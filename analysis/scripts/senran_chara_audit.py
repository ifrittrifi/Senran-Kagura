#!/usr/bin/env python3
"""SENRAN KAGURA Burst Re:Newal (PC) - automatic character audit.

Checks every playable character the same way the Switch viewer composes it and
reports problems, so characters do not have to be inspected one by one.

Per character (plNN):
  files    face / hair / costume / motion / vis CAT found (incl. odd file names)
  costume  clothing states and body sizes present, placeholder textures and
           whether a real copy exists (Playable face CAT, Costume/Bura)
  face     draw groups vs the ct_face_defa vis table, iris tags (UNI/NNJ)
  skeleton body bones, head bone, face/hair attach bone
  motion   default motion (ntrl00): body bones animated, rotation key wraps,
           posed height at frame 0 (T-pose / exploded mesh detection)

Pure Python (no numpy). Usage (Termux):
  python senran_chara_audit.py "<...>/GameData" [pl00 pl09 ...] > audit.txt
"""
import math
import os
import struct
import sys

# ------------------------------------------------------------------ CAT
def u32(b, o): return struct.unpack_from("<I", b, o)[0]
def u64(b, o): return struct.unpack_from("<Q", b, o)[0]


def node(d, st, sz):
    if sz < 0x20 or st + 8 > len(d): return None
    kind, cnt = u32(d, st), u32(d, st + 4)
    if kind > 1 or cnt == 0 or cnt > 65536: return None
    pos = 0xC if kind else 0x14
    need = 8 * cnt
    if pos + need > sz: return None
    prev, last, kids = pos + need, 0, []
    for i in range(cnt):
        o, s = u32(d, st + pos + 4 * i), u32(d, st + pos + 4 * (cnt + i))
        if o == 0 and s == 0: kids.append((0, 0)); continue
        if o < prev or o + s > sz or s == 0: return None
        prev = last = o + s
        kids.append((o, s))
    if sz - last > 0x100: return None
    return kids


def names_of(txt):
    out = []
    for part in txt.split(b","):
        p = part.strip(b"\r\n\0 ")
        if p: out.append(p.decode("latin1"))
    return out


def leaves(d):
    """[(magic, off, size, name)] in file order; names from name-list children."""
    out = []

    def walk(st, sz, depth, nm):
        k = node(d, st, sz) if depth < 10 else None
        if k is None:
            out.append((d[st:st + 4], st, sz, nm)); return
        names, first = [], 0
        if k and k[0][1] and k[0][1] < 0x100000:
            m = d[st + k[0][0]:st + k[0][0] + 4]
            if m not in (b"tmd0", b"tmo1", b"GNF ", b"DDS ") and node(d, st + k[0][0], k[0][1]) is None:
                t = d[st + k[0][0]:st + k[0][0] + k[0][1]]
                if b"," in t and t[:4] != b"\x00\x00\x00\x00":
                    names, first = names_of(t), 1
        for i in range(first, len(k)):
            o, s = k[i]
            if not s: continue
            n2 = names[i - 1] if first and i - 1 < len(names) else nm
            walk(st + o, s, depth + 1, n2)
    walk(0, len(d), 0, "")
    return out


def tex_names(d):
    """{texture name: max pixels} from DDS / GNF bundles with name lists."""
    res = {}

    def walk(st, sz, depth):
        k = node(d, st, sz) if depth < 10 else None
        if k is None: return
        if k and k[0][1] and k[0][1] < 0x10000 and node(d, st + k[0][0], k[0][1]) is None:
            nm = names_of(d[st + k[0][0]:st + k[0][0] + k[0][1]])
            for o, s in k[1:]:
                if not s: continue
                b = st + o
                if d[b:b + 4] == b"GNF ":
                    cnt = d[b + 9]
                    for i in range(min(cnt, len(nm))):
                        dw2 = u32(d, b + 0x10 + 32 * i + 8)
                        w, h = (dw2 & 0x3FFF) + 1, ((dw2 >> 14) & 0x3FFF) + 1
                        res[nm[i]] = max(res.get(nm[i], 0), w * h)
                else:  # bundle of DDS
                    hdr, cnt = u32(d, b), u32(d, b + 4)
                    if hdr == 0xC + 4 * cnt and cnt <= len(nm):
                        for i in range(cnt):
                            e = b + hdr + u32(d, b + 0xC + 4 * i)
                            if d[e:e + 4] == b"DDS ":
                                h, w = u32(d, e + 12), u32(d, e + 16)
                                res[nm[i]] = max(res.get(nm[i], 0), w * h)
        for o, s in k:
            if s: walk(st + o, s, depth + 1)
    walk(0, len(d), 0)
    return res


# ------------------------------------------------------------------ tmd0
class Model:
    def __init__(self, d, off, size):
        b = d[off:off + size]
        self.b = b
        q = struct.unpack_from("<16Q", b, 0x28)
        self.mask = struct.unpack_from("<H", b, 6)[0]
        nvtx = u32(b, 0xDC); vb = q[13]
        self.nvtx, self.vb = nvtx, vb
        self.stride = (len(b) - vb) // nvtx if nvtx else 0
        # groups + tags
        ngrp, sto = u32(b, 0xA8), q[6]
        self.tags = []
        for g in range(ngrp):
            so = u32(b, q[0] + 56 * g + 40)
            e = b.find(b"\0", sto + so)
            self.tags.append(b[sto + so:e].decode("latin1") if so < u32(b, 0xC0) else "")
        # skeleton
        nslot = u32(b, 0xD8)
        s = (q[12] + 12 * nslot + 15) & ~15
        n = 0
        while s + 64 * (n + 1) <= vb:
            m = struct.unpack_from("<16f", b, s + 64 * n)
            if abs(m[3]) > 1e-4 or abs(m[7]) > 1e-4 or abs(m[11]) > 1e-4 or abs(m[15] - 1) > 1e-4: break
            n += 1
        self.inv = [struct.unpack_from("<16f", b, s + 64 * i) for i in range(n)]
        bo = s + 64 * n
        self.bones = [struct.unpack_from("<I3fiI", b, bo + 24 * i) for i in range(n)] if self.mask & 0x400 else []
        if not self.bones: self.inv = []

    def states(self):
        st, sz = set(), set()
        for t in self.tags:
            for k in t.split():
                if k in ("NTRL", "BRK0", "BRK1", "BRK2", "BRK3", "BRKS"): st.add(k)
                if k in ("BAKU", "HIN"): sz.add(k)
        return st, sz

    def sample_verts(self, step):
        out = []
        for i in range(0, self.nvtx, step):
            o = self.vb + i * self.stride
            p = struct.unpack_from("<3f", self.b, o)
            w = self.b[o + 12:o + 16]; ix = self.b[o + 16:o + 20]
            out.append((p, w, ix))
        return out


# ------------------------------------------------------------------ tmo1
class Anim:
    def __init__(self, t):
        self.t = t
        self.div = struct.unpack_from("<f", t, 0xC)[0] or 1000.0
        info = u64(t, 0x18)
        self.frames, nb = struct.unpack_from("<HH", t, info)
        self.hashes = list(struct.unpack_from("<%dI" % nb, t, u64(t, 0x38)))
        self.by = {h: i for i, h in enumerate(self.hashes)}
        self.ct, self.ko = u64(t, 0x48), u64(t, 0x58)

    def keys(self, i, c):
        s, _, cnt, _ = struct.unpack_from("<4I", self.t, self.ct + 16 * (i * 9 + c))
        return [struct.unpack_from("<Hh", self.t, self.ko + 4 * (s + k)) for k in range(cnt)]

    def wraps(self):
        n = 0
        for i in range(len(self.hashes)):
            for c in (3, 4, 5):
                v = [k[1] for k in self.keys(i, c)]
                n += sum(1 for a, b in zip(v, v[1:]) if abs(b - a) > 32768)
        return n

    def local(self, h, bt, fr=0):
        T = list(bt); r = [0.0] * 3; S = [1.0] * 3
        if h in self.by:
            i = self.by[h]
            for c in range(9):
                ks = self.keys(i, c)
                if not ks: continue
                v = ks[0][1]
                for f, val in ks:
                    if f <= fr: v = val
                if c < 3: T[c] += v / self.div
                elif c < 6: r[c - 3] = v * 2 * math.pi / 65535
                else: S[c - 6] = v / 100.0
        cx, sx, cy, sy, cz, sz = math.cos(r[0]), math.sin(r[0]), math.cos(r[1]), math.sin(r[1]), math.cos(r[2]), math.sin(r[2])
        R = [[cz * cy, cz * sy * sx - sz * cx, cz * sy * cx + sz * sx],
             [sz * cy, sz * sy * sx + cz * cx, sz * sy * cx - cz * sx],
             [-sy, cy * sx, cy * cx]]
        return [[R[i][0] * S[0], R[i][1] * S[1], R[i][2] * S[2], T[i]] for i in range(3)] + [[0, 0, 0, 1]]


def mm(a, b): return [[sum(a[i][k] * b[k][j] for k in range(4)) for j in range(4)] for i in range(4)]
def colmajor(m16): return [[m16[c * 4 + r] for c in range(4)] for r in range(4)]


def posed_height(model, anim, fr=0, step=40):
    G = []
    for (h, x, y, z, p, _) in model.bones:
        L = anim.local(h, (x, y, z), fr) if anim else [[1, 0, 0, x], [0, 1, 0, y], [0, 0, 1, z], [0, 0, 0, 1]]
        G.append(mm(G[p], L) if 0 <= p < len(G) else L)
    K = [mm(g, colmajor(ib)) for g, ib in zip(G, model.inv)]
    ys = []
    for p, w, ix in model.sample_verts(step):
        ws = sum(w) or 1
        y = 0.0
        for j in range(4):
            if not w[j] or ix[j] >= len(K): continue
            m = K[ix[j]]
            y += w[j] / ws * (m[1][0] * p[0] + m[1][1] * p[1] + m[1][2] * p[2] + m[1][3])
        ys.append(y)
    return (min(ys), max(ys)) if ys else (0, 0)


# ------------------------------------------------------------------ helpers
def first_h(folder):
    try:
        for f in sorted(os.listdir(folder)):
            if f.endswith("_H.cat"): return os.path.join(folder, f)
    except OSError:
        pass
    return None


def read(p):
    with open(p, "rb") as f: return f.read()


def models(d):
    return [Model(d, o, s) for m, o, s, n in leaves(d) if m == b"tmd0"]


def bone_hash(s):
    c = len(s)
    for ch in s.encode():
        c ^= ch
        for _ in range(8): c = (c >> 1) ^ 0xEDB88320 if c & 1 else c >> 1
    return c


HEAD = bone_hash("head")
COST = ["Ninja", "Uniform", "FreeCos", "NrskCos", "Bura", "Swim"]


def audit(root, pid, out):
    M = os.path.join(root, "Model")
    probs = []
    face_p = first_h(os.path.join(M, "Playable", "pl%s_00" % pid))
    if not face_p: return None
    hair_p = first_h(os.path.join(M, "Playable", "hr%s" % pid))
    body_p, ctype = None, None
    for t in COST:
        p = os.path.join(M, "Costume", t, "%s_00_H.cat" % pid)
        if os.path.exists(p): body_p, ctype = p, t; break
    act = os.path.join(root, "Motion", "Player", "pl%s_act.cat" % pid)
    own_act = os.path.exists(act)
    if not own_act: act = os.path.join(root, "Motion", "Player", "pl00_act.cat")
    vis = os.path.join(root, "Motion", "Player", "pl%s_act_vis.cat" % pid)
    line = ["pl%s" % pid]
    if os.path.basename(face_p) != "pl%s_00_H.cat" % pid: line.append("face=" + os.path.basename(face_p))
    if not hair_p: probs.append("no hair CAT")
    elif os.path.basename(hair_p) != "hr%s_H.cat" % pid: line.append("hair=" + os.path.basename(hair_p))
    if not body_p:
        probs.append("NO COSTUME in any Model/Costume/* (skipped by viewer)")
        out.append("  ".join(line) + "\n   ! " + "\n   ! ".join(probs)); return probs
    line.append("costume=" + ctype)
    if not own_act: line.append("motion=pl00 (fallback)")

    fd = read(face_p); bd = read(body_p)
    fm, bm = models(fd), models(bd)
    if not bm: probs.append("costume has no tmd0"); out.append("  ".join(line)); return probs
    body = max(bm, key=lambda m: len(m.bones))
    st, sz = body.states()
    line.append("states=" + ",".join(sorted(st)) + " sizes=" + (",".join(sorted(sz)) or "-"))
    if st and "BRK0" not in st: probs.append("no BRK0 state (viewer falls back to %s)" % ("NTRL" if "NTRL" in st else sorted(st)[0]))
    if sz and "BAKU" not in sz: probs.append("no BAKU size (falls back to HIN)")

    # placeholders (<= 4x4) and a real copy
    tex = tex_names(bd)
    pool = dict(tex_names(fd))
    bura = os.path.join(M, "Costume", "Bura", "00_00_H.cat")
    if os.path.exists(bura):
        for k, v in tex_names(read(bura)).items(): pool[k] = max(pool.get(k, 0), v)
    for n, px in sorted(tex.items()):
        if px <= 16 and pool.get(n, 0) <= 16:
            probs.append("placeholder texture %s has no real copy" % n)

    # face groups vs vis
    if fm:
        face = fm[0]
        ng = len(face.tags)
        parts = None
        if os.path.exists(vis):
            vd = read(vis)
            for m, o, s, n in leaves(vd):
                if "ct_face_defa" in n and s >= 16:
                    parts = u32(vd, o + 4); break
        extra = [face.tags[g] for g in range(parts or 0, ng)] if parts is not None else []
        line.append("face groups=%d vis=%s" % (ng, parts))
        if parts is None: probs.append("no ct_face_defa vis entry (default groups 0-1)")
        elif parts < ng:
            unk = [t for t in extra if not any(k in t for k in ("UNI", "NNJ"))]
            if unk: probs.append("face groups beyond vis table with unknown tags: %s" % unk)
        bidx = {b[0]: i for i, b in enumerate(body.bones)}
        votes = {}
        for b in face.bones:
            if b[0] in bidx and body.bones[bidx[b[0]]][4] >= 0:
                p = body.bones[bidx[b[0]]][4]; votes[p] = votes.get(p, 0) + 1
        att = max(votes, key=votes.get) if votes else None
        if att is None or body.bones[att][0] != HEAD:
            probs.append("face attaches to bone %s, not head" % att)

    # motion
    if os.path.exists(act):
        ad = read(act)
        ntrl = None; total = 0; wraps = 0
        for m, o, s, n in leaves(ad):
            if m != b"tmo1": continue
            total += 1
            if ntrl is None and "ntrl00" in n and "_sin" not in n:
                ntrl = (n, Anim(ad[o:o + s]))
        if ntrl is None:
            for m, o, s, n in leaves(ad):
                if m == b"tmo1" and s > 0x80: ntrl = (n, Anim(ad[o:o + s])); break
        if ntrl:
            name, an = ntrl
            cov = sum(1 for b in body.bones if b[0] in an.by)
            wraps = an.wraps()
            line.append("motion %s: %d/%d body bones" % (name, cov, len(body.bones)))
            if cov < 0.5 * len(body.bones): probs.append("default motion animates only %d/%d body bones (T-pose)" % (cov, len(body.bones)))
            lo, hi = posed_height(body, an)
            b0, b1 = posed_height(body, None)
            line.append("height bind %.2f posed %.2f" % (b1 - b0, hi - lo))
            if hi - lo > 2.5 or hi - lo < 0.6: probs.append("posed height %.2f m (exploded / collapsed)" % (hi - lo))
        else:
            probs.append("motion CAT has no tmo1")
    else:
        probs.append("no motion CAT (T-pose)")
    out.append("  ".join(line) + ("\n   ! " + "\n   ! ".join(probs) if probs else "\n   ok"))
    return probs


def main():
    if len(sys.argv) < 2:
        print(__doc__); return
    root = sys.argv[1].rstrip("/")
    ids = [a[2:] for a in sys.argv[2:]] or ["%02d" % i for i in range(70)]
    out, bad = [], 0
    for pid in ids:
        try:
            p = audit(root, pid, out)
        except Exception as e:  # keep going
            out.append("pl%s  ERROR %r" % (pid, e)); p = ["error"]
        if p: bad += 1
        print(out[-1] if out else "", flush=True)
    print("\n%d characters with findings" % bad)


if __name__ == "__main__":
    main()
