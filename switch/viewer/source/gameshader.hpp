// Game shaders on the Switch: GLSL translated from the game's own bytecode
// (analysis/scripts/dxbc_to_glsl.py) + the exe's material shader table
// (analysis/scripts/senran_shader_table.py), both generated on the user's side into
// sdmc:/switch/Senran-Switch/GameData/Shaders/ (NNNN_vs.glsl, NNNN_ps.glsl, shader_table.txt).
//
// Verified from SKBurstReNewal.exe (docs/KNOWLEDGE_BASE.md):
//  - material tag normalisation 0x1402BB540: 4th char '2'->'0', '3'->'1'; BDS->BGS, FRD->FRR
//  - runtime vertex mask 0x1402BAAB0 from the tmd0 file mask
//  - input layout bits 0..11 (table 0x140747400) -> fixed attribute locations below
//  - cbuffer slots: b0 Constants, b1 Bones, b2 Shadow, b3 Outline, b4 Param, b5 Color (16-byte registers)
//  - material texture slot j -> register tj (0x1402B2D80); samplers: MIN_MAG_MIP_LINEAR,
//    WRAP, MinLOD = MaxLOD = 0 (only mip 0 is sampled; init 0x140284220)
#pragma once
#include <glad/glad.h>
#include <cstdio>
#include <cstring>
#include <map>
#include <string>
#include <vector>

namespace gs {

enum { A_POS = 0, A_WGT = 1, A_IDX = 2, A_NRM = 3, A_TAN = 4, A_BIN = 5, A_COL0 = 6, A_COL1 = 7,
       A_COL2 = 8, A_TEX0 = 9, A_TEX1 = 10, A_TEX2 = 11 };

inline void normTag(const char* in, char out[5]) {
    memcpy(out, in, 4);
    out[4] = 0;
    if (out[3] == '2') out[3] = '0';
    else if (out[3] == '3') out[3] = '1';
    if (!memcmp(out, "BDS", 3)) out[1] = 'G';
    else if (!memcmp(out, "FRD", 3)) out[2] = 'R';
}

inline uint32_t runtimeMask(uint32_t fm, bool skinned) {
    uint32_t m = (fm & 0x8) ? 0x279u : 0x249u;
    if (fm & 0x100) m |= 1u << 7;
    if (fm & 0x200) m |= 0x100;
    if (fm & 0x20) m |= 1u << 10;
    if (fm & 0x40) m |= 1u << 11;
    if (skinned) m |= 6;
    return m & ~(1u << 12);
}

// cbuffer b3 "Outline" (160 B, RDEF of the character/face/water shaders): CPU copy 0x140DA5980,
// uploaded on dirty bit 0x8 (0x1402A2200), initial values written by 0x1402A1840:
//  +0x00 m_UVOffset 0, +0x10 m_UVOffset2 0, +0x20 m_UVScale (1,1,1,0) and +0x30 m_UVScale2 (1,1,1,0)
//  [0x1406AA090], +0x40 m_OutlineColor (0.2,0.2,0.2,0.15) [0x1406AB820], +0x50 m_OutlineParam
//  (0.4,0.015,0.005,50000) [0x1406AC210], +0x60 m_RendOffset 0, +0x70 m_BendPower (0,7,3.5,0)
//  [0x1406AA190], +0x80 m_MaskParam 0, +0x90 m_ToonLightDir (0.264,0.075,0.962,1) [0x1406ABC70].
// Per-draw rewrites (OutlineParam 0x14013AB18.., ToonLightDir 0x140006C1F, 0x14003FCD0, ...) not read yet.
static const float kOutlineInit[40] = {
    0, 0, 0, 0,  0, 0, 0, 0,  1, 1, 1, 0,  1, 1, 1, 0,
    0.2f, 0.2f, 0.2f, 0.15f,  0.4f, 0.015f, 0.005f, 50000.0f,  0, 0, 0, 0,  0, 7.0f, 3.5f, 0,
    0, 0, 0, 0,  0.264f, 0.075f, 0.962f, 1.0f};

struct Entry { char tag[5]; uint32_t vmask; int vs, ps, flag; };

struct Lib {
    std::string dir;
    std::vector<Entry> table;
    std::map<std::pair<int, int>, GLuint> progs;
    std::map<GLuint, GLint> screenLoc;
    GLuint ubo[6] = {};
    GLuint sampler = 0, white = 0;
    bool ok = false;
    std::string lastErr;

    bool load(const std::string& d) {
        dir = d;
        FILE* f = fopen((d + "/shader_table.txt").c_str(), "r");
        if (!f) return false;
        char tag[16];
        unsigned vm;
        int vs, ps, fl;
        while (fscanf(f, "%15s %x %d %d %d", tag, &vm, &vs, &ps, &fl) == 5) {
            Entry e;
            memcpy(e.tag, tag, 4); e.tag[4] = 0;
            e.vmask = vm; e.vs = vs; e.ps = ps; e.flag = fl;
            table.push_back(e);
        }
        fclose(f);
        static const int sizes[6] = {240, 16384, 592, 160, 208, 208};
        glGenBuffers(6, ubo);
        for (int i = 0; i < 6; i++) {
            if (!sizes[i]) continue;
            glBindBuffer(GL_UNIFORM_BUFFER, ubo[i]);
            std::vector<uint8_t> z(sizes[i], 0);
            if (i == 3) memcpy(z.data(), kOutlineInit, sizeof kOutlineInit);
            glBufferData(GL_UNIFORM_BUFFER, sizes[i], z.data(), GL_DYNAMIC_DRAW);
        }
        glGenSamplers(1, &sampler);
        glSamplerParameteri(sampler, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glSamplerParameteri(sampler, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glSamplerParameteri(sampler, GL_TEXTURE_WRAP_S, GL_REPEAT);
        glSamplerParameteri(sampler, GL_TEXTURE_WRAP_T, GL_REPEAT);
        glSamplerParameterf(sampler, GL_TEXTURE_MIN_LOD, 0.0f);
        glSamplerParameterf(sampler, GL_TEXTURE_MAX_LOD, 0.0f);
        const uint8_t w[4] = {255, 255, 255, 255};
        glGenTextures(1, &white);
        glBindTexture(GL_TEXTURE_2D, white);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 1, 1, 0, GL_RGBA, GL_UNSIGNED_BYTE, w);
        ok = !table.empty();
        return ok;
    }

    const Entry* find(const char* tag4, uint32_t vmask) const {
        for (auto& e : table)
            if (!memcmp(e.tag, tag4, 4) && e.vmask == vmask) return &e;
        return nullptr;
    }

    static std::string readFile(const std::string& p) {
        FILE* f = fopen(p.c_str(), "rb");
        if (!f) return std::string();
        fseek(f, 0, SEEK_END);
        long n = ftell(f);
        fseek(f, 0, SEEK_SET);
        std::string s(n > 0 ? (size_t)n : 0, '\0');
        if (n > 0 && fread(&s[0], 1, (size_t)n, f) != (size_t)n) s.clear();
        fclose(f);
        return s;
    }

    GLuint compileStage(GLenum ty, const std::string& src) {
        GLuint s = glCreateShader(ty);
        const char* p = src.c_str();
        glShaderSource(s, 1, &p, nullptr);
        glCompileShader(s);
        GLint st = 0;
        glGetShaderiv(s, GL_COMPILE_STATUS, &st);
        if (!st) {
            char log[512] = "";
            glGetShaderInfoLog(s, sizeof log, nullptr, log);
            lastErr = log;
            glDeleteShader(s);
            return 0;
        }
        return s;
    }

    GLuint program(int vs, int ps) {
        auto key = std::make_pair(vs, ps);
        auto it = progs.find(key);
        if (it != progs.end()) return it->second;
        char a[32], b[32];
        snprintf(a, sizeof a, "/%04d_vs.glsl", vs);
        snprintf(b, sizeof b, "/%04d_ps.glsl", ps);
        std::string vsrc = readFile(dir + a), psrc = readFile(dir + b);
        GLuint p = 0;
        if (!vsrc.empty() && !psrc.empty()) {
            GLuint s1 = compileStage(GL_VERTEX_SHADER, vsrc), s2 = s1 ? compileStage(GL_FRAGMENT_SHADER, psrc) : 0;
            if (s1 && s2) {
                p = glCreateProgram();
                glAttachShader(p, s1);
                glAttachShader(p, s2);
                static const char* names[12] = {"a_POSITION0", "a_BONEWEIGHT0", "a_BONEINDICES0", "a_NORMAL0",
                                                "a_TANGENT0", "a_BINORMAL0", "a_COLOR0", "a_COLOR1",
                                                "a_COLOR2", "a_TEXCOORD0", "a_TEXCOORD1", "a_TEXCOORD2"};
                for (int k = 0; k < 12; k++) glBindAttribLocation(p, k, names[k]);
                glLinkProgram(p);
                GLint st = 0;
                glGetProgramiv(p, GL_LINK_STATUS, &st);
                if (!st) {
                    char log[512] = "";
                    glGetProgramInfoLog(p, sizeof log, nullptr, log);
                    lastErr = log;
                    glDeleteProgram(p);
                    p = 0;
                } else {
                    // sampler uniforms t<T>_s<S> -> texture unit T
                    glUseProgram(p);
                    GLint n = 0;
                    glGetProgramiv(p, GL_ACTIVE_UNIFORMS, &n);
                    for (GLint u = 0; u < n; u++) {
                        char nm[64];
                        GLint sz;
                        GLenum ty;
                        glGetActiveUniform(p, u, sizeof nm, nullptr, &sz, &ty, nm);
                        int t = -1;
                        if (nm[0] == 't' && sscanf(nm + 1, "%d", &t) == 1 && t >= 0 && t < 16)
                            glUniform1i(glGetUniformLocation(p, nm), t);
                    }
                    screenLoc[p] = glGetUniformLocation(p, "uScreenSize");
                }
            }
            if (s1) glDeleteShader(s1);
            if (s2) glDeleteShader(s2);
        } else {
            lastErr = "missing " + std::string(a) + " / " + b;
        }
        progs[key] = p;
        return p;
    }

    void upload(int slot, const void* data, size_t n) {
        glBindBuffer(GL_UNIFORM_BUFFER, ubo[slot]);
        glBufferSubData(GL_UNIFORM_BUFFER, 0, (GLsizeiptr)n, data);
    }
    void bindAll() {
        for (int s : {0, 1, 2, 3, 4, 5}) glBindBufferBase(GL_UNIFORM_BUFFER, s, ubo[s]);
    }
};

// column-major GL matrix -> D3D row registers (row k = (m[k], m[4+k], m[8+k], m[12+k]))
inline void rows(const float* m, float* out) {
    for (int k = 0; k < 4; k++)
        for (int c = 0; c < 4; c++) out[4 * k + c] = m[4 * c + k];
}

}  // namespace gs
