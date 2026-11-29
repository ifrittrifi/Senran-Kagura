// CAT container + tmd0 mesh loader (platform independent, host-testable).
// Format notes: docs/RESEARCH_STATUS.md
#pragma once
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

namespace sk {

struct Material {
    char shader[5] = {0, 0, 0, 0, 0};  // BGS0, MTA3, WTR0, ...
    int slots[8] = {-1, -1, -1, -1, -1, -1, -1, -1};  // texture indices (slot 0 = diffuse)
    float params[32] = {};  // m_Param: 32 floats (cb4 registers 4..11)
    int nslots = 0, nparams = 0;
    // Animated params: record id > 0 = key count, value = first key in the model's material
    // key array (+0x60, count +0xC4, 8 B: u16 frame, u16 flags, f32 value). 0 = constant.
    uint32_t animStart[32] = {};
    uint16_t animCount[32] = {};
};

struct SubMesh {
    uint32_t firstIdx, idxCount;  // into MeshData::idx
    int tex;                      // diffuse index in the model's texture group, -1 none
    Material mat;
    int group = -1;               // first draw group drawing this submesh (for _vis tables)
    uint8_t sizeBits = 0;         // body size variant: 1 = BAKU, 2 = HIN, 0 = all sizes
    uint8_t stateBits = 0;        // clothing state: bit0 NTRL, bit1..4 BRK0..BRK3, bit5 BRKS; 0 = all
};

struct MeshData {
    std::string name;
    std::vector<float> pos;     // xyz per vertex
    std::vector<float> uv;      // uv0 per vertex
    std::vector<float> uv12;    // uv1 (lightmap / mask), uv2 (second layer) per vertex: 4 floats
    std::vector<uint8_t> col;   // vertex colour RGBA8
    // u8x3 biased (b - 128) / 127: normal (mask 0x10), tangent + binormal (mask 0x8) [V]
    std::vector<float> nrm, tan, bin;
    bool hasUv1 = false, hasUv2 = false;
    std::vector<uint32_t> idx;  // triangle list
    std::vector<SubMesh> subs;
    float bmin[3], bmax[3];
    uint32_t stride = 0, mask = 0, uvOff = 0;
    bool idx32 = false;
    uint32_t ngroups = 0;
    std::vector<uint8_t> matKeys;        // material key array (8 B per key), see Material::animStart
    std::vector<std::string> groupTags;  // per draw group tag string (NTRL, BAKU, UNI, NNJ, ...)
    // skinning (vertex mask bit3): 4 x u8 weights + 4 x u8 bone indices per vertex
    std::vector<uint8_t> skin;  // 8 bytes per vertex
    struct Bone { uint32_t hash; float t[3]; int32_t parent; };
    std::vector<Bone> bones;       // bind-pose local translation + parent
    std::vector<float> invBind;    // 16 floats per bone, column-major
};

inline uint32_t rd32(const uint8_t* p) { uint32_t v; memcpy(&v, p, 4); return v; }
inline uint64_t rd64(const uint8_t* p) { uint64_t v; memcpy(&v, p, 8); return v; }

class CatReader {
public:
    explicit CatReader(FILE* f) : f_(f) {}

    bool read(uint64_t off, void* dst, size_t n) {
        if (fseeko(f_, (off_t)off, SEEK_SET) != 0) return false;
        return fread(dst, 1, n, f_) == n;
    }

    // type 1: table @+0x0C, type 0: table @+0x14 (offsets[count], sizes[count]).
    bool node(uint64_t start, uint64_t size,
              std::vector<std::pair<uint32_t, uint32_t>>& kids) {
        kids.clear();
        if (size < 0x20) return false;
        uint8_t h[8];
        if (!read(start, h, 8)) return false;
        uint32_t kind = rd32(h), count = rd32(h + 4);
        if (kind > 1 || count == 0 || count > 65536) return false;
        uint32_t pos = kind ? 0x0C : 0x14;
        uint64_t need = 8ull * count;
        if (pos + need > size) return false;
        std::vector<uint8_t> t(need);
        if (!read(start + pos, t.data(), need)) return false;
        uint64_t prev = pos + need, last = 0;
        for (uint32_t i = 0; i < count; i++) {
            uint32_t o = rd32(&t[4 * i]), s = rd32(&t[4 * (count + i)]);
            if (o == 0 && s == 0) { kids.push_back({0, 0}); continue; }
            if (o < prev || (uint64_t)o + s > size || s == 0) { kids.clear(); return false; }
            prev = last = (uint64_t)o + s;
            kids.push_back({o, s});
        }
        if (size - last > 0x100) { kids.clear(); return false; }
        return true;
    }

    template <class F>
    void walk(uint64_t start, uint64_t size, F&& leaf, int depth = 0) {
        std::vector<std::pair<uint32_t, uint32_t>> kids;
        if (depth < 10 && node(start, size, kids)) {
            for (auto& k : kids)
                if (k.second) walk(start + k.first, k.second, leaf, depth + 1);
            return;
        }
        uint8_t m[4];
        if (size >= 4 && read(start, m, 4)) leaf(start, size, m);
    }

private:
    FILE* f_;
};

// tmd0 header (see docs/RESEARCH_STATUS.md):
//  +0x06 u16 vertex attribute mask (bit 0x400 = skin weights+indices at +12, bit 0x8 = tangent
//  after the normal; checked on all 59 local tmd0: weights sum to 255 exactly when 0x400 is set)   +0x40 u16 refs (3 per submesh, type<<12|idx)
//  +0x48 material records (20 B)     +0x68 submesh table (16 B)
//  +0x70 u16 index buffer            +0x78 texture table (12 B)  +0x88 slot table (12 B)
//  +0x90 vertex buffer
//  +0xB4 ref count  +0xB8 material count  +0xC8 submesh count  +0xCC triangle count
//  +0xD0 texture count  +0xD8 slot count  +0xDC vertex count
// Vertex: pos f32x3, [bit10 0x400: weights u8x4 + indices u8x4], [bit4: normal 4B],
//         [bit3: tangent 8B], color 4B, uv0 s16x2/1024, [uv1], [uv2].
inline uint32_t uv0Offset(uint32_t mask) {
    return 12 + ((mask & 0x8) ? 8 : 0) + ((mask & 0x10) ? 4 : 0) + ((mask & 0x400) ? 8 : 0) + 4;
}

inline bool load_tmd0(CatReader& r, uint64_t start, uint64_t size, MeshData& out,
                      std::string& err) {
    if (size < 0xE0) { err = "short"; return false; }
    std::vector<uint8_t> hd((size_t)size);
    if (!r.read(start, hd.data(), hd.size())) { err = "read"; return false; }
    const uint8_t* h = hd.data();
    uint32_t mask = (uint32_t)h[6] | ((uint32_t)h[7] << 8);
    uint64_t refOff = rd64(h + 0x40), matOff = rd64(h + 0x48), sub = rd64(h + 0x68),
             ib = rd64(h + 0x70), slotOff = rd64(h + 0x88), vb = rd64(h + 0x90);
    uint32_t nref = rd32(h + 0xB4), nmat = rd32(h + 0xB8), nsub = rd32(h + 0xC8),
             ntri = rd32(h + 0xCC), nslot = rd32(h + 0xD8), nvtx = rd32(h + 0xDC);
    if (!ntri || !nvtx || !ib || !vb || vb >= size) { err = "fields"; return false; }
    if ((size - vb) % nvtx) { err = "stride"; return false; }
    uint32_t stride = (uint32_t)((size - vb) / nvtx);
    if (stride < 12 || ib + 6ull * ntri > size) { err = "layout"; return false; }
    uint32_t uvo = uv0Offset(mask);
    bool hasUv = uvo + 4 <= stride;
    out.stride = stride; out.mask = mask; out.uvOff = hasUv ? uvo : 0;

    out.pos.resize(3ull * nvtx);
    out.uv.assign(2ull * nvtx, 0.0f);
    out.uv12.assign(4ull * nvtx, 0.0f);
    out.col.assign(4ull * nvtx, 255);
    out.hasUv1 = hasUv && (mask & 0x20) && uvo + 8 <= stride;
    out.hasUv2 = hasUv && (mask & 0x40) && uvo + (out.hasUv1 ? 12 : 8) <= stride;
    for (int k = 0; k < 3; k++) { out.bmin[k] = 1e30f; out.bmax[k] = -1e30f; }
    for (uint32_t i = 0; i < nvtx; i++) {
        const uint8_t* v = h + vb + (size_t)i * stride;
        float p[3];
        memcpy(p, v, 12);
        for (int k = 0; k < 3; k++) {
            float x = p[k];
            if (!(x == x) || x > 1e6f || x < -1e6f) x = 0;
            out.pos[3ull * i + k] = x;
            if (x < out.bmin[k]) out.bmin[k] = x;
            if (x > out.bmax[k]) out.bmax[k] = x;
        }
        {
            uint32_t no = 12 + ((mask & 0x400) ? 8 : 0);
            auto dec = [&](uint32_t o, std::vector<float>& dst) {
                if (o + 3 > stride) return;
                if (dst.empty()) dst.assign(3ull * nvtx, 0.0f);
                for (int k = 0; k < 3; k++) dst[3ull * i + k] = ((int)v[o + k] - 128) / 127.0f;
            };
            if (mask & 0x10) {
                dec(no, out.nrm);
                if (mask & 0x8) { dec(no + 4, out.tan); dec(no + 8, out.bin); }
            }
        }
        if (hasUv) {
            int16_t uv[2];
            memcpy(uv, v + uvo, 4);
            out.uv[2ull * i] = uv[0] / 1024.0f;
            out.uv[2ull * i + 1] = uv[1] / 1024.0f;
            memcpy(&out.col[4ull * i], v + uvo - 4, 4);
            uint32_t o = uvo + 4;
            if (out.hasUv1) {
                memcpy(uv, v + o, 4); o += 4;
                out.uv12[4ull * i] = uv[0] / 1024.0f;
                out.uv12[4ull * i + 1] = uv[1] / 1024.0f;
            }
            if (out.hasUv2) {
                memcpy(uv, v + o, 4);
                out.uv12[4ull * i + 2] = uv[0] / 1024.0f;
                out.uv12[4ull * i + 3] = uv[1] / 1024.0f;
            }
        }
    }

    // skin weights/indices
    if (mask & 0x400) {
        out.skin.resize(8ull * nvtx);
        for (uint32_t i = 0; i < nvtx; i++)
            memcpy(&out.skin[8ull * i], h + vb + (size_t)i * stride + 12, 8);
    }
    // skeleton: after the slot table (16-aligned): N inverse-bind matrices (64 B, column-major,
    // last row 0,0,0,1) followed by N bone records (hash, f32 x3 local bind translation,
    // i32 parent, 0). N is found by scanning the matrices.
    {
        // exe CTmd2::Construct 0x1402BD9C0: flags +6 & 0x2000 -> section at +0xE0:
        // +0x10 inverse-bind matrices, +0x18 bone records (24 B), +0x2C bone count. [V]
        if ((mask & 0x2000) && size >= 0x110) {
            uint64_t im = rd64(h + 0xF0), br = rd64(h + 0xF8);
            uint32_t nb = rd32(h + 0x10C);
            if (nb && im + 64ull * nb <= size && br + 24ull * nb <= size) {
                for (uint32_t i = 0; i < nb; i++) {
                    MeshData::Bone bn;
                    memcpy(&bn.hash, h + br + 24ull * i, 4);
                    memcpy(bn.t, h + br + 24ull * i + 4, 12);
                    memcpy(&bn.parent, h + br + 24ull * i + 16, 4);
                    out.bones.push_back(bn);
                }
                out.invBind.resize(16ull * nb);
                memcpy(out.invBind.data(), h + im, 64ull * nb);
            }
        }
        uint64_t s = (slotOff + 12ull * nslot + 15) & ~15ull;
        uint32_t n = 0;
        while (out.bones.empty() && slotOff && s + 64ull * (n + 1) <= vb) {
            float m[16];
            memcpy(m, h + s + 64ull * n, 64);
            if (fabsf(m[3]) > 1e-4f || fabsf(m[7]) > 1e-4f || fabsf(m[11]) > 1e-4f ||
                fabsf(m[15] - 1.0f) > 1e-4f)
                break;
            n++;
        }
        uint64_t b = s + 64ull * n;
        if (n && b + 24ull * n <= vb) {
            bool ok = true;
            for (uint32_t i = 0; i < n && ok; i++) {
                MeshData::Bone bn;
                memcpy(&bn.hash, h + b + 24ull * i, 4);
                memcpy(bn.t, h + b + 24ull * i + 4, 12);
                memcpy(&bn.parent, h + b + 24ull * i + 16, 4);
                if (bn.parent < -1 || bn.parent >= (int32_t)i) ok = false;
                out.bones.push_back(bn);
            }
            if (ok) {
                out.invBind.resize(16ull * n);
                memcpy(out.invBind.data(), h + s, 64ull * n);
            } else {
                out.bones.clear();
            }
        }
    }

    // submesh -> material (shader tag, texture slots, params)
    uint64_t parOff = rd64(h + 0x50);
    uint32_t npar = rd32(h + 0xBC);
    auto readMat = [&](uint32_t m, Material& mt) -> int {
        if (m >= nmat || matOff + 20ull * (m + 1) > size) return -1;
        const uint8_t* rec = h + matOff + 20ull * m;
        memcpy(mt.shader, rec + 4, 4);
        uint16_t ss, sc, ps, pc;
        memcpy(&ss, rec + 8, 2); memcpy(&sc, rec + 10, 2);
        memcpy(&ps, rec + 12, 2); memcpy(&pc, rec + 14, 2);
        for (uint32_t j = 0; j < sc && j < 8; j++) {
            if (ss + j >= nslot || slotOff + 12ull * (ss + j + 1) > size) break;
            uint16_t ti;
            memcpy(&ti, h + slotOff + 12ull * (ss + j) + 4, 2);
            mt.slots[j] = ti;
            mt.nslots = (int)j + 1;
        }
        for (uint32_t j = 0; j < pc && j < 32; j++) {
            if (ps + j >= npar || parOff + 8ull * (ps + j + 1) > size) break;
            memcpy(&mt.params[j], h + parOff + 8ull * (ps + j) + 4, 4);
            uint32_t pid = rd32(h + parOff + 8ull * (ps + j));
            if (pid > 0 && pid < 65536) {
                uint32_t st;
                memcpy(&st, &mt.params[j], 4);
                mt.animStart[j] = st;
                mt.animCount[j] = (uint16_t)pid;
                mt.params[j] = 0.0f;
            }
            mt.nparams = (int)j + 1;
        }
        return mt.slots[0];
    };

    // Draw groups (+0x28 table, count +0xA8, 56 B each): bbox f32 x6, +24 u8 ref count,
    // +32 u32 first ref, +40 u32 offset (0xFFFFFFFF = none) into the state string table (+0x58, length +0xC0), e.g. "NTRL",
    // "BRK0 BAKU". The ref stream (+0x40) per group: 0x6nnn = set material n,
    // 0x3nnn = draw submesh n with the current material, 0x1nnn = end.
    // Normal state shows groups tagged NTRL or carrying no damage-state tag.
    std::vector<int> subMat(nsub, -1), subGroup(nsub, -1);
    std::vector<uint8_t> subVis(nsub, 0), subSize(nsub, 0), subState(nsub, 0);
    {
        uint64_t grpOff = rd64(h + 0x28), strOff = rd64(h + 0x58);
        uint32_t ngrp = rd32(h + 0xA8), strLen = rd32(h + 0xC0);
        bool grpOk = grpOff && ngrp && grpOff + 56ull * ngrp <= size && refOff + 2ull * nref <= size;
        out.ngroups = grpOk ? ngrp : 0;
        {
            uint64_t ko = rd64(h + 0x60);
            uint32_t nk = rd32(h + 0xC4);
            if (ko && nk && nk < (1u << 22) && ko + 8ull * nk <= size)
                out.matKeys.assign(h + ko, h + ko + 8ull * nk);
        }
        // Tag tokens: clothing state NTRL / BRK0..BRK3 / BRKS, body size variant BAKU / HIN
        // (no token = shared by all). Both are filtered at draw time (SubMesh::stateBits/sizeBits).
        auto parseTag = [&](uint32_t so, uint8_t& stateBits, uint8_t& sizeBits) {
            stateBits = 0; sizeBits = 0;
            if (!strOff || so >= strLen || strOff + strLen > size) return;
            std::string tag((const char*)h + strOff + so, strnlen((const char*)h + strOff + so, strLen - so));
            static const char* st[] = {"NTRL", "BRK0", "BRK1", "BRK2", "BRK3", "BRKS"};
            size_t p = 0;
            while (p < tag.size()) {
                size_t e = tag.find(' ', p);
                std::string t = tag.substr(p, e == std::string::npos ? std::string::npos : e - p);
                for (int k = 0; k < 6; k++) if (t == st[k]) stateBits |= (uint8_t)(1u << k);
                if (t == "BAKU") sizeBits |= 1;
                else if (t == "HIN") sizeBits |= 2;
                if (e == std::string::npos) break;
                p = e + 1;
            }
        };
        if (grpOk) {
            for (uint32_t g = 0; g < ngrp; g++) {
                const uint8_t* gr = h + grpOff + 56ull * g;
                uint32_t cnt = gr[24], first = rd32(gr + 32), so = rd32(gr + 40);
                uint8_t stb, szb;
                parseTag(so, stb, szb);
                if (strOff && so < strLen && strOff + strLen <= size)
                    out.groupTags.emplace_back((const char*)h + strOff + so,
                                               strnlen((const char*)h + strOff + so, strLen - so));
                else
                    out.groupTags.emplace_back();
                int cur = -1;
                for (uint32_t k = 0; k < cnt && first + k < nref; k++) {
                    uint16_t ref;
                    memcpy(&ref, h + refOff + 2ull * (first + k), 2);
                    uint32_t ty = ref >> 12, ix = ref & 0xFFF;
                    if (ty == 6) cur = (int)ix;
                    else if (ty == 3 && ix < nsub) {
                        if (subMat[ix] < 0) subMat[ix] = cur;
                        if (subGroup[ix] < 0) subGroup[ix] = (int)g;
                        // a submesh can be drawn by several groups: union of their states/sizes,
                        // 0 (= all) as soon as one group carries no token
                        if (!subVis[ix]) { subVis[ix] = 1; subSize[ix] = szb; subState[ix] = stb; }
                        else {
                            subState[ix] = (subState[ix] && stb) ? (uint8_t)(subState[ix] | stb) : 0;
                            subSize[ix] = (subSize[ix] && szb) ? (uint8_t)(subSize[ix] | szb) : 0;
                        }
                    }
                }
            }
        } else {
            for (uint32_t s2 = 0; s2 < nsub; s2++) subVis[s2] = 1;
        }
    }
    auto matFor = [&](uint32_t s2, Material& mt) -> int {
        return (s2 < nsub && subMat[s2] >= 0) ? readMat((uint32_t)subMat[s2], mt) : -1;
    };

    struct Sub { uint32_t first, count; int tex; Material mat; int group = -1; uint8_t sizeBits = 0, stateBits = 0; };
    std::vector<Sub> subs;
    if (sub && nsub && nsub < 4096 && sub + 16ull * nsub <= size) {
        uint64_t total = 0;
        for (uint32_t s = 0; s < nsub; s++) {
            uint32_t cnt = rd32(h + sub + 16 * s), first = rd32(h + sub + 16 * s + 8);
            if ((uint64_t)first + cnt > ntri) { subs.clear(); break; }
            total += cnt;
            if (!subVis[s]) continue;  // damage-state variant, hidden in the normal state
            Material mt;
            int tx = matFor(s, mt);
            subs.push_back({first, cnt, tx, mt, subGroup[s], subSize[s], subState[s]});
        }
        if (total != ntri) subs.clear();
        if (subs.empty() && total == ntri) subs.push_back({0, 0, -1, Material{}});
    }
    if (subs.empty()) subs.push_back({0, ntri, -1, Material{}});

    // Index width: the buffer runs from +0x70 to the next table (+0x78). Models with more than
    // 65536 vertices (mask bit 0x800, e.g. bg12 with 429k vertices) store 32-bit indices.
    uint64_t ibEnd = rd64(h + 0x78);
    bool idx32 = (mask & 0x800) || (ntri > 8 && ibEnd > ib && ibEnd <= size && ibEnd - ib >= 12ull * ntri);
    if (idx32 && ib + 12ull * ntri > size) idx32 = false;
    const uint8_t* ip = h + ib;
    out.idx.clear();
    out.idx.reserve(3ull * ntri);
    out.subs.clear();
    uint32_t bad = 0;
    for (auto& s : subs) {
        uint32_t startIdx = (uint32_t)out.idx.size();
        for (uint32_t t = s.first; t < s.first + s.count; t++) {
            uint32_t v[3];
            for (int k = 0; k < 3; k++) {
                if (idx32) memcpy(&v[k], ip + 12ull * t + 4 * k, 4);
                else { uint16_t x; memcpy(&x, ip + 6ull * t + 2 * k, 2); v[k] = x; }
            }
            if (v[0] >= nvtx || v[1] >= nvtx || v[2] >= nvtx) { bad++; continue; }
            out.idx.push_back(v[0]); out.idx.push_back(v[1]); out.idx.push_back(v[2]);
        }
        out.subs.push_back({startIdx, (uint32_t)out.idx.size() - startIdx, s.tex, s.mat, s.group, s.sizeBits, s.stateBits});
    }
    out.idx32 = idx32;
    if (bad) err = "dropped_tris=" + std::to_string(bad);
    return !out.idx.empty();
}

// Texture group = type-0 node {names, bundle|GNF}. Bundle: hdr=0xC+4n, n, total,
// offsets[n] relative to hdr. Entries are DDS files (or a GNF with n textures).
struct TexGroup {
    uint64_t off = 0, size = 0;  // the bundle or GNF leaf
    bool gnf = false;
    std::vector<std::pair<uint64_t, uint64_t>> entries;  // bundle entries (abs offset, size)
    std::vector<std::string> names;  // texture names from the node's name list (same order)
};

inline bool parseBundle(CatReader& r, uint64_t off, uint64_t size, TexGroup& g) {
    uint8_t h[16];
    if (size < 16 || !r.read(off, h, 16)) return false;
    uint32_t hdr = rd32(h), n = rd32(h + 4), total = rd32(h + 8), first = rd32(h + 12);
    if (!n || n > 4096 || hdr != 0x0C + 4 * n || total != size || first != 0) return false;
    std::vector<uint8_t> t(4ull * n);
    if (!r.read(off + 0x0C, t.data(), t.size())) return false;
    g = TexGroup{off, size, false, {}, {}};
    for (uint32_t i = 0; i < n; i++) {
        uint64_t a = hdr + rd32(&t[4 * i]);
        uint64_t b = (i + 1 < n) ? hdr + rd32(&t[4 * (i + 1)]) : total;
        if (a > b || b > size) return false;
        g.entries.push_back({off + a, b - a});
    }
    return true;
}

// Collect tmd0 leaves and texture groups in file order.
inline std::vector<std::string> parseNames(const std::string& txt) {
    std::vector<std::string> out;
    size_t p = 0;
    while (p < txt.size() && txt[p]) {
        size_t e = txt.find(',', p);
        if (e == std::string::npos) break;
        out.push_back(txt.substr(p, e - p));
        p = e + 1;
        while (p < txt.size() && (txt[p] == '\r' || txt[p] == '\n')) p++;
    }
    return out;
}

// Collect tmd0 leaves and texture groups in file order. A type-0 node whose first child is
// a name list and that yields exactly one texture group gives that group its names.
// meshNames (optional) gets one entry per mesh: the name from a sibling name list
// (Field CATs: 00/00/00 = "bg16_00,bg16_00_a,..." + one tmd0 per name), else "".
inline void collect(CatReader& r, uint64_t start, uint64_t size,
                    std::vector<std::pair<uint64_t, uint64_t>>& meshes,
                    std::vector<TexGroup>& groups, int depth = 0,
                    std::vector<std::string>* meshNames = nullptr) {
    std::vector<std::pair<uint32_t, uint32_t>> kids;
    if (depth < 10 && r.node(start, size, kids)) {
        std::vector<std::string> names;
        size_t before = groups.size(), meshBefore = meshes.size();
        for (size_t i = 0; i < kids.size(); i++) {
            auto& k = kids[i];
            if (!k.second) continue;
            if (i == 0 && k.second < 0x10000) {
                uint8_t m[4] = {0, 0, 0, 0};
                std::vector<std::pair<uint32_t, uint32_t>> sub;
                r.read(start + k.first, m, 4);
                if (memcmp(m, "tmd0", 4) && memcmp(m, "GNF ", 4) && memcmp(m, "DDS ", 4) &&
                    !r.node(start + k.first, k.second, sub)) {
                    std::string txt(k.second, '\0');
                    if (r.read(start + k.first, &txt[0], txt.size())) names = parseNames(txt);
                    TexGroup probe;
                    if (!names.empty() && !parseBundle(r, start + k.first, k.second, probe)) continue;
                    names.clear();
                }
            }
            collect(r, start + k.first, k.second, meshes, groups, depth + 1, meshNames);
        }
        if (!names.empty() && groups.size() == before + 1 && groups.back().names.empty())
            groups.back().names = names;
        if (meshNames && !names.empty() && meshes.size() - meshBefore == names.size())
            for (size_t i = 0; i < names.size(); i++) (*meshNames)[meshBefore + i] = names[i];
        return;
    }
    uint8_t m[4];
    if (size < 16 || !r.read(start, m, 4)) return;
    if (!memcmp(m, "tmd0", 4)) {
        meshes.push_back({start, size});
        if (meshNames) meshNames->resize(meshes.size());
        return;
    }
    if (!memcmp(m, "GNF ", 4)) { groups.push_back(TexGroup{start, size, true, {}, {}}); return; }
    TexGroup g;
    if (parseBundle(r, start, size, g)) groups.push_back(std::move(g));
}

// Find a named leaf in a CAT (type-0 nodes: child 0 = name list, child i = names[i-1]).
// Returns false if not found. Matches when the name contains `needle`.
inline bool findNamedLeaf(CatReader& r, uint64_t start, uint64_t size, const std::string& needle,
                          uint64_t& outOff, uint64_t& outSize, int depth = 0) {
    std::vector<std::pair<uint32_t, uint32_t>> kids;
    if (depth > 8 || !r.node(start, size, kids)) return false;
    std::vector<std::string> names;
    size_t first = 0;
    if (!kids.empty() && kids[0].second && kids[0].second < 0x10000) {
        std::vector<std::pair<uint32_t, uint32_t>> sub;
        if (!r.node(start + kids[0].first, kids[0].second, sub)) {
            std::string txt(kids[0].second, '\0');
            if (r.read(start + kids[0].first, &txt[0], txt.size())) names = parseNames(txt);
            first = 1;
        }
    }
    for (size_t i = first; i < kids.size(); i++) {
        if (!kids[i].second) continue;
        if (first && i - 1 < names.size() && names[i - 1].find(needle) != std::string::npos) {
            outOff = start + kids[i].first;
            outSize = kids[i].second;
            return true;
        }
        if (findNamedLeaf(r, start + kids[i].first, kids[i].second, needle, outOff, outSize, depth + 1))
            return true;
    }
    return false;
}

}  // namespace sk
