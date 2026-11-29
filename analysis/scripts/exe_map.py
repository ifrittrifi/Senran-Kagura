#!/usr/bin/env python3
"""Full function map of SKBurstReNewal.exe in address order.
Function boundaries: the exe's own .pdata (RUNTIME_FUNCTION table), plus direct call targets
and vtable entries that lie outside any .pdata range (leaf functions without unwind data).
Per function, facts taken from the disassembly only: size, instruction count, RTTI class /
vtable slot, callers, direct callees, indirect call slots, imported APIs, referenced strings,
referenced globals (.data/.bss) read/written, float constants loaded.
Usage: exe_map.py SKBurstReNewal.exe out_dir   (needs objdump)"""
import re, struct, sys, os, subprocess, collections, json
exe_path, out = sys.argv[1], sys.argv[2]
os.makedirs(out, exist_ok=True)
exe = open(exe_path, 'rb').read()
pe = struct.unpack_from('<I', exe, 0x3c)[0]
nsec = struct.unpack_from('<H', exe, pe + 6)[0]
osz = struct.unpack_from('<H', exe, pe + 20)[0]
base = struct.unpack_from('<Q', exe, pe + 24 + 24)[0]
secs = []
o = pe + 24 + osz
for i in range(nsec):
    name = exe[o:o + 8].rstrip(b'\0').decode()
    vs, va, rs, raw = struct.unpack_from('<IIII', exe, o + 8)
    secs.append((name, base + va, vs, raw, rs)); o += 40
def sec_of(va):
    for n, b, vs, raw, rs in secs:
        if b <= va < b + max(vs, rs): return n
def rd(va, n):
    for _, b, vs, raw, rs in secs:
        if b <= va < b + rs: return exe[raw + va - b: raw + va - b + n]
    return b''
def off2va(off):
    for _, b, vs, raw, rs in secs:
        if raw <= off < raw + rs: return b + off - raw
# imports
dd = pe + 24 + 112
imp_rva = struct.unpack_from('<I', exe, dd + 8)[0]
iat = {}
d = imp_rva
while True:
    ilt, _, _, name_rva, ft = struct.unpack('<IIIII', rd(base + d, 20))
    if not name_rva: break
    dll = rd(base + name_rva, 64).split(b'\0')[0].decode()
    k = 0
    while True:
        e = struct.unpack('<Q', rd(base + (ilt or ft) + 8 * k, 8))[0]
        if not e: break
        nm = ('#%d' % (e & 0xffff)) if e >> 63 else rd(base + (e & 0x7fffffff) + 2, 128).split(b'\0')[0].decode()
        iat[base + ft + 8 * k] = dll + '!' + nm
        k += 1
    d += 20
# .pdata
pdata = [s for s in secs if s[0] == '.pdata'][0]
funcs = {}
pd = rd(pdata[1], pdata[2])
for i in range(0, len(pd) - 11, 12):
    b0, e0, uw = struct.unpack_from('<III', pd, i)
    if b0: funcs.setdefault(base + b0, base + e0)
pdata_starts = set(funcs)
# RTTI
names = {}
for m in re.finditer(rb'\.\?A[VU][^\x00]{1,200}\x00', exe):
    td = off2va(m.start() - 16)
    if td: names[td - base] = m.group()[4:-1].decode('latin1')
vt = {}
for i in range(0, len(exe) - 24, 4):
    sig, offs, cd, trva, hrva, srva = struct.unpack_from('<6I', exe, i)
    if sig == 1 and trva in names:
        col = off2va(i)
        if not col or srva != col - base: continue
        p = struct.pack('<Q', col); j = exe.find(p)
        while j != -1:
            v = off2va(j) + 8; ents = []
            while True:
                q = struct.unpack('<Q', rd(v + 8 * len(ents), 8) or b'\0' * 8)[0]
                if sec_of(q) == '.text': ents.append(q)
                else: break
            vt[v] = (names[trva], offs, ents)
            j = exe.find(p, j + 1)
slots = collections.defaultdict(list)
for v, (n, offs, ents) in vt.items():
    for k, e in enumerate(ents): slots[e].append('%s+0x%x(vt %x)' % (n, 8 * k, v))
# disassembly
txt = subprocess.run(['objdump', '-d', '-M', 'intel', '--no-show-raw-insn', exe_path],
                     capture_output=True, text=True).stdout.split('\n')
ins = []
r = re.compile(r'^\s+([0-9a-f]+):\s+(.*)$')
for l in txt:
    m = r.match(l)
    if m: ins.append((int(m.group(1), 16), m.group(2).strip()))
calls = collections.defaultdict(set)
for a, t in ins:
    m = re.match(r'call\s+0x([0-9a-f]+)', t)
    if m: calls[int(m.group(1), 16)].add(a)
# add leaf functions: call targets / vtable entries not inside a .pdata range
ranges = sorted(funcs.items())
import bisect
starts_sorted = [s for s, _ in ranges]
def inside(a):
    i = bisect.bisect_right(starts_sorted, a) - 1
    return i >= 0 and ranges[i][0] <= a < ranges[i][1]
# code that starts right after int3 alignment padding (or at .text start) is also a function entry
after_pad = set(); prev = True
for a, t in ins:
    if prev and not t.startswith('int3') and sec_of(a) == '.text': after_pad.add(a)
    prev = t.startswith('int3')
# code addresses referenced by lea/mov (rip-relative) and pointers stored in .rdata/.data
code_refs = set()
for a, t in ins:
    m = re.search(r'# 0x([0-9a-f]+)', t)
    if m and sec_of(int(m.group(1), 16)) == '.text': code_refs.add(int(m.group(1), 16))
for n_, b_, vs_, raw_, rs_ in secs:
    if n_ in ('.rdata', '.data'):
        blob = exe[raw_:raw_ + rs_]
        for k in range(0, len(blob) - 7, 8):
            q = struct.unpack_from('<Q', blob, k)[0]
            if 0x140001000 <= q < 0x140001000 + 0x406b89: code_refs.add(q)
insn_addrs = set(a for a, _ in ins)
code_refs &= insn_addrs
extra = set(x for x in list(calls) + list(slots) + list(after_pad) + list(code_refs) if sec_of(x) == '.text' and not inside(x))
allst = sorted(set(funcs) | extra)
# end of extra functions = next start
ends = {}
first_pad = {}
pads = sorted(a for a, t in ins if t.startswith('int3'))
for i, s in enumerate(allst):
    nxt = allst[i + 1] if i + 1 < len(allst) else s
    if s in funcs: ends[s] = funcs[s]; continue
    j = bisect.bisect_left(pads, s)
    ends[s] = min(nxt, pads[j]) if j < len(pads) else nxt
def owner(a):
    i = bisect.bisect_right(allst, a) - 1
    return allst[i] if i >= 0 and a < ends[allst[i]] else None
def sval(va):
    b = rd(va, 96).split(b'\0')[0]
    if len(b) >= 2 and all(32 <= c < 127 or c in (9, 10, 13) for c in b): return b.decode()
    w = rd(va, 192)
    try:
        s = w.decode('utf-16le').split('\0')[0]
        if len(s) >= 2 and all(32 <= ord(c) < 127 for c in s): return 'L"' + s + '"'
    except Exception: pass
after_ret = collections.defaultdict(list)
prev_ret = None
for a, t in ins:
    if prev_ret is not None and not t.startswith('int3'):
        f = owner(a)
        if f is not None and f == owner(prev_ret) and f not in pdata_starts: after_ret[f].append(a)
    prev_ret = a if t.startswith(('ret', 'repz ret')) else None
info = {s: dict(n=0, callees=set(), icalls=collections.Counter(), imports=set(), strings=set(),
                gr=set(), gw=set(), floats=set()) for s in allst}
for a, t in ins:
    f = owner(a)
    if f is None: continue
    I = info[f]; I['n'] += 1
    m = re.match(r'(call|jmp)\s+0x([0-9a-f]+)', t)
    if m and m.group(1) == 'call': I['callees'].add(int(m.group(2), 16))
    m = re.search(r'call\s+QWORD PTR \[r[a-z0-9]+\+0x([0-9a-f]+)\]', t)
    if m: I['icalls']['+0x' + m.group(1)] += 1
    m = re.search(r'# 0x([0-9a-f]+)', t)
    if m:
        va = int(m.group(1), 16); sn = sec_of(va)
        if va in iat: I['imports'].add(iat[va]); continue
        if sn == '.rdata':
            s = sval(va)
            if s: I['strings'].add(s[:80])
            elif 'ss ' in t.split()[0] or t.startswith(('movss', 'mulss', 'addss', 'subss', 'divss', 'comiss', 'ucomiss', 'maxss', 'minss')):
                I['floats'].add('%g' % struct.unpack('<f', rd(va, 4))[0])
        elif sn == '.data':
            dst = t.split(',')[0]
            (I['gw'] if '# 0x' in dst or ('PTR [rip' in dst and not t.startswith(('cmp', 'test'))) else I['gr']).add(va)
# write: one file per 64 KiB of .text, address order; plus index
idx = open(os.path.join(out, 'functions.tsv'), 'w')
idx.write('addr\tend\tsize\tinstr\tsource\tcallers\tclasses\n')
chunk = None; cf = None
for s in allst:
    I = info[s]; e = ends[s]
    src = 'pdata' if s in pdata_starts else 'leaf'
    sl = slots.get(s, [])
    cls = '; '.join(sl[:12]) + (' (+%d more)' % (len(sl) - 12) if len(sl) > 12 else '')
    idx.write('%x\t%x\t%d\t%d\t%s\t%d\t%s\n' % (s, e, e - s, I['n'], src, len(calls.get(s, ())), cls))
    c = (s - 0x140000000) >> 16
    if c != chunk:
        if cf: cf.close()
        chunk = c; cf = open(os.path.join(out, 'text_%05x.md' % (c << 16)), 'w')
        cf.write('# .text 0x%x - 0x%x (address order)\n\n' % (0x140000000 + (c << 16), 0x140000000 + ((c + 1) << 16)))
    cf.write('## %x  (%d B, %d instr, %s)\n' % (s, e - s, I['n'], src))
    if cls: cf.write('- vtable: %s\n' % cls)
    if after_ret.get(s): cf.write('- code after ret (unreferenced entry, no padding): %s\n' % ' '.join('%x' % x for x in after_ret[s]))
    cl = sorted(set(owner(x) for x in calls.get(s, ()) if owner(x)))
    if cl: cf.write('- callers (%d): %s\n' % (len(cl), ' '.join('%x' % x for x in cl[:40]) + (' …' if len(cl) > 40 else '')))
    if I['callees']: cf.write('- calls: %s\n' % ' '.join('%x' % x for x in sorted(I['callees'])))
    if I['icalls']: cf.write('- indirect: %s\n' % ' '.join('%s×%d' % kv for kv in sorted(I['icalls'].items())))
    if I['imports']: cf.write('- imports: %s\n' % ', '.join(sorted(I['imports'])))
    if I['strings']: cf.write('- strings: %s\n' % ' | '.join(json.dumps(x, ensure_ascii=False) for x in sorted(I['strings'])))
    if I['floats']: cf.write('- floats: %s\n' % ' '.join(sorted(I['floats'], key=lambda x: float(x))))
    if I['gr'] or I['gw']: cf.write('- globals: read %s; write %s\n' % (' '.join('%x' % x for x in sorted(I['gr'])[:30]), ' '.join('%x' % x for x in sorted(I['gw'])[:30])))
    cf.write('\n')
cf.close(); idx.close()
with open(os.path.join(out, 'classes.tsv'), 'w') as f:
    f.write('vtable\tclass\toffset\tslots\n')
    for v, (n, offs, ents) in sorted(vt.items()):
        f.write('%x\t%s\t%d\t%s\n' % (v, n, offs, ' '.join('%x' % e for e in ents)))
# all strings in .rdata (ASCII >= 4 chars) with the functions referencing them
strref = collections.defaultdict(set)
for a, t in ins:
    m = re.search(r'# 0x([0-9a-f]+)', t)
    if m:
        f = owner(a)
        if f: strref[int(m.group(1), 16)].add(f)
rn = [x for x in secs if x[0] == '.rdata'][0]
blob = exe[rn[3]:rn[3] + rn[4]]
with open(os.path.join(out, 'rdata_strings.tsv'), 'w') as f:
    f.write('addr\tstring\treferenced_by\n')
    for m in re.finditer(rb'[\x20-\x7e\t\r\n]{4,}\x00', blob):
        va = rn[1] + m.start()
        sv = m.group()[:-1].decode('latin1').replace('\t', '\\t').replace('\n', '\\n').replace('\r', '\\r')
        f.write('%x\t%s\t%s\n' % (va, sv[:200], ' '.join('%x' % x for x in sorted(strref.get(va, ())))))
print('functions', len(allst), 'pdata', len(pdata_starts), 'leaf', len(extra), 'classes', len(vt), 'imports', len(iat))
