#!/usr/bin/env python3
"""Extract compiled DirectX shader blobs (DXBC) embedded in SKBurstReNewal.exe.

GameData/Binary/shader only holds parameter tables (filed_param.bin,
hair_*_param.bin); the compiled shaders are expected inside the executable.
Each DXBC container starts with b'DXBC', 16-byte checksum, u32 1, u32 total
size, u32 chunk count, chunk offsets. Blobs are written as NNNN_<stage>.dxbc
with a summary (stage, size, constant-buffer and variable names from RDEF).
The exe is only read.

Usage (Termux):
  python senran_exe_shader_extract.py "<game folder>/SKBurstReNewal.exe" /storage/emulated/0/SK_extract/shaders
  cd /storage/emulated/0/SK_extract && zip -r shaders.zip shaders
"""
from __future__ import annotations

import argparse
import struct
from pathlib import Path

STAGES = {0xFFFE: "vs", 0xFFFF: "ps", 0xFFFD: "gs", 0xFFFC: "cs", 0xFFFB: "ds", 0xFFF9: "hs"}
SHEX_TYPES = {0: "ps", 1: "vs", 2: "gs", 3: "hs", 4: "ds", 5: "cs"}


def cstr(b: bytes, off: int) -> str:
    end = b.find(b"\0", off)
    return b[off:end if end >= 0 else len(b)].decode("ascii", "replace")


def rdef_names(chunk: bytes) -> list[str]:
    out = []
    try:
        cb_count, cb_off = struct.unpack_from("<II", chunk, 0)
        for i in range(cb_count):
            name_off, var_count, var_off, size = struct.unpack_from("<IIII", chunk, cb_off + 24 * i)
            vars_ = []
            for v in range(var_count):
                vo = var_off + 40 * v if len(chunk) >= var_off + 40 * (v + 1) else var_off + 24 * v
                vname, start, vsize = struct.unpack_from("<III", chunk, vo)
                vars_.append(f"{cstr(chunk, vname)}@{start}")
            out.append(f"{cstr(chunk, name_off)}[{size}]:" + ",".join(vars_))
        rb_count, rb_off = struct.unpack_from("<II", chunk, 8)
        res = [cstr(chunk, struct.unpack_from("<I", chunk, rb_off + 32 * i)[0]) for i in range(rb_count)]
        out.append("resources:" + ",".join(res))
    except struct.error:
        out.append("rdef_parse_error")
    return out


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__,
                                 formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("exe", type=Path)
    ap.add_argument("output", type=Path)
    args = ap.parse_args()
    data = args.exe.expanduser().read_bytes()
    out = args.output.expanduser()
    out.mkdir(parents=True, exist_ok=True)
    lines, pos, n, total = [], data.find(b"DXBC"), 0, 0
    while pos >= 0:
        ok = False
        if pos + 32 <= len(data):
            one, size, chunks = struct.unpack_from("<III", data, pos + 20)
            if one == 1 and 32 < size <= len(data) - pos and 0 < chunks < 64:
                blob = data[pos:pos + size]
                stage, info = "unk", []
                for c in range(chunks):
                    co = struct.unpack_from("<I", blob, 32 + 4 * c)[0]
                    if co + 8 > size:
                        break
                    tag = blob[co:co + 4]
                    clen = struct.unpack_from("<I", blob, co + 4)[0]
                    body = blob[co + 8:co + 8 + clen]
                    if tag in (b"SHEX", b"SHDR") and len(body) >= 4:
                        stage = SHEX_TYPES.get(struct.unpack_from("<I", body, 0)[0] >> 16, "unk")
                    elif tag == b"RDEF":
                        info = rdef_names(body)
                name = f"{n:04d}_{stage}.dxbc"
                (out / name).write_bytes(blob)
                lines.append(f"{name} exe_off=0x{pos:X} size={size} " + " | ".join(info))
                n += 1
                total += size
                pos += size
                ok = True
        pos = data.find(b"DXBC", pos if ok else pos + 4)
    (out / "shaders_summary.txt").write_text("\n".join(lines) + "\n", encoding="utf-8")
    print(f"DXBC blobs: {n}, total {total} bytes -> {out}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
