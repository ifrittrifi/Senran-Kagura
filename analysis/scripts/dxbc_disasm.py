#!/usr/bin/env python3
"""Minimal SM4/SM5 (DXBC SHEX/SHDR) disassembler for reading game shaders.

Covers arithmetic, flow control, sampling and declarations well enough to read
the math of vertex/pixel shaders. Output resembles fxc /dumpbin syntax.
Also prints RDEF constant buffers with variable offsets and the I/O signatures.

Usage: python dxbc_disasm.py file.dxbc [...]
"""
from __future__ import annotations

import struct
import sys

OPS = """add and break breakc call callc case continue continuec cut default deriv_rtx
deriv_rty discard div dp2 dp3 dp4 else emit emitthencut endif endloop endswitch eq exp frc
ftoi ftou ge iadd if ieq ige ilt imad imax imin imul ine ineg ishl ishr itof label ld ld_ms
log loop lt mad min max customdata mov movc mul ne nop not or resinfo ret retc round_ne
round_ni round_pi round_z rsq sample sample_c sample_c_lz sample_l sample_d sample_b sqrt
switch sincos udiv ult uge umul umad umax umin ushr utof xor dcl_resource dcl_constantbuffer
dcl_sampler dcl_index_range dcl_gs_output_primitive_topology dcl_gs_input_primitive
dcl_max_output_vertex_count dcl_input dcl_input_sgv dcl_input_siv dcl_input_ps
dcl_input_ps_sgv dcl_input_ps_siv dcl_output dcl_output_sgv dcl_output_siv dcl_temps
dcl_indexable_temp dcl_global_flags reserved lod gather4 sample_pos sample_info""".split()
EXT_OPS = {0x79: "hs_decls", 0x8F: "dcl_thread_group", 0x6A: "dcl_global_flags",
           0xA2: "dcl_resource_raw", 0xA4: "dcl_resource_structured", 0xA6: "ld_raw",
           0xA7: "ld_structured", 0x7F: "deriv_rtx_coarse", 0x80: "deriv_rtx_fine",
           0x81: "deriv_rty_coarse", 0x82: "deriv_rty_fine", 0x83: "gather4_c",
           0x84: "gather4_po", 0x85: "gather4_po_c", 0x86: "rcp", 0x87: "f32tof16",
           0x88: "f16tof32", 0x8B: "countbits", 0x8C: "firstbit_hi", 0x8D: "firstbit_lo",
           0x8E: "firstbit_shi", 0x9A: "bfi", 0x89: "uaddc", 0x8A: "usubb", 0x95: "ubfe",
           0x96: "ibfe", 0x97: "bfrev", 0x98: "swapc", 0xA9: "dadd"}
OPTYPE = {0: "r", 1: "v", 2: "o", 3: "x", 4: "l", 5: "d", 6: "s", 7: "t", 8: "cb", 9: "icb",
          10: "label", 11: "vPrim", 12: "oDepth", 13: "null", 0x14: "vThreadID",
          0x15: "vThreadGroupID", 0x16: "vThreadIDInGroup", 0x1A: "oMask", 0x23: "vCoverage"}
COMP = "xyzw"


def operand(tok: list[int], i: int):
    t = tok[i]; i += 1
    ncomp = t & 3
    sel = (t >> 2) & 3
    otype = (t >> 12) & 0xFF
    idxdim = (t >> 20) & 3
    reps = [(t >> 22) & 7, (t >> 25) & 7, (t >> 28) & 7]
    neg = absf = False
    if t >> 31:
        ext = tok[i]; i += 1
        if ext & 0x3F == 1:
            mod = (ext >> 6) & 0xFF
            neg, absf = bool(mod & 1), bool(mod & 2)
    if otype == 4:  # immediate32
        n = 4 if ncomp == 2 else 1
        vals = tok[i:i + n]; i += n
        fl = [struct.unpack("<f", struct.pack("<I", v))[0] for v in vals]
        s = "l(" + ", ".join(f"{f:.6g}" if abs(f) > 1e-30 or v == 0 else f"0x{v:X}"
                            for f, v in zip(fl, vals)) + ")"
        return s, i
    name = OPTYPE.get(otype, f"?{otype}")
    idx = []
    for d in range(idxdim):
        rep = reps[d]
        if rep == 0:
            idx.append(str(tok[i])); i += 1
        elif rep == 2:
            sub, i = operand(tok, i); idx.append(sub)
        elif rep == 3:
            base = tok[i]; i += 1
            sub, i = operand(tok, i); idx.append(f"{sub} + {base}")
        else:
            idx.append("?"); i += 1
    if not idx:
        s = name
    elif name in ("cb", "icb", "x") or len(idx) > 1:
        s = name + idx[0] + "".join(f"[{x}]" for x in idx[1:]) if name == "cb" else \
            name + "".join(f"[{x}]" for x in idx)
    else:
        s = name + idx[0]
    if ncomp == 2:
        data = (t >> 4) & 0xFF
        if sel == 0:
            m = "".join(COMP[k] for k in range(4) if data & (1 << k))
            s += "." + m if m and m != "xyzw" else ""
        elif sel == 1:
            sw = "".join(COMP[(data >> (2 * k)) & 3] for k in range(4))
            s += "." + sw if sw != "xyzw" else ""
        elif sel == 2:
            s += "." + COMP[data & 3]
    if absf:
        s = f"|{s}|"
    if neg:
        s = "-" + s
    return s, i


def disasm(code: bytes) -> list[str]:
    tok = list(struct.unpack(f"<{len(code) // 4}I", code))
    ver = tok[0]
    stage = ["ps", "vs", "gs", "hs", "ds", "cs"][(ver >> 16) & 7] if (ver >> 16) < 6 else "?"
    out = [f"{stage}_{(ver >> 4) & 0xF}_{ver & 0xF}"]
    i, indent = 2, 0
    while i < len(tok):
        t = tok[i]
        op = t & 0x7FF
        length = (t >> 24) & 0x7F
        if op == 53:  # customdata: length in next dword
            length = tok[i + 1]
            cls = (t >> 11) & 0x1FFFFF
            if cls == 3:
                vals = tok[i + 2:i + length]
                fl = [struct.unpack("<f", struct.pack("<I", v))[0] for v in vals]
                out.append("  " * indent + "dcl_immediateConstantBuffer { " +
                           ", ".join(f"{f:.6g}" for f in fl[:64]) + (" ..." if len(fl) > 64 else "") + " }")
            i += max(length, 2)
            continue
        if length == 0:
            break
        name = OPS[op] if op < len(OPS) else EXT_OPS.get(op, f"op{op:#x}")
        j = i + 1
        sat = bool(t & (1 << 13)) and op < 88
        ext = t >> 31
        while ext:
            e = tok[j]; j += 1
            ext = e >> 31
        if name in ("endif", "endloop", "endswitch", "else"):
            indent = max(0, indent - 1)
        args = []
        if name == "dcl_temps":
            args = [str(tok[j])]
        elif name == "dcl_constantbuffer":
            s, _ = operand(tok, j); args = [s]
        elif name in ("dcl_global_flags", "dcl_thread_group", "dcl_max_output_vertex_count"):
            args = [str(x) for x in tok[j:i + length]]
        elif name == "dcl_resource":
            s, j2 = operand(tok, j); args = [s]
        else:
            while j < i + length:
                try:
                    s, j = operand(tok, j)
                except IndexError:
                    break
                args.append(s)
                if name.startswith("dcl_input_s") or name.startswith("dcl_output_s"):
                    if j < i + length:
                        args.append(f"sv{tok[j]}"); j = i + length
        if name in ("if", "breakc", "retc", "discard", "continuec", "callc"):
            name += "_nz" if t & (1 << 18) else "_z"
        line = "  " * indent + name + ("_sat" if sat else "") + (" " + ", ".join(args) if args else "")
        out.append(line)
        if name.startswith("if") or name in ("loop", "else", "switch"):
            indent += 1
        i += length
    return out


def cstr(b, o):
    e = b.find(b"\0", o)
    return b[o:e].decode("ascii", "replace")


def rdef(body: bytes) -> list[str]:
    out = []
    cbn, cbo, rbn, rbo, target = struct.unpack_from("<IIIII", body, 0)
    vsz = 40 if (target & 0xFF00) >= 0x500 else 24
    for c in range(cbn):
        no, vn, vo, size = struct.unpack_from("<IIII", body, cbo + 24 * c)
        out.append(f"cbuffer {cstr(body, no)} (size {size})")
        for v in range(vn):
            vno, start, vsize, flags, tyo = struct.unpack_from("<IIIII", body, vo + vsz * v)
            out.append(f"  {cstr(body, vno):32s} offset {start:4d} size {vsize:3d}  -> cb[{start // 16}].{COMP[(start % 16) // 4]}")
    for r in range(rbn):
        no, typ, ret, dim, ns, bp, bc, fl = struct.unpack_from("<8I", body, rbo + 32 * r)
        out.append(f"resource {cstr(body, no)} type {typ} slot {bp}")
    return out


def sig(body: bytes, tag: str) -> list[str]:
    n, _ = struct.unpack_from("<II", body, 0)
    out = []
    stride = 24 if tag in ("ISGN", "OSGN") else 28
    for k in range(n):
        f = struct.unpack_from("<6I", body, 8 + stride * k)
        out.append(f"{tag} {cstr(body, f[0])}{f[1]} reg {f[5] if False else f[4]} mask {f[5] & 0xF:#x}")
    return out


def dump(path: str) -> str:
    b = open(path, "rb").read()
    n = struct.unpack_from("<I", b, 28)[0]
    lines = [f"// {path}"]
    for c in range(n):
        co = struct.unpack_from("<I", b, 32 + 4 * c)[0]
        tag = b[co:co + 4].decode("ascii", "replace")
        ln = struct.unpack_from("<I", b, co + 4)[0]
        body = b[co + 8:co + 8 + ln]
        try:
            if tag == "RDEF":
                lines += ["// " + x for x in rdef(body)]
            elif tag in ("ISGN", "OSGN", "ISG1", "OSG1"):
                lines += ["// " + x for x in sig(body, tag)]
            elif tag in ("SHEX", "SHDR"):
                lines += disasm(body)
        except (struct.error, IndexError) as exc:
            lines.append(f"// {tag} parse error {exc}")
    return "\n".join(lines)


if __name__ == "__main__":
    for p in sys.argv[1:]:
        print(dump(p))
        print()
