#!/usr/bin/env python3
"""SENRAN KAGURA Burst Re:Newal: material shader table from the exe -> shader_table.txt.

Table at file 0x7066D0 (VA 0x1407078D0), 56-byte entries until 0x14070A730:
  tag[8], u64 shader object, u64 runtime vertex mask, u64 VS ptr, u64 VS size,
  u64 PS ptr, u32 PS size, u32 blend flag.
VS/PS pointers are mapped to the blob numbers used by senran_exe_shader_extract.py
(DXBC containers in file order).

Output lines: "TAG VMASK VS PS FLAG" (hex mask, decimal blob numbers).
Usage: python senran_shader_table.py <SKBurstReNewal.exe> shader_table.txt
"""
import re
import struct
import sys


def main():
    if len(sys.argv) < 3:
        print(__doc__); return
    d = open(sys.argv[1], "rb").read()
    pe = struct.unpack_from("<I", d, 0x3C)[0]
    n = struct.unpack_from("<H", d, pe + 6)[0]
    so = struct.unpack_from("<H", d, pe + 20)[0]
    secs = []
    for i in range(n):
        s = d[pe + 24 + so + 40 * i:pe + 24 + so + 40 * i + 40]
        vs, va, rs, ra = struct.unpack_from("<IIII", s, 8)
        secs.append((0x140000000 + va, max(vs, rs), ra))

    def off(v):
        for base, size, raw in secs:
            if base <= v < base + size:
                return v - base + raw
        return None

    blobs = [m.start() for m in re.finditer(b"DXBC", d) if struct.unpack_from("<I", d, m.start() + 20)[0] == 1]
    index = {o: i for i, o in enumerate(blobs)}
    start, end = off(0x1407078D0), off(0x14070A730)
    out = []
    for o in range(start, end, 56):
        tag = d[o:o + 8].split(b"\0")[0].decode("ascii", "replace")
        _, vm, vs, _, ps, flags = struct.unpack_from("<QQQQQQ", d, o + 8)
        if not tag or not vs or not ps:
            continue
        vi, pi = index.get(off(vs)), index.get(off(ps))
        if vi is None or pi is None:
            continue
        out.append("%s %x %d %d %d" % (tag, vm, vi, pi, flags >> 32))
    open(sys.argv[2], "w").write("\n".join(out) + "\n")
    print("%d entries -> %s" % (len(out), sys.argv[2]))


if __name__ == "__main__":
    main()
