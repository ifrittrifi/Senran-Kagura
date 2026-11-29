// SENRAN KAGURA Burst Re:Newal — stage viewer (runtime milestone 1).
// Loads every tmd0 mesh from a CAT on the SD card and renders it with a free
// camera. Assets are read from the user's own game files; nothing is bundled.
//
// SD layout:  sdmc:/switch/senran-viewer/senran-viewer.nro
//             *.cat next to the NRO, in sdmc:/switch/senran-viewer or sdmc:/senran (3 sub-levels)
//             sdmc:/switch/senran-viewer/chara/<name>/*.cat   one character per folder
//                 (face Playable/plXX_00/plXX_00_H.cat + hair Playable/hrXX/hrXX_H.cat
//                  + costume Costume/<type>/NN_NN_H.cat, drawn together in bind pose)
// Log:        sdmc:/switch/senran-viewer/log.txt
//
// Controls: L stick move, R stick look, ZL/ZR down/up, hold B fast,
//           L/R previous/next CAT, A textures on/off, Y wireframe, X reset camera, + exit.
#include <EGL/egl.h>
#include <EGL/eglext.h>
#include <glad/glad.h>
#include <switch.h>

#include <algorithm>
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <dirent.h>
#include <string>
#include <strings.h>
#include <sys/stat.h>
#include <vector>

#include "cat.hpp"
#include "tex.hpp"

#ifndef GL_COMPRESSED_RGBA_S3TC_DXT1_EXT
#define GL_COMPRESSED_RGBA_S3TC_DXT1_EXT 0x83F1
#define GL_COMPRESSED_RGBA_S3TC_DXT3_EXT 0x83F2
#define GL_COMPRESSED_RGBA_S3TC_DXT5_EXT 0x83F3
#endif

static const char* kDir = "sdmc:/switch/senran-viewer";
// m_SasParameter.x time unit is not yet known; tuned on hardware against the game.
static const float kFlowTimeScale = 1.0f;   // waterfall / flowing layers (MTA*)
static const float kWaterSpeed = 0.08f;     // water surface drift (WTR*), uv per second
static FILE* g_log = nullptr;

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
uniform mat4 uMvp;
out vec3 vWorld;
out vec2 vUv;
void main() { vWorld = aPos; vUv = aUv; gl_Position = uMvp * vec4(aPos, 1.0); }
)";

static const char* kFs = R"(#version 430 core
in vec3 vWorld;
in vec2 vUv;
uniform sampler2D uTex;
uniform sampler2D uTex2;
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
        // Game shader (e.g. VS #46): t = 1 + m_SasParameter.x,
        // uv0 += t * (P1.x, -P1.y), layer2 offset = t * (P1.z, -P1.w).
        vec4 a = texture(uTex, vUv + uScroll.xy * uTime);
        vec4 b = texture(uTex, vUv + uScroll.zw * uTime);
        vec4 t = max(a, b);
        if (t.a < 0.02) discard;
        base = t.rgb;
        alpha = t.a;
        l = 1.0;
    } else if (uUseTex > 0.5 && uMode == 2) {
        // Game shader (water VS #374 / PS #227): two normal maps,
        // uvA = uv - P1.xy, uvB = (uv.x - P1.x, uv.y - 0.1 * P1.y), both * tile.
        vec2 uvA = (vUv - uScroll.xy) * uTile;
        vec2 uvB = vec2(vUv.x - uScroll.x, vUv.y - 0.1 * uScroll.y) * uTile;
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
    } else if (uUseTex > 0.5) {
        vec4 t = texture(uTex, vUv);
        if (t.a < 0.25) discard;
        base = t.rgb;
        l = 0.55 + 0.45 * l;
    }
    float d = length(vWorld - uEye) / max(length(uMax - uMin), 1e-3);
    vec3 c = mix(base * l, vec3(0.55, 0.65, 0.80), clamp(d * 0.6, 0.0, 0.7));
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

struct GpuSub { GLuint first; GLsizei count; GLuint tex, tex2; int mode; float scroll[4]; float tile; float period[4]; float mpu, height; };

struct GpuMesh {
    GLuint vao = 0, vbo = 0, ebo = 0;
    GLsizei count = 0;
    std::vector<GpuSub> subs;
};

struct Scene {
    std::vector<GpuMesh> meshes;
    std::vector<GLuint> textures;
    uint32_t texLoaded = 0, texFailed = 0;
    float bmin[3] = {0, 0, 0}, bmax[3] = {1, 1, 1};
    uint64_t tris = 0, verts = 0;

    void clear() {
        for (auto& m : meshes) {
            glDeleteBuffers(1, &m.vbo);
            glDeleteBuffers(1, &m.ebo);
            glDeleteVertexArrays(1, &m.vao);
        }
        meshes.clear();
        if (!textures.empty()) glDeleteTextures((GLsizei)textures.size(), textures.data());
        textures.clear();
        tris = verts = 0;
        texLoaded = texFailed = 0;
    }
};

static GLuint uploadTex(const sk::TexImage& t) {
    GLenum cf = 0, fmt = 0, type = GL_UNSIGNED_BYTE;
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
    for (size_t l = 0; l < t.mips.size(); l++) {
        uint32_t w = std::max(1u, t.w >> l), h = std::max(1u, t.h >> l);
        if (cf)
            glCompressedTexImage2D(GL_TEXTURE_2D, (GLint)l, cf, w, h, 0,
                                   (GLsizei)t.mips[l].size(), t.mips[l].data());
        else
            glTexImage2D(GL_TEXTURE_2D, (GLint)l, fmt == GL_BGR ? GL_RGB8 : GL_RGBA8, w, h, 0,
                         fmt, type, t.mips[l].data());
    }
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAX_LEVEL, (GLint)t.mips.size() - 1);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER,
                    t.mips.size() > 1 ? GL_LINEAR_MIPMAP_LINEAR : GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    if (glGetError() != GL_NO_ERROR) { glDeleteTextures(1, &id); return 0; }
    return id;
}

static int loadCatInto(const std::string& path, Scene& sc) {
    FILE* f = fopen(path.c_str(), "rb");
    if (!f) { logf("open failed: %s", path.c_str()); return 0; }
    fseeko(f, 0, SEEK_END);
    uint64_t size = (uint64_t)ftello(f);
    sk::CatReader r(f);

    std::vector<std::pair<uint64_t, uint64_t>> meshList;
    std::vector<sk::TexGroup> groups;
    sk::collect(r, 0, size, meshList, groups);
    logf("%s: tmd0=%zu texture groups=%zu", path.c_str(), meshList.size(), groups.size());

    // texture cache: (group, index) -> GL id
    std::vector<std::vector<GLuint>> cache(groups.size());
    std::vector<uint8_t> gnfBuf;
    int gnfBufGroup = -1;
    auto getTex = [&](size_t gi, int ti) -> GLuint {
        if (gi >= groups.size() || ti < 0) return 0;
        auto& g = groups[gi];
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
        glGenBuffers(1, &g.ebo);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, g.ebo);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER, md.idx.size() * 4, md.idx.data(), GL_STATIC_DRAW);
        glBindVertexArray(0);
        g.count = (GLsizei)md.idx.size();
        int texd = 0;
        for (auto& s : md.subs) {
            GpuSub gs{s.firstIdx, (GLsizei)s.idxCount, 0, 0, 0, {0, 0, 0, 0}, 1.0f, {0, 0, 0, 0}, 0.0f, 0.0f};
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
            } else {
                if (!memcmp(mt.shader, "MTA", 3)) {
                    gs.mode = 1;
                    // m_Param[1] = params[4..7]: uv += t * (p4, -p5), layer 2 t * (p6, -p7)
                    for (int k = 0; k < 4; k++) {
                        float v = mt.nparams > 4 + k ? mt.params[4 + k] : 0;
                        gs.scroll[k] = ((k & 1) ? -v : v) * kFlowTimeScale;
                    }
                }
                gs.tex = md.uvOff ? getTex(mi, s.tex) : 0;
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
            texd += gs.tex != 0;
            logf("    sub %s slots=%d tex=%d mode=%d params=%.2f %.2f %.2f %.2f %.2f %.2f %.2f %.2f", mt.shader[0] ? mt.shader : "----",
                 mt.nslots, s.tex, gs.mode, mt.params[0], mt.params[1], mt.params[2], mt.params[3],
                 mt.params[4], mt.params[5], mt.params[6], mt.params[7]);
            g.subs.push_back(gs);
        }
        sc.meshes.push_back(std::move(g));
        sc.tris += md.idx.size() / 3;
        sc.verts += md.pos.size() / 3;
        for (int k = 0; k < 3; k++) {
            sc.bmin[k] = std::min(sc.bmin[k], md.bmin[k]);
            sc.bmax[k] = std::max(sc.bmax[k], md.bmax[k]);
        }
        logf("  tmd0 @0x%llX mask=%04X stride=%u verts=%zu tris=%zu subs=%zu textured=%d %s",
             (unsigned long long)off, md.mask, md.stride, md.pos.size() / 3, md.idx.size() / 3,
             md.subs.size(), texd, err.c_str());
        n++;
    }
    fclose(f);
    logf("%s: meshes=%d failed=%d", path.c_str(), n, failed);
    return n;
}

// A scene is one CAT (stage) or several CATs drawn together (character = face + hair + costume).
static bool loadScene(const std::vector<std::string>& paths, Scene& sc) {
    sc.clear();
    for (int k = 0; k < 3; k++) { sc.bmin[k] = 1e30f; sc.bmax[k] = -1e30f; }
    int n = 0;
    for (auto& p : paths) n += loadCatInto(p, sc);
    // Same uv speed looks faster on strongly stretched falls. Falling sheets (height > 1 m)
    // are matched to the world-space speed of the least stretched fall (tuned on hardware:
    // the small fall at material speed looks right, the tall one was too fast). Flat flow
    // sheets keep the material speed.
    float minMpu = 0;
    for (auto& m : sc.meshes)
        for (auto& gsb : m.subs)
            if (gsb.mode == 1 && gsb.height > 1.0f && gsb.mpu > 0 && (minMpu == 0 || gsb.mpu < minMpu))
                minMpu = gsb.mpu;
    for (auto& m : sc.meshes)
        for (auto& gsb : m.subs)
            if (gsb.mode == 1 && gsb.height > 1.0f && gsb.mpu > 0) {
                float k = minMpu / gsb.mpu;
                for (int c = 0; c < 4; c++) gsb.scroll[c] *= k;
                logf("  fall sheet: h=%.1f %.2f m/uv -> speed x%.2f", gsb.height, gsb.mpu, k);
            }
    logf("scene: files=%zu meshes=%d verts=%llu tris=%llu textures=%u (failed %u) "
         "bbox=(%.2f %.2f %.2f)-(%.2f %.2f %.2f)",
         paths.size(), n, (unsigned long long)sc.verts, (unsigned long long)sc.tris, sc.texLoaded,
         sc.texFailed, sc.bmin[0], sc.bmin[1], sc.bmin[2], sc.bmax[0], sc.bmax[1], sc.bmax[2]);
    if (n == 0) { for (int k = 0; k < 3; k++) { sc.bmin[k] = -1; sc.bmax[k] = 1; } }
    return n > 0;
}

static bool isCat(const std::string& n) {
    return n.size() > 4 && strcasecmp(n.c_str() + n.size() - 4, ".cat") == 0;
}

static void scanDir(const std::string& dir, int depth, std::vector<std::string>& out,
                    bool skipChara) {
    DIR* d = opendir(dir.c_str());
    if (!d) { logf("scan: cannot open %s", dir.c_str()); return; }
    logf("scan: %s", dir.c_str());
    while (dirent* e = readdir(d)) {
        std::string n = e->d_name;
        if (n == "." || n == "..") continue;
        std::string full = dir + "/" + n;
        struct stat st;
        bool isDir = stat(full.c_str(), &st) == 0 && S_ISDIR(st.st_mode);
        logf("  %s%s", n.c_str(), isDir ? "/" : "");
        if (isDir) {
            if (skipChara && strcasecmp(n.c_str(), "chara") == 0) continue;
            if (depth > 0) scanDir(full, depth - 1, out, skipChara);
        } else if (isCat(n)) out.push_back(full);
    }
    closedir(d);
}

// Scenes:
//  * every CAT found next to the NRO, in sdmc:/switch/senran-viewer or sdmc:/senran
//    (3 sub-folder levels) is one stage scene;
//  * every sub-folder of <dir>/chara is one character scene: all CATs inside it are drawn
//    together (e.g. Playable/pl00_00/pl00_00_H.cat + Playable/hr00/hr00_H.cat +
//    Costume/Ninja/00_00_H.cat).
static std::vector<std::vector<std::string>> listScenes(const char* argv0) {
    std::vector<std::string> dirs = {kDir, "sdmc:/senran"};
    if (argv0 && *argv0) {
        std::string a = argv0;
        size_t cut = a.find_last_of('/');
        if (cut != std::string::npos) {
            std::string d = a.substr(0, cut);
            if (d.rfind("sdmc:", 0) != 0 && d.rfind("/", 0) == 0) d = "sdmc:" + d;
            if (d != kDir) dirs.insert(dirs.begin(), d);
        }
    }
    std::vector<std::vector<std::string>> scenes;
    std::vector<std::string> charaDirs;
    for (auto& d : dirs) {
        std::string cd = d + "/chara";
        DIR* dd = opendir(cd.c_str());
        if (!dd) continue;
        while (dirent* e = readdir(dd)) {
            std::string n = e->d_name;
            if (n == "." || n == "..") continue;
            struct stat st;
            std::string full = cd + "/" + n;
            if (stat(full.c_str(), &st) == 0 && S_ISDIR(st.st_mode)) charaDirs.push_back(full);
        }
        closedir(dd);
    }
    std::sort(charaDirs.begin(), charaDirs.end());
    charaDirs.erase(std::unique(charaDirs.begin(), charaDirs.end()), charaDirs.end());
    for (auto& cd : charaDirs) {
        std::vector<std::string> files;
        scanDir(cd, 3, files, false);
        std::sort(files.begin(), files.end());
        if (!files.empty()) {
            logf("CHARA scene %s: %zu CAT", cd.c_str(), files.size());
            scenes.push_back(files);
        }
    }
    std::vector<std::string> out;
    for (auto& d : dirs) scanDir(d, 3, out, true);
    std::sort(out.begin(), out.end());
    out.erase(std::unique(out.begin(), out.end()), out.end());
    for (auto& c : out) { logf("CAT: %s", c.c_str()); scenes.push_back({c}); }
    return scenes;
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
int main(int argc, char** argv) {
    mkdir(kDir, 0777);
    g_log = fopen((std::string(kDir) + "/log.txt").c_str(), "w");
    logf("senran-viewer 0.3.0 argv0=%s", argc > 0 ? argv[0] : "");

    NWindow* win = nwindowGetDefault();
    nwindowSetDimensions(win, 1280, 720);
    if (!initEgl(win)) { logf("EGL init failed"); if (g_log) fclose(g_log); return 1; }
    gladLoadGL();
    logf("GL %s | %s", glGetString(GL_VERSION), glGetString(GL_RENDERER));

    padConfigureInput(1, HidNpadStyleSet_NpadStandard);
    PadState pad;
    padInitializeDefault(&pad);

    GLuint prog = makeProgram();
    GLint uMvp = glGetUniformLocation(prog, "uMvp"), uMin = glGetUniformLocation(prog, "uMin"),
          uMax = glGetUniformLocation(prog, "uMax"), uEye = glGetUniformLocation(prog, "uEye"),
          uWire = glGetUniformLocation(prog, "uWire"),
          uUseTex = glGetUniformLocation(prog, "uUseTex"),
          uMode = glGetUniformLocation(prog, "uMode"), uTime = glGetUniformLocation(prog, "uTime"),
          uScroll = glGetUniformLocation(prog, "uScroll"), uTile = glGetUniformLocation(prog, "uTile");
    glUseProgram(prog);
    glUniform1i(glGetUniformLocation(prog, "uTex"), 0);
    glUniform1i(glGetUniformLocation(prog, "uTex2"), 1);

    std::vector<std::vector<std::string>> cats = listScenes(argc > 0 ? argv[0] : nullptr);
    logf("scenes found: %zu", cats.size());
    Scene sc;
    int cur = 0;
    float eye[3], yaw = 0, pitch = 0, extent = 1;
    bool wire = false, useTex = true;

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
        if (down & HidNpadButton_X) resetCam();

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
        glPolygonMode(GL_FRONT_AND_BACK, wire ? GL_LINE : GL_FILL);
        float now = (float)((armTicksToNs(armGetSystemTick()) / 1000000ull) % 100000000ull) / 1000.0f;
        glUniform1f(uTime, now);
        for (int pass = 0; pass < 2; pass++) {  // opaque, then blended
            if (pass == 1) {
                glEnable(GL_BLEND);
                glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
                glDepthMask(GL_FALSE);
            }
            for (auto& m : sc.meshes) {
                glBindVertexArray(m.vao);
                for (auto& s : m.subs) {
                    bool tex = useTex && s.tex && !wire;
                    bool blended = tex && s.mode != 0;
                    if (blended != (pass == 1)) continue;
                    glUniform1f(uUseTex, tex ? 1.0f : 0.0f);
                    glUniform1i(uMode, tex ? s.mode : 0);
                    if (s.mode == 2) {
                        // m_Param[1] for water is animated by the CPU (params tagged 9001; exact
                        // formula not yet found in the exe). Stream flow along -v, same visual
                        // direction as the waterfall layers: P1 = (0, -kWaterSpeed * t).
                        float off[4] = {0.0f, -fmodf(now * kWaterSpeed, 1000.0f), 0.0f, 0.0f};
                        glUniform4fv(uScroll, 1, off);
                    } else {
                        glUniform4fv(uScroll, 1, s.scroll);
                    }
                    glUniform1f(uTile, s.tile);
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
        glDepthMask(GL_TRUE);
        eglSwapBuffers(s_display, s_surface);
    }

    sc.clear();
    glDeleteProgram(prog);
    deinitEgl();
    logf("exit");
    if (g_log) fclose(g_log);
    return 0;
}
