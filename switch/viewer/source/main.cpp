// SENRAN KAGURA Burst Re:Newal — stage viewer (runtime milestone 1).
// Loads every tmd0 mesh from a CAT on the SD card and renders it with a free
// camera. Assets are read from the user's own game files; nothing is bundled.
//
// SD layout:  sdmc:/switch/senran-viewer/senran-viewer.nro
//             *.cat next to the NRO, in sdmc:/switch/senran-viewer or sdmc:/senran (3 sub-levels)
// Log:        sdmc:/switch/senran-viewer/log.txt
//
// Controls: L stick move, R stick look, ZL/ZR down/up, hold B fast,
//           L/R previous/next CAT, Y wireframe, X reset camera, + exit.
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

static const char* kDir = "sdmc:/switch/senran-viewer";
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
uniform mat4 uMvp;
out vec3 vWorld;
void main() { vWorld = aPos; gl_Position = uMvp * vec4(aPos, 1.0); }
)";

static const char* kFs = R"(#version 430 core
in vec3 vWorld;
uniform vec3 uMin;
uniform vec3 uMax;
uniform vec3 uEye;
uniform float uWire;
out vec4 oColor;
void main() {
    if (uWire > 0.5) { oColor = vec4(0.1, 1.0, 0.4, 1.0); return; }
    vec3 n = normalize(cross(dFdx(vWorld), dFdy(vWorld)));
    float l = 0.30 + 0.70 * abs(dot(n, normalize(vec3(0.35, 0.85, 0.40))));
    float h = clamp((vWorld.y - uMin.y) / max(uMax.y - uMin.y, 1e-3), 0.0, 1.0);
    vec3 base = mix(vec3(0.45, 0.50, 0.42), vec3(0.85, 0.80, 0.70), h);
    float d = length(vWorld - uEye) / max(length(uMax - uMin), 1e-3);
    vec3 c = mix(base * l, vec3(0.55, 0.65, 0.80), clamp(d * 0.6, 0.0, 0.7));
    oColor = vec4(c, 1.0);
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

struct GpuMesh {
    GLuint vao = 0, vbo = 0, ebo = 0;
    GLsizei count = 0;
};

struct Scene {
    std::vector<GpuMesh> meshes;
    float bmin[3] = {0, 0, 0}, bmax[3] = {1, 1, 1};
    uint64_t tris = 0, verts = 0;

    void clear() {
        for (auto& m : meshes) {
            glDeleteBuffers(1, &m.vbo);
            glDeleteBuffers(1, &m.ebo);
            glDeleteVertexArrays(1, &m.vao);
        }
        meshes.clear();
        tris = verts = 0;
    }
};

static bool loadCat(const std::string& path, Scene& sc) {
    sc.clear();
    FILE* f = fopen(path.c_str(), "rb");
    if (!f) { logf("open failed: %s", path.c_str()); return false; }
    fseeko(f, 0, SEEK_END);
    uint64_t size = (uint64_t)ftello(f);
    sk::CatReader r(f);
    for (int k = 0; k < 3; k++) { sc.bmin[k] = 1e30f; sc.bmax[k] = -1e30f; }
    int n = 0, failed = 0;
    r.walk(0, size, [&](uint64_t off, uint64_t len, const uint8_t* magic) {
        if (memcmp(magic, "tmd0", 4) != 0) return;
        sk::MeshData md;
        std::string err;
        if (!sk::load_tmd0(r, off, len, md, err)) {
            failed++;
            logf("  tmd0 @0x%llX size=0x%llX FAILED %s", (unsigned long long)off,
                 (unsigned long long)len, err.c_str());
            return;
        }
        GpuMesh g;
        glGenVertexArrays(1, &g.vao);
        glBindVertexArray(g.vao);
        glGenBuffers(1, &g.vbo);
        glBindBuffer(GL_ARRAY_BUFFER, g.vbo);
        glBufferData(GL_ARRAY_BUFFER, md.pos.size() * 4, md.pos.data(), GL_STATIC_DRAW);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 12, nullptr);
        glEnableVertexAttribArray(0);
        glGenBuffers(1, &g.ebo);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, g.ebo);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER, md.idx.size() * 4, md.idx.data(), GL_STATIC_DRAW);
        glBindVertexArray(0);
        g.count = (GLsizei)md.idx.size();
        sc.meshes.push_back(g);
        sc.tris += md.idx.size() / 3;
        sc.verts += md.pos.size() / 3;
        for (int k = 0; k < 3; k++) {
            sc.bmin[k] = std::min(sc.bmin[k], md.bmin[k]);
            sc.bmax[k] = std::max(sc.bmax[k], md.bmax[k]);
        }
        logf("  tmd0 @0x%llX verts=%zu tris=%zu %s", (unsigned long long)off,
             md.pos.size() / 3, md.idx.size() / 3, err.c_str());
        n++;
    });
    fclose(f);
    logf("%s: meshes=%d failed=%d verts=%llu tris=%llu bbox=(%.1f %.1f %.1f)-(%.1f %.1f %.1f)",
         path.c_str(), n, failed, (unsigned long long)sc.verts, (unsigned long long)sc.tris,
         sc.bmin[0], sc.bmin[1], sc.bmin[2], sc.bmax[0], sc.bmax[1], sc.bmax[2]);
    if (n == 0) { for (int k = 0; k < 3; k++) { sc.bmin[k] = -1; sc.bmax[k] = 1; } }
    return n > 0;
}

static bool isCat(const std::string& n) {
    return n.size() > 4 && strcasecmp(n.c_str() + n.size() - 4, ".cat") == 0;
}

static void scanDir(const std::string& dir, int depth, std::vector<std::string>& out) {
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
        if (isDir) { if (depth > 0) scanDir(full, depth - 1, out); }
        else if (isCat(n)) out.push_back(full);
    }
    closedir(d);
}

// Looks next to the NRO, in sdmc:/switch/senran-viewer and in sdmc:/senran
// (plus up to 3 sub-folder levels, e.g. GameData/Model/Field copied as-is).
static std::vector<std::string> listCats(const char* argv0) {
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
    std::vector<std::string> out;
    for (auto& d : dirs) scanDir(d, 3, out);
    std::sort(out.begin(), out.end());
    out.erase(std::unique(out.begin(), out.end()), out.end());
    for (auto& c : out) logf("CAT: %s", c.c_str());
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
int main(int argc, char** argv) {
    mkdir(kDir, 0777);
    g_log = fopen((std::string(kDir) + "/log.txt").c_str(), "w");
    logf("senran-viewer 0.1.1 argv0=%s", argc > 0 ? argv[0] : "");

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
          uWire = glGetUniformLocation(prog, "uWire");

    std::vector<std::string> cats = listCats(argc > 0 ? argv[0] : nullptr);
    logf("CAT files found: %zu", cats.size());
    Scene sc;
    int cur = 0;
    float eye[3], yaw = 0, pitch = 0, extent = 1;
    bool wire = false;

    auto resetCam = [&]() {
        float c[3], e[3];
        for (int k = 0; k < 3; k++) { c[k] = (sc.bmin[k] + sc.bmax[k]) * 0.5f; e[k] = sc.bmax[k] - sc.bmin[k]; }
        extent = std::max({e[0], e[1], e[2], 1.0f});
        eye[0] = c[0]; eye[1] = c[1] + extent * 0.25f; eye[2] = c[2] + extent * 0.6f;
        yaw = 0; pitch = -0.35f;
    };
    auto load = [&]() {
        if (!cats.empty()) loadCat(cats[cur], sc);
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
        for (auto& m : sc.meshes) {
            glBindVertexArray(m.vao);
            glDrawElements(GL_TRIANGLES, m.count, GL_UNSIGNED_INT, nullptr);
        }
        eglSwapBuffers(s_display, s_surface);
    }

    sc.clear();
    glDeleteProgram(prog);
    deinitEgl();
    logf("exit");
    if (g_log) fclose(g_log);
    return 0;
}
