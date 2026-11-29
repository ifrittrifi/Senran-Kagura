#!/usr/bin/env python3
"""SENRAN KAGURA Burst Re:Newal (PC) - stage material / animation audit.

For every Model/Field/*.cat lists each material (shader tag) with its texture
names and parameters, the per-model tmo1 node animation, and which ones the
Switch viewer does not animate yet. Used to implement water / flow / fire /
sky movement for all stages at once instead of testing stage by stage.

Pure Python. Usage (Termux):
  python senran_stage_audit.py "<...>/GameData" > stage_audit.txt
"""
import os
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from senran_chara_audit import leaves, node, names_of, u32, u64  # noqa: E402

HANDLED = {"MTA": "flow", "WTR": "water", "VFG": "add", "LMB": "add", "LMP": "add", "AD": "add",
           "SUN": "add", "BG": "lightmap", "MT": "blend"}


def handled(tag):
    for k, v in HANDLED.items():
        if tag.startswith(k): return v
    return "-"


def tex_name_lists(d):
    """name lists of texture bundles in file order (one per model)."""
    out = []

    def walk(st, sz, depth):
        k = node(d, st, sz) if depth < 10 else None
        if k is None: return
        if k and k[0][1] and k[0][1] < 0x10000 and node(d, st + k[0][0], k[0][1]) is None:
            if len(k) >= 2 and k[1][1]:
                b = st + k[1][0]
                if d[b:b + 4] == b"GNF " or u32(d, b) == 0xC + 4 * u32(d, b + 4):
                    out.append(names_of(d[st + k[0][0]:st + k[0][0] + k[0][1]]))
                    return
        for o, s in k:
            if s: walk(st + o, s, depth + 1)
    walk(0, len(d), 0)
    return out


def materials(b):
    q = struct.unpack_from("<16Q", b, 0x28)
    mo, mc, po, so, to = q[4], u32(b, 0xB8), q[5], q[12], q[10]
    out = []
    for i in range(mc):
        r = mo + 20 * i
        tag = b[r + 4:r + 8].decode("latin1", "replace")
        ss, sc, ps, pc = struct.unpack_from("<HHHH", b, r + 8)
        slots = [u32(b, so + 12 * (ss + k) + 4) & 0xFFFF for k in range(sc)]
        prm = []
        for k in range(pc):
            pid = u32(b, po + 8 * (ps + k))
            raw = u32(b, po + 8 * (ps + k) + 4)
            f = struct.unpack_from("<f", b, po + 8 * (ps + k) + 4)[0]
            prm.append("%s%s" % ("#%d:" % pid if pid else "", ("i%d" % raw) if pid == 9001 else ("%.3g" % f)))
        out.append((tag, slots, prm))
    return out


def main():
    if len(sys.argv) < 2:
        print(__doc__); return
    root = sys.argv[1].rstrip("/")
    fld = os.path.join(root, "Model", "Field")
    todo = {}
    for fn in sorted(os.listdir(fld)):
        if not fn.endswith(".cat"): continue
        d = open(os.path.join(fld, fn), "rb").read()
        lv = leaves(d)
        meshes = [(o, s, n) for m, o, s, n in lv if m == b"tmd0"]
        tmos = [(o, s, n) for m, o, s, n in lv if m == b"tmo1"]
        tnames = tex_name_lists(d)
        print("== %s  models=%d tmo1=%d" % (fn, len(meshes), len(tmos)))
        for i, (o, s, n) in enumerate(meshes):
            b = d[o:o + s]
            names = tnames[i] if i < len(tnames) else []
            anim = ""
            if i < len(tmos) and tmos[i][1] > 0x80:
                t = d[tmos[i][0]:tmos[i][0] + tmos[i][1]]
                fr, nb = struct.unpack_from("<HH", t, u64(t, 0x18))
                anim = "  NODEANIM %d frames %d bones%s" % (fr, nb, "" if struct.unpack_from("<H", b, 6)[0] & 0x400 else " (model NOT skinned)")
            print("  [%d] %s%s" % (i, n, anim))
            seen = set()
            for tag, slots, prm in materials(b):
                key = (tag, tuple(slots), tuple(prm))
                if key in seen: continue
                seen.add(key)
                tn = [names[k] if k < len(names) else "#%d" % k for k in slots]
                h = handled(tag)
                print("     %-4s %-8s tex=%s  p=%s" % (tag, h, ",".join(tn), " ".join(prm)))
                if h in ("-", "lightmap", "blend"):
                    low = " ".join(tn).lower()
                    if any(w in low for w in ("mizu", "water", "taki", "flow", "lava", "yogan", "fire", "hono",
                                              "smoke", "kemuri", "cloud", "kumo", "wave", "nami", "river", "kawa")):
                        todo.setdefault(tag, []).append("%s[%d] %s" % (fn, i, ",".join(tn)))
            if anim:
                todo.setdefault("NODEANIM", []).append("%s[%d]%s" % (fn, i, anim))
    print("\n== candidates not animated by the viewer (by texture name) ==")
    for k, v in sorted(todo.items()):
        print(k, len(v))
        for x in v: print("   ", x)


if __name__ == "__main__":
    main()
