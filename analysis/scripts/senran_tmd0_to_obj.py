#!/usr/bin/env python3
"""Convert extracted SENRAN KAGURA tmd0 models to Wavefront OBJ.

tmd0 header fields used (verified on Playable hair hr00 and Field bg00 block 4):
  +0x68 u64  submesh table offset (16-byte records: tri_count, ?, first_tri, 0)
  +0x70 u64  index buffer offset (uint16 triangle list; uint32 when mask bit 0x800,
             i.e. more than 65536 vertices)
  +0x90 u64  vertex buffer offset (runs to end of tmd0)
  +0xC8 u32  submesh count
  +0xCC u32  triangle count
  +0xD8 u32  unknown (2, 4, 8, 76 seen; not the vertex stride)
  +0xDC u32  vertex count
Stride = (tmd0 size - vertex offset) / vertex count (40 skinned, 28 static).
Vertex: +0x00 float32 xyz. UV = uint16 pair / 1024 at +0x24 (stride 40)
or +0x18 (stride 28); verified by overlaying hair UVs on its texture.

Usage (Termux):
  python senran_tmd0_to_obj.py <extracted folder or .tmd0>
Writes <name>.obj beside each .tmd0 and prints a summary.
"""
from __future__ import annotations

import argparse
import struct
from pathlib import Path

UV_OFFSET = {40: 0x24, 28: 0x18}


def convert(path: Path) -> str:
    d = path.read_bytes()
    if d[:4] != b"tmd0" or len(d) < 0xE0:
        return "not_tmd0"
    sub_off = struct.unpack_from("<Q", d, 0x68)[0]
    ib = struct.unpack_from("<Q", d, 0x70)[0]
    vb = struct.unpack_from("<Q", d, 0x90)[0]
    n_sub, n_tri = struct.unpack_from("<2I", d, 0xC8)
    vfmt, n_vtx = struct.unpack_from("<2I", d, 0xD8)
    if not (n_vtx and n_tri and vb and ib) or vb > len(d):
        return f"missing_fields sub={n_sub} tri={n_tri} vtx={n_vtx}"
    stride, rem = divmod(len(d) - vb, n_vtx)
    if rem or stride < 12:
        return f"stride_unknown vb=0x{vb:X} vtx={n_vtx} rem={rem}"
    mask = struct.unpack_from("<H", d, 6)[0]
    ib_end = struct.unpack_from("<Q", d, 0x78)[0]
    idx32 = bool(mask & 0x800) or (n_tri > 8 and ib < ib_end <= len(d) and ib_end - ib >= 12 * n_tri)
    width = 4 if idx32 else 2
    if ib + n_tri * 3 * width > len(d):
        return "index_out_of_file"
    idx = struct.unpack_from(f"<{n_tri * 3}{'I' if idx32 else 'H'}", d, ib)
    if max(idx) >= n_vtx:
        return f"index_out_of_range max={max(idx)} vtx={n_vtx}"
    uv_off = UV_OFFSET.get(stride, stride - 4)

    subs = []
    if sub_off and 0 < n_sub < 4096 and sub_off + 16 * n_sub <= len(d):
        for i in range(n_sub):
            cnt, _, first, _ = struct.unpack_from("<4I", d, sub_off + 16 * i)
            if first + cnt <= n_tri:
                subs.append((first, cnt))
    if sum(c for _, c in subs) != n_tri:
        subs = [(0, n_tri)]

    out = [f"# {path.name} fmt={vfmt} stride={stride} vtx={n_vtx} tri={n_tri}"]
    for i in range(n_vtx):
        x, y, z = struct.unpack_from("<3f", d, vb + i * stride)
        out.append(f"v {x:.6f} {y:.6f} {z:.6f}")
    for i in range(n_vtx):
        u, v = struct.unpack_from("<2H", d, vb + i * stride + uv_off)
        out.append(f"vt {u / 1024:.6f} {1 - v / 1024:.6f}")
    for s, (first, cnt) in enumerate(subs):
        out.append(f"g sub{s:02d}")
        for t in range(first, first + cnt):
            a, b, c = (idx[3 * t + k] + 1 for k in range(3))
            out.append(f"f {a}/{a} {b}/{b} {c}/{c}")
    path.with_suffix(".obj").write_text("\n".join(out) + "\n")
    return f"ok fmt={vfmt} stride={stride} vtx={n_vtx} tri={n_tri} sub={len(subs)}"


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__,
                                 formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("path", type=Path)
    args = ap.parse_args()
    p = args.path.expanduser().resolve()
    files = [p] if p.is_file() else sorted(p.rglob("*.tmd0"))
    stats: dict[str, int] = {}
    lines = []
    for f in files:
        res = convert(f)
        key = res.split(" ")[0]
        stats[key] = stats.get(key, 0) + 1
        lines.append(f"{f.relative_to(p.parent if p.is_file() else p)}: {res}")
    report = (p.parent if p.is_file() else p) / "tmd0_to_obj_report.txt"
    report.write_text("\n".join(lines) + "\n")
    print(", ".join(f"{k}={v}" for k, v in stats.items()), f"\nreport: {report}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
