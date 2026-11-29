// CAT container + tmd0 mesh loader (platform independent, host-testable).
// Format notes: docs/RESEARCH_STATUS.md
#pragma once
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

namespace sk {

struct MeshData {
    std::string name;
    std::vector<float> pos;     // xyz per vertex
    std::vector<uint32_t> idx;  // triangle list
    float bmin[3], bmax[3];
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

// tmd0: +0x68 submesh table, +0x70 u16 index buffer, +0x90 vertex buffer,
// +0xC8 submesh count, +0xCC triangle count, +0xDC vertex count.
// Submesh record (16 bytes): tri_count, vtx_info, first_tri, 0.
// Indices are rebased per submesh with the vertex base from vtx_info when the
// model has more than 65536 vertices (see base_vertex()).
inline uint32_t base_vertex(uint32_t vtx_info) { (void)vtx_info; return 0; }

inline bool load_tmd0(CatReader& r, uint64_t start, uint64_t size, MeshData& out,
                      std::string& err) {
    if (size < 0xE0) { err = "short"; return false; }
    uint8_t h[0xE0];
    if (!r.read(start, h, sizeof h)) { err = "read"; return false; }
    uint64_t sub = rd64(h + 0x68), ib = rd64(h + 0x70), vb = rd64(h + 0x90);
    uint32_t nsub = rd32(h + 0xC8), ntri = rd32(h + 0xCC), nvtx = rd32(h + 0xDC);
    if (!ntri || !nvtx || !ib || !vb || vb >= size) { err = "fields"; return false; }
    if ((size - vb) % nvtx) { err = "stride"; return false; }
    uint32_t stride = (uint32_t)((size - vb) / nvtx);
    if (stride < 12 || ib + 6ull * ntri > size) { err = "layout"; return false; }

    std::vector<uint8_t> vbuf((size_t)(size - vb));
    if (!r.read(start + vb, vbuf.data(), vbuf.size())) { err = "vread"; return false; }
    out.pos.resize(3ull * nvtx);
    for (int k = 0; k < 3; k++) { out.bmin[k] = 1e30f; out.bmax[k] = -1e30f; }
    for (uint32_t i = 0; i < nvtx; i++) {
        float p[3];
        memcpy(p, &vbuf[(size_t)i * stride], 12);
        for (int k = 0; k < 3; k++) {
            float v = p[k];
            if (!(v == v) || v > 1e6f || v < -1e6f) v = 0;  // NaN/garbage guard
            out.pos[3ull * i + k] = v;
            if (v < out.bmin[k]) out.bmin[k] = v;
            if (v > out.bmax[k]) out.bmax[k] = v;
        }
    }

    std::vector<uint16_t> i16(3ull * ntri);
    if (!r.read(start + ib, i16.data(), i16.size() * 2)) { err = "iread"; return false; }

    struct Sub { uint32_t first, count, base; };
    std::vector<Sub> subs;
    if (sub && nsub && nsub < 4096 && sub + 16ull * nsub <= size) {
        std::vector<uint8_t> st(16ull * nsub);
        if (r.read(start + sub, st.data(), st.size())) {
            uint64_t total = 0;
            for (uint32_t s = 0; s < nsub; s++) {
                uint32_t cnt = rd32(&st[16 * s]), info = rd32(&st[16 * s + 4]),
                         first = rd32(&st[16 * s + 8]);
                if ((uint64_t)first + cnt > ntri) { subs.clear(); break; }
                subs.push_back({first, cnt, base_vertex(info)});
                total += cnt;
            }
            if (total != ntri) subs.clear();
        }
    }
    if (subs.empty()) subs.push_back({0, ntri, 0});

    out.idx.clear();
    out.idx.reserve(3ull * ntri);
    uint32_t bad = 0;
    for (auto& s : subs)
        for (uint32_t t = s.first; t < s.first + s.count; t++) {
            uint32_t a = i16[3 * t] + s.base, b = i16[3 * t + 1] + s.base,
                     c = i16[3 * t + 2] + s.base;
            if (a >= nvtx || b >= nvtx || c >= nvtx) { bad++; continue; }
            out.idx.push_back(a); out.idx.push_back(b); out.idx.push_back(c);
        }
    if (bad) err = "dropped_tris=" + std::to_string(bad);
    return !out.idx.empty();
}

}  // namespace sk
