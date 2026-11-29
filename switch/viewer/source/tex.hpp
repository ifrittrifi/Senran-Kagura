// DDS / GNF (PS4, tile mode 13) texture decode to GPU-ready mip levels.
// Host-testable; no GL calls here.
#pragma once
#include <cstdint>
#include <cstring>
#include <vector>

namespace sk {

enum class TexFmt { None, BC1, BC2, BC3, BC4, BC5, BC7, RGBA8, BGR8 };

struct TexImage {
    TexFmt fmt = TexFmt::None;
    uint32_t w = 0, h = 0;
    std::vector<std::vector<uint8_t>> mips;  // linear, level 0 first
};

inline bool isBlock(TexFmt f) { return f != TexFmt::RGBA8 && f != TexFmt::BGR8 && f != TexFmt::None; }
inline uint32_t blockBytes(TexFmt f) {
    switch (f) {
        case TexFmt::BC1: case TexFmt::BC4: return 8;
        case TexFmt::RGBA8: return 4;
        case TexFmt::BGR8: return 3;
        default: return 16;
    }
}
inline size_t levelSize(TexFmt f, uint32_t w, uint32_t h) {
    if (isBlock(f)) return (size_t)((w + 3) / 4) * ((h + 3) / 4) * blockBytes(f);
    return (size_t)w * h * blockBytes(f);
}

inline uint32_t le32(const uint8_t* p) { uint32_t v; memcpy(&v, p, 4); return v; }

// Plain DDS (2D only; cubemaps/volumes rejected).
inline bool decodeDds(const uint8_t* d, size_t n, TexImage& out) {
    if (n < 128 || memcmp(d, "DDS ", 4) != 0) return false;
    uint32_t h = le32(d + 12), w = le32(d + 16), mips = le32(d + 28);
    uint32_t pfFlags = le32(d + 80), bits = le32(d + 88), caps2 = le32(d + 112);
    if (caps2 & 0x200 || caps2 & 0x200000) return false;  // cube / volume
    const uint8_t* fourcc = d + 84;
    size_t off = 128;
    TexFmt f = TexFmt::None;
    if (pfFlags & 0x4) {
        if (!memcmp(fourcc, "DXT1", 4)) f = TexFmt::BC1;
        else if (!memcmp(fourcc, "DXT3", 4)) f = TexFmt::BC2;
        else if (!memcmp(fourcc, "DXT5", 4)) f = TexFmt::BC3;
        else if (!memcmp(fourcc, "ATI1", 4) || !memcmp(fourcc, "BC4U", 4)) f = TexFmt::BC4;
        else if (!memcmp(fourcc, "ATI2", 4) || !memcmp(fourcc, "BC5U", 4)) f = TexFmt::BC5;
        else if (!memcmp(fourcc, "DX10", 4) && n >= 148) {
            uint32_t dxgi = le32(d + 128), arr = le32(d + 140), misc = le32(d + 136);
            if (arr > 1 || (misc & 4)) return false;
            off = 148;
            if (dxgi >= 70 && dxgi <= 72) f = TexFmt::BC1;
            else if (dxgi >= 73 && dxgi <= 75) f = TexFmt::BC2;
            else if (dxgi >= 76 && dxgi <= 78) f = TexFmt::BC3;
            else if (dxgi >= 79 && dxgi <= 81) f = TexFmt::BC4;
            else if (dxgi >= 82 && dxgi <= 84) f = TexFmt::BC5;
            else if (dxgi >= 97 && dxgi <= 99) f = TexFmt::BC7;
            else if (dxgi == 28 || dxgi == 29) f = TexFmt::RGBA8;
        }
    } else if (bits == 32) {
        f = TexFmt::RGBA8;  // masks assumed BGRA/RGBA; swizzle handled by caller
    } else if (bits == 24) {
        f = TexFmt::BGR8;
    }
    if (f == TexFmt::None || !w || !h) return false;
    if (!mips) mips = 1;
    out = TexImage{f, w, h, {}};
    for (uint32_t l = 0; l < mips; l++) {
        uint32_t lw = w >> l ? w >> l : 1, lh = h >> l ? h >> l : 1;
        size_t sz = levelSize(f, lw, lh);
        if (off + sz > n) break;
        out.mips.emplace_back(d + off, d + off + sz);
        off += sz;
    }
    return !out.mips.empty();
}

// GNF: 'GNF ', u32 contentsOffset-8, u8 ver, u8 count, ..., 32-byte T# each.
struct GnfTex { uint32_t fmt, w, h, pitch, mips, tile, type, off, size; };

inline std::vector<GnfTex> parseGnf(const uint8_t* d, size_t n) {
    std::vector<GnfTex> v;
    if (n < 0x100 || memcmp(d, "GNF ", 4) != 0) return v;
    uint32_t contents = le32(d + 4) + 8, count = d[9];
    if (0x10 + 0x20ull * count > n) return v;
    for (uint32_t i = 0; i < count; i++) {
        const uint8_t* t = d + 0x10 + 0x20 * i;
        uint32_t w0 = le32(t), w1 = le32(t + 4), w2 = le32(t + 8), w3 = le32(t + 12),
                 w4 = le32(t + 16), w7 = le32(t + 28);
        GnfTex g;
        g.fmt = (w1 >> 20) & 0x3F;
        g.w = (w2 & 0x3FFF) + 1;
        g.h = ((w2 >> 14) & 0x3FFF) + 1;
        g.tile = (w3 >> 20) & 0x1F;
        g.type = (w3 >> 28) & 0xF;
        g.mips = ((w3 >> 16) & 0xF) - ((w3 >> 12) & 0xF) + 1;
        g.pitch = ((w4 >> 13) & 0x3FFF) + 1;
        g.off = contents + w0;
        g.size = w7;
        if (g.off > n) g.size = 0;
        else if ((uint64_t)g.off + g.size > n) g.size = (uint32_t)(n - g.off);
        v.push_back(g);
    }
    return v;
}

// 1D-thin: 8x8 element micro tiles, row-major tiles, Morton order inside.
inline bool untile1d(const uint8_t* src, size_t avail, uint32_t bw, uint32_t bh,
                     uint32_t pitchB, uint32_t elem, std::vector<uint8_t>& out, size_t& used) {
    uint32_t pw = (pitchB + 7) / 8 * 8, ph = (bh + 7) / 8 * 8;
    used = (size_t)pw * ph * elem;
    if (used > avail) return false;
    out.assign((size_t)bw * bh * elem, 0);
    uint32_t tilesX = pw / 8;
    for (uint32_t ty = 0; ty < ph / 8; ty++)
        for (uint32_t tx = 0; tx < tilesX; tx++) {
            size_t base = ((size_t)ty * tilesX + tx) * 64 * elem;
            for (uint32_t i = 0; i < 64; i++) {
                uint32_t mx = (i & 1) | ((i >> 1) & 2) | ((i >> 2) & 4);
                uint32_t my = ((i >> 1) & 1) | ((i >> 2) & 2) | ((i >> 3) & 4);
                uint32_t x = tx * 8 + mx, y = ty * 8 + my;
                if (x < bw && y < bh)
                    memcpy(&out[((size_t)y * bw + x) * elem], src + base + (size_t)i * elem, elem);
            }
        }
    return true;
}

inline bool decodeGnf(const uint8_t* d, size_t n, const GnfTex& g, TexImage& out) {
    TexFmt f;
    switch (g.fmt) {
        case 35: f = TexFmt::BC1; break;
        case 36: f = TexFmt::BC2; break;
        case 37: f = TexFmt::BC3; break;
        case 38: f = TexFmt::BC4; break;
        case 39: f = TexFmt::BC5; break;
        case 41: f = TexFmt::BC7; break;
        case 10: f = TexFmt::RGBA8; break;
        default: return false;
    }
    if (g.tile != 13 || g.type != 9 || !g.size) return false;
    uint32_t blk = isBlock(f) ? 4 : 1, elem = blockBytes(f);
    out = TexImage{f, g.w, g.h, {}};
    size_t pos = 0;
    for (uint32_t l = 0; l < g.mips; l++) {
        uint32_t w = g.w >> l ? g.w >> l : 1, h = g.h >> l ? g.h >> l : 1;
        uint32_t pw = g.pitch >> l ? g.pitch >> l : 1;
        std::vector<uint8_t> lvl;
        size_t used = 0;
        if (!untile1d(d + g.off + pos, g.size - pos, (w + blk - 1) / blk, (h + blk - 1) / blk,
                      (pw + blk - 1) / blk, elem, lvl, used))
            break;
        out.mips.push_back(std::move(lvl));
        pos += used;
    }
    return !out.mips.empty();
}

}  // namespace sk
