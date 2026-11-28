#!/usr/bin/env python3
"""Read-only attribute statistics for SENRAN KAGURA bg00.cat.

This tool does not export or modify game assets. It reports numeric distributions
for candidate UV, normal, color, and position fields so UV hypotheses can be
narrowed before visual comparison with matching textures.

Usage:
  python senran_bg00_attribute_stats.py
  python senran_bg00_attribute_stats.py "/path/to/bg00.cat"
"""
import os
import sys
import math
import struct

BLOCKS = [
    ("block4", 0x24F200, 24336, 28392),
    ("block5", 0x335100, 46032, 33291),
]
STRIDE = 28

def u32(data, off):
    return struct.unpack_from("<I", data, off)[0]

def quantile(values, q):
    values = sorted(values)
    if not values:
        return float("nan")
    p = (len(values) - 1) * q
    lo = int(p)
    hi = min(lo + 1, len(values) - 1)
    return values[lo] + (values[hi] - values[lo]) * (p - lo)

def stats(label, values):
    vals = [float(v) for v in values if math.isfinite(float(v))]
    if not vals:
        return [f"  {label}: no finite values"]
    return [
        f"  {label}: min={min(vals):.6g} p01={quantile(vals, .01):.6g} "
        f"p50={quantile(vals, .50):.6g} p99={quantile(vals, .99):.6g} "
        f"max={max(vals):.6g}",
    ]

def pair_report(label, pairs):
    flat = [v for pair in pairs for v in pair]
    lines = stats(label + " flattened", flat)
    lines += stats(label + " U", [p[0] for p in pairs])
    lines += stats(label + " V", [p[1] for p in pairs])
    for low, high in ((0, 1), (0, 2), (-1, 1)):
        inside = sum(1 for u, v in pairs
                     if low <= u <= high and low <= v <= high)
        lines.append(f"  fraction both components in [{low},{high}]: "
                     f"{inside}/{len(pairs)} ({inside/len(pairs):.2%})")
    return lines

def main():
    default_path = (
        "/storage/emulated/0/GAMES/PC/SENRAN KAGURA Burst Re Newal/"
        "GameData/Model/Field/bg00.cat"
    )
    src = sys.argv[1] if len(sys.argv) > 1 else default_path
    if not os.path.isfile(src):
        raise SystemExit("ERROR: CAT file not found: " + src)

    with open(src, "rb") as f:
        data = f.read()

    out = [
        "SENRAN KAGURA - BG00 ATTRIBUTE STATISTICS",
        "READ ONLY: source CAT is opened read-only and never modified.",
        "Source: " + src,
        f"File size: {len(data)} bytes",
        "Statistics are diagnostic only; they do not prove attribute semantics.",
        "",
    ]

    for name, base, expected_triangles, expected_vertices in BLOCKS:
        if base + 0xE0 > len(data):
            raise SystemExit(f"{name}: header outside source file")
        index_start = base + u32(data, base + 0x70)
        index_end = base + u32(data, base + 0x78)
        vertex_start = base + u32(data, base + 0x90)
        vertex_count = u32(data, base + 0xDC)
        if vertex_count != expected_vertices:
            raise SystemExit(f"{name}: vertex count mismatch {vertex_count}")
        if index_start < base or index_end < index_start or index_end > len(data):
            raise SystemExit(f"{name}: invalid index span")
        if vertex_start < base or vertex_start + vertex_count * STRIDE > len(data):
            raise SystemExit(f"{name}: invalid vertex span")
        index_count = (index_end - index_start) // 2
        if (index_end - index_start) % 2 or index_count != expected_triangles * 3:
            raise SystemExit(f"{name}: index count mismatch {index_count}")
        indices = struct.unpack_from("<" + "H" * index_count, data, index_start)
        if indices and max(indices) >= vertex_count:
            raise SystemExit(f"{name}: out-of-range index {max(indices)}")

        positions, uv14_s, uv14_u, uv18_u = [], [], [], []
        normal_lengths, color_channels = [], [[], [], [], []]
        for i in range(vertex_count):
            off = vertex_start + i * STRIDE
            pos = struct.unpack_from("<3f", data, off)
            if not all(math.isfinite(v) and abs(v) < 1e20 for v in pos):
                raise SystemExit(f"{name}: invalid position at vertex {i}")
            positions.append(pos)
            uv14_s.append(struct.unpack_from("<2h", data, off + 0x14))
            uv14_u.append(struct.unpack_from("<2H", data, off + 0x14))
            uv18_u.append(struct.unpack_from("<2H", data, off + 0x18))
            n = struct.unpack_from("<3b", data, off + 0x0C)
            normal_lengths.append(math.sqrt(sum((v / 127.0) ** 2 for v in n)))
            rgba = data[off + 0x10:off + 0x14]
            for c in range(4):
                color_channels[c].append(rgba[c])

        out += [
            f"=== {name.upper()} ===",
            f"vertices={vertex_count}; triangles={expected_triangles}; "
            f"indices={index_count}; max_index={max(indices)}",
            f"vertex_start=0x{vertex_start:X}; stride={STRIDE}",
            "Position bounds:",
        ]
        for axis, idx in zip(("X", "Y", "Z"), range(3)):
            vals = [p[idx] for p in positions]
            out += stats(axis, vals)
        out += pair_report("offset +0x14 as signed int16 / 1024",
                           [(a / 1024.0, b / 1024.0) for a, b in uv14_s])
        out += pair_report("offset +0x14 as unsigned uint16 / 1024",
                           [(a / 1024.0, b / 1024.0) for a, b in uv14_u])
        out += pair_report("offset +0x18 as unsigned uint16 / 1023",
                           [(a / 1023.0, b / 1023.0) for a, b in uv18_u])
        out += stats("raw signed-byte normal length before normalization",
                     normal_lengths)
        for label, vals in zip(("R", "G", "B", "A"), color_channels):
            out += stats("candidate color channel " + label, vals)
        out.append("")

    out += [
        "Interpretation notes:",
        "- A UV candidate mostly inside [0,1] is not automatically correct.",
        "- Repeated, tiled, mirrored, or atlas UVs may legitimately exceed [0,1].",
        "- Normal lengths near 1 may support, but do not prove, the normal hypothesis.",
        "- Color bytes may be color, weights, flags, or another packed attribute.",
        "- Compare with the exact matching texture and inspect rendered OBJ variants.",
        "",
    ]
    report = "\n".join(out)
    report_path = os.path.join(os.path.dirname(os.path.abspath(src)),
                               "senran_bg00_attribute_stats.txt")
    with open(report_path, "w", encoding="utf-8", newline="\n") as f:
        f.write(report)
    print(report)
    print("Report: " + report_path)
    print("Source CAT was not modified.")

if __name__ == "__main__":
    main()
