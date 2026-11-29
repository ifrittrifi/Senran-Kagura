// SENRAN KAGURA Burst Re:Newal — stage viewer (runtime milestone 1).
// Loads every tmd0 mesh from a CAT on the SD card and renders it with a free
// camera. Assets are read from the user's own game files; nothing is bundled.
//
// SD layout:  sdmc:/switch/Senran-Switch/Senran-Switch.nro
//             sdmc:/switch/Senran-Switch/GameData/...   same layout as the PC game GameData
// Log:        sdmc:/switch/Senran-Switch/log.txt
//
// Controls: L stick move, R stick look, ZL/ZR down/up, hold B fast,
//           L/R previous/next scene, D-pad left/right motion, D-pad up pause motion,
//           A textures on/off, Y wireframe, X reset camera, - HUD on/off, + exit.
#include <EGL/egl.h>
#include <EGL/eglext.h>
#include <glad/glad.h>
#include <switch.h>

#include <algorithm>
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <dirent.h>
#include <functional>
#include <map>
#include <unordered_map>
#include <string>
#include <strings.h>
#include <sys/stat.h>
#include <vector>

#include "cat.hpp"
#include "tex.hpp"
#include "anim.hpp"
#include "font.h"
#include "gameshader.hpp"

#ifndef GL_COMPRESSED_RGBA_S3TC_DXT1_EXT
#define GL_COMPRESSED_RGBA_S3TC_DXT1_EXT 0x83F1
#define GL_COMPRESSED_RGBA_S3TC_DXT3_EXT 0x83F2
#define GL_COMPRESSED_RGBA_S3TC_DXT5_EXT 0x83F3
#endif

static const char* kDir = "sdmc:/switch/Senran-Switch";
static uint32_t kMaxTexDim = 1024;                // see uploadTex(); raised in full-memory mode
static uint64_t kTexBudget = 160ull << 20;
static uint64_t g_texBytes = 0;
// m_SasParameter.x time unit is not yet known; tuned on hardware against the game.
static const char* kStateNames[] = {"NTRL", "BRK0", "BRK1", "BRK2", "BRK3", "BRKS"};
static const float kLightScale = 1.0f;      // baked lightmaps are stored dark (game applies exposure later)
static const float kWaterSpeed = 0.08f;     // water surface drift (WTR*), uv per second
static FILE* g_log = nullptr;
static gs::Lib g_gs;  // translated game shaders (sdmc:/switch/Senran-Switch/GameData/Shaders)

static void logf(const char* fmt, ...) {
    if (!g_log) return;
    va_list ap;
    va_start(ap, fmt);
    vfprintf(g_log, fmt, ap);
    va_end(ap);
    fputc('\n', g_log);
    fflush(g_log);
}

// ------------------------------------------------------------------ EGL
static EGLDisplay s_display;
static EGLContext s_context;
static EGLSurface s_surface;

static bool initEgl(NWindow* win) {
    s_display = eglGetDisplay(EGL_DEFAULT_DISPLAY);
    if (!s_display || !eglInitialize(s_display, nullptr, nullptr)) return false;
    if (eglBindAPI(EGL_OPENGL_API) == EGL_FALSE) return false;
    EGLConfig config;
    EGLint numConfigs;
    static const EGLint attrs[] = {EGL_RENDERABLE_TYPE, EGL_OPENGL_BIT,
                                   EGL_RED_SIZE, 8, EGL_GREEN_SIZE, 8,
                                   EGL_BLUE_SIZE, 8, EGL_ALPHA_SIZE, 8,
                                   EGL_DEPTH_SIZE, 24, EGL_STENCIL_SIZE, 8, EGL_NONE};
    eglChooseConfig(s_display, attrs, &config, 1, &numConfigs);
    if (numConfigs == 0) return false;
    s_surface = eglCreateWindowSurface(s_display, config, win, nullptr);
    if (!s_surface) return false;
    static const EGLint ctx[] = {EGL_CONTEXT_OPENGL_PROFILE_MASK_KHR,
                                 EGL_CONTEXT_OPENGL_CORE_PROFILE_BIT_KHR,
                                 EGL_CONTEXT_MAJOR_VERSION_KHR, 4,
                                 EGL_CONTEXT_MINOR_VERSION_KHR, 3, EGL_NONE};
    s_context = eglCreateContext(s_display, config, EGL_NO_CONTEXT, ctx);
    if (!s_context) return false;
    eglMakeCurrent(s_display, s_surface, s_surface, s_context);
    return true;
}

static void deinitEgl() {
    if (!s_display) return;
    eglMakeCurrent(s_display, EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT);
    if (s_context) eglDestroyContext(s_display, s_context);
    if (s_surface) eglDestroySurface(s_display, s_surface);
    eglTerminate(s_display);
    s_display = nullptr;
}

// ------------------------------------------------------------------ GL
static const char* kVs = R"(#version 430 core
layout(location = 0) in vec3 aPos;
layout(location = 1) in vec2 aUv;
layout(location = 2) in vec4 aW;
layout(location = 3) in uvec4 aI;
layout(location = 4) in vec4 aUv12;
layout(location = 5) in vec4 aCol;
uniform mat4 uMvp;
uniform vec2 uUvOfs;   // NRS*/ADS* VS: uv0 - m_Param[1].xy (material key curves)
uniform int uSkinned;
layout(std430, binding = 0) readonly buffer Bones { mat4 uBones[]; };
out vec3 vWorld;
out vec2 vUv;
out vec4 vUv12;
out vec4 vCol;
void main() {
    vec4 p = vec4(aPos, 1.0);
    if (uSkinned != 0) {
        float ws = aW.x + aW.y + aW.z + aW.w;
        vec4 w = ws > 0.0 ? aW / ws : vec4(1, 0, 0, 0);
        p = w.x * (uBones[aI.x] * p) + w.y * (uBones[aI.y] * p) +
            w.z * (uBones[aI.z] * p) + w.w * (uBones[aI.w] * p);
        p.w = 1.0;
    }
    vWorld = p.xyz; vUv = aUv - uUvOfs; vUv12 = aUv12; vCol = aCol; gl_Position = uMvp * p;
}
)";

static const char* kFs = R"(#version 430 core
in vec3 vWorld;
in vec2 vUv;
in vec4 vUv12;
in vec4 vCol;
uniform sampler2D uTex;
uniform sampler2D uTex2;
uniform sampler2D uMulMap;   // multiMap (baked lightmap, uv1)
uniform sampler2D uAddMap;   // addMap (uv1)
uniform sampler2D uBlendMap; // MT* blendMap (uv1)
uniform float uAlphaRef;     // m_Param[0].w: discard if alpha <= ref
uniform float uLightScale;
uniform int uDebug;          // 1: colour by material handling
uniform int uHasLm;          // multiMap/addMap bound (else lighting term = 1)
uniform vec3 uFcs;           // m_FieldColorScale.xyz (stage table, exe 0x14018B166)
uniform vec4 uFogColor;      // m_NearFogColor, a = fog strength
uniform vec2 uFogNF;         // m_FogParameter.xy * 0.01 (near, far)
uniform int uFogOn;
uniform float uSasX;         // m_SasParameter.x = 0.4 + game seconds (exe 0x1402A3950)
uniform vec4 uFls;           // FLS0 params p0..p3
uniform float uFls4;         // FLS0 p4
uniform int uSkinned;        // characters: textures carry painted (toon) shading -> unlit, no fog
uniform float uUseTex;
uniform int uMode;        // 0 opaque, 1 flowing alpha (MTA*), 2 water (WTR*)
uniform float uTime;
uniform vec4 uScroll;     // layer1.xy, layer2.xy (uv units per second)
uniform float uTile;
uniform vec3 uMin;
uniform vec3 uMax;
uniform vec3 uEye;
uniform float uWire;
out vec4 oColor;
const vec3 kSun = normalize(vec3(0.35, 0.85, 0.40));
void main() {
    if (uWire > 0.5) { oColor = vec4(0.1, 1.0, 0.4, 1.0); return; }
    vec3 n = normalize(cross(dFdx(vWorld), dFdy(vWorld)));
    float l = 0.30 + 0.70 * abs(dot(n, kSun));
    float h = clamp((vWorld.y - uMin.y) / max(uMax.y - uMin.y, 1e-3), 0.0, 1.0);
    vec3 base = mix(vec3(0.45, 0.50, 0.42), vec3(0.85, 0.80, 0.70), h);
    float alpha = 1.0;
    vec3 V = normalize(uEye - vWorld);
    if (uUseTex > 0.5 && uMode == 1) {
        // MTA* VS #156/#78/#255/#260: t = 1 + m_SasParameter.x; uvA = uv + t*(P1.x, -P1.y),
        // uvB = uv + t*(P1.z, -P1.w). PS #93/#313: (colorMap(uvA) * (multi+add)(uv1)
        // + colorMap2(uvB)) * vertex colour * 0.5; alpha test m_Param[0].w.
        float t = 1.0 + uSasX;
        vec2 uvA = vUv + t * vec2(uScroll.x, -uScroll.y);
        vec2 uvB = vUv + t * vec2(uScroll.z, -uScroll.w);
        vec4 c0 = texture(uTex, uvA);
        if (c0.a <= uAlphaRef) discard;
        vec3 lm = uHasLm != 0 ? texture(uMulMap, vUv12.xy).rgb + texture(uAddMap, vUv12.xy).rgb : vec3(1.0);
        vec4 c2 = texture(uTex2, uvB);
        base = (c0.rgb * lm + c2.rgb) * vCol.rgb * 0.5;
        alpha = (c0.a + c2.a) * vCol.a * 0.5;
        l = 1.0;
    } else if (uUseTex > 0.5 && uMode == 6) {
        // FLS0 PS #102: two flow-mapped layers. time = p0 * m_SasParameter.x, cycles p2 / p4,
        // strengths p1 / p3; layer 1 on uv1; out = mix(L0, L1, L1.a * vertex alpha).
        float tt = uFls.x * uSasX;
        float ph0 = tt / uFls.z, ph1 = tt / uFls4;
        float z0 = fract(ph0 * 0.5), y0 = fract(ph0 * 0.5 + 0.5);
        float w0 = z0 > 0.5 ? 2.0 * (1.0 - z0) : 2.0 * z0;
        vec2 f0 = (texture(uMulMap, vUv).xy * 2.0 - 1.0) * uFls.y;
        vec4 L0 = mix(texture(uTex, vUv + f0 * y0), texture(uTex, vUv + f0 * z0), w0);
        float z1 = fract(ph1 * 0.5), y1 = fract(ph1 * 0.5 + 0.5);
        float w1 = z1 > 0.5 ? 2.0 * (1.0 - z1) : 2.0 * z1;
        vec2 f1 = (texture(uAddMap, vUv12.xy).xy * 2.0 - 1.0) * uFls.w;
        vec4 L1 = mix(texture(uTex2, vUv12.xy + f1 * y1), texture(uTex2, vUv12.xy + f1 * z1), w1);
        vec4 o = mix(L0, L1, L1.a * vCol.a);
        base = o.rgb;
        l = 1.0;
    } else if (uUseTex > 0.5 && uMode == 2) {
        // Game shader (water VS #374 / PS #227): two normal maps,
        // uvA = uv - P1.xy, uvB = (uv.x - P1.x, uv.y - 0.1 * P1.y), both * tile.
        // WTR0 (VS #235 / PS #234): uvA = (uv - P1.xy) * 9, uvB = (uv - P1.zw) * 9,
        // P1 = m_Param[1] from the material key curves.
        vec2 uvA = (vUv - uScroll.xy) * 9.0;
        vec2 uvB = (vUv - uScroll.zw) * 9.0;
        vec3 n1 = texture(uTex, uvA).xyz - 0.5;
        vec3 n2 = texture(uTex2, uvB).xyz - 0.5;
        vec3 nt = normalize(n1 * 2.0 + n2 * 2.0);
        vec3 N = normalize(vec3(nt.x, nt.z, nt.y));  // tangent z -> world up
        float fres = pow(1.0 - max(dot(N, V), 0.0), 3.0);
        float spec = pow(max(dot(reflect(-kSun, N), V), 0.0), 64.0);
        float ripple = clamp(0.5 + 1.6 * dot(N.xz, vec2(0.6, 0.8)), 0.0, 1.0);
        vec3 deep = vec3(0.04, 0.20, 0.24), sky = vec3(0.62, 0.78, 0.88);
        base = mix(deep, sky, clamp(0.15 + 0.55 * fres + 0.45 * ripple, 0.0, 1.0)) + spec * 0.9;
        alpha = 0.72 + 0.23 * fres;
        l = 1.0;
    } else if (uUseTex > 0.5 && (uMode == 4 || uMode == 5)) {
        // Game PS (BGS/BGG #62, MT* #57): colour * (multiMap + addMap)(uv1) * vertex colour.
        // MT*: second layer colorMap2 (uv2), weight w = max(a0 - (1 - blend.x), 0) * vcol.a.
        vec4 c0 = texture(uTex, vUv);
        if (c0.a <= uAlphaRef) discard;
        vec3 diff = c0.rgb;
        if (uMode == 5) {
            float k = max(c0.a - (1.0 - texture(uBlendMap, vUv12.xy).x), 0.0);
            float w = k * vCol.a;
            diff = c0.rgb * w + texture(uTex2, vUv12.zw).rgb * (1.0 - w);
        }
        vec3 lm = texture(uMulMap, vUv12.xy).rgb + texture(uAddMap, vUv12.xy).rgb;
        base = min(diff * lm * vCol.rgb * uLightScale, vec3(1.0));
        l = 1.0;
    } else if (uUseTex > 0.5 && uMode == 3) {
        // VFG/LMP/LMB/ADS*/SBS* PS (#261/#123/#129/#306): colorMap * vertex colour
        // * (multiMap + addMap)(uv1); alpha = colorMap.a * vertex alpha; blend = exe state per
        // material flag (set on the CPU side).
        vec4 c0 = texture(uTex, vUv);
        if (c0.a <= uAlphaRef) discard;
        vec3 lm = uHasLm != 0 ? texture(uMulMap, vUv12.xy).rgb + texture(uAddMap, vUv12.xy).rgb : vec3(1.0);
        oColor = vec4(c0.rgb * vCol.rgb * lm, c0.a * vCol.a);
        return;
    } else if (uUseTex > 0.5) {
        vec4 t = texture(uTex, vUv);
        if (t.a < 0.25) discard;
        base = t.rgb;
        l = 0.55 + 0.45 * l;
    }
    if (uDebug != 0) {
        // 0 fallback = magenta, 1 flow = cyan, 2 water = blue, 3 additive = yellow,
        // 4 lightmapped = green, 5 terrain blend = orange
        vec3 mc = uMode == 1 ? vec3(0, 1, 1) : uMode == 2 ? vec3(0.1, 0.3, 1) : uMode == 3 ? vec3(1, 1, 0)
                : uMode == 4 ? vec3(0.2, 1, 0.2) : uMode == 5 ? vec3(1, 0.55, 0)
                : uMode == 6 ? vec3(0.6, 0.3, 1) : vec3(1, 0, 1);
        if (uUseTex < 0.5) mc = vec3(0.5);
        oColor = vec4(mc * (0.35 + 0.65 * dot(base * l, vec3(0.333))), alpha);
        return;
    }
    if (uSkinned != 0 && uUseTex > 0.5) { oColor = vec4(base, alpha); return; }
    // Stage PS tail (e.g. #57): c = colour * m_FieldColorScale; f = saturate((far - d) /
    // (far - near)) from the VS (#156); fogged = mix(fogColour, c, f); out = mix(fogged, c, 1 - a).
    vec3 c = base * l * uFcs;
    if (uFogOn != 0) {
        float d = length(vWorld - uEye);
        float f = clamp((uFogNF.y - d) / max(uFogNF.y - uFogNF.x, 1e-4), 0.0, 1.0);
        vec3 fogged = mix(uFogColor.rgb, c, f);
        c = mix(fogged, c, 1.0 - uFogColor.a);
    }
    oColor = vec4(c, alpha);
}
)";

static GLuint compile(GLenum type, const char* src) {
    GLuint s = glCreateShader(type);
    glShaderSource(s, 1, &src, nullptr);
    glCompileShader(s);
    GLint ok = 0;
    glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        char buf[1024];
        glGetShaderInfoLog(s, sizeof buf, nullptr, buf);
        logf("shader error: %s", buf);
    }
    return s;
}

static GLuint makeProgram() {
    GLuint p = glCreateProgram();
    GLuint v = compile(GL_VERTEX_SHADER, kVs), f = compile(GL_FRAGMENT_SHADER, kFs);
    glAttachShader(p, v);
    glAttachShader(p, f);
    glLinkProgram(p);
    glDeleteShader(v);
    glDeleteShader(f);
    return p;
}

struct GpuSub { GLuint first; GLsizei count; GLuint tex, tex2; int mode; float scroll[4]; float tile; float period[4]; float mpu, height; int group; bool cull; uint8_t sizeBits; uint8_t stateBits; GLuint mul = 0, add = 0, blend = 0; float alphaRef = 0.25f;
    int blendIdx = 0;            // exe blend state index (flag column of the shader table)
    // material key curves (sk::Material::animStart/animCount), sampled every frame
    int animKind = 0;            // 0 none, 1 uv0 offset (NRS/ADS/ADT/SBS), 2 water P1
    float prm[8] = {};
    uint32_t aStart[8] = {};
    uint16_t aCount[8] = {};
    int tableFlag = 0;           // shader-table flag of the material tag (blend state in the _a pass)
    // game shader path (gameshader.hpp): normalised tag, texture per material slot (register tj),
    // m_Param floats (params 0..15, curves per param), program for (tag, runtime vertex mask)
    char gtag[5] = {};
    GLuint slotTex[8] = {};
    float gprm[32] = {};
    uint32_t gaS[32] = {};
    uint16_t gaC[32] = {};
    GLuint gprog = 0;
    bool noFog = false;          // LMB PS #129: colour * m_FieldColorScale only, no fog term
};

struct GpuMesh {
    GLuint vao = 0, vbo = 0, ebo = 0, sbo = 0, vbo2 = 0, cbo = 0;
    GLsizei count = 0;
    std::vector<GpuSub> subs;
    // skinning
    std::vector<sk::MeshData::Bone> bones;
    std::vector<float> invBind, palette;  // 16 floats per bone
    bool skinned = false;
    bool isBody = false;  // loaded from Model/Costume (the character's body)
    GLuint gvao = 0, nbo = 0, tbo = 0, bbo = 0;  // game shader vertex layout (fixed locations)
    uint32_t rmask = 0;                          // runtime vertex mask (exe 0x1402BAAB0)
    int fieldPass = 0;    // Field model pass from its name (exe 0x14015E3C6): "_o" 1, "_a" 2, else 0
    bool field = false;   // mesh from a Field CAT (posed by poseStage, never attached to a body)
    int stageAnim = -1;   // Field CATs: index into Scene::stageAnims (node animation, e.g. bg16 lava)
    bool isFace = false;  // Model/Playable/plNN_00 (face, expression parts per draw group)
    uint32_t ngroups = 0;
    std::vector<std::string> groupTags;
    std::vector<uint8_t> matKeys;  // material key curves (8 B per key)
    uint8_t stateMask = 0;
    uint8_t sizeMask = 0;   // union of body-size variants (1 BAKU, 2 HIN)  // union of clothing states this model has (0 = none tagged)
    std::vector<uint8_t> groupVis;  // per draw group, from Motion/*_vis.cat; empty = all visible
};

struct Scene {
    std::vector<GpuMesh> meshes;
    std::vector<GLuint> textures;
    uint32_t texLoaded = 0, texFailed = 0;
    float bmin[3] = {0, 0, 0}, bmax[3] = {1, 1, 1};
    uint64_t tris = 0, verts = 0;
    // Stage post-effect record (postfx.txt from senran_postfx_extract.py)
    bool hasFx = false;
    float fcs[3] = {1, 1, 1}, fogColor[4] = {0, 0, 0, 0}, fogNear = 0, fogFar = 0;
    // exe defaults (0x1402A1B31 / 0x1400B8E50) until a postfx.txt record is read
    float shadowCol[4] = {0.15f, 0.25f, 0.35f, 1.0f}, shadowDir[3] = {0, -1, 0}, rim[4] = {0, 0, 0, 0};
    float charaLight[2] = {6.0831857f, 0.62831855f};  // radians
    float fogRaw[2] = {4000.0f, 100000.0f};            // m_FogParameter.xy as in the cbuffer
    float bodyScale = 1.0f;  // plbodyscl.bin root scale for this character (logged only)
    struct BoneScl { float off[3], scl[3]; };
    std::unordered_map<uint32_t, BoneScl> boneScl;  // bone hash -> plbodyscl entry (body only)
    bool ninja = false;  // body costume is Model/Costume/Ninja (face iris variant NNJ)
    std::map<std::string, std::pair<int, int>> matStats;  // shader tag -> (subs, render mode)
    std::vector<sk::Anim> stageAnims;  // Field CATs: tmo1 per mesh (same order as the tmd0 list)
    std::vector<sk::Anim> anims;  // character scenes: Motion/Player/plNN_act.cat
    // Texture-by-name across all CATs of a scene: a costume may carry a 4x4 placeholder
    // (e.g. skin00_EE) while the character CAT holds the real 1024x1024 texture.
    struct TexRef { std::string path; int group = -1, entry = -1; uint64_t pixels = 0; };
    std::unordered_map<std::string, TexRef> bestByName;
    // Character texture overrides (exe 0x140130A60): model path -> texture name -> candidate
    // sources {cat path, texture name}, first one holding the name wins.
    std::unordered_map<std::string, std::unordered_map<std::string,
        std::vector<std::pair<std::string, std::string>>>> texOverride;
    std::unordered_map<std::string, uint64_t> pixelsAt;   // "path#g#e" -> w*h
    std::unordered_map<std::string, GLuint> texByKey;     // "path#g#e" -> GL id
    int anim = -1;
    float animTime = 0;
    bool attachLogged = false;

    void clear() {
        bestByName.clear();
        texOverride.clear();
        pixelsAt.clear();
        texByKey.clear();
        matStats.clear();
        bodyScale = 1.0f;
        boneScl.clear();
        hasFx = false;
        fcs[0] = fcs[1] = fcs[2] = 1;
        shadowCol[0] = 0.15f; shadowCol[1] = 0.25f; shadowCol[2] = 0.35f; shadowCol[3] = 1.0f;
        shadowDir[0] = 0; shadowDir[1] = -1; shadowDir[2] = 0;
        rim[0] = rim[1] = rim[2] = rim[3] = 0;
        charaLight[0] = 6.0831857f; charaLight[1] = 0.62831855f;
        anims.clear();
        stageAnims.clear();
        anim = -1;
        animTime = 0;
        attachLogged = false;
        for (auto& m : meshes) {
            if (m.sbo) glDeleteBuffers(1, &m.sbo);
            if (m.vbo2) glDeleteBuffers(1, &m.vbo2);
            if (m.cbo) glDeleteBuffers(1, &m.cbo);
            glDeleteBuffers(1, &m.vbo);
            glDeleteBuffers(1, &m.ebo);
            glDeleteVertexArrays(1, &m.vao);
        }
        meshes.clear();
        if (!textures.empty()) glDeleteTextures((GLsizei)textures.size(), textures.data());
        textures.clear();
        g_texBytes = 0;
        tris = verts = 0;
        texLoaded = texFailed = 0;
    }
};

// Texture memory budget: large stages (bg03 ~160 MB of textures) exhausted memory when
// launched as an applet. Mip levels above kMaxTexDim are skipped; once a scene passes
// kTexBudget the cap drops to 512.

static void logMemory(const char* tag) {
    u64 total = 0, used = 0;
    svcGetInfo(&total, InfoType_TotalMemorySize, CUR_PROCESS_HANDLE, 0);
    svcGetInfo(&used, InfoType_UsedMemorySize, CUR_PROCESS_HANDLE, 0);
    logf("memory %s: used %llu MB / %llu MB, textures %llu MB", tag, (unsigned long long)(used >> 20),
         (unsigned long long)(total >> 20), (unsigned long long)(g_texBytes >> 20));
}

static GLuint uploadTex(const sk::TexImage& t) {
    GLenum cf = 0, fmt = 0, type = GL_UNSIGNED_BYTE;
    uint32_t cap = g_texBytes > kTexBudget ? 512 : kMaxTexDim;
    size_t base = 0;
    while (base + 1 < t.mips.size() && std::max(t.w >> base, t.h >> base) > cap) base++;
    switch (t.fmt) {
        case sk::TexFmt::BC1: cf = GL_COMPRESSED_RGBA_S3TC_DXT1_EXT; break;
        case sk::TexFmt::BC2: cf = GL_COMPRESSED_RGBA_S3TC_DXT3_EXT; break;
        case sk::TexFmt::BC3: cf = GL_COMPRESSED_RGBA_S3TC_DXT5_EXT; break;
        case sk::TexFmt::BC4: cf = GL_COMPRESSED_RED_RGTC1; break;
        case sk::TexFmt::BC5: cf = GL_COMPRESSED_RG_RGTC2; break;
        case sk::TexFmt::BC7: cf = GL_COMPRESSED_RGBA_BPTC_UNORM; break;
        case sk::TexFmt::RGBA8: fmt = GL_BGRA; break;
        case sk::TexFmt::BGR8: fmt = GL_BGR; break;
        default: return 0;
    }
    GLuint id;
    glGenTextures(1, &id);
    glBindTexture(GL_TEXTURE_2D, id);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    for (size_t l = base; l < t.mips.size(); l++) {
        uint32_t w = std::max(1u, t.w >> l), h = std::max(1u, t.h >> l);
        if (cf)
            glCompressedTexImage2D(GL_TEXTURE_2D, (GLint)(l - base), cf, w, h, 0,
                                   (GLsizei)t.mips[l].size(), t.mips[l].data());
        else
            glTexImage2D(GL_TEXTURE_2D, (GLint)(l - base), fmt == GL_BGR ? GL_RGB8 : GL_RGBA8, w, h, 0,
                         fmt, type, t.mips[l].data());
        g_texBytes += t.mips[l].size();
    }
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAX_LEVEL, (GLint)(t.mips.size() - 1 - base));
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER,
                    t.mips.size() - base > 1 ? GL_LINEAR_MIPMAP_LINEAR : GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    if (glGetError() != GL_NO_ERROR) { glDeleteTextures(1, &id); return 0; }
    return id;
}

static bool decodeGroupEntry(sk::CatReader& r, const sk::TexGroup& g, int ti, sk::TexImage& img) {
    if (g.gnf) {
        std::vector<uint8_t> buf(g.size);
        if (!r.read(g.off, buf.data(), buf.size())) return false;
        auto list = sk::parseGnf(buf.data(), buf.size());
        return (size_t)ti < list.size() && sk::decodeGnf(buf.data(), buf.size(), list[ti], img);
    }
    if ((size_t)ti >= g.entries.size()) return false;
    std::vector<uint8_t> b(g.entries[ti].second);
    return r.read(g.entries[ti].first, b.data(), b.size()) && sk::decodeDds(b.data(), b.size(), img);
}

static std::string texKey(const std::string& path, int g, int e) {
    return path + "#" + std::to_string(g) + "#" + std::to_string(e);
}

// Pre-scan: texture names and sizes of every CAT in the scene.
static void scanSceneTextures(const std::vector<std::string>& paths, Scene& sc) {
    for (auto& pathIn : paths) {
        if (pathIn.rfind("anim:", 0) == 0 || pathIn.rfind("vis:", 0) == 0 || pathIn.rfind("scl:", 0) == 0 ||
            pathIn.rfind("ovr:", 0) == 0) continue;
        // "tex:" = texture source only (no meshes): Costume/Bura for the bura00_00_EE placeholder
        const std::string path = pathIn.rfind("tex:", 0) == 0 ? pathIn.substr(4) : pathIn;
        FILE* f = fopen(path.c_str(), "rb");
        if (!f) continue;
        fseeko(f, 0, SEEK_END);
        uint64_t size = (uint64_t)ftello(f);
        sk::CatReader r(f);
        std::vector<std::pair<uint64_t, uint64_t>> ml;
        std::vector<sk::TexGroup> gs;
        sk::collect(r, 0, size, ml, gs);
        for (size_t gi = 0; gi < gs.size(); gi++) {
            const auto& g = gs[gi];
            std::vector<uint64_t> px;
            if (g.gnf) {
                std::vector<uint8_t> hd(std::min<uint64_t>(g.size, 0x2100));
                if (r.read(g.off, hd.data(), hd.size()))
                    for (auto& t : sk::parseGnf(hd.data(), hd.size())) px.push_back((uint64_t)t.w * t.h);
            } else {
                for (auto& e : g.entries) {
                    uint8_t hd[20] = {0};
                    uint64_t p = 0;
                    if (e.second >= 20 && r.read(e.first, hd, 20) && !memcmp(hd, "DDS ", 4))
                        p = (uint64_t)sk::le32(hd + 12) * sk::le32(hd + 16);
                    px.push_back(p);
                }
            }
            for (size_t ti = 0; ti < px.size(); ti++) {
                sc.pixelsAt[texKey(path, (int)gi, (int)ti)] = px[ti];
                if (ti < g.names.size()) {
                    auto& best = sc.bestByName[g.names[ti]];
                    if (px[ti] > best.pixels) best = {path, (int)gi, (int)ti, px[ti]};
                }
            }
        }
        fclose(f);
    }
}

// Material key curve (tmd0 +0x60): keys [start, start+count) of {u16 frame, u16 flags, f32 value},
// linear between keys, repeating over the last key's frame (curves end on whole uv units, so the
// wrap is seamless). frame = game frames (60 per second).
static float sampleKeys(const std::vector<uint8_t>& k, uint32_t start, uint32_t count, float frame) {
    if ((uint64_t)(start + count) * 8 > k.size() || !count) return 0.0f;
    auto fr = [&](uint32_t i) { uint16_t f; memcpy(&f, &k[8ull * (start + i)], 2); return (float)f; };
    auto val = [&](uint32_t i) { float v; memcpy(&v, &k[8ull * (start + i) + 4], 4); return v; };
    if (count == 1) return val(0);
    float last = fr(count - 1);
    if (last > 0) frame = fmodf(frame, last);
    if (frame <= fr(0)) return val(0);
    uint32_t lo = 0, hi = count - 1;
    while (hi - lo > 1) { uint32_t mid = (lo + hi) / 2; if (fr(mid) <= frame) lo = mid; else hi = mid; }
    float f0 = fr(lo), f1 = fr(hi);
    float t = f1 > f0 ? (frame - f0) / (f1 - f0) : 0.0f;
    return val(lo) + (val(hi) - val(lo)) * t;
}

// Blend states created by the exe (0x140283A90 from the table at 0x140747220, 20 B each):
// 0 SRC_ALPHA/INV_SRC_ALPHA ADD, 1 SRC_ALPHA/ONE ADD, 2 SRC_ALPHA/ONE REV_SUB,
// 3 INV_SRC_COLOR/DEST_COLOR, 4 INV_DEST_COLOR/INV_SRC_ALPHA, 5 SRC_COLOR/INV_SRC_ALPHA,
// 6 SRC_COLOR/ONE ADD, 7 SRC_COLOR/ONE REV_SUB, 8 off, 9 off + no colour write.
static void applyBlend(int i) {
    static const GLenum src[] = {GL_SRC_ALPHA, GL_SRC_ALPHA, GL_SRC_ALPHA, GL_ONE_MINUS_SRC_COLOR,
                                 GL_ONE_MINUS_DST_COLOR, GL_SRC_COLOR, GL_SRC_COLOR, GL_SRC_COLOR};
    static const GLenum dst[] = {GL_ONE_MINUS_SRC_ALPHA, GL_ONE, GL_ONE, GL_DST_COLOR,
                                 GL_ONE_MINUS_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_ONE, GL_ONE};
    if (i == 8 || i == 9) { glBlendFunc(GL_ONE, GL_ZERO); glBlendEquation(GL_FUNC_ADD); return; }  // blending off
    if (i < 0 || i > 7) i = 0;
    glBlendFunc(src[i], dst[i]);
    glBlendEquation((i == 2 || i == 7) ? GL_FUNC_REVERSE_SUBTRACT : GL_FUNC_ADD);
}

// Shader-table flag per material tag (docs/SHADER_TABLE.md, exe 0x7066D0).
static int blendFlagFor(const char* t) {
    struct F { const char* tag; int flag; };
    static const F tab[] = {{"LMB", 6}, {"NEB", 6}, {"ADS", 1}, {"ADT", 1}, {"BAD", 1}, {"BAR0", 1},
                            {"BAR1", 2}, {"SBS", 2}, {"PRN", 9}};
    for (auto& f : tab)
        if (!strncmp(t, f.tag, strlen(f.tag))) return f.flag;
    return 0;
}

static int loadCatInto(const std::string& path, Scene& sc) {
    FILE* f = fopen(path.c_str(), "rb");
    if (!f) { logf("open failed: %s", path.c_str()); return 0; }
    fseeko(f, 0, SEEK_END);
    uint64_t size = (uint64_t)ftello(f);
    sk::CatReader r(f);

    std::vector<std::pair<uint64_t, uint64_t>> meshList;
    std::vector<sk::TexGroup> groups;
    std::vector<std::string> meshNames;
    sk::collect(r, 0, size, meshList, groups, 0, &meshNames);
    logf("%s: tmd0=%zu texture groups=%zu", path.c_str(), meshList.size(), groups.size());
    // Field CATs carry one tmo1 per model (bg16: 05_bg16_01 has 60 frames / 20 bones of node
    // animation, the rest are empty). Same order as the tmd0 list.
    std::vector<int> meshAnim(meshList.size(), -1);
    if (path.find("/Field/") != std::string::npos) {
        std::vector<std::pair<uint64_t, uint64_t>> tmo;
        r.walk(0, size, [&](uint64_t o, uint64_t n, const uint8_t* m) {
            if (!memcmp(m, "tmo1", 4)) tmo.push_back({o, n});
        });
        // first N tmo1 leaves = per-model motions (a later one is the camera, 00/03/00/01.tmo1)
        if (tmo.size() >= meshList.size())
            for (size_t i = 0; i < meshList.size(); i++) {
                if (tmo[i].second <= 0x80 || tmo[i].second > (16u << 20)) continue;
                std::vector<uint8_t> b(tmo[i].second);
                sk::Anim an;
                if (r.read(tmo[i].first, b.data(), b.size()) && an.parse(b.data(), b.size()) && an.frames > 1) {
                    an.name = "stage" + std::to_string(i);
                    meshAnim[i] = (int)sc.stageAnims.size();
                    sc.stageAnims.push_back(std::move(an));
                    logf("  stage anim for mesh %zu: %u frames", i, sc.stageAnims.back().frames);
                }
            }
    }

    // texture cache: (group, index) -> GL id
    std::vector<std::vector<GLuint>> cache(groups.size());
    std::vector<uint8_t> gnfBuf;
    int gnfBufGroup = -1;
    auto getTex = [&](size_t gi, int ti) -> GLuint {
        if (gi >= groups.size() || ti < 0) return 0;
        auto& g = groups[gi];
        // tmd0 texture table entry i (+0x78, 12 B: u32 name CRC (table 0x14060FCC0, init =
        // strlen), u16 index) = own texture group entry i. Only characters get replacements, from
        // the exe's explicit name lists (0x140130A60); everything else binds its own texture.
        if ((size_t)ti < g.names.size()) {
            auto mo = sc.texOverride.find(path);
            if (mo != sc.texOverride.end()) {
                auto o = mo->second.find(g.names[ti]);
                if (o != mo->second.end())
                    for (auto& src : o->second) {
                        std::string key = src.first + "#" + src.second;
                        auto hit = sc.texByKey.find(key);
                        if (hit != sc.texByKey.end()) { if (hit->second) return hit->second; continue; }
                        GLuint id = 0;
                        FILE* f2 = fopen(src.first.c_str(), "rb");
                        if (f2) {
                            fseeko(f2, 0, SEEK_END);
                            uint64_t sz2 = (uint64_t)ftello(f2);
                            sk::CatReader r2(f2);
                            std::vector<std::pair<uint64_t, uint64_t>> ml2;
                            std::vector<sk::TexGroup> gs2;
                            sk::collect(r2, 0, sz2, ml2, gs2);
                            // exe 0x1400645E0: first texture group of the file holding the name
                            for (auto& g2 : gs2) {
                                auto nit = std::find(g2.names.begin(), g2.names.end(), src.second);
                                if (nit == g2.names.end()) continue;
                                sk::TexImage img;
                                if (decodeGroupEntry(r2, g2, (int)(nit - g2.names.begin()), img)) id = uploadTex(img);
                                break;
                            }
                            fclose(f2);
                        }
                        sc.texByKey[key] = id;
                        if (id) {
                            sc.textures.push_back(id);
                            sc.texLoaded++;
                            logf("    texture %s <- %s from %s", g.names[ti].c_str(), src.second.c_str(), src.first.c_str());
                            return id;
                        }
                    }
            }
        }
        auto& c = cache[gi];
        if (c.size() <= (size_t)ti) c.resize(ti + 1, (GLuint)-1);
        if (c[ti] != (GLuint)-1) return c[ti];
        sk::TexImage img;
        bool ok = false;
        if (g.gnf) {
            if (gnfBufGroup != (int)gi) {
                gnfBuf.resize(g.size);
                if (!r.read(g.off, gnfBuf.data(), gnfBuf.size())) gnfBuf.clear();
                gnfBufGroup = (int)gi;
            }
            auto list = sk::parseGnf(gnfBuf.data(), gnfBuf.size());
            if ((size_t)ti < list.size()) ok = sk::decodeGnf(gnfBuf.data(), gnfBuf.size(), list[ti], img);
        } else if ((size_t)ti < g.entries.size()) {
            std::vector<uint8_t> b(g.entries[ti].second);
            if (r.read(g.entries[ti].first, b.data(), b.size()))
                ok = sk::decodeDds(b.data(), b.size(), img);
        }
        GLuint id = ok ? uploadTex(img) : 0;
        if (id) { sc.textures.push_back(id); sc.texLoaded++; }
        else { sc.texFailed++; logf("    texture g%zu #%d not loaded (%s)", gi, ti, ok ? "upload" : "decode"); }
        c[ti] = id;
        return id;
    };

    int n = 0, failed = 0;
    for (size_t mi = 0; mi < meshList.size(); mi++) {
        uint64_t off = meshList[mi].first, len = meshList[mi].second;
        sk::MeshData md;
        std::string err;
        if (!sk::load_tmd0(r, off, len, md, err)) {
            failed++;
            logf("  tmd0 @0x%llX FAILED %s", (unsigned long long)off, err.c_str());
            continue;
        }
        std::vector<float> vtx(5 * (md.pos.size() / 3));
        for (size_t v = 0; v < md.pos.size() / 3; v++) {
            memcpy(&vtx[5 * v], &md.pos[3 * v], 12);
            vtx[5 * v + 3] = md.uv[2 * v];
            vtx[5 * v + 4] = md.uv[2 * v + 1];
        }
        GpuMesh g;
        glGenVertexArrays(1, &g.vao);
        glBindVertexArray(g.vao);
        glGenBuffers(1, &g.vbo);
        glBindBuffer(GL_ARRAY_BUFFER, g.vbo);
        glBufferData(GL_ARRAY_BUFFER, vtx.size() * 4, vtx.data(), GL_STATIC_DRAW);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 20, nullptr);
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 20, (void*)12);
        glEnableVertexAttribArray(1);
        glGenBuffers(1, &g.vbo2);
        glBindBuffer(GL_ARRAY_BUFFER, g.vbo2);
        glBufferData(GL_ARRAY_BUFFER, md.uv12.size() * 4, md.uv12.data(), GL_STATIC_DRAW);
        glVertexAttribPointer(4, 4, GL_FLOAT, GL_FALSE, 16, nullptr);
        glEnableVertexAttribArray(4);
        glGenBuffers(1, &g.cbo);
        glBindBuffer(GL_ARRAY_BUFFER, g.cbo);
        glBufferData(GL_ARRAY_BUFFER, md.col.size(), md.col.data(), GL_STATIC_DRAW);
        glVertexAttribPointer(5, 4, GL_UNSIGNED_BYTE, GL_TRUE, 4, nullptr);
        glEnableVertexAttribArray(5);
        if (!md.skin.empty() && !md.bones.empty() && md.bones.size() <= 1024) {
            glGenBuffers(1, &g.sbo);
            glBindBuffer(GL_ARRAY_BUFFER, g.sbo);
            glBufferData(GL_ARRAY_BUFFER, md.skin.size(), md.skin.data(), GL_STATIC_DRAW);
            glVertexAttribPointer(2, 4, GL_UNSIGNED_BYTE, GL_TRUE, 8, nullptr);
            glEnableVertexAttribArray(2);
            glVertexAttribIPointer(3, 4, GL_UNSIGNED_BYTE, 8, (void*)4);
            glEnableVertexAttribArray(3);
            g.bones = md.bones;
            g.invBind = md.invBind;
            g.palette.assign(16 * md.bones.size(), 0.0f);
            g.skinned = true;
            g.isBody = path.find("/Costume/") != std::string::npos;
            g.isFace = path.find("/Playable/pl") != std::string::npos;
            g.stageAnim = meshAnim[mi];
            g.field = path.find("/Field/") != std::string::npos;
        }
        glGenBuffers(1, &g.ebo);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, g.ebo);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER, md.idx.size() * 4, md.idx.data(), GL_STATIC_DRAW);
        glBindVertexArray(0);
        g.count = (GLsizei)md.idx.size();
        // Game shader vertex layout: fixed attribute locations (gameshader.hpp, exe input layout
        // table 0x140747400). Missing attributes read the GL default (0,0,0,1) like D3D.
        g.rmask = gs::runtimeMask(md.mask, !md.skin.empty() && !md.bones.empty());
        if (g_gs.ok) {
            glGenVertexArrays(1, &g.gvao);
            glBindVertexArray(g.gvao);
            glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, g.ebo);
            glBindBuffer(GL_ARRAY_BUFFER, g.vbo);
            glVertexAttribPointer(gs::A_POS, 3, GL_FLOAT, GL_FALSE, 20, nullptr);
            glEnableVertexAttribArray(gs::A_POS);
            glVertexAttribPointer(gs::A_TEX0, 2, GL_FLOAT, GL_FALSE, 20, (void*)12);
            glEnableVertexAttribArray(gs::A_TEX0);
            glBindBuffer(GL_ARRAY_BUFFER, g.vbo2);
            glVertexAttribPointer(gs::A_TEX1, 2, GL_FLOAT, GL_FALSE, 16, nullptr);
            glEnableVertexAttribArray(gs::A_TEX1);
            glVertexAttribPointer(gs::A_TEX2, 2, GL_FLOAT, GL_FALSE, 16, (void*)8);
            glEnableVertexAttribArray(gs::A_TEX2);
            glBindBuffer(GL_ARRAY_BUFFER, g.cbo);
            glVertexAttribPointer(gs::A_COL0, 4, GL_UNSIGNED_BYTE, GL_TRUE, 4, nullptr);  // R32G32B32A32F = u8/255
            glEnableVertexAttribArray(gs::A_COL0);
            if (g.sbo) {
                glBindBuffer(GL_ARRAY_BUFFER, g.sbo);
                glVertexAttribPointer(gs::A_WGT, 4, GL_UNSIGNED_BYTE, GL_TRUE, 8, nullptr);
                glEnableVertexAttribArray(gs::A_WGT);
                glVertexAttribIPointer(gs::A_IDX, 4, GL_UNSIGNED_BYTE, 8, (void*)4);
                glEnableVertexAttribArray(gs::A_IDX);
            }
            auto vec3buf = [&](const std::vector<float>& v, GLuint& b, int loc) {
                if (v.empty()) return;
                glGenBuffers(1, &b);
                glBindBuffer(GL_ARRAY_BUFFER, b);
                glBufferData(GL_ARRAY_BUFFER, v.size() * 4, v.data(), GL_STATIC_DRAW);
                glVertexAttribPointer(loc, 3, GL_FLOAT, GL_FALSE, 12, nullptr);
                glEnableVertexAttribArray(loc);
            };
            vec3buf(md.nrm, g.nbo, gs::A_NRM);
            vec3buf(md.tan, g.tbo, gs::A_TAN);
            vec3buf(md.bin, g.bbo, gs::A_BIN);
            glBindVertexArray(0);
        }
        g.ngroups = md.ngroups;
        g.groupTags = md.groupTags;
        g.matKeys = md.matKeys;
        int texd = 0;
        for (auto& s : md.subs) {
            GpuSub gs{s.firstIdx, (GLsizei)s.idxCount, 0, 0, 0, {0, 0, 0, 0}, 1.0f, {0, 0, 0, 0}, 0.0f, 0.0f, s.group, false, s.sizeBits, s.stateBits};
            const sk::Material& mt = s.mat;
            if (!memcmp(mt.shader, "WTR", 3)) {
                gs.mode = 2;
                gs.tile = mt.nparams > 0 && mt.params[0] > 0 ? mt.params[0] : 8.0f;
                // params[4..7] are tagged 9001 and hold integers (0, 9000, 18000, 27000 in bg00):
                // CPU-animated m_Param[1]. Treated as per-axis cycle length in frames (0 = still).
                for (int k = 0; k < 4; k++) {
                    uint32_t bits;
                    memcpy(&bits, &mt.params[4 + k], 4);
                    gs.period[k] = (mt.nparams > 4 + k && bits > 0 && bits < 1000000) ? bits / 60.0f : 0;
                }
                if (md.uvOff) {
                    gs.tex = getTex(mi, mt.nslots > 2 ? mt.slots[2] : -1);
                    gs.tex2 = getTex(mi, mt.nslots > 3 ? mt.slots[3] : mt.slots[2]);
                    if (!gs.tex2) gs.tex2 = gs.tex;
                }
            } else if (!memcmp(mt.shader, "VFG", 3) || !memcmp(mt.shader, "LMB", 3) ||
                       !memcmp(mt.shader, "LMP", 3) || !memcmp(mt.shader, "AD", 2)) {
                // AD* (ADSC: sun / moon halo, black background) are additive as well
                // light shafts / fog volumes / lamp glow: additive, drawn after opaque geometry
                gs.mode = 3;
                gs.tex = md.uvOff ? getTex(mi, s.tex) : 0;
                gs.alphaRef = mt.nparams > 3 ? mt.params[3] : 0.0f;
                if (md.uvOff && mt.nslots >= 4) {
                    gs.mul = getTex(mi, mt.slots[2]);
                    gs.add = getTex(mi, mt.slots[3]);
                }
                // material flag -> exe blend state (table 0x140747220, docs/KNOWLEDGE_BASE.md)
                gs.blendIdx = blendFlagFor(mt.shader);
                gs.noFog = !memcmp(mt.shader, "LMB", 3);
            } else {
                if (!memcmp(mt.shader, "MTA", 3)) {
                    gs.mode = 1;
                    // m_Param[1] = params[4..7] (raw; the shader applies t and the signs)
                    for (int k = 0; k < 4; k++) gs.scroll[k] = mt.nparams > 4 + k ? mt.params[4 + k] : 0;
                    gs.alphaRef = mt.nparams > 3 ? mt.params[3] : 0.0f;
                    if (md.uvOff) {
                        gs.mul = getTex(mi, mt.nslots > 2 ? mt.slots[2] : -1);
                        gs.add = getTex(mi, mt.nslots > 3 ? mt.slots[3] : -1);
                        gs.tex2 = getTex(mi, mt.nslots > 4 ? mt.slots[4] : -1);
                    }
                } else if (!memcmp(mt.shader, "FLS", 3) && md.uvOff && mt.nslots >= 4) {
                    gs.mode = 6;  // slots: colorMap, flowMap, colorMap1, flowMap1
                    gs.mul = getTex(mi, mt.slots[1]);
                    gs.tex2 = getTex(mi, mt.slots[2]);
                    gs.add = getTex(mi, mt.slots[3]);
                    for (int k = 0; k < 5; k++) gs.prm[k] = k < mt.nparams ? mt.params[k] : 1.0f;
                }
                gs.tex = md.uvOff ? getTex(mi, s.tex) : 0;
                // Lightmapped stage materials: slots colorMap, speculerMap, multiMap, addMap
                // [, colorMap2, blendMap, speculerMap2 for MT*].
                bool bg = !memcmp(mt.shader, "BG", 2) || (!memcmp(mt.shader, "MT", 2) && mt.shader[2] != 'A') ||
                          !memcmp(mt.shader, "NRS", 3) ||  // NRS*: PS #306/#215, same lighting as BGS
                          !memcmp(mt.shader, "SUN", 3);    // SUN0: table -> VS #47 / PS #315 (= BGS0)
                if (gs.mode == 0 && gs.tex && bg && md.bones.empty() && md.hasUv1 && mt.nslots >= 4) {
                    gs.mul = getTex(mi, mt.slots[2]);
                    gs.add = getTex(mi, mt.slots[3]);
                    if (gs.mul && gs.add) {
                        gs.mode = 4;
                        gs.alphaRef = mt.nparams > 3 ? mt.params[3] : 0.0f;
                        if (!memcmp(mt.shader, "MT", 2) && mt.nslots >= 7 && md.hasUv2) {
                            gs.tex2 = getTex(mi, mt.slots[4]);
                            gs.blend = getTex(mi, mt.slots[5]);
                            if (gs.tex2 && gs.blend) gs.mode = 5;
                        }
                    }
                }
            }
            {
                bool anyAnim = false;
                for (int k = 0; k < 8; k++) {
                    gs.prm[k] = k < mt.nparams ? mt.params[k] : 0.0f;
                    gs.aStart[k] = mt.animStart[k];
                    gs.aCount[k] = mt.animCount[k];
                    anyAnim |= mt.animCount[k] > 0;
                }
                if (!memcmp(mt.shader, "WTR", 3)) gs.animKind = 2;
                else if (anyAnim && (!memcmp(mt.shader, "NRS", 3) || !memcmp(mt.shader, "ADS", 3) ||
                                     !memcmp(mt.shader, "ADT", 3) || !memcmp(mt.shader, "SBS", 3)))
                    gs.animKind = 1;
            }
            {
                std::string tg = mt.shader[0] ? mt.shader : "----";
                auto& st = sc.matStats[tg];
                st.first++;
                st.second = gs.mode;
            }
            if (gs.mode == 1) {
                // world metres per uv unit along v (flow direction) for this submesh
                double world = 0, dv = 0;
                for (uint32_t t = s.firstIdx; t + 2 < s.firstIdx + s.idxCount; t += 3)
                    for (int e = 0; e < 3; e++) {
                        uint32_t a = md.idx[t + e], b = md.idx[t + (e + 1) % 3];
                        double d = fabs(md.uv[2 * a + 1] - md.uv[2 * b + 1]);
                        if (d < 1e-4) continue;
                        double dx = md.pos[3 * a] - md.pos[3 * b], dy = md.pos[3 * a + 1] - md.pos[3 * b + 1],
                               dz = md.pos[3 * a + 2] - md.pos[3 * b + 2];
                        world += sqrt(dx * dx + dy * dy + dz * dz);
                        dv += d;
                    }
                gs.mpu = dv > 0 ? (float)(world / dv) : 0.0f;
                float ylo = 1e30f, yhi = -1e30f;
                for (uint32_t t = s.firstIdx; t < s.firstIdx + s.idxCount; t++) {
                    float y = md.pos[3 * md.idx[t] + 1];
                    ylo = std::min(ylo, y); yhi = std::max(yhi, y);
                }
                gs.height = yhi - ylo;
            }
            // Back-face culling (front = CCW; verified against stored vertex normals) for opaque
            // stage geometry: thin walls otherwise show their inner faces / z-fight. Grass and
            // leaves (BGG*) and skinned characters stay double-sided.
            gs.tableFlag = blendFlagFor(mt.shader);
            if (g_gs.ok) {
                gs::normTag(mt.shader, gs.gtag);
                for (int k = 0; k < mt.nslots && k < 8; k++) gs.slotTex[k] = md.uvOff ? getTex(mi, mt.slots[k]) : 0;
                for (int k = 0; k < 32; k++) {
                    gs.gprm[k] = k < mt.nparams ? mt.params[k] : 0.0f;
                    gs.gaS[k] = mt.animStart[k];
                    gs.gaC[k] = mt.animCount[k];
                }
                const gs::Entry* e = g_gs.find(gs.gtag, g.rmask);
                if (e) {
                    gs.gprog = g_gs.program(e->vs, e->ps);
                    if (!gs.gprog) logf("    game shader %s %X (%d/%d) failed: %s", gs.gtag, g.rmask, e->vs, e->ps, g_gs.lastErr.c_str());
                } else {
                    logf("    game shader %s %X: no table entry", gs.gtag, g.rmask);
                }
            }
            gs.cull = (gs.mode == 0 || gs.mode == 4 || gs.mode == 5) && md.bones.empty() && memcmp(mt.shader, "BGG", 3) != 0;
            texd += gs.tex != 0;
            logf("    sub %s slots=%d tex=%d mode=%d params=%.2f %.2f %.2f %.2f %.2f %.2f %.2f %.2f", mt.shader[0] ? mt.shader : "----",
                 mt.nslots, s.tex, gs.mode, mt.params[0], mt.params[1], mt.params[2], mt.params[3],
                 mt.params[4], mt.params[5], mt.params[6], mt.params[7]);
            g.stateMask |= gs.stateBits;
            g.sizeMask |= gs.sizeBits;
            g.subs.push_back(gs);
        }
        if (path.find("/Field/") != std::string::npos) {
            g.field = true;
            const std::string& nm = mi < meshNames.size() ? meshNames[mi] : std::string();
            // exe 0x14015E3C6: strstr "_o" -> pass 1, else "_a" -> pass 2 (transparent: material
            // blend flags apply, 0x14014087D / 0x1402BB192), else pass 0 (blend state 8 = off)
            g.fieldPass = nm.find("_o") != std::string::npos ? 1 : nm.find("_a") != std::string::npos ? 2 : 0;
            logf("  field model %s: pass %d", nm.c_str(), g.fieldPass);
        }
        sc.meshes.push_back(std::move(g));
        sc.tris += md.idx.size() / 3;
        sc.verts += md.pos.size() / 3;
        for (int k = 0; k < 3; k++) {
            sc.bmin[k] = std::min(sc.bmin[k], md.bmin[k]);
            sc.bmax[k] = std::max(sc.bmax[k], md.bmax[k]);
        }
        logf("  tmd0 @0x%llX mask=%04X stride=%u verts=%zu tris=%zu subs=%zu textured=%d bones=%zu %s",
             (unsigned long long)off, md.mask, md.stride, md.pos.size() / 3, md.idx.size() / 3,
             md.subs.size(), texd, md.bones.size(), err.c_str());
        n++;
    }
    fclose(f);
    logf("%s: meshes=%d failed=%d", path.c_str(), n, failed);
    return n;
}

// tmo1 animations of a Motion CAT, named from its name list.
// Motion layers (from the act data: same frame count, disjoint bone sets per model): base X drives
// the body (141 tracks), X_hd the face (74 = face model bones), X_hr the hair, X_wpNN the
// weapons. All layers of the selected base play together; layers are not listed on their own.
static bool isLayerName(const std::string& n) {
    size_t u = n.rfind('_');
    if (u == std::string::npos) return false;
    std::string t = n.substr(u + 1);
    if (t == "hd" || t == "hr") return true;
    return t.size() == 4 && t[0] == 'w' && t[1] == 'p' && isdigit((unsigned char)t[2]) && isdigit((unsigned char)t[3]);
}
static std::vector<const sk::Anim*> animLayers(const Scene& sc) {
    std::vector<const sk::Anim*> v;
    if (sc.anim < 0 || sc.anim >= (int)sc.anims.size()) return v;
    const std::string& base = sc.anims[sc.anim].name;
    v.push_back(&sc.anims[sc.anim]);
    for (auto& a : sc.anims)
        if (&a != v[0] && a.name.size() > base.size() + 1 && !a.name.compare(0, base.size(), base) &&
            a.name[base.size()] == '_' && isLayerName(a.name) && a.name.find('_', base.size() + 1) == std::string::npos)
            v.push_back(&a);
    return v;
}

static void loadAnims(const std::string& path, Scene& sc) {
    FILE* f = fopen(path.c_str(), "rb");
    if (!f) { logf("anim: cannot open %s", path.c_str()); return; }
    fseeko(f, 0, SEEK_END);
    uint64_t size = (uint64_t)ftello(f);
    sk::CatReader r(f);
    std::vector<std::string> names;
    std::vector<std::pair<uint64_t, uint64_t>> leaves;
    std::function<void(uint64_t, uint64_t, int)> walk = [&](uint64_t st, uint64_t sz, int depth) {
        std::vector<std::pair<uint32_t, uint32_t>> kids;
        if (depth < 8 && r.node(st, sz, kids)) {
            for (size_t i = 0; i < kids.size(); i++) {
                if (!kids[i].second) continue;
                uint8_t m[4];
                r.read(st + kids[i].first, m, 4);
                std::vector<std::pair<uint32_t, uint32_t>> sub;
                if (i == 0 && memcmp(m, "tmo1", 4) != 0 && kids[i].second < 0x100000 &&
                    !r.node(st + kids[i].first, kids[i].second, sub)) {
                    std::string txt(kids[i].second, '\0');
                    r.read(st + kids[i].first, &txt[0], txt.size());
                    names.clear();
                    size_t p = 0;
                    while (p < txt.size() && txt[p]) {
                        size_t e = txt.find(',', p);
                        if (e == std::string::npos) break;
                        names.push_back(txt.substr(p, e - p));
                        p = e + 1;
                        while (p < txt.size() && (txt[p] == '\r' || txt[p] == '\n')) p++;
                    }
                    continue;
                }
                walk(st + kids[i].first, kids[i].second, depth + 1);
            }
            return;
        }
        uint8_t m[4];
        if (sz >= 0x60 && r.read(st, m, 4) && !memcmp(m, "tmo1", 4)) leaves.push_back({st, sz});
    };
    walk(0, size, 0);
    for (size_t i = 0; i < leaves.size(); i++) {
        std::vector<uint8_t> b(leaves[i].second);
        if (!r.read(leaves[i].first, b.data(), b.size())) continue;
        sk::Anim an;
        if (!an.parse(b.data(), b.size()) || an.frames == 0) continue;
        an.name = i < names.size() ? names[i] : ("anim" + std::to_string(i));
        sc.anims.push_back(std::move(an));
    }
    fclose(f);
    sc.anim = -1;
    for (size_t i = 0; i < sc.anims.size(); i++)
        if (sc.anims[i].name.find("ntrl00") != std::string::npos && sc.anims[i].name.find("_sin") == std::string::npos && !isLayerName(sc.anims[i].name)) { sc.anim = (int)i; break; }
    if (sc.anim < 0 && !sc.anims.empty()) sc.anim = 0;
    logf("anim: %s -> %zu motions, current %s", path.c_str(), sc.anims.size(),
         sc.anim >= 0 ? sc.anims[sc.anim].name.c_str() : "-");
}

// Binary/Param/Player/plbodyscl.bin: u32 header size (16), 16 name offsets, then per character
// (pl00..) 16 bones x {f32 offset[3], f32 scale[3]} (384 bytes) from 0x44. Bone 0 = "offset"
// (whole body), 7 head, 8/9 bust_R00/L00. Only the whole-body scale is applied for now
// (bone-name hashes of the skeleton are not decoded yet).
static void loadBodyScale(const std::string& spec, Scene& sc) {
    size_t h = spec.rfind('#');
    if (h == std::string::npos) return;
    int id = atoi(spec.c_str() + h + 1);
    FILE* f = fopen(spec.substr(0, h).c_str(), "rb");
    if (!f) return;
    fseeko(f, 0, SEEK_END);
    long size = (long)ftello(f);
    std::vector<uint8_t> d((size_t)std::max(size, 0L));
    fseeko(f, 0, SEEK_SET);
    bool ok = size > 0x44 && fread(d.data(), 1, d.size(), f) == d.size();
    fclose(f);
    if (!ok) return;
    uint32_t hdr;
    memcpy(&hdr, d.data(), 4);
    uint32_t nb = hdr;  // 16 bone names
    if (nb == 0 || nb > 64 || 4 + 4ull * nb > d.size()) return;
    uint64_t base = 0x44, entry = 24ull * nb;
    if (base + entry * (id + 1) > d.size()) return;
    for (uint32_t b = 0; b < nb; b++) {
        uint32_t no;
        memcpy(&no, &d[4 + 4 * b], 4);
        if (no >= d.size()) continue;
        std::string name((const char*)&d[no], strnlen((const char*)&d[no], d.size() - no));
        Scene::BoneScl bs;
        memcpy(&bs, &d[base + entry * id + 24ull * b], 24);
        bool ident = !bs.off[0] && !bs.off[1] && !bs.off[2] && bs.scl[0] == 1 && bs.scl[1] == 1 && bs.scl[2] == 1;
        if (ident || !(bs.scl[0] > 0.1f && bs.scl[0] < 4.0f)) continue;
        uint32_t hs = sk::boneHash(name);
        sc.boneScl[hs] = bs;
        if (name == "offset") sc.bodyScale = bs.scl[1];
        logf("body scale pl%02d %s (%08X): off %.3f %.3f %.3f scl %.3f %.3f %.3f", id, name.c_str(), hs,
             bs.off[0], bs.off[1], bs.off[2], bs.scl[0], bs.scl[1], bs.scl[2]);
    }
}

// sdmc:/switch/Senran-Switch/GameData/Shaders/postfx.txt: "name fcs.xyz fog.rgba near far bloom.4 shadow.4"
static void loadPostFx(const std::string& stage, Scene& sc) {
    FILE* f = fopen((std::string(kDir) + "/GameData/Shaders/postfx.txt").c_str(), "r");
    if (!f) { logf("postfx: no postfx.txt"); return; }
    char line[512];
    while (fgets(line, sizeof line, f)) {
        char name[64];
        float v[10];
        if (sscanf(line, "%63s %f %f %f %f %f %f %f %f %f", name, &v[0], &v[1], &v[2], &v[3], &v[4], &v[5],
                   &v[6], &v[7], &v[8]) == 10 && stage == name) {
            for (int k = 0; k < 3; k++) sc.fcs[k] = v[k];
            for (int k = 0; k < 4; k++) sc.fogColor[k] = v[3 + k];
            sc.fogNear = v[7] * 0.01f;  // VS #156: m_FogParameter.xy * 0.01
            sc.fogFar = v[8] * 0.01f;
            sc.fogRaw[0] = v[7]; sc.fogRaw[1] = v[8];
            float e[17];
            if (sscanf(line, "%*s %*f %*f %*f %*f %*f %*f %*f %*f %*f %*f %*f %*f %*f %f %f %f %f %f %f %f %f %f %f %f %f %f",
                       &e[0], &e[1], &e[2], &e[3], &e[4], &e[5], &e[6], &e[7], &e[8], &e[9], &e[10], &e[11], &e[12]) == 13) {
                for (int k = 0; k < 4; k++) sc.shadowCol[k] = e[k];
                for (int k = 0; k < 3; k++) sc.shadowDir[k] = e[4 + k];
                for (int k = 0; k < 4; k++) sc.rim[k] = e[7 + k];
                sc.charaLight[0] = e[11] * 0.017453292f;
                sc.charaLight[1] = e[12] * 0.017453292f;
            }
            sc.hasFx = true;
            logf("postfx %s: fcs %.2f %.2f %.2f fog %.2f %.2f %.2f a%.2f %.1f..%.1f", name, v[0], v[1], v[2],
                 v[3], v[4], v[5], v[6], sc.fogNear, sc.fogFar);
            break;
        }
    }
    fclose(f);
}

// Pose all skinned meshes. The mesh with the most bones is the body; face/hair models have
// their own skeleton rooted at the head: their root attaches to the body bone that is the
// parent of the first bone they share with the body (by hash), or to that same head bone
// found for an earlier model (hair shares no bone with the body).
static void poseStage(Scene& sc) {
    for (auto& m : sc.meshes) {
        if (!m.skinned || !m.field) continue;
        static const sk::Anim kNone;
        const sk::Anim& A = (m.stageAnim >= 0 && m.stageAnim < (int)sc.stageAnims.size()) ? sc.stageAnims[m.stageAnim] : kNone;
        // keys run 0..frames (bg16_01: 61 keys for 60 frames) -> period frames + 1 [A: same wrap
        // as the exe anim players, time > frames -> 0, 0x1402C1340]
        float frame = A.frames ? fmodf(sc.animTime * 60.0f, (float)A.frames + 1.0f) : 0.0f;
        size_t nb = m.bones.size();
        std::vector<float> G(16 * nb, 0.0f);
        for (size_t i = 0; i < nb; i++) {
            float L[16];
            A.local(m.bones[i].hash, m.bones[i].t, frame, L);
            if (m.bones[i].parent >= 0 && (size_t)m.bones[i].parent < i) sk::mul4(&G[16 * m.bones[i].parent], L, &G[16 * i]);
            else memcpy(&G[16 * i], L, 64);
        }
        for (size_t i = 0; i < nb; i++) sk::mul4(&G[16 * i], &m.invBind[16 * i], &m.palette[16 * i]);
    }
}

static void poseScene(Scene& sc) {
    bool chara = false;
    for (auto& m : sc.meshes) if (m.isBody || m.isFace) chara = true;
    poseStage(sc);
    if (!chara) return;
    const sk::Anim* an = (sc.anim >= 0 && sc.anim < (int)sc.anims.size()) ? &sc.anims[sc.anim] : nullptr;
    static const sk::Anim kEmpty;
    const sk::Anim& A = an ? *an : kEmpty;
    std::vector<const sk::Anim*> layers = animLayers(sc);
    auto localOf = [&](uint32_t h, const float* t, float fr, float* L) {
        for (auto* l : layers)
            if (l->byHash.count(h)) { l->local(h, t, fr, L); return; }
        A.local(h, t, fr, L);  // no track: bind (identity rotation + bind translation, exe 0x14006BA00)
    };
    float frame = an ? fmodf(sc.animTime * 60.0f, (float)an->frames + 1.0f) : 0.0f;
    int body = -1;
    for (size_t i = 0; i < sc.meshes.size(); i++)
        if (sc.meshes[i].skinned && !sc.meshes[i].field && sc.meshes[i].isBody &&
            (body < 0 || sc.meshes[i].bones.size() > sc.meshes[body].bones.size()))
            body = (int)i;
    if (body < 0)
        for (size_t i = 0; i < sc.meshes.size(); i++)
            if (sc.meshes[i].skinned && !sc.meshes[i].field && (body < 0 || sc.meshes[i].bones.size() > sc.meshes[body].bones.size()))
                body = (int)i;
    if (body < 0) return;
    // A model whose root bone is also in the body skeleton (skin body sknNN, costumes) hangs
    // under that bone's parent in the body, like the body itself; only models without a shared
    // root (hair, face) attach to the voted body bone.
    std::function<bool(uint32_t, const float*, float*)> rootIn;
    auto evalChain = [&](GpuMesh& m, const float* rootParent, std::vector<float>& G) {
        size_t nb = m.bones.size();
        G.assign(16 * nb, 0.0f);
        bool isB = &m == &sc.meshes[body];
        for (size_t i = 0; i < nb; i++) {
            float L[16];
            localOf(m.bones[i].hash, m.bones[i].t, frame, L);
            if (isB && !sc.boneScl.empty()) {  // plbodyscl.bin: local offset + scale (children inherit)
                auto it = sc.boneScl.find(m.bones[i].hash);
                if (it != sc.boneScl.end()) {
                    for (int c = 0; c < 3; c++) {
                        for (int r = 0; r < 3; r++) L[c * 4 + r] *= it->second.scl[c];
                        L[12 + c] += it->second.off[c];
                    }
                }
            }
            if (m.bones[i].parent >= 0) sk::mul4(&G[16 * m.bones[i].parent], L, &G[16 * i]);
            else if (!isB && rootIn && rootIn(m.bones[i].hash, L, &G[16 * i])) {}
            else if (rootParent) sk::mul4(rootParent, L, &G[16 * i]);
            else memcpy(&G[16 * i], L, 64);
        }
        for (size_t i = 0; i < nb; i++) sk::mul4(&G[16 * i], &m.invBind[16 * i], &m.palette[16 * i]);
    };
    std::vector<float> GB, GX;
    GpuMesh& B = sc.meshes[body];
    evalChain(B, nullptr, GB);
    std::unordered_map<uint32_t, int> bodyIdx;
    for (size_t i = 0; i < B.bones.size(); i++) bodyIdx[B.bones[i].hash] = (int)i;
    rootIn = [&](uint32_t h, const float* L, float* out) -> bool {
        auto it = bodyIdx.find(h);
        if (it == bodyIdx.end()) return false;
        int p = B.bones[it->second].parent;
        if (p >= 0) sk::mul4(&GB[16 * p], L, out);
        else memcpy(out, L, 64);
        return true;
    };
    int head = -1;
    // Head bone when a model shares no bone with the body: pl00 body head hash, else the
    // highest bind-pose bone that has at least 3 children.
    auto headFallback = [&]() -> int {
        auto it = bodyIdx.find(0x09D5BED7u);
        if (it != bodyIdx.end()) return it->second;
        std::vector<float> wy(B.bones.size(), 0.0f);
        std::vector<int> kids(B.bones.size(), 0);
        int best = -1;
        for (size_t i = 0; i < B.bones.size(); i++) {
            int p = B.bones[i].parent;
            wy[i] = B.bones[i].t[1] + (p >= 0 ? wy[p] : 0.0f);
            if (p >= 0) kids[p]++;
        }
        for (size_t i = 0; i < B.bones.size(); i++)
            if (kids[i] >= 3 && (best < 0 || wy[i] > wy[best])) best = (int)i;
        return best;
    };
    if (!sc.attachLogged) logf("  body mesh %d (%zu bones)", body, B.bones.size());
    for (size_t mi = 0; mi < sc.meshes.size(); mi++) {
        GpuMesh& m = sc.meshes[mi];
        if (!m.skinned || m.field || (int)mi == body) continue;
        // Root attaches to the body bone that is most often the parent of the bones this model
        // shares with the body (face: eyes/jaw -> head).
        int attach = -1;
        {
            std::unordered_map<int, int> votes;
            for (auto& bn : m.bones) {
                if (!bn.hash) continue;
                auto it = bodyIdx.find(bn.hash);
                if (it != bodyIdx.end() && B.bones[it->second].parent >= 0) votes[B.bones[it->second].parent]++;
            }
            int bestVotes = 0;
            for (auto& v : votes)
                if (v.second > bestVotes) { bestVotes = v.second; attach = v.first; }
        }
        if (attach < 0) attach = head;
        if (attach < 0) attach = headFallback();
        if (head < 0) head = attach;
        if (!sc.attachLogged) logf("  attach mesh %zu (%zu bones) -> body bone %d", mi, m.bones.size(), attach);
        evalChain(m, attach >= 0 ? &GB[16 * attach] : nullptr, GX);
    }
    sc.attachLogged = true;
}

// Motion/Player/plNN_act_vis.cat: per-motion part visibility. Entry: f32 frame count,
// u32 part count (= draw groups of the target model), 8 bytes, then one byte per frame per part.
// "plNN_ct_face_defa" = default face: groups 0-1 shown, expression overlays (blush, tears,
// closed-eye lines) hidden.
// Face draw groups beyond the _vis table (e.g. pl34: 9 groups, table has 7) carry costume tags:
// UNI = iris for school uniform / other outfits, NNJ = shinobi-transformed iris (Ninja costume).
static void applyFaceVis(GpuMesh& m, const std::vector<uint8_t>& parts, bool ninja) {
    m.groupVis.assign(m.ngroups, 0);
    for (uint32_t g = 0; g < m.ngroups; g++) {
        if (g < parts.size()) { m.groupVis[g] = parts[g]; continue; }
        const std::string t = g < m.groupTags.size() ? m.groupTags[g] : std::string();
        if (t.find("NNJ") != std::string::npos) m.groupVis[g] = ninja;
        else if (t.find("UNI") != std::string::npos) m.groupVis[g] = !ninja;
    }
}

static void loadFaceVis(const std::string& path, Scene& sc) {
    FILE* f = fopen(path.c_str(), "rb");
    if (!f) { logf("vis: cannot open %s", path.c_str()); return; }
    fseeko(f, 0, SEEK_END);
    uint64_t size = (uint64_t)ftello(f);
    sk::CatReader r(f);
    std::vector<uint8_t> parts;
    uint64_t lo = 0, ls = 0;
    if (sk::findNamedLeaf(r, 0, size, "ct_face_defa", lo, ls) && ls >= 16) {
        std::vector<uint8_t> b(ls);
        if (r.read(lo, b.data(), b.size())) {
            float frames; uint32_t n;
            memcpy(&frames, b.data(), 4); memcpy(&n, b.data() + 4, 4);
            uint32_t fr = (uint32_t)frames;
            if (n && n < 64 && fr && 16ull + (uint64_t)n * fr <= b.size()) {
                parts.resize(n);
                for (uint32_t k = 0; k < n; k++) parts[k] = b[16 + (size_t)k * fr];  // frame 0
            }
        }
    }
    fclose(f);
    int applied = 0;
    for (auto& m : sc.meshes)
        if (m.isFace && !parts.empty()) { applyFaceVis(m, parts, sc.ninja); applied++; }
    logf("vis: %s ct_face_defa parts=%zu applied to %d face mesh(es)", path.c_str(), parts.size(), applied);
}

// A scene is one CAT (stage) or several CATs drawn together (character = face + hair + costume).
static bool loadScene(const std::vector<std::string>& paths, Scene& sc) {
    sc.clear();
    for (int k = 0; k < 3; k++) { sc.bmin[k] = 1e30f; sc.bmax[k] = -1e30f; }
    int n = 0;
    scanSceneTextures(paths, sc);
    sc.ninja = false;
    for (auto& p : paths)
        if (p.find("/Field/") != std::string::npos) {
            std::string fn = p.substr(p.rfind('/') + 1);
            loadPostFx(fn.substr(0, fn.find('.')), sc);
        }
    for (auto& p : paths) if (p.find("/Costume/Ninja/") != std::string::npos) sc.ninja = true;
    auto applyVis = [&]() {
        for (auto& p : paths) if (p.rfind("vis:", 0) == 0) loadFaceVis(p.substr(4), sc);
        for (auto& m : sc.meshes)  // no usable vis table: default face = first two draw groups
            if (m.isFace && m.groupVis.empty() && m.ngroups > 2) {
                applyFaceVis(m, {1, 1, 0, 0, 0, 0, 0}, sc.ninja);
                logf("vis: default face groups 0-1 of %u", m.ngroups);
            }
    };
    for (auto& p : paths)
        if (p.rfind("ovr:", 0) == 0) {  // ovr:model|name|source cat|source name
            std::vector<std::string> f;
            size_t q = 4, e;
            while ((e = p.find('|', q)) != std::string::npos) { f.push_back(p.substr(q, e - q)); q = e + 1; }
            f.push_back(p.substr(q));
            if (f.size() == 4) sc.texOverride[f[0]][f[1]].push_back({f[2], f[3]});
        }
    for (auto& p : paths) {
        if (p.rfind("ovr:", 0) == 0) continue;
        if (p.rfind("anim:", 0) == 0) loadAnims(p.substr(5), sc);
        else if (p.rfind("scl:", 0) == 0) loadBodyScale(p.substr(4), sc);
        else if (p.rfind("vis:", 0) == 0) continue;  // applied after all meshes are loaded
        else if (p.rfind("tex:", 0) == 0) continue;  // textures only (scanSceneTextures)
        else n += loadCatInto(p, sc);
    }
    applyVis();
    logf("scene: files=%zu meshes=%d verts=%llu tris=%llu textures=%u (failed %u) "
         "bbox=(%.2f %.2f %.2f)-(%.2f %.2f %.2f)",
         paths.size(), n, (unsigned long long)sc.verts, (unsigned long long)sc.tris, sc.texLoaded,
         sc.texFailed, sc.bmin[0], sc.bmin[1], sc.bmin[2], sc.bmax[0], sc.bmax[1], sc.bmax[2]);
    for (auto& kv : sc.matStats)
        logf("  material %s subs=%d mode=%d", kv.first.c_str(), kv.second.first, kv.second.second);
    if (n == 0) { for (int k = 0; k < 3; k++) { sc.bmin[k] = -1; sc.bmax[k] = 1; } }
    logMemory("after load");
    return n > 0;
}

static bool isCat(const std::string& n) {
    return n.size() > 4 && strcasecmp(n.c_str() + n.size() - 4, ".cat") == 0;
}

static bool fileExists(const std::string& p) {
    struct stat st;
    return stat(p.c_str(), &st) == 0 && S_ISREG(st.st_mode);
}

static std::vector<std::string> listDir(const std::string& dir, bool wantDirs) {
    std::vector<std::string> out;
    DIR* d = opendir(dir.c_str());
    if (!d) return out;
    while (dirent* e = readdir(d)) {
        std::string n = e->d_name;
        if (n == "." || n == "..") continue;
        struct stat st;
        bool isDir = stat((dir + "/" + n).c_str(), &st) == 0 && S_ISDIR(st.st_mode);
        if (isDir == wantDirs) out.push_back(n);
    }
    closedir(d);
    std::sort(out.begin(), out.end());
    return out;
}

// Data uses the game's own layout: copy GameData (or the parts you need) as-is to
// sdmc:/switch/Senran-Switch/GameData (or sdmc:/senran/GameData, or next to the NRO).
// Scenes:
//  * GameData/Model/Field/*.cat              one stage each
//  * GameData/Model/Playable/plNN_00/plNN_00_H.cat  one character each, drawn together with
//    hair GameData/Model/Playable/hrNN/hrNN_H.cat and costume
//    GameData/Model/Costume/Ninja/NN_00_H.cat when present (bind pose)

// ---- Character composition exactly as the exe builds it (0x1400A4080, defaults 0x1400A3A90) ----
// File ids index GameData/Fnames/filename.bin (u32 ?, u32 count at +4, 8-byte entries from +8:
// u32 name offset, u32 flags). Per character id (0..69):
//   face 0x282+id, skin body 0x2492 + 2*(5*id + variant) (variant = table +0x5C, 0 at start),
//   costumes: uniform = cosinfo rec+0 (E+0), shinobi = rec+2 (E+4) -> 0x6F7 + 580*(v/290) + v%290,
//   hair slots rec+0x30/+0x32/+0x34 -> 0x5CB + hairIndex(id, v) (0x1400A51E0),
//   motions plcmn_act (0x2750) + plNN_act (0x2751+id), vis 0x27DF+id.
struct FNames {
    std::vector<std::string> n;
    bool load(const std::string& path) {
        FILE* f = fopen(path.c_str(), "rb");
        if (!f) return false;
        fseeko(f, 0, SEEK_END);
        size_t sz = (size_t)ftello(f);
        fseeko(f, 0, SEEK_SET);
        std::vector<char> d(sz + 1, 0);
        bool ok = fread(d.data(), 1, sz, f) == sz;
        fclose(f);
        if (!ok || sz < 8) return false;
        uint32_t cnt;
        memcpy(&cnt, &d[4], 4);
        for (uint32_t i = 0; i < cnt && 8 + 8ull * (i + 1) <= sz; i++) {
            uint32_t off;
            memcpy(&off, &d[8 + 8ull * i], 4);
            n.push_back(off < sz ? std::string(&d[off]) : std::string());
        }
        return !n.empty();
    }
    std::string get(int i) const { return i >= 0 && (size_t)i < n.size() ? n[i] : std::string(); }
};

static int hairNorm(int x) {
    if (x >= 47 && x <= 79) return x - 47;
    if (x == 87 || x == 88) return x - 2;
    if (x == 89) return 84;
    return x;
}
// exe 0x1400A51E0 with r8 = 0 (E+0x1C.. are zero in the default equipment)
static int hairIndex(int c, int h) {
    int e = hairNorm(h);
    if (!((e >= 0 && e <= 32) || (e >= 84 && e <= 86))) {
        if (h != -1) return e;
        return c == 33 ? 0x55 : c == 34 ? 0x56 : c;
    }
    int d = hairNorm(e);
    int r11 = c == 33 ? 0x55 : c == 34 ? 0x56 : c;
    int r10 = c == 25 ? 0x54 : r11;
    if (d == r11 || d == r10) return e;                 // own hair
    if (e >= 0 && e <= 32) return e + 47;               // other character's hair: refit set
    return e == 84 ? 0x59 : e == 85 ? 0x57 : 0x58;
}
static int costumeFile(int v) { return 0x6F7 + 580 * (v / 290) + v % 290; }

struct CharaFiles {
    std::string face, skin, uni, ninja, buraUni, buraNinja;
    std::vector<std::string> hair;
    std::string act, vis;
};
// Bura texture pack for a costume + underwear (exe 0x1400A9090, H): u <= 0x77 -> 0x124B, else
// 0x3B0B (u -= 0x78); + 20 * k + u % 20, k = cosinfo second table [cos % 290] (8 B entries,
// default 1 past entry 0x121).
static int buraFile(const std::vector<uint8_t>& cos, uint32_t n, int c, int u) {
    if (u < 0 || c < 0) return -1;
    int base = 0x124B;
    if (u > 0x77) { base = 0x3B0B; u -= 0x78; }
    int m = c % 290, k = 1;
    size_t t = 16 + 56ull * n + 8ull * m;
    if (m <= 0x121 && t + 4 <= cos.size()) memcpy(&k, &cos[t], 4);
    return base + 20 * k + u % 20;
}
static bool charaFromExe(const std::string& root, int id, CharaFiles& out) {
    static FNames fn;
    static std::vector<uint8_t> cos;
    static std::string loadedRoot;
    if (loadedRoot != root) {
        loadedRoot = root;
        fn = FNames();
        cos.clear();
        fn.load(root + "/Fnames/filename.bin");
        FILE* f = fopen((root + "/Binary/Param/Player/cosinfo.bin").c_str(), "rb");
        if (f) {
            fseeko(f, 0, SEEK_END);
            cos.resize((size_t)ftello(f));
            fseeko(f, 0, SEEK_SET);
            if (fread(cos.data(), 1, cos.size(), f) != cos.size()) cos.clear();
            fclose(f);
        }
        logf("chara tables: filename.bin %zu names, cosinfo %zu bytes", fn.n.size(), cos.size());
    }
    if (fn.n.empty() || cos.size() < 16) return false;
    uint32_t cnt;
    memcpy(&cnt, &cos[8], 4);
    if ((uint32_t)id >= cnt || 16 + 56ull * (id + 1) > cos.size()) return false;
    int16_t r[28];
    memcpy(r, &cos[16 + 56ull * id], sizeof r);
    auto path = [&](int i) {
        std::string s = fn.get(i);
        if (s.empty()) return s;
        std::string p = root + "/" + s;
        if (!fileExists(p) && s.rfind("Revision", 0) == 0) p = root + "/" + s.substr(8);
        return p;
    };
    out.face = path(0x282 + id);
    out.skin = path(0x2492 + 2 * (5 * id));
    out.uni = path(costumeFile(r[0]));
    out.ninja = path(costumeFile(r[1]));
    // E+8 = rec+4 (underwear with the uniform), E+0xC = rec+6 (with the shinobi costume)
    out.buraUni = path(buraFile(cos, cnt, r[0], r[2]));
    out.buraNinja = path(buraFile(cos, cnt, r[1], r[3]));
    for (int k = 0; k < 3; k++) {
        if (r[24 + k] == -1) continue;
        std::string h = path(0x5CB + hairIndex(id, r[24 + k]));
        if (!h.empty() && std::find(out.hair.begin(), out.hair.end(), h) == out.hair.end()) out.hair.push_back(h);
    }
    out.act = path(0x2751 + id);
    out.vis = path(0x27DF + id);
    return true;
}

static std::vector<std::vector<std::string>> listScenes(const char* argv0) {
    std::vector<std::string> roots = {std::string(kDir) + "/GameData", "sdmc:/senran/GameData"};
    if (argv0 && *argv0) {
        std::string a = argv0;
        size_t cut = a.find_last_of('/');
        if (cut != std::string::npos) {
            std::string d = a.substr(0, cut);
            if (d.rfind("sdmc:", 0) != 0 && d.rfind("/", 0) == 0) d = "sdmc:" + d;
            if (d != kDir) roots.insert(roots.begin(), d + "/GameData");
        }
    }
    std::vector<std::vector<std::string>> scenes;
    for (auto& root : roots) {
        std::string model = root + "/Model";
        auto fieldCats = listDir(model + "/Field", false);
        auto playable = listDir(model + "/Playable", true);
        if (fieldCats.empty() && playable.empty()) { logf("GameData not found at %s", root.c_str()); continue; }
        logf("GameData: %s", root.c_str());
        for (auto& n : playable) {
            if (n.size() < 7 || n.compare(0, 2, "pl") != 0 || n.compare(4, 3, "_00") != 0) continue;
            std::string id = n.substr(2, 2);
            {
                CharaFiles cf;
                if (charaFromExe(root, atoi(id.c_str()), cf) && fileExists(cf.face)) {
                    std::vector<std::string> sc = {cf.face};
                    for (auto& h : cf.hair) if (fileExists(h)) sc.push_back(h);
                    // battle start = uniform (E+0); shinobi costume (E+4) only after transformation
                    std::string body = fileExists(cf.uni) ? cf.uni : cf.ninja;
                    if (fileExists(body)) sc.push_back(body);
                    // Texture replacements, exe 0x140130A60 in its order (later ones win):
                    //  costumes: skin00_EE, skin00_nml_EE, skin00_outline_EE, name00_00_EE,
                    //   name01_00_EE <- face pack (0x282+id); bura00_00_EE, bura00_00_nml_EE,
                    //   bura00_00_outline_EE, wetbura00_EE <- Bura pack (0x1400A9090);
                    //   skin00_EE, skin00_outline_EE <- skin pack sknNN (overrides the face pack)
                    //  face: plNN_face00_EE, plNN_face00_outline_EE, skin00_EE, skin00_outline_EE <- skin pack
                    //  hair slot k: hair00_EE / hair00_nml_EE <- face pack hairN_EE / hairN_nml_EE,
                    //   N = E+0x1C+4k (0 in the default equipment, 0x1400A3A90)
                    auto ovr = [&](const std::string& tgt, const std::string& nm, const std::string& src, const std::string& sn) {
                        if (!tgt.empty() && fileExists(src)) sc.push_back("ovr:" + tgt + "|" + nm + "|" + src + "|" + sn);
                    };
                    const std::string pfx = "pl" + id;
                    for (auto* cos : {&cf.uni, &cf.ninja}) {
                        const std::string& bp = cos == &cf.uni ? cf.buraUni : cf.buraNinja;
                        for (const char* nm : {"skin00_EE", "skin00_outline_EE"}) { ovr(*cos, nm, cf.skin, nm); ovr(*cos, nm, cf.face, nm); }
                        for (const char* nm : {"skin00_nml_EE", "name00_00_EE", "name01_00_EE"}) ovr(*cos, nm, cf.face, nm);
                        for (const char* nm : {"bura00_00_EE", "bura00_00_nml_EE", "bura00_00_outline_EE", "wetbura00_EE"}) ovr(*cos, nm, bp, nm);
                    }
                    for (const std::string nm : {pfx + "_face00_EE", pfx + "_face00_outline_EE", std::string("skin00_EE"), std::string("skin00_outline_EE")})
                        ovr(cf.face, nm, cf.skin, nm);
                    for (auto& h : cf.hair) { ovr(h, "hair00_EE", cf.face, "hair00_EE"); ovr(h, "hair00_nml_EE", cf.face, "hair00_nml_EE"); }
                    std::string scl = root + "/Binary/Param/Player/plbodyscl.bin";
                    if (fileExists(scl)) sc.push_back("scl:" + scl + "#" + id);
                    // own motions first (their ntrl00 is picked), then the common set (0x2750)
                    if (fileExists(cf.act)) sc.push_back("anim:" + cf.act);
                    std::string cmn = root + "/Motion/Player/plcmn_act.cat";
                    if (fileExists(cmn)) sc.push_back("anim:" + cmn);
                    if (fileExists(cf.vis)) sc.push_back("vis:" + cf.vis);
                    logf("CHARA pl%s (exe): face %s | hair %zu | skin %s | body %s | act %s", id.c_str(),
                         cf.face.c_str(), cf.hair.size(), fileExists(cf.skin) ? cf.skin.c_str() : "-",
                         body.c_str(), fileExists(cf.act) ? "own+cmn" : "cmn only");
                    scenes.push_back(sc);
                    continue;
                }
            }
            // Face: plNN_00/plNN_00_H.cat; some folders hold a differently named file
            // (pl20, pl22-24, pl27-32: plNN_00/pl00_00_H.cat).
            std::string face = model + "/Playable/" + n + "/" + n + "_H.cat";
            if (!fileExists(face))
                for (auto& ff : listDir(model + "/Playable/" + n, false))
                    if (ff.size() > 6 && ff.compare(ff.size() - 6, 6, "_H.cat") == 0) {
                        face = model + "/Playable/" + n + "/" + ff;
                        break;
                    }
            if (!fileExists(face)) { logf("CHARA %s skipped: no face CAT", n.c_str()); continue; }
            std::vector<std::string> sc = {face};
            // Hair: hrNN/hrNN_H.cat, but some folders hold a differently named file (hr67/hr00_H.cat).
            std::string hair = model + "/Playable/hr" + id + "/hr" + id + "_H.cat";
            if (!fileExists(hair))
                for (auto& hf : listDir(model + "/Playable/hr" + id, false))
                    if (hf.size() > 6 && hf.compare(hf.size() - 6, 6, "_H.cat") == 0) {
                        hair = model + "/Playable/hr" + id + "/" + hf;
                        break;
                    }
            // Body: first costume found for this id (Ninja, Uniform, FreeCos, NrskCos, Bura, Swim).
            std::string body, bodyType;
            for (const char* ty : {"Ninja", "Uniform", "FreeCos", "NrskCos", "Bura", "Swim"}) {
                std::string c = model + "/Costume/" + ty + "/" + id + "_00_H.cat";
                if (fileExists(c)) { body = c; bodyType = ty; break; }
            }
            if (body.empty()) { logf("CHARA pl%s skipped: no costume (body) for id %s", id.c_str(), id.c_str()); continue; }
            if (fileExists(hair)) sc.push_back(hair);
            sc.push_back(body);
            // Costumes reference bura00_00_EE (underwear) as a 4x4 transparent placeholder; the real
            // texture is in Model/Costume/Bura/00_00_H.cat (default underwear design 00, colour 00).
            std::string bura = model + "/Costume/Bura/00_00_H.cat";
            if (fileExists(bura)) sc.push_back("tex:" + bura);
            std::string scl = root + "/Binary/Param/Player/plbodyscl.bin";
            if (fileExists(scl)) sc.push_back("scl:" + scl + "#" + id);
            std::string act = root + "/Motion/Player/pl" + id + "_act.cat";
            // Characters without their own motion CAT (pl42-46, pl49-69): plcmn_act.cat only drives
            // 37 base bones (audit: posed height 0.97 m, arms in T-pose), so use pl00's full set
            // (pl36/37 already ship pl00_* motions in their own CAT).
            if (!fileExists(act)) act = root + "/Motion/Player/pl00_act.cat";
            if (fileExists(act)) sc.push_back("anim:" + act);
            std::string vis = root + "/Motion/Player/pl" + id + "_act_vis.cat";
            if (fileExists(vis)) sc.push_back("vis:" + vis);
            logf("CHARA pl%s: face%s + costume %s", id.c_str(), fileExists(hair) ? " + hair" : "",
                 bodyType.c_str());
            scenes.push_back(sc);
        }
        for (auto& n : fieldCats)
            if (isCat(n)) { scenes.push_back({model + "/Field/" + n}); logf("STAGE %s", n.c_str()); }
        break;  // first GameData found wins
    }
    return scenes;
}

// ------------------------------------------------------------------ HUD text
static const char* kHudVs = R"(#version 430 core
layout(location = 0) in vec4 aPosUv;
out vec2 vUv;
void main() { vUv = aPosUv.zw; gl_Position = vec4(aPosUv.xy, 0.0, 1.0); }
)";
static const char* kHudFs = R"(#version 430 core
in vec2 vUv;
uniform sampler2D uFont;
uniform vec4 uColor;
out vec4 oColor;
void main() { float a = texture(uFont, vUv).r; if (a < 0.5) discard; oColor = uColor; }
)";

struct Hud {
    GLuint prog = 0, tex = 0, vao = 0, vbo = 0;
    GLint uColor = -1;
    void init() {
        GLuint v = glCreateShader(GL_VERTEX_SHADER), f = glCreateShader(GL_FRAGMENT_SHADER);
        glShaderSource(v, 1, &kHudVs, nullptr); glCompileShader(v);
        glShaderSource(f, 1, &kHudFs, nullptr); glCompileShader(f);
        prog = glCreateProgram(); glAttachShader(prog, v); glAttachShader(prog, f); glLinkProgram(prog);
        glDeleteShader(v); glDeleteShader(f);
        uColor = glGetUniformLocation(prog, "uColor");
        std::vector<uint8_t> px(95 * kFontW * kFontH, 0);
        for (int g = 0; g < 95; g++)
            for (int y = 0; y < kFontH; y++)
                for (int x = 0; x < kFontW; x++)
                    if (kFont[g * kFontH + y] >> x & 1) px[y * 95 * kFontW + g * kFontW + x] = 255;
        glGenTextures(1, &tex);
        glBindTexture(GL_TEXTURE_2D, tex);
        glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_R8, 95 * kFontW, kFontH, 0, GL_RED, GL_UNSIGNED_BYTE, px.data());
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAX_LEVEL, 0);
        glGenVertexArrays(1, &vao);
        glGenBuffers(1, &vbo);
        glBindVertexArray(vao);
        glBindBuffer(GL_ARRAY_BUFFER, vbo);
        glVertexAttribPointer(0, 4, GL_FLOAT, GL_FALSE, 16, nullptr);
        glEnableVertexAttribArray(0);
        glBindVertexArray(0);
    }
    // x, y in pixels from the top-left of a 1280x720 screen; scale = pixel size of a font dot
    void text(float x, float y, const std::string& str, float scale, float r, float g, float b) {
        std::vector<float> v;
        float cx = x;
        for (char ch : str) {
            int gi = (unsigned char)ch - 32;
            if (gi < 0 || gi >= 95) gi = '?' - 32;
            float x0 = cx, y0 = y, x1 = cx + kFontW * scale, y1 = y + kFontH * scale;
            float u0 = gi / 95.0f, u1 = (gi + 1) / 95.0f;
            auto P = [&](float px, float py, float u, float vv) {
                v.push_back(px / 640.0f - 1.0f); v.push_back(1.0f - py / 360.0f); v.push_back(u); v.push_back(vv);
            };
            P(x0, y0, u0, 0); P(x1, y0, u1, 0); P(x1, y1, u1, 1);
            P(x0, y0, u0, 0); P(x1, y1, u1, 1); P(x0, y1, u0, 1);
            cx += kFontW * scale;
        }
        if (v.empty()) return;
        glUseProgram(prog);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, tex);
        glBindVertexArray(vao);
        glBindBuffer(GL_ARRAY_BUFFER, vbo);
        glBufferData(GL_ARRAY_BUFFER, v.size() * 4, v.data(), GL_STREAM_DRAW);
        glUniform4f(uColor, 0, 0, 0, 1);  // shadow
        glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
        glDisable(GL_DEPTH_TEST);
        std::vector<float> sh = v;
        for (size_t i = 0; i < sh.size(); i += 4) { sh[i] += 2.0f / 640.0f; sh[i + 1] -= 2.0f / 360.0f; }
        glBufferData(GL_ARRAY_BUFFER, sh.size() * 4, sh.data(), GL_STREAM_DRAW);
        glDrawArrays(GL_TRIANGLES, 0, (GLsizei)(sh.size() / 4));
        glBufferData(GL_ARRAY_BUFFER, v.size() * 4, v.data(), GL_STREAM_DRAW);
        glUniform4f(uColor, r, g, b, 1);
        glDrawArrays(GL_TRIANGLES, 0, (GLsizei)(v.size() / 4));
        glEnable(GL_DEPTH_TEST);
        glBindVertexArray(0);
    }
};

// Human-readable scene label: stage file name, or "plNN + hair + costume".
static std::string sceneLabel(const std::vector<std::string>& paths) {
    auto base = [](const std::string& p) {
        size_t c = p.find_last_of('/');
        return c == std::string::npos ? p : p.substr(c + 1);
    };
    if (paths.size() == 1) return "Stage " + base(paths[0]);
    std::string out = "Chara";
    for (auto& p : paths) {
        if (p.rfind("anim:", 0) == 0 || p.rfind("vis:", 0) == 0 || p.rfind("tex:", 0) == 0 ||
            p.rfind("scl:", 0) == 0 || p.rfind("ovr:", 0) == 0) continue;
        std::string b = base(p);
        if (b.size() > 6 && b.compare(b.size() - 6, 6, "_H.cat") == 0) b = b.substr(0, b.size() - 6);
        size_t ci = p.find("/Costume/");
        if (ci != std::string::npos) {
            size_t e = p.find('/', ci + 9);
            b = p.substr(ci + 9, e - ci - 9) + "/" + b;
        }
        out += " " + b;
    }
    return out;
}

// ------------------------------------------------------------------ math
struct Mat4 { float m[16]; };

static Mat4 mul(const Mat4& a, const Mat4& b) {
    Mat4 r;
    for (int c = 0; c < 4; c++)
        for (int rr = 0; rr < 4; rr++) {
            float s = 0;
            for (int k = 0; k < 4; k++) s += a.m[k * 4 + rr] * b.m[c * 4 + k];
            r.m[c * 4 + rr] = s;
        }
    return r;
}

static Mat4 perspective(float fovy, float aspect, float zn, float zf) {
    Mat4 r = {};
    float f = 1.0f / tanf(fovy * 0.5f);
    r.m[0] = f / aspect;
    r.m[5] = f;
    r.m[10] = (zf + zn) / (zn - zf);
    r.m[11] = -1;
    r.m[14] = 2 * zf * zn / (zn - zf);
    return r;
}

static Mat4 lookDir(const float e[3], float yaw, float pitch) {
    const float f[3] = {cosf(pitch) * sinf(yaw), sinf(pitch), -cosf(pitch) * cosf(yaw)};
    const float r[3] = {cosf(yaw), 0.0f, sinf(yaw)};  // normalize(cross(f, +Y))
    const float u[3] = {r[1] * f[2] - r[2] * f[1], r[2] * f[0] - r[0] * f[2],
                        r[0] * f[1] - r[1] * f[0]};  // cross(r, f)
    Mat4 v = {};
    v.m[0] = r[0]; v.m[4] = r[1]; v.m[8] = r[2];
    v.m[1] = u[0]; v.m[5] = u[1]; v.m[9] = u[2];
    v.m[2] = -f[0]; v.m[6] = -f[1]; v.m[10] = -f[2];
    v.m[12] = -(r[0] * e[0] + r[1] * e[1] + r[2] * e[2]);
    v.m[13] = -(u[0] * e[0] + u[1] * e[1] + u[2] * e[2]);
    v.m[14] = (f[0] * e[0] + f[1] * e[1] + f[2] * e[2]);
    v.m[15] = 1.0f;
    return v;
}

// ------------------------------------------------------------------ main
// 24-bit BMP of the current back buffer (GL rows are bottom-up, like BMP).
static void saveShot() {
    const int W = 1280, H = 720;
    std::vector<uint8_t> px(W * H * 4);
    glReadPixels(0, 0, W, H, GL_RGBA, GL_UNSIGNED_BYTE, px.data());
    std::string dir = std::string(kDir) + "/shots";
    mkdir(dir.c_str(), 0777);
    char name[256];
    for (int i = 0; i < 10000; i++) {
        snprintf(name, sizeof name, "%s/shot_%04d.bmp", dir.c_str(), i);
        if (!fileExists(name)) break;
    }
    FILE* f = fopen(name, "wb");
    if (!f) { logf("screenshot: cannot write %s", name); return; }
    uint32_t rowBytes = W * 3, dataSize = rowBytes * H;
    uint8_t hd[54] = {'B', 'M'};
    uint32_t v;
    v = 54 + dataSize; memcpy(hd + 2, &v, 4);
    v = 54; memcpy(hd + 10, &v, 4);
    v = 40; memcpy(hd + 14, &v, 4);
    v = W; memcpy(hd + 18, &v, 4);
    v = H; memcpy(hd + 22, &v, 4);
    uint16_t planes = 1, bpp = 24;
    memcpy(hd + 26, &planes, 2); memcpy(hd + 28, &bpp, 2);
    v = dataSize; memcpy(hd + 34, &v, 4);
    fwrite(hd, 1, 54, f);
    std::vector<uint8_t> row(rowBytes);
    for (int y = 0; y < H; y++) {
        const uint8_t* src = &px[(size_t)y * W * 4];
        for (int x = 0; x < W; x++) { row[3 * x] = src[4 * x + 2]; row[3 * x + 1] = src[4 * x + 1]; row[3 * x + 2] = src[4 * x]; }
        fwrite(row.data(), 1, rowBytes, f);
    }
    fclose(f);
    logf("screenshot: %s", name);
}

int main(int argc, char** argv) {
    mkdir(kDir, 0777);
    g_log = fopen((std::string(kDir) + "/log.txt").c_str(), "w");
    logf("Senran-Switch 0.8.8 argv0=%s", argc > 0 ? argv[0] : "");
    // Capture button: homebrew applets/forwarders start with screenshots blocked ("could not save")
    Result shot = appletSetScreenShotPermission(AppletScreenShotPermission_Enable);
    logf("screenshot permission: 0x%X", (unsigned)shot);

    NWindow* win = nwindowGetDefault();
    nwindowSetDimensions(win, 1280, 720);
    if (!initEgl(win)) { logf("EGL init failed"); if (g_log) fclose(g_log); return 1; }
    gladLoadGL();
    logf("GL %s | %s", glGetString(GL_VERSION), glGetString(GL_RENDERER));
    if (g_gs.load(std::string(kDir) + "/GameData/Shaders")) logf("game shaders: %zu table entries", g_gs.table.size());
    else logf("game shaders: no glsl/shader_table.txt (built-in shading)");
    AppletType at = appletGetAppletType();
    bool fullMem = at == AppletType_Application || at == AppletType_SystemApplication;
    if (fullMem) { kMaxTexDim = 8192; kTexBudget = 2048ull << 20; }  // no reduction
    logf("applet type %d (%s), texture cap %u", (int)at, fullMem ? "full memory"
         : "applet mode: limited memory, launch via a game title (hold R) or a forwarder for more",
         kMaxTexDim);
    logMemory("start");

    padConfigureInput(1, HidNpadStyleSet_NpadStandard);
    PadState pad;
    padInitializeDefault(&pad);

    GLuint prog = makeProgram();
    Hud hud;
    hud.init();
    bool showHud = true;
    GLint uMvp = glGetUniformLocation(prog, "uMvp"), uMin = glGetUniformLocation(prog, "uMin"),
          uMax = glGetUniformLocation(prog, "uMax"), uEye = glGetUniformLocation(prog, "uEye"),
          uWire = glGetUniformLocation(prog, "uWire"),
          uUseTex = glGetUniformLocation(prog, "uUseTex"),
          uMode = glGetUniformLocation(prog, "uMode"), uTime = glGetUniformLocation(prog, "uTime"),
          uScroll = glGetUniformLocation(prog, "uScroll"), uTile = glGetUniformLocation(prog, "uTile"),
          uSkinned = glGetUniformLocation(prog, "uSkinned");
    GLuint boneSsbo = 0;
    glGenBuffers(1, &boneSsbo);
    glUseProgram(prog);
    glUniform1i(glGetUniformLocation(prog, "uTex"), 0);
    glUniform1i(glGetUniformLocation(prog, "uTex2"), 1);
    glUniform1i(glGetUniformLocation(prog, "uMulMap"), 2);
    glUniform1i(glGetUniformLocation(prog, "uAddMap"), 3);
    glUniform1i(glGetUniformLocation(prog, "uBlendMap"), 4);
    glUniform1f(glGetUniformLocation(prog, "uLightScale"), kLightScale);
    GLint uAlphaRef = glGetUniformLocation(prog, "uAlphaRef");
    GLint uUvOfs = glGetUniformLocation(prog, "uUvOfs");
    GLint uSasX = glGetUniformLocation(prog, "uSasX");
    GLint uHasLm = glGetUniformLocation(prog, "uHasLm");
    GLint uFcs = glGetUniformLocation(prog, "uFcs");
    GLint uFogColor = glGetUniformLocation(prog, "uFogColor");
    GLint uFogNF = glGetUniformLocation(prog, "uFogNF");
    GLint uFogOn = glGetUniformLocation(prog, "uFogOn");
    GLint uFls = glGetUniformLocation(prog, "uFls");
    GLint uFls4 = glGetUniformLocation(prog, "uFls4");
    GLint uDebug = glGetUniformLocation(prog, "uDebug");

    std::vector<std::vector<std::string>> cats = listScenes(argc > 0 ? argv[0] : nullptr);
    logf("scenes found: %zu", cats.size());
    Scene sc;
    int cur = 0;
    float eye[3], yaw = 0, pitch = 0, extent = 1;
    bool wire = false, useTex = true, animPaused = false;
    // Body size variant shown for costume parts tagged BAKU/HIN (character size table not yet
    // decoded): 1 = BAKU (default), 2 = HIN. D-pad down toggles.
    uint8_t bodySize = 1;
    // Clothing state: 0 NTRL, 1 BRK0 (battle, intact; default: carries body skin + underwear),
    // 2..4 BRK1..BRK3, 5 BRKS. Right stick click cycles.
    int clothState = 1;
    bool matDebug = false;  // left stick click: colour each submesh by how its material is rendered

    auto resetCam = [&]() {
        float c[3], e[3];
        for (int k = 0; k < 3; k++) { c[k] = (sc.bmin[k] + sc.bmax[k]) * 0.5f; e[k] = sc.bmax[k] - sc.bmin[k]; }
        extent = std::max({e[0], e[1], e[2], 1.0f});
        eye[0] = c[0]; eye[1] = c[1] + extent * 0.25f; eye[2] = c[2] + extent * 0.6f;
        yaw = 0; pitch = -0.35f;
    };
    auto load = [&]() {
        if (!cats.empty()) loadScene(cats[cur], sc);
        resetCam();
    };
    load();

    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LEQUAL);
    glCullFace(GL_BACK);
    glFrontFace(GL_CCW);
    while (appletMainLoop()) {
        padUpdate(&pad);
        u64 down = padGetButtonsDown(&pad), held = padGetButtons(&pad);
        if (down & HidNpadButton_Plus) break;
        if (!cats.empty() && (down & (HidNpadButton_L | HidNpadButton_R))) {
            cur = (cur + ((down & HidNpadButton_R) ? 1 : (int)cats.size() - 1)) % (int)cats.size();
            load();
        }
        if (down & HidNpadButton_Y) wire = !wire;
        if (down & HidNpadButton_A) useTex = !useTex;
        if (down & HidNpadButton_Minus) showHud = !showHud;
        if (down & HidNpadButton_X) resetCam();
        if (down & HidNpadButton_StickL) matDebug = !matDebug;
        if (down & HidNpadButton_StickR) clothState = (clothState + 1) % 6;
        if (!sc.anims.empty() && (down & (HidNpadButton_Left | HidNpadButton_Right))) {
            int n = (int)sc.anims.size();
            for (int k = 0; k < n; k++) {
                sc.anim = (sc.anim + ((down & HidNpadButton_Right) ? 1 : n - 1)) % n;
                if (!isLayerName(sc.anims[sc.anim].name)) break;
            }
            sc.animTime = 0;
            logf("motion %d/%d %s (%u frames)", sc.anim + 1, n, sc.anims[sc.anim].name.c_str(),
                 sc.anims[sc.anim].frames);
        }
        if (down & HidNpadButton_Up) animPaused = !animPaused;
        if (down & HidNpadButton_Down) bodySize = bodySize == 1 ? 2 : 1;
        if (!animPaused) sc.animTime += 1.0f / 60.0f;
        poseScene(sc);

        HidAnalogStickState ls = padGetStickPos(&pad, 0), rs = padGetStickPos(&pad, 1);
        auto dz = [](float v) { v /= 32767.0f; return fabsf(v) < 0.12f ? 0.0f : v; };
        float lx = dz(ls.x), ly = dz(ls.y), rx = dz(rs.x), ry = dz(rs.y);
        yaw += rx * 0.035f;
        pitch = std::clamp(pitch + ry * 0.03f, -1.5f, 1.5f);
        float speed = extent * ((held & HidNpadButton_B) ? 0.012f : 0.003f);
        float fx = cosf(pitch) * sinf(yaw), fy = sinf(pitch), fz = -cosf(pitch) * cosf(yaw);
        float sx = cosf(yaw), sz = sinf(yaw);
        eye[0] += (fx * ly + sx * lx) * speed;
        eye[1] += fy * ly * speed;
        eye[2] += (fz * ly + sz * lx) * speed;
        if (held & HidNpadButton_ZR) eye[1] += speed;
        if (held & HidNpadButton_ZL) eye[1] -= speed;

        glViewport(0, 0, 1280, 720);
        if (cats.empty()) glClearColor(0.5f, 0.1f, 0.1f, 1);  // red = no CAT on SD
        else if (sc.meshes.empty()) glClearColor(0.5f, 0.4f, 0.1f, 1);  // amber = no mesh
        else glClearColor(0.55f, 0.65f, 0.80f, 1);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        Mat4 mvp = mul(perspective(1.0f, 1280.0f / 720.0f, extent * 0.0005f, extent * 4.0f),
                       lookDir(eye, yaw, pitch));
        glUseProgram(prog);
        glUniformMatrix4fv(uMvp, 1, GL_FALSE, mvp.m);
        glUniform3fv(uMin, 1, sc.bmin);
        glUniform3fv(uMax, 1, sc.bmax);
        glUniform3fv(uEye, 1, eye);
        glUniform1f(uWire, wire ? 1.0f : 0.0f);
        glUniform1i(uDebug, matDebug ? 1 : 0);
        glUniform3fv(uFcs, 1, sc.fcs);
        glUniform4fv(uFogColor, 1, sc.fogColor);
        glUniform2f(uFogNF, sc.fogNear, sc.fogFar);
        glUniform1i(uFogOn, sc.hasFx ? 1 : 0);
        glPolygonMode(GL_FRONT_AND_BACK, wire ? GL_LINE : GL_FILL);
        float now = (float)((armTicksToNs(armGetSystemTick()) / 1000000ull) % 100000000ull) / 1000.0f;
        glUniform1f(uTime, now);
        // m_SasParameter.x: starts at 0.4, += frame delta * game speed / 60 each frame (exe
        // 0x1402A3950, constants 0x1406AC0D0 / 0x1406A90C0) = 0.4 + elapsed game seconds.
        glUniform1f(uSasX, 0.4f + fmodf(now, 3600.0f));
        if (g_gs.ok) {
            // Constants (b0): D3D-style projection (z in [0,1]; the translated VS maps it to GL)
            Mat4 view = lookDir(eye, yaw, pitch);
            Mat4 pd = perspective(1.0f, 1280.0f / 720.0f, extent * 0.0005f, extent * 4.0f);
            float zn = extent * 0.0005f, zf = extent * 4.0f;
            pd.m[10] = zf / (zn - zf);
            pd.m[14] = zn * zf / (zn - zf);
            Mat4 vp = mul(pd, view);
            float cst[60] = {};
            gs::rows(vp.m, cst);
            gs::rows(view.m, cst + 16);
            gs::rows(pd.m, cst + 32);
            const float fw[3] = {cosf(pitch) * sinf(yaw), sinf(pitch), -cosf(pitch) * cosf(yaw)};
            cst[48] = eye[0]; cst[49] = eye[1]; cst[50] = eye[2]; cst[51] = 1.0f;
            cst[52] = fw[0]; cst[53] = fw[1]; cst[54] = fw[2];
            g_gs.upload(0, cst, sizeof cst);
            // Chara light (exe 0x1400B8E70): d = horizontal view direction, axis = cross(d, up),
            // M = RotationNormal(axis, X) * RotY(Y) (row vectors), dir = normalize(d * M).
            float d[3] = {fw[0], 0.0f, fw[2]};
            float ax[3] = {-d[2], 0.0f, d[0]};
            float al = sqrtf(ax[0] * ax[0] + ax[2] * ax[2]);
            float ldir[3] = {1, -1, -1};
            if (al > 1e-6f) {
                ax[0] /= al; ax[2] /= al;
                float a = sc.charaLight[0], c = cosf(a), sn = sinf(a), t = 1 - c;
                float x = ax[0], y = ax[1], z = ax[2];
                float R[3][3] = {{c + t * x * x, t * x * y + sn * z, t * x * z - sn * y},
                                 {t * x * y - sn * z, c + t * y * y, t * y * z + sn * x},
                                 {t * x * z + sn * y, t * y * z - sn * x, c + t * z * z}};
                float b = sc.charaLight[1], cb = cosf(b), sb = sinf(b);
                float M[3][3];
                for (int r = 0; r < 3; r++) {  // row * RotY: (x c + z s, y, -x s + z c)
                    M[r][0] = R[r][0] * cb + R[r][2] * sb;
                    M[r][1] = R[r][1];
                    M[r][2] = -R[r][0] * sb + R[r][2] * cb;
                }
                for (int k = 0; k < 3; k++) ldir[k] = d[0] * M[0][k] + d[1] * M[1][k] + d[2] * M[2][k];
                float ll = sqrtf(ldir[0] * ldir[0] + ldir[1] * ldir[1] + ldir[2] * ldir[2]);
                if (ll > 0) for (float& v : ldir) v /= ll;
            }
            // Color (b5), see docs/KNOWLEDGE_BASE.md "Color cbuffer CPU"
            float col[52] = {};
            for (int k = 0; k < 4; k++) col[k] = 1.0f;                       // m_ColorScale
            col[4] = ldir[0]; col[5] = ldir[1]; col[6] = ldir[2]; col[7] = 1;  // m_LightDirection
            col[8] = ldir[0]; col[9] = ldir[1]; col[10] = ldir[2]; col[11] = 1;  // m_HighLightDirection
            for (int k = 0; k < 4; k++) col[12 + k] = 1.0f;                  // m_HighLightColor = ColorScale
            for (int k = 0; k < 4; k++) col[16 + k] = sc.shadowCol[k];       // m_FieldShadowColor
            col[20] = sc.fcs[0]; col[21] = sc.fcs[1]; col[22] = sc.fcs[2]; col[23] = 1;  // m_FieldColorScale
            for (int k = 0; k < 4; k++) col[28 + k] = col[32 + k] = sc.fogColor[k];  // Near/FarFogColor
            if (!sc.hasFx) col[31] = col[35] = 0.0f;                         // no record: fog off (viewer)
            col[36] = sc.fogRaw[0]; col[37] = sc.fogRaw[1];                   // m_FogParameter
            col[40] = 0.4f + fmodf(now, 3600.0f); col[41] = 0.3f; col[42] = 0.3f; col[43] = 2.5f;  // m_SasParameter
            for (int k = 0; k < 4; k++) col[48 + k] = sc.rim[k];              // m_RimParam
            g_gs.upload(5, col, sizeof col);
            // Shadow (b2): shadows off (m_ExShadowParam = 0), m_ShadowDir from the stage table
            float sh[148] = {};
            sh[112] = sc.shadowDir[0]; sh[113] = sc.shadowDir[1]; sh[114] = sc.shadowDir[2];
            g_gs.upload(2, sh, sizeof sh);
            g_gs.bindAll();
        }
        for (int pass = 0; pass < 2; pass++) {  // opaque, then blended
            if (pass == 1) {
                glEnable(GL_BLEND);
                glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
                glDepthMask(GL_FALSE);
            }
            for (auto& m : sc.meshes) {
                bool gBonesUp = false;
                glBindVertexArray(m.vao);
                glUniform1i(uSkinned, m.skinned ? 1 : 0);
                if (m.skinned) {
                    glBindBuffer(GL_SHADER_STORAGE_BUFFER, boneSsbo);
                    glBufferData(GL_SHADER_STORAGE_BUFFER, m.palette.size() * 4, m.palette.data(), GL_STREAM_DRAW);
                    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 0, boneSsbo);
                }
                // Costumes without the selected state (FreeCos etc. carry only NTRL) fall back to
                // NTRL, else to their first state.
                int cs = clothState;
                if (m.stateMask && !(m.stateMask & (1u << cs))) {
                    cs = (m.stateMask & 1) ? 0 : __builtin_ctz(m.stateMask);
                }
                // Body size: models carrying only one variant (pl08: HIN only) use that one.
                uint8_t bs = bodySize;
                if (m.sizeMask && !(m.sizeMask & bs)) bs = m.sizeMask & 1 ? 1 : 2;
                for (auto& s : m.subs) {
                    if (!m.groupVis.empty() && s.group >= 0 && (size_t)s.group < m.groupVis.size() &&
                        !m.groupVis[s.group])
                        continue;
                    if (s.sizeBits && !(s.sizeBits & bs)) continue;  // other body-size variant
                    if (s.stateBits && !(s.stateBits & (1u << cs))) continue;  // other clothing state
                    bool tex = useTex && s.tex && !wire;
                    bool game = s.gprog && useTex && !wire && !matDebug && m.gvao;
                    bool blended = m.field ? m.fieldPass == 2
                                 : game ? s.tableFlag != 0 && s.tableFlag != 8
                                 : tex && (s.mode == 1 || s.mode == 2 || s.mode == 3);
                    if (blended != (pass == 1)) continue;
                    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
                    if (pass == 1) {
                        if (m.field) {
                            applyBlend(s.tableFlag);
                            if (s.tableFlag == 9) glColorMask(GL_FALSE, GL_FALSE, GL_FALSE, GL_FALSE);
                        } else {
                            applyBlend(s.mode == 3 ? s.blendIdx : 0);
                        }
                    }
                    if (game) {
                        // Game shader: CTmd2Shader slot 6 (0x14002A990) = cull back, front CCW.
                        glEnable(GL_CULL_FACE);
                        glCullFace(GL_BACK);
                        glFrontFace(GL_CCW);
                        if (!gBonesUp && m.skinned) {
                            std::vector<float> rowsBuf(16 * std::min<size_t>(m.bones.size(), 255));
                            for (size_t b = 0; b * 16 < rowsBuf.size(); b++) gs::rows(&m.palette[16 * b], &rowsBuf[16 * b]);
                            g_gs.upload(1, rowsBuf.data(), rowsBuf.size() * 4);
                        }
                        gBonesUp = true;
                        // Param cbuffer: m_ModelMatrix (identity: positions are already in model
                        // space / skinned), m_Param = material params (curves evaluated, exe
                        // evaluator 0x1402C0110 at 60 fps), m_AlphaParam.
                        float prm[52] = {};
                        prm[0] = prm[5] = prm[10] = prm[15] = 1.0f;
                        for (int k = 0; k < 32; k++)
                            prm[16 + k] = s.gaC[k] ? sampleKeys(m.matKeys, s.gaS[k], s.gaC[k], now * 60.0f) : s.gprm[k];
                        g_gs.upload(4, prm, sizeof prm);
                        glUseProgram(s.gprog);
                        auto sl = g_gs.screenLoc.find(s.gprog);
                        if (sl != g_gs.screenLoc.end() && sl->second >= 0) glUniform2f(sl->second, 1280.0f, 720.0f);
                        for (int k = 0; k < 8; k++) {
                            glActiveTexture(GL_TEXTURE0 + k);
                            glBindTexture(GL_TEXTURE_2D, s.slotTex[k] ? s.slotTex[k] : g_gs.white);
                            glBindSampler(k, g_gs.sampler);
                        }
                        for (int k : {14, 15}) {
                            glActiveTexture(GL_TEXTURE0 + k);
                            glBindTexture(GL_TEXTURE_2D, g_gs.white);
                            glBindSampler(k, g_gs.sampler);
                        }
                        glActiveTexture(GL_TEXTURE0);
                        glBindVertexArray(m.gvao);
                        glDrawElements(GL_TRIANGLES, s.count, GL_UNSIGNED_INT, (void*)(uintptr_t)(s.first * 4u));
                        glBindVertexArray(m.vao);
                        glUseProgram(prog);
                        for (int k = 0; k < 16; k++) glBindSampler(k, 0);
                        continue;
                    }
                    if (s.cull && !wire) glEnable(GL_CULL_FACE); else glDisable(GL_CULL_FACE);
                    glUniform1f(uUseTex, tex ? 1.0f : 0.0f);
                    glUniform1i(uMode, tex ? s.mode : 0);
                    glUniform1i(uFogOn, sc.hasFx && !s.noFog ? 1 : 0);
                    float uvo[2] = {0.0f, 0.0f};
                    if (s.animKind) {
                        float p[8];
                        for (int k = 0; k < 8; k++)
                            p[k] = s.aCount[k] ? sampleKeys(m.matKeys, s.aStart[k], s.aCount[k], now * 60.0f) : s.prm[k];
                        if (s.animKind == 1) { uvo[0] = p[4]; uvo[1] = p[5]; }
                        else { float P1[4] = {p[4], p[5], p[6], p[7]}; glUniform4fv(uScroll, 1, P1); }
                    } else if (s.mode != 2) {
                        glUniform4fv(uScroll, 1, s.scroll);
                    } else {
                        float z[4] = {0, 0, 0, 0};
                        glUniform4fv(uScroll, 1, z);
                    }
                    glUniform2fv(uUvOfs, 1, uvo);
                    if (s.mode == 6) {
                        glUniform4f(uFls, s.prm[0], s.prm[1], s.prm[2] != 0 ? s.prm[2] : 1.0f, s.prm[3]);
                        glUniform1f(uFls4, s.prm[4] != 0 ? s.prm[4] : 1.0f);
                    }
                    glUniform1f(uTile, s.tile);
                    glUniform1f(uAlphaRef, (s.mode >= 3 || s.mode == 1) ? s.alphaRef : 0.25f);
                    glUniform1i(uHasLm, (s.mul && s.add) ? 1 : 0);
                    if (tex && (s.mode >= 3 || s.mode == 1)) {
                        glActiveTexture(GL_TEXTURE2);
                        glBindTexture(GL_TEXTURE_2D, s.mul);
                        glActiveTexture(GL_TEXTURE3);
                        glBindTexture(GL_TEXTURE_2D, s.add);
                        glActiveTexture(GL_TEXTURE4);
                        glBindTexture(GL_TEXTURE_2D, s.blend);
                    }
                    glActiveTexture(GL_TEXTURE1);
                    glBindTexture(GL_TEXTURE_2D, tex ? s.tex2 : 0);
                    glActiveTexture(GL_TEXTURE0);
                    glBindTexture(GL_TEXTURE_2D, tex ? s.tex : 0);
                    glDrawElements(GL_TRIANGLES, s.count, GL_UNSIGNED_INT,
                                   (void*)(uintptr_t)(s.first * 4u));
                }
            }
        }
        glDisable(GL_BLEND);
        glBlendEquation(GL_FUNC_ADD);
        glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
        glDisable(GL_CULL_FACE);
        glDepthMask(GL_TRUE);
        if (showHud) {
            char line[256];
            if (cats.empty()) {
                hud.text(16, 16, "No GameData found - see log.txt", 2.0f, 1, 0.4f, 0.4f);
            } else {
                snprintf(line, sizeof line, "[%d/%d] %s", cur + 1, (int)cats.size(), sceneLabel(cats[cur]).c_str());
                hud.text(16, 16, line, 2.0f, 1, 1, 1);
                snprintf(line, sizeof line, "meshes %zu  tris %llu  textures %u (failed %u)", sc.meshes.size(),
                         (unsigned long long)sc.tris, sc.texLoaded, sc.texFailed);
                hud.text(16, 46, line, 1.5f, 0.85f, 0.85f, 0.85f);
                {
                    size_t gsOn = 0, gsAll = 0;
                    for (auto& m : sc.meshes)
                        for (auto& s2 : m.subs) { gsAll++; gsOn += s2.gprog != 0; }
                    snprintf(line, sizeof line, "game shaders: %s  %zu/%zu submeshes", g_gs.ok ? "loaded" : "NOT FOUND", gsOn, gsAll);
                    hud.text(700, 46, line, 1.5f, gsOn ? 0.5f : 1.0f, gsOn ? 1.0f : 0.4f, 0.4f);
                }
                if (!sc.anims.empty()) {
                    snprintf(line, sizeof line, "motion [%d/%zu] %s%s   body %s   state %s (R-stick)", sc.anim + 1,
                             sc.anims.size(), sc.anims[sc.anim].name.c_str(), animPaused ? "  (paused)" : "",
                             bodySize == 1 ? "BAKU" : "HIN", kStateNames[clothState]);
                    hud.text(16, 70, line, 1.5f, 1, 0.9f, 0.5f);
                }
                if (matDebug) {
                    hud.text(16, 100, "MATERIAL VIEW (L-stick click):", 1.5f, 1, 1, 1);
                    hud.text(16, 122, "magenta=not implemented  green=lightmap  orange=terrain blend", 1.5f, 1, 0.5f, 1);
                    hud.text(16, 144, "cyan=flow  blue=water  yellow=additive  grey=no texture", 1.5f, 0.6f, 1, 1);
                    int y = 172;
                    static const char* mn[] = {"NOT IMPL", "flow", "water", "additive", "lightmap", "blend", "flowmap"};
                    for (auto& kv : sc.matStats) {
                        if (y > 660) break;
                        int md = kv.second.second;
                        snprintf(line, sizeof line, "%s x%d  %s", kv.first.c_str(), kv.second.first,
                                 md >= 0 && md <= 6 ? mn[md] : "?");
                        hud.text(16, y, line, 1.5f, md == 0 ? 1.0f : 0.6f, md == 0 ? 0.3f : 1.0f, md == 0 ? 1.0f : 0.6f);
                        y += 20;
                    }
                }
            }
            hud.text(16, 690, "L/R scene  D-pad motion/pause/body  R-stick state  L-stick mat  A tex  Y wire  X cam  ZL+ZR shot  -HUD +exit", 1.5f, 0.7f, 0.7f, 0.7f);
        }
        // ZL + ZR: save the frame to sdmc:/switch/Senran-Switch/shots/ (the system capture button
        // refuses homebrew run as an applet: "could not save")
        if (((down & HidNpadButton_ZR) && (held & HidNpadButton_ZL)) || ((down & HidNpadButton_ZL) && (held & HidNpadButton_ZR)))
            saveShot();
        eglSwapBuffers(s_display, s_surface);
    }

    sc.clear();
    glDeleteProgram(prog);
    deinitEgl();
    logf("exit");
    if (g_log) fclose(g_log);
    return 0;
}
