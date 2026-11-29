#!/usr/bin/env python3
"""Translate SM4 (vs_4_0 / ps_4_0) DXBC blobs into GLSL 4.30 for the Switch viewer.

Exact translation of the game's own shader bytecode (no hand-written approximations):
 - every register is kept as raw 32-bit bits (ivec4) so integer and float data stored in
   the same register survive (DXBC registers are typeless);
 - literals are emitted from their raw bits;
 - constant buffers become std140 UBOs `ivec4 cbN[size]` at binding N (16-byte registers,
   same layout as D3D), read through intBitsToFloat;
 - textures + samplers become combined `sampler*` uniforms named t<T>_s<S>;
 - VS outputs / PS inputs are linked by semantic (SEMANTIC<index>), compacted to .x...;
 - VS inputs are named a_<SEMANTIC><index> (the viewer binds attribute locations by name);
 - SV_Position (VS o) -> gl_Position with D3D depth [0,1] mapped to GL [-1,1];
   ddy is negated (GL window y points up, D3D down).
Writes <name>.glsl plus <name>.json (inputs, outputs, cbuffers, textures, samplers).

The DXBC blobs come from the user's own exe (senran_exe_shader_extract.py); nothing from
the game is stored in this repository.

Usage: python dxbc_to_glsl.py <dir with NNNN_vs.dxbc / NNNN_ps.dxbc> <out dir>
"""
from __future__ import annotations

import json
import os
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
C = "xyzw"


class Opnd:
    def __init__(self):
        self.type = 0
        self.idx = []      # list of (const, Opnd or None)
        self.ncomp = 0
        self.mode = 0      # 0 mask, 1 swizzle, 2 select1
        self.comps = "xyzw"
        self.neg = False
        self.abs = False
        self.imm = []      # raw literal bits


def read_operand(tok, i):
    t = tok[i]; i += 1
    o = Opnd()
    o.ncomp = t & 3
    o.mode = (t >> 2) & 3
    o.type = (t >> 12) & 0xFF
    idxdim = (t >> 20) & 3
    reps = [(t >> 22) & 7, (t >> 25) & 7, (t >> 28) & 7]
    if t >> 31:
        ext = tok[i]; i += 1
        if ext & 0x3F == 1:
            mod = (ext >> 6) & 0xFF
            o.neg, o.abs = bool(mod & 1), bool(mod & 2)
    if o.ncomp == 2:
        d = (t >> 4) & 0xFF
        if o.mode == 0:
            o.comps = "".join(C[k] for k in range(4) if d & (1 << k)) or "xyzw"
        elif o.mode == 1:
            o.comps = "".join(C[(d >> (2 * k)) & 3] for k in range(4))
        else:
            o.comps = C[d & 3]
    elif o.ncomp == 1:
        o.comps = "x"
    if o.type == 4:
        n = 4 if o.ncomp == 2 else 1
        o.imm = tok[i:i + n]; i += n
        return o, i
    for dd in range(idxdim):
        rep = reps[dd]
        if rep == 0:
            o.idx.append((tok[i], None)); i += 1
        elif rep == 1:
            o.idx.append((tok[i] | (tok[i + 1] << 32), None)); i += 2
        elif rep == 2:
            sub, i = read_operand(tok, i); o.idx.append((0, sub))
        elif rep == 3:
            base = tok[i]; i += 1
            sub, i = read_operand(tok, i); o.idx.append((base, sub))
        else:
            raise ValueError("index rep %d" % rep)
    return o, i


def cstr(b, o):
    e = b.find(b"\0", o)
    return b[o:e].decode("ascii", "replace")


def parse_rdef(body):
    cbn, cbo, rbn, rbo, target = struct.unpack_from("<IIIII", body, 0)
    vsz = 40 if (target & 0xFF00) >= 0x500 else 24
    cbs, res = {}, []
    names = []
    for c in range(cbn):
        no, vn, vo, size = struct.unpack_from("<IIII", body, cbo + 24 * c)
        vars_ = []
        for v in range(vn):
            vno, start, vsize = struct.unpack_from("<III", body, vo + vsz * v)
            vars_.append({"name": cstr(body, vno), "offset": start, "size": vsize})
        names.append((cstr(body, no), size, vars_))
    for r in range(rbn):
        no, typ, ret, dim, ns, bp, bc, fl = struct.unpack_from("<8I", body, rbo + 32 * r)
        res.append({"name": cstr(body, no), "type": typ, "slot": bp, "dim": dim})
    for nm, size, vars_ in names:
        slot = next((r["slot"] for r in res if r["type"] == 0 and r["name"] == nm), None)
        cbs[nm] = {"slot": slot, "size": size, "vars": vars_}
    return cbs, res


def parse_sig(body):
    n, _ = struct.unpack_from("<II", body, 0)
    out = []
    for k in range(n):
        f = struct.unpack_from("<6I", body, 8 + 24 * k)
        out.append({"semantic": cstr(body, f[0]), "index": f[1], "sv": f[2], "ctype": f[3],
                    "reg": f[4], "mask": f[5] & 0xF, "rw": (f[5] >> 8) & 0xF})
    return out


def lit_bits(v):
    return "%d" % (v - (1 << 32) if v & 0x80000000 else v)


class Translator:
    def __init__(self, stage, isgn, osgn, cbs, res):
        self.stage = stage
        self.isgn, self.osgn, self.cbs, self.res = isgn, osgn, cbs, res
        self.lines = []
        self.ind = 1
        self.ntemps = 0
        self.cbdecl = {}      # slot -> size
        self.texdim = {}      # t slot -> dim
        self.pairs = set()    # (t, s)
        self.icb = None
        self.inputs = set()
        self.outputs = set()
        self.sv_in = {}       # reg -> sv
        self.sv_out = {}

    # ---- operand rendering -------------------------------------------------
    def reg_name(self, o):
        t = o.type
        if t == 0:
            return "r%d" % o.idx[0][0]
        if t == 1:
            if len(o.idx) == 1 and o.idx[0][1] is None:
                return "v%d" % o.idx[0][0]
            raise ValueError("indexed input")
        if t == 2:
            return "o%d" % o.idx[0][0]
        if t == 8:
            slot = o.idx[0][0]
            return "cb%d[%s]" % (slot, self.index_expr(o.idx[1]))
        if t == 9:
            return "icb[%s]" % self.index_expr(o.idx[0])
        raise ValueError("operand type %d" % t)

    def index_expr(self, ix):
        base, sub = ix
        if sub is None:
            return str(base)
        e = "%s.%s" % (self.reg_name(sub), sub.comps[0])
        return "(%s + %d)" % (e, base) if base else e

    def src_bits(self, o, want):
        """ivec of len(want) components selected through the operand swizzle; want = dest comps."""
        n = len(want)
        if o.type == 4:
            vals = o.imm
            if len(vals) == 1:
                vals = vals * 4
            sel = [vals[C.index(c)] for c in want]
            if n == 1:
                return "int(%s)" % lit_bits(sel[0])
            return "ivec%d(%s)" % (n, ", ".join(lit_bits(v) for v in sel))
        base = self.reg_name(o)
        if o.mode == 2:
            sw = o.comps[0] * n
        elif o.mode == 1:
            sw = "".join(o.comps[C.index(c)] for c in want)
        else:
            sw = want  # mask mode on a source: identity
        return "%s.%s" % (base, sw)

    def src_f(self, o, want):
        e = "intBitsToFloat(%s)" % self.src_bits(o, want)
        if o.abs:
            e = "abs(%s)" % e
        if o.neg:
            e = "(-%s)" % e
        return e

    def src_i(self, o, want):
        e = self.src_bits(o, want)
        if o.abs:
            e = "abs(%s)" % e
        if o.neg:
            e = "(-%s)" % e
        return e

    def src_u(self, o, want):
        return "uvec%s(%s)" % (len(want) if len(want) > 1 else "", self.src_i(o, want)) if len(want) > 1 \
            else "uint(%s)" % self.src_i(o, want)

    def dest(self, o):
        return self.reg_name(o), o.comps if o.mode == 0 else "xyzw"

    def emit(self, s):
        self.lines.append("    " * self.ind + s)

    def assign_f(self, d, expr_fn, sat):
        name, m = self.dest(d)
        e = expr_fn(m)
        if sat:
            e = "clamp(%s, 0.0, 1.0)" % e
        self.emit("%s.%s = floatBitsToInt(%s);" % (name, m, e))

    def assign_i(self, d, expr_fn):
        name, m = self.dest(d)
        self.emit("%s.%s = %s;" % (name, m, expr_fn(m)))

    @staticmethod
    def vt(n):
        return "float" if n == 1 else "vec%d" % n

    @staticmethod
    def it(n):
        return "int" if n == 1 else "ivec%d" % n

    # ---- main loop ------------------------------------------------------------
    def run(self, code):
        tok = list(struct.unpack("<%dI" % (len(code) // 4), code))
        i = 2
        while i < len(tok):
            t = tok[i]
            op = t & 0x7FF
            ln = (t >> 24) & 0x7F
            if op == 53:
                ln = tok[i + 1]
                if (t >> 11) & 0x1FFFFF == 3:
                    self.icb = tok[i + 2:i + ln]
                i += max(ln, 2)
                continue
            if ln == 0:
                break
            name = OPS[op] if op < len(OPS) else "op%d" % op
            j = i + 1
            sat = bool(t & (1 << 13))
            nz = bool(t & (1 << 18))
            ext = t >> 31
            while ext:
                e = tok[j]; j += 1
                ext = e >> 31
            ops = []
            if name == "dcl_temps":
                self.ntemps = tok[j]
            elif name == "dcl_constantbuffer":
                o, _ = read_operand(tok, j)
                self.cbdecl[o.idx[0][0]] = o.idx[1][0]
            elif name == "dcl_resource":
                o, j2 = read_operand(tok, j)
                self.texdim[o.idx[0][0]] = (t >> 11) & 0x1F
            elif name in ("dcl_sampler", "dcl_global_flags", "dcl_index_range", "dcl_indexable_temp"):
                pass
            elif name.startswith("dcl_input") or name.startswith("dcl_output"):
                o, j2 = read_operand(tok, j)
                reg = o.idx[0][0] if o.idx else -1
                sv = tok[j2] if j2 < i + ln and name.endswith(("sgv", "siv")) else None
                if name.startswith("dcl_input"):
                    self.inputs.add(reg)
                    if sv is not None:
                        self.sv_in[reg] = sv
                else:
                    self.outputs.add(reg)
                    if sv is not None:
                        self.sv_out[reg] = sv
            else:
                while j < i + ln:
                    o, j = read_operand(tok, j)
                    ops.append(o)
                self.instr(name, ops, sat, nz, t)
            i += ln

    def instr(self, name, a, sat, nz, t):
        f, I = self.src_f, self.src_i
        if name in ("add", "mul", "div", "min", "max"):
            sym = {"add": "+", "mul": "*", "div": "/"}.get(name)
            if sym:
                self.assign_f(a[0], lambda m: "(%s %s %s)" % (f(a[1], m), sym, f(a[2], m)), sat)
            else:
                self.assign_f(a[0], lambda m: "%s(%s, %s)" % (name, f(a[1], m), f(a[2], m)), sat)
        elif name == "mad":
            self.assign_f(a[0], lambda m: "(%s * %s + %s)" % (f(a[1], m), f(a[2], m), f(a[3], m)), sat)
        elif name in ("dp2", "dp3", "dp4"):
            k = int(name[2])
            w = C[:k]
            name0, m = self.dest(a[0])
            e = "dot(%s, %s)" % (f(a[1], w), f(a[2], w))
            if sat:
                e = "clamp(%s, 0.0, 1.0)" % e
            self.emit("%s.%s = %s(floatBitsToInt(%s));" % (name0, m, self.it(len(m)) if len(m) > 1 else "", e)
                      if len(m) > 1 else "%s.%s = floatBitsToInt(%s);" % (name0, m, e))
        elif name in ("rsq", "sqrt", "log", "exp", "frc", "round_ne", "round_ni", "round_pi", "round_z"):
            fn = {"rsq": "inversesqrt", "sqrt": "sqrt", "log": "log2", "exp": "exp2", "frc": "fract",
                  "round_ne": "roundEven", "round_ni": "floor", "round_pi": "ceil", "round_z": "trunc"}[name]
            self.assign_f(a[0], lambda m: "%s(%s)" % (fn, f(a[1], m)), sat)
        elif name == "mov":
            if sat or a[1].neg or a[1].abs:
                self.assign_f(a[0], lambda m: f(a[1], m), sat)
            else:
                self.assign_i(a[0], lambda m: self.src_bits(a[1], m))
        elif name == "movc":
            self.assign_i(a[0], lambda m: self.sel(a[1], a[2], a[3], m))
            if sat:
                self.assign_f(a[0], lambda m: "intBitsToFloat(%s.%s)" % (self.reg_name(a[0]), m), True)
        elif name in ("eq", "ne", "lt", "ge"):
            fn = {"eq": "equal", "ne": "notEqual", "lt": "lessThan", "ge": "greaterThanEqual"}[name]
            op = {"eq": "==", "ne": "!=", "lt": "<", "ge": ">="}[name]
            self.assign_i(a[0], lambda m: self.cmp(fn, op, f(a[1], m), f(a[2], m), len(m)))
        elif name in ("ieq", "ine", "ilt", "ige", "ult", "uge"):
            fn = {"ieq": "equal", "ine": "notEqual", "ilt": "lessThan", "ige": "greaterThanEqual",
                  "ult": "lessThan", "uge": "greaterThanEqual"}[name]
            op = {"ieq": "==", "ine": "!=", "ilt": "<", "ige": ">=", "ult": "<", "uge": ">="}[name]
            g = self.src_u if name[0] == "u" else I
            self.assign_i(a[0], lambda m: self.cmp(fn, op, g(a[1], m), g(a[2], m), len(m)))
        elif name in ("and", "or", "xor"):
            sym = {"and": "&", "or": "|", "xor": "^"}[name]
            self.assign_i(a[0], lambda m: "(%s %s %s)" % (I(a[1], m), sym, I(a[2], m)))
        elif name == "not":
            self.assign_i(a[0], lambda m: "(~%s)" % I(a[1], m))
        elif name in ("iadd", "imax", "imin", "imul", "ineg"):
            if name == "iadd":
                self.assign_i(a[0], lambda m: "(%s + %s)" % (I(a[1], m), I(a[2], m)))
            elif name == "ineg":
                self.assign_i(a[0], lambda m: "(-%s)" % I(a[1], m))
            elif name == "imul":
                self.assign_i(a[1], lambda m: "(%s * %s)" % (I(a[2], m), I(a[3], m)))
            else:
                self.assign_i(a[0], lambda m: "%s(%s, %s)" % (name[1:], I(a[1], m), I(a[2], m)))
        elif name in ("ishl", "ishr", "ushr"):
            if name == "ushr":
                self.assign_i(a[0], lambda m: "%s(%s >> (%s & 31u))" % (
                    self.it(len(m)), self.src_u(a[1], m), self.src_u(a[2], m)))
            else:
                sym = "<<" if name == "ishl" else ">>"
                self.assign_i(a[0], lambda m: "(%s %s (%s & 31))" % (I(a[1], m), sym, I(a[2], m)))
        elif name == "ftoi":
            self.assign_i(a[0], lambda m: "%s(%s)" % (self.it(len(m)), f(a[1], m)))
        elif name == "ftou":
            self.assign_i(a[0], lambda m: "%s(%s(%s))" % (self.it(len(m)), "uint" if len(m) == 1 else "uvec%d" % len(m), f(a[1], m)))
        elif name == "itof":
            self.assign_f(a[0], lambda m: "%s(%s)" % (self.vt(len(m)), I(a[1], m)), sat)
        elif name == "utof":
            self.assign_f(a[0], lambda m: "%s(%s)" % (self.vt(len(m)), self.src_u(a[1], m)), sat)
        elif name in ("deriv_rtx", "deriv_rty"):
            fn = "dFdx(%s)" if name == "deriv_rtx" else "(-dFdy(%s))"
            self.assign_f(a[0], lambda m: fn % f(a[1], m), sat)
        elif name == "sincos":
            if a[0].type != 13:
                self.assign_f(a[0], lambda m: "sin(%s)" % f(a[2], m), sat)
            if a[1].type != 13:
                self.assign_f(a[1], lambda m: "cos(%s)" % f(a[2], m), sat)
        elif name in ("sample", "sample_l", "sample_d", "sample_b", "sample_c", "sample_c_lz"):
            self.sample(name, a, sat)
        elif name == "ld":
            tslot = a[2].idx[0][0]
            dim = self.texdim.get(tslot, 3)
            nc = {3: 2, 5: 3, 8: 3}.get(dim, 2)
            self.pairs.add((tslot, -1))
            tn = "t%d_s-1" % tslot
            uv = I(a[1], C[:nc])
            lod = I(a[1], "w")
            nm, m = self.dest(a[0])
            sw = "".join(a[2].comps[C.index(c)] for c in m) if a[2].mode == 1 else m
            self.emit("%s.%s = floatBitsToInt(texelFetch(%s, %s, %s).%s);" % (nm, m, self.tname(tslot, -1), uv, lod, sw))
        elif name == "resinfo":
            tslot = a[2].idx[0][0]
            self.pairs.add((tslot, -1))
            nm, m = self.dest(a[0])
            self.emit("{ ivec2 sz = textureSize(%s, %s); %s.%s = floatBitsToInt(vec4(vec2(sz), 1.0, float(textureQueryLevels(%s)))).%s; }"
                      % (self.tname(tslot, -1), I(a[1], "x"), nm, m, self.tname(tslot, -1), m))
        elif name == "discard":
            self.emit("if ((%s != 0) == %s) discard;" % (I(a[0], "x"), "true" if nz else "false"))
        elif name == "if":
            self.emit("if ((%s != 0) == %s) {" % (I(a[0], "x"), "true" if nz else "false"))
            self.ind += 1
        elif name == "else":
            self.ind -= 1
            self.emit("} else {")
            self.ind += 1
        elif name in ("endif", "endloop"):
            self.ind -= 1
            self.emit("}")
        elif name == "loop":
            self.emit("for (;;) {")
            self.ind += 1
        elif name == "break":
            self.emit("break;")
        elif name == "breakc":
            self.emit("if ((%s != 0) == %s) break;" % (I(a[0], "x"), "true" if nz else "false"))
        elif name == "continue":
            self.emit("continue;")
        elif name == "continuec":
            self.emit("if ((%s != 0) == %s) continue;" % (I(a[0], "x"), "true" if nz else "false"))
        elif name == "ret":
            self.emit("finish(); return;")
        elif name == "retc":
            self.emit("if ((%s != 0) == %s) { finish(); return; }" % (I(a[0], "x"), "true" if nz else "false"))
        elif name == "nop":
            pass
        else:
            raise ValueError("unsupported instruction %s" % name)

    def sel(self, c, x, y, m):
        n = len(m)
        cond = "notEqual(%s, %s(0))" % (self.src_i(c, m), self.it(n)) if n > 1 else "(%s != 0)" % self.src_i(c, m)
        if n == 1:
            return "(%s ? %s : %s)" % (cond, self.src_i(x, m), self.src_i(y, m))
        return "isel(%s, %s, %s)" % (cond, self.src_i(x, m), self.src_i(y, m))

    def cmp(self, fn, op, x, y, n):
        if n == 1:
            return "((%s %s %s) ? -1 : 0)" % (x, op, y)
        return "isel(%s(%s, %s), %s(-1), %s(0))" % (fn, x, y, self.it(n), self.it(n))

    def tname(self, t, s):
        return "t%d_s%s" % (t, s if s >= 0 else "x")

    def sample(self, name, a, sat):
        d, coord, tex, smp = a[0], a[1], a[2], a[3]
        tslot, sslot = tex.idx[0][0], smp.idx[0][0]
        dim = self.texdim.get(tslot, 3)
        nc = {2: 1, 3: 2, 5: 3, 6: 3, 8: 3}.get(dim, 2)
        self.pairs.add((tslot, sslot))
        tn = self.tname(tslot, sslot)
        uv = self.src_f(coord, C[:nc])
        nm, m = self.dest(d)
        sw = "".join(tex.comps[C.index(c)] for c in m) if tex.mode == 1 else m
        if name == "sample":
            e = "texture(%s, %s)" % (tn, uv)
        elif name == "sample_l":
            e = "textureLod(%s, %s, %s)" % (tn, uv, self.src_f(a[4], "x"))
        elif name == "sample_b":
            e = "texture(%s, %s, %s)" % (tn, uv, self.src_f(a[4], "x"))
        elif name == "sample_d":
            e = "textureGrad(%s, %s, %s, %s)" % (tn, uv, self.src_f(a[4], C[:nc]), self.src_f(a[5], C[:nc]))
        else:
            raise ValueError("compare sampling not supported")
        e = "%s.%s" % (e, sw)
        if sat:
            e = "clamp(%s, 0.0, 1.0)" % e
        self.emit("%s.%s = floatBitsToInt(%s);" % (nm, m, e))

    # ---- assembly -------------------------------------------------------------
    def source(self):
        st = self.stage
        out = ["#version 430 core", "// generated by dxbc_to_glsl.py from the game's own shader bytecode",
               "ivec2 isel(bvec2 c, ivec2 a, ivec2 b) { return ivec2(c.x ? a.x : b.x, c.y ? a.y : b.y); }",
               "ivec3 isel(bvec3 c, ivec3 a, ivec3 b) { return ivec3(isel(c.xy, a.xy, b.xy), c.z ? a.z : b.z); }",
               "ivec4 isel(bvec4 c, ivec4 a, ivec4 b) { return ivec4(isel(c.xyz, a.xyz, b.xyz), c.w ? a.w : b.w); }"]
        rdef_size = {c["slot"]: c["size"] for c in self.cbs.values() if c["slot"] is not None}
        for slot, size in sorted(self.cbdecl.items()):
            # full RDEF size so the same block matches in VS and PS (GL requires identical blocks)
            regs = max(size, (rdef_size.get(slot, 0) + 15) // 16, 1)
            out.append("layout(std140, binding = %d) uniform CB%d { ivec4 cb%d[%d]; };" % (slot, slot, slot, regs))
        if self.icb is not None:
            vals = self.icb
            n = len(vals) // 4
            out.append("const ivec4 icb[%d] = ivec4[](%s);" % (n, ", ".join(
                "ivec4(%s)" % ", ".join(lit_bits(v) for v in vals[4 * k:4 * k + 4]) for k in range(n))))
        samp = {2: "sampler1D", 3: "sampler2D", 5: "sampler3D", 6: "samplerCube", 8: "sampler2DArray"}
        for tslot, sslot in sorted(self.pairs):
            dim = self.texdim.get(tslot, 3)
            out.append("uniform %s %s;" % (samp.get(dim, "sampler2D"), self.tname(tslot, sslot)))
        # inputs
        if st == "vs":
            for e in self.isgn:
                if e["sv"]:
                    continue
                ty = "ivec4" if e["ctype"] in (1, 2) else "vec4"
                out.append("in %s a_%s%d;" % (ty, e["semantic"], e["index"]))
            for e in self.osgn:
                if e["sv"] == 1:
                    continue
                out.append("out vec4 %s%d;" % (e["semantic"], e["index"]))
        else:
            for e in self.isgn:
                if e["sv"] == 1:
                    continue
                if e["sv"]:
                    continue
                out.append("in vec4 %s%d;" % (e["semantic"], e["index"]))
            out.append("uniform vec2 uScreenSize;")
            for e in self.osgn:
                if e["semantic"] == "SV_Target" and e["index"] == 0:
                    out.append("layout(location = 0) out vec4 fragColor;")
        regs = ["r%d" % k for k in range(self.ntemps)]
        ins = sorted(self.inputs | {e["reg"] for e in self.isgn})
        outs = sorted(self.outputs | {e["reg"] for e in self.osgn})
        out.append("ivec4 " + ", ".join(["%s = ivec4(0)" % r for r in regs] +
                                        ["v%d = ivec4(0)" % k for k in ins if k >= 0] +
                                        ["o%d = ivec4(0)" % k for k in outs if k >= 0]) + ";")
        # finish(): outputs
        fin = ["void finish() {"]
        if st == "vs":
            for e in self.osgn:
                comps = "".join(C[k] for k in range(4) if e["mask"] & (1 << k))
                if e["sv"] == 1:
                    fin.append("    vec4 p = intBitsToFloat(o%d);" % e["reg"])
                    fin.append("    gl_Position = vec4(p.x, p.y, p.z * 2.0 - p.w, p.w);")
                else:
                    pad = ", ".join(["intBitsToFloat(o%d.%s)" % (e["reg"], comps)] + ["0.0"] * (4 - len(comps)))
                    fin.append("    %s%d = vec4(%s);" % (e["semantic"], e["index"], pad))
        else:
            for e in self.osgn:
                if e["semantic"] == "SV_Target" and e["index"] == 0:
                    fin.append("    fragColor = intBitsToFloat(o%d);" % e["reg"])
        fin.append("}")
        out += fin
        out.append("void main() {")
        if st == "vs":
            for e in self.isgn:
                comps = "".join(C[k] for k in range(4) if e["mask"] & (1 << k))
                if e["sv"] == 6:  # vertex id
                    out.append("    v%d.%s = ivec%d(gl_VertexID);" % (e["reg"], comps, len(comps)) if len(comps) > 1
                               else "    v%d.%s = gl_VertexID;" % (e["reg"], comps))
                elif e["sv"] == 8:
                    out.append("    v%d.%s = gl_InstanceID;" % (e["reg"], comps))
                elif e["ctype"] in (1, 2):
                    out.append("    v%d.%s = a_%s%d.%s;" % (e["reg"], comps, e["semantic"], e["index"], comps))
                else:
                    out.append("    v%d.%s = floatBitsToInt(a_%s%d.%s);" % (e["reg"], comps, e["semantic"], e["index"], comps))
        else:
            for e in self.isgn:
                comps = "".join(C[k] for k in range(4) if e["mask"] & (1 << k))
                if e["sv"] == 1:
                    out.append("    v%d = floatBitsToInt(vec4(gl_FragCoord.x, uScreenSize.y - gl_FragCoord.y, gl_FragCoord.z, 1.0 / gl_FragCoord.w));" % e["reg"])
                elif e["sv"] == 9:
                    out.append("    v%d.%s = gl_FrontFacing ? -1 : 0;" % (e["reg"], comps))
                elif e["sv"]:
                    continue
                else:
                    src = C[:len(comps)]
                    out.append("    v%d.%s = floatBitsToInt(%s%d.%s);" % (e["reg"], comps, e["semantic"], e["index"], src))
        out += self.lines
        out.append("    finish();")
        out.append("}")
        return "\n".join(out) + "\n"


def translate(path):
    b = open(path, "rb").read()
    n = struct.unpack_from("<I", b, 28)[0]
    chunks = {}
    for c in range(n):
        co = struct.unpack_from("<I", b, 32 + 4 * c)[0]
        tag = b[co:co + 4].decode("ascii", "replace")
        ln = struct.unpack_from("<I", b, co + 4)[0]
        chunks[tag] = b[co + 8:co + 8 + ln]
    cbs, res = parse_rdef(chunks["RDEF"]) if "RDEF" in chunks else ({}, [])
    isgn = parse_sig(chunks["ISGN"]) if "ISGN" in chunks else []
    osgn = parse_sig(chunks["OSGN"]) if "OSGN" in chunks else []
    code = chunks.get("SHDR") or chunks.get("SHEX")
    ver = struct.unpack_from("<I", code, 0)[0]
    stage = {0: "ps", 1: "vs"}.get((ver >> 16) & 0xFFFF, "other")
    if stage == "other":
        raise ValueError("not a vs/ps")
    tr = Translator(stage, isgn, osgn, cbs, res)
    tr.run(code)
    meta = {"stage": stage, "inputs": isgn, "outputs": osgn, "cbuffers": cbs,
            "resources": res, "samplers": sorted([list(p) for p in tr.pairs])}
    return tr.source(), meta


def main():
    if len(sys.argv) < 3:
        print(__doc__); return
    src, dst = sys.argv[1], sys.argv[2]
    os.makedirs(dst, exist_ok=True)
    ok = bad = 0
    for fn in sorted(os.listdir(src)):
        if not fn.endswith(".dxbc"):
            continue
        base = fn[:-5]
        try:
            glsl, meta = translate(os.path.join(src, fn))
        except Exception as exc:  # noqa: BLE001 - report and continue
            print("%s: %s" % (fn, exc)); bad += 1
            continue
        open(os.path.join(dst, base + ".glsl"), "w").write(glsl)
        json.dump(meta, open(os.path.join(dst, base + ".json"), "w"), indent=1)
        ok += 1
    print("%d translated, %d failed -> %s" % (ok, bad, dst))


if __name__ == "__main__":
    main()
