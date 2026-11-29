// tmo1 skeletal animation (Motion/*/*.cat) — host-testable, no GL.
//  header: +0x0C f32 translation divisor (1000), +0x18 u64 info offset (u16 frames,
//  u16 track bones), +0x38 u64 bone hash table, +0x48 u64 channel table (16 B: key start,
//  0, key count, last frame), +0x58 u64 key data (u16 frame, i16 value).
//  9 channels per bone: translation xyz (/divisor, added to bind), rotation xyz
//  (* 2pi/65535, matrix = Rz*Ry*Rx for column vectors), scale xyz (/100, default 1).
//  Constants and Euler order taken from SKBurstReNewal.exe (0x1402A8760, 0x140083D10).
//  +0x08 u16 flags picks the key format (exe 0x1402A8F60 / loader 0x1402A75F0):
//   bit1 = 16-byte keys (not seen in the data), bit0 = 8-byte keys {u16 frame, u16, f32 value}
//   evaluated by 0x1402A8670: raw values (translation delta, rotation in radians, scale; scale
//   default 1), no interpolation - the key with the largest frame <= (int)frame, last key once
//   frame >= last frame (0x1402AC4B0). Else 4-byte keys {u16 frame, i16} (0x1402A8760):
//   translation / divisor, rotation * 2pi/65535 (0x1406AB6C0), scale * 0.01 (default 100).
//   Field node animations (bg16_01, bg19_07..11) use the float format (flags 0x11/0x21/0x31).
#pragma once
#include <cmath>
#include <cstdint>
#include <cstring>
#include <string>
#include <unordered_map>
#include <vector>

namespace sk {

struct Anim {
    std::string name;
    uint32_t frames = 0;
    float transDiv = 1000.0f;
    std::vector<uint32_t> hashes;                  // per track bone
    struct Ch { uint32_t start, count; };
    std::vector<Ch> ch;                            // 9 per track bone
    std::vector<uint8_t> keys;                     // keySize bytes per key
    uint32_t keySize = 4;
    bool floatKeys = false;
    std::unordered_map<uint32_t, uint32_t> byHash;

    bool parse(const uint8_t* d, size_t n) {
        if (n < 0x60 || memcmp(d, "tmo1", 4) != 0) return false;
        uint64_t info, ht, ct, kc, ko, cc;
        memcpy(&transDiv, d + 0x0C, 4);
        uint16_t flags;
        memcpy(&flags, d + 0x08, 2);
        keySize = (flags & 2) ? 16 : (flags & 1) ? 8 : 4;
        floatKeys = (flags & 3) != 0;
        memcpy(&info, d + 0x18, 8); memcpy(&ht, d + 0x38, 8); memcpy(&cc, d + 0x40, 8);
        memcpy(&ct, d + 0x48, 8); memcpy(&kc, d + 0x50, 8); memcpy(&ko, d + 0x58, 8);
        if (info + 4 > n) return false;
        uint16_t fr, nb;
        memcpy(&fr, d + info, 2); memcpy(&nb, d + info + 2, 2);
        frames = fr;
        if (!nb || ht + 4ull * nb > n || ct + 16ull * cc > n || ko + (uint64_t)keySize * kc > n) return false;
        if (cc < 9ull * nb) return false;
        if (!(transDiv > 0)) transDiv = 1000.0f;
        hashes.resize(nb);
        memcpy(hashes.data(), d + ht, 4ull * nb);
        ch.resize(9ull * nb);
        for (size_t i = 0; i < ch.size(); i++) {
            uint32_t e[4];
            memcpy(e, d + ct + 16 * i, 16);
            ch[i] = {e[0], (e[0] + (uint64_t)e[2] <= kc) ? e[2] : 0};
        }
        keys.assign(d + ko, d + ko + (uint64_t)keySize * kc);
        for (uint32_t i = 0; i < nb; i++) byHash[hashes[i]] = i;
        return true;
    }

    // One channel at integer frame (int)f; returns false when the channel has no keys.
    // Both key formats are step-sampled like the exe: the key with the largest frame <= (int)f,
    // the last key once frame >= last frame, key 0 before the first key (key search 0x1402AC560,
    // i16 evaluator 0x1402A83E0 reads that key's value directly - no interpolation).
    bool sample(uint32_t c, float f, float& out, bool = false) const {
        const Ch& k = ch[c];
        if (!k.count) return false;
        auto fr = [&](uint32_t i) { uint16_t v; memcpy(&v, &keys[(size_t)keySize * (k.start + i)], 2); return v; };
        uint32_t fi = (uint32_t)(f < 0 ? 0 : f), idx = 0;
        if (fi >= fr(k.count - 1)) idx = k.count - 1;
        else {
            uint32_t lo = 0, hi = k.count - 1;  // largest key frame <= fi
            while (lo < hi) { uint32_t mid = (lo + hi + 1) / 2; if (fr(mid) <= fi) lo = mid; else hi = mid - 1; }
            idx = lo;
        }
        const uint8_t* kp = &keys[(size_t)keySize * (k.start + idx)];
        if (floatKeys) { memcpy(&out, kp + 4, 4); return true; }
        int16_t v;
        memcpy(&v, kp + 2, 2);
        out = (float)v;
        return true;
    }

    // Local transform (column-major 4x4) for a bone with bind translation bt.
    void local(uint32_t hash, const float bt[3], float f, float m[16]) const {
        float t[3] = {bt[0], bt[1], bt[2]}, r[3] = {0, 0, 0}, s[3] = {1, 1, 1};
        auto it = byHash.find(hash);
        if (it != byHash.end()) {
            uint32_t b = it->second * 9;
            float v;
            for (int i = 0; i < 3; i++) {
                if (floatKeys) {
                    if (sample(b + i, f, v)) t[i] += v;
                    if (sample(b + 3 + i, f, v)) r[i] = v;
                    if (sample(b + 6 + i, f, v)) s[i] = v;
                    continue;
                }
                if (sample(b + i, f, v)) t[i] += v / transDiv;
                if (sample(b + 3 + i, f, v, true)) r[i] = v * (6.2831853f / 65535.0f);
                if (sample(b + 6 + i, f, v)) s[i] = v * 0.01f;
            }
        }
        float cx = cosf(r[0]), sx = sinf(r[0]), cy = cosf(r[1]), sy = sinf(r[1]),
              cz = cosf(r[2]), sz = sinf(r[2]);
        // R = Rz * Ry * Rx (column vectors)
        float R[9] = {cz * cy, cz * sy * sx - sz * cx, cz * sy * cx + sz * sx,
                      sz * cy, sz * sy * sx + cz * cx, sz * sy * cx - cz * sx,
                      -sy,     cy * sx,                cy * cx};
        // M = T * R * S ; column-major storage
        for (int c = 0; c < 3; c++)
            for (int rr = 0; rr < 3; rr++) m[c * 4 + rr] = R[rr * 3 + c] * s[c];
        m[3] = m[7] = m[11] = 0;
        m[12] = t[0]; m[13] = t[1]; m[14] = t[2]; m[15] = 1;
    }
};

// Bone name hash (from the exe): CRC-32 table (0xEDB88320, reflected), initial value = name length,
// no final xor. head -> 0x09D5BED7, bust_R00 -> 0x7B5699EA.
inline uint32_t boneHash(const std::string& s) {
    static uint32_t T[256];
    static bool init = false;
    if (!init) {
        for (uint32_t i = 0; i < 256; i++) {
            uint32_t c = i;
            for (int k = 0; k < 8; k++) c = (c & 1) ? 0xEDB88320u ^ (c >> 1) : c >> 1;
            T[i] = c;
        }
        init = true;
    }
    uint32_t c = (uint32_t)s.size();
    for (unsigned char ch : s) c = T[(c ^ ch) & 0xFF] ^ (c >> 8);
    return c;
}

inline void mul4(const float a[16], const float b[16], float o[16]) {
    float r[16];
    for (int c = 0; c < 4; c++)
        for (int rr = 0; rr < 4; rr++) {
            float s = 0;
            for (int k = 0; k < 4; k++) s += a[k * 4 + rr] * b[c * 4 + k];
            r[c * 4 + rr] = s;
        }
    memcpy(o, r, 64);
}

}  // namespace sk
