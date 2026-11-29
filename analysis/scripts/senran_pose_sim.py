#!/usr/bin/env python3
"""Pose simulator with the same math as the Switch viewer (0.8.8, step-sampled keys,
layers X/X_hd/X_hr/X_wpNN, face/hair rooted at the body head bone 0x09D5BED7).
Reports per-bone A->B->A spikes over every base motion.
usage: senran_pose_sim.py BODY.cat FACE.cat HAIR.cat ACT.cat [CMN_ACT.cat] [prefix]"""
import struct, math, re, sys, collections
import numpy as np

def node(d, st, sz):
    if sz < 0x20: return None
    kind, cnt = struct.unpack_from('<II', d, st)
    if kind > 1 or cnt == 0 or cnt > 65536: return None
    pos = 0x0c if kind else 0x14
    if pos + 8 * cnt > sz: return None
    offs = struct.unpack_from('<%dI' % cnt, d, st + pos); sizes = struct.unpack_from('<%dI' % cnt, d, st + pos + 4 * cnt)
    prev = pos + 8 * cnt; last = 0; kids = []
    for o, s in zip(offs, sizes):
        if o == 0 and s == 0: kids.append((0, 0)); continue
        if o < prev or o + s > sz or s == 0: return None
        prev = last = o + s; kids.append((o, s))
    if sz - last > 0x100: return None
    return kids

def tmd_bones(path):
    d = open(path, 'rb').read(); i = d.find(b'tmd0'); h = d[i:]
    assert struct.unpack_from('<H', h, 6)[0] & 0x2000
    rec, = struct.unpack_from('<Q', h, 0xf8); n = struct.unpack_from('<I', h, 0x10c)[0]
    return [struct.unpack_from('<I3fi', h, rec + 24 * k) for k in range(n)]

def anims(path):
    d = open(path, 'rb').read(); names = []; leaves = []
    def w(st, sz, depth):
        k = node(d, st, sz) if depth < 8 else None
        if k is not None:
            for i, (o, s) in enumerate(k):
                if not s: continue
                if i == 0 and d[st+o:st+o+4] != b'tmo1' and s < 0x100000 and node(d, st+o, s) is None:
                    txt = d[st+o:st+o+s].split(b'\0')[0].decode('latin1')
                    names[:] = [x.strip() for x in txt.split(',')][:-1]
                    continue
                w(st + o, s, depth + 1)
            return
        if sz >= 0x60 and d[st:st+4] == b'tmo1': leaves.append(st)
    w(0, len(d), 0)
    return {names[i]: parse(d, st) for i, st in enumerate(leaves)}

def parse(d, st):
    h = memoryview(d)[st:]
    fl = struct.unpack_from('<H', h, 8)[0]; ks = 16 if fl & 2 else 8 if fl & 1 else 4
    div = struct.unpack_from('<f', h, 0xc)[0] or 1000
    info, = struct.unpack_from('<Q', h, 0x18); ht, = struct.unpack_from('<Q', h, 0x38)
    ct, = struct.unpack_from('<Q', h, 0x48); ko, = struct.unpack_from('<Q', h, 0x58)
    fr, nb = struct.unpack_from('<HH', h, info)
    hs = struct.unpack_from('<%dI' % nb, h, ht); K = []
    for c in range(9 * nb):
        s0, _, cnt, _ = struct.unpack_from('<4I', h, ct + 16 * c)
        if ks == 4: K.append([struct.unpack_from('<Hh', h, ko + 4 * (s0 + i)) for i in range(cnt)])
        else: K.append([(struct.unpack_from('<H', h, ko + ks*(s0+i))[0], struct.unpack_from('<f', h, ko + ks*(s0+i) + 4)[0]) for i in range(cnt)])
    return dict(frames=fr, hash={x: i for i, x in enumerate(hs)}, K=K, fk=ks != 4, div=div)

def samp(ks, f):
    if not ks: return None
    if f >= ks[-1][0]: return ks[-1][1]
    v = ks[0][1]
    for fr, val in ks:
        if fr <= f: v = val
        else: break
    return v

def loc(ls, h, bt, f):
    An = next((l for l in ls if h in l['hash']), None)
    t = list(bt); r = [0, 0, 0]; s = [1, 1, 1]
    if An:
        b = An['hash'][h] * 9
        for i in range(3):
            v = samp(An['K'][b+i], f)
            if v is not None: t[i] += v if An['fk'] else v / An['div']
            v = samp(An['K'][b+3+i], f)
            if v is not None: r[i] = v if An['fk'] else v * 2 * math.pi / 65535
            v = samp(An['K'][b+6+i], f)
            if v is not None: s[i] = v if An['fk'] else v * 0.01
    cx, sx, cy, sy, cz, sz = math.cos(r[0]), math.sin(r[0]), math.cos(r[1]), math.sin(r[1]), math.cos(r[2]), math.sin(r[2])
    Rx = np.array([[1,0,0],[0,cx,-sx],[0,sx,cx]]); Ry = np.array([[cy,0,sy],[0,1,0],[-sy,0,cy]]); Rz = np.array([[cz,-sz,0],[sz,cz,0],[0,0,1]])
    M = np.eye(4); M[:3,:3] = Rz @ Ry @ Rx @ np.diag(s); M[:3,3] = t
    return M

def chain(bones, ls, f, root=None):
    G = [None] * len(bones)
    for i, (h, tx, ty, tz, p) in enumerate(bones):
        L = loc(ls, h, (tx, ty, tz), f)
        G[i] = G[p] @ L if p >= 0 else (root @ L if root is not None else L)
    return G

def isLayer(n):
    t = n.rsplit('_', 1)[-1]
    return t in ('hd', 'hr') or re.fullmatch(r'wp\d\d', t) is not None

def main():
    body, face, hair = (tmd_bones(p) for p in sys.argv[1:4])
    A = anims(sys.argv[4])
    extra = [a for a in sys.argv[5:] if a.endswith('.cat')]
    for p in extra:
        for k, v in anims(p).items(): A.setdefault(k, v)
    pre = next((a for a in sys.argv[5:] if not a.endswith('.cat')), '')
    head = {b[0]: i for i, b in enumerate(body)}[0x09D5BED7]
    res = []
    for bn in [n for n in A if not isLayer(n) and n.startswith(pre)]:
        ls = [A[bn]] + [A[n] for n in A if n != bn and n.startswith(bn + '_') and isLayer(n) and '_' not in n[len(bn)+1:]]
        P = {'B': [], 'F': [], 'H': []}
        for f in range(A[bn]['frames'] + 1):
            GB = chain(body, ls, f)
            P['B'].append([g[:3,3] for g in GB])
            P['F'].append([g[:3,3] for g in chain(face, ls, f, GB[head])])
            P['H'].append([g[:3,3] for g in chain(hair, ls, f, GB[head])])
        for k, X in P.items():
            X = np.array(X)
            if len(X) < 3: continue
            d1 = np.linalg.norm(X[1:-1]-X[:-2], axis=2); d2 = np.linalg.norm(X[2:]-X[1:-1], axis=2); d0 = np.linalg.norm(X[2:]-X[:-2], axis=2)
            m = np.minimum(d1, d2)
            for f, b in zip(*np.nonzero((m > 0.03) & (d0 < 0.3 * m))):
                res.append((bn, k, int(f) + 1, int(b), round(float(m[f, b]), 3)))
    for (bn, k), c in collections.Counter((r[0], r[1]) for r in res).most_common():
        fr = sorted({r[2] for r in res if r[0] == bn and r[1] == k})
        print(f'{bn}\t{k}\t{c} spikes\tframes {fr[0]}..{fr[-1]}')

if __name__ == '__main__':
    main()
