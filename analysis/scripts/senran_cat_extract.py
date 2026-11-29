#!/usr/bin/env python3
"""SENRAN KAGURA Burst Re:Newal (PC) CAT extractor.

Container rules (from the GameData/Model tree reports):
  type 1 node : +0x00 u32 1, +0x04 count, offsets[count] @+0x0C, sizes[count] after
  type 0 node : +0x00 u32 0, +0x04 count, offsets[count] @+0x14, sizes[count] after
                child 0 is a name list ("name,\\r\\n" ...)
  texture bundle (leaf): +0x00 hdr = 0x0C + 4*count, +0x04 count,
                +0x08 total size, +0x0C offsets[count] relative to hdr end
                entries are 'DDS ' files or other texture records
  GNF (PS4 Orbis texture, used by most Playable/character textures):
                'GNF ', u32 0xF8, u8 ver 2, u8 count, u8 align, u8 0,
                u32 stream size, count x 32-byte T# descriptors, data @0x100

Writes extracted files to an output folder; the source CAT is only read.
GNF textures with tile mode 13 (1D thin) are untiled to DDS (BC1-BC7,
RGBA8). With Pillow installed (pkg install python-pillow) --png writes a
PNG preview of each 2D texture (mip 0).

Usage (Termux):
  python senran_cat_extract.py <file.cat | folder> <output folder> [--png]
"""
from __future__ import annotations

import argparse
import csv
import struct
from pathlib import Path

ALIGN_SLACK = 0x100


def u32(b: bytes, o: int) -> int:
    return struct.unpack_from("<I", b, o)[0]


# ---------------------------------------------------------------- container
def parse_node(fh, start: int, size: int):
    """Return list[(off, size)] for a type 0/1 container, else None."""
    if size < 0x20:
        return None
    fh.seek(start)
    head = fh.read(0x40)
    if len(head) < 0x20:
        return None
    kind, count = u32(head, 0), u32(head, 4)
    if kind not in (0, 1) or not 1 <= count <= 65536:
        return None
    pos = 0x0C if kind == 1 else 0x14
    need = 8 * count
    if pos + need > size:
        return None
    fh.seek(start + pos)
    raw = fh.read(need)
    offs = struct.unpack_from(f"<{count}I", raw, 0)
    sizes = struct.unpack_from(f"<{count}I", raw, 4 * count)
    prev, last = pos + need, 0
    kids = []
    for o, s in zip(offs, sizes):
        if o == 0 and s == 0:
            kids.append((0, 0))
            continue
        if o < prev or o + s > size or s == 0:
            return None
        prev = last = o + s
        kids.append((o, s))
    if size - last > ALIGN_SLACK:
        return None
    return kids


def bundle_entries(data: bytes):
    if len(data) < 0x10:
        return None
    hdr, count, total, first = struct.unpack_from("<4I", data)
    if hdr != 0x0C + 4 * count or total != len(data) or first != 0 or count == 0:
        return None
    offs = list(struct.unpack_from(f"<{count}I", data, 0x0C)) + [total - hdr]
    out = []
    for i in range(count):
        a, b = hdr + offs[i], hdr + offs[i + 1]
        if not hdr <= a <= b <= total:
            return None
        out.append(data[a:b])
    return out


def names_from(blob: bytes) -> list[str]:
    txt = blob.split(b"\0", 1)[0].decode("ascii", "replace")
    return [n.strip() for n in txt.replace("\r", "").split("\n")
            if n.strip().rstrip(",")]


def safe(name: str) -> str:
    name = name.rstrip(",").strip()
    return "".join(c if c.isalnum() or c in "._-" else "_" for c in name)[:80] or "noname"


# ---------------------------------------------------------------- DDS writer
DXGI = {"BC1": 71, "BC2": 74, "BC3": 77, "BC4": 80, "BC5": 83, "BC6H": 95,
        "BC7": 98, "RGBA8": 28}
FOURCC = {"BC1": b"DXT1", "BC2": b"DXT3", "BC3": b"DXT5", "BC4": b"ATI1", "BC5": b"ATI2"}


def dds_header(fmt: str, w: int, h: int, mips: int, cube: bool = False) -> bytes:
    hdr = bytearray(128)
    hdr[0:4] = b"DDS "
    flags = 0x1 | 0x2 | 0x4 | 0x1000 | (0x20000 if mips > 1 else 0)
    struct.pack_into("<7I", hdr, 4, 124, flags, h, w, 0, 0, mips)
    caps = 0x1000 | (0x400008 if mips > 1 else 0) | (0x8 if cube else 0)
    caps2 = 0xFE00 if cube else 0
    if fmt in FOURCC:
        struct.pack_into("<II4s", hdr, 76, 32, 0x4, FOURCC[fmt])
        ext = b""
    elif fmt == "RGBA8":
        struct.pack_into("<IIIIIIII", hdr, 76, 32, 0x41, 0, 32,
                         0xFF, 0xFF00, 0xFF0000, 0xFF000000)
        ext = b""
    else:
        struct.pack_into("<II4s", hdr, 76, 32, 0x4, b"DX10")
        ext = struct.pack("<5I", DXGI[fmt], 3, 4 if cube else 0, 1, 0)
    struct.pack_into("<II", hdr, 108, caps, caps2)
    return bytes(hdr) + ext


# ---------------------------------------------------------------- GNF
GNM_FMT = {35: ("BC1", 8, 4), 36: ("BC2", 16, 4), 37: ("BC3", 16, 4),
           38: ("BC4", 8, 4), 39: ("BC5", 16, 4), 40: ("BC6H", 16, 4),
           41: ("BC7", 16, 4), 10: ("RGBA8", 4, 1)}


def morton_table() -> list[tuple[int, int]]:
    out = []
    for i in range(64):
        x = (i & 1) | ((i >> 1) & 2) | ((i >> 2) & 4)
        y = ((i >> 1) & 1) | ((i >> 2) & 2) | ((i >> 3) & 4)
        out.append((x, y))
    return out


MORTON = morton_table()


def untile_1d_thin(src: bytes, bw: int, bh: int, pitch_b: int, elem: int):
    """8x8-element micro tiles, row-major, Morton inside. Returns bytes, used."""
    pw = (pitch_b + 7) // 8 * 8
    ph = (bh + 7) // 8 * 8
    need = pw * ph * elem
    if len(src) < need:
        return None, need
    out = bytearray(bw * bh * elem)
    tiles_x = pw // 8
    for ty in range(ph // 8):
        for tx in range(tiles_x):
            base = ((ty * tiles_x) + tx) * 64 * elem
            for i, (mx, my) in enumerate(MORTON):
                x, y = tx * 8 + mx, ty * 8 + my
                if x < bw and y < bh:
                    s = base + i * elem
                    d = (y * bw + x) * elem
                    out[d:d + elem] = src[s:s + elem]
    return bytes(out), need


def parse_gnf(data: bytes):
    if data[:4] != b"GNF " or len(data) < 0x100:
        return None
    contents = u32(data, 4) + 8
    count = data[9]
    texs = []
    for i in range(count):
        d = struct.unpack_from("<8I", data, 0x10 + 0x20 * i)
        fmt_id = (d[1] >> 20) & 0x3F
        w = (d[2] & 0x3FFF) + 1
        h = ((d[2] >> 14) & 0x3FFF) + 1
        tile = (d[3] >> 20) & 0x1F
        ttype = (d[3] >> 28) & 0xF
        base_lvl = (d[3] >> 12) & 0xF
        last_lvl = (d[3] >> 16) & 0xF
        pitch = ((d[4] >> 13) & 0x3FFF) + 1
        texs.append({"fmt_id": fmt_id, "w": w, "h": h, "tile": tile, "type": ttype,
                     "mips": last_lvl - base_lvl + 1, "pitch": pitch,
                     "offset": contents + d[0], "size": d[7], "raw": d})
    if len(texs) > 1 and len({t["offset"] for t in texs}) == 1:
        pos = contents
        for t in texs:  # offsets not stored: assume sequential, 256-aligned
            t["offset"] = pos
            pos += (t["size"] + 0xFF) & ~0xFF
    for i, t in enumerate(texs):
        end = texs[i + 1]["offset"] if i + 1 < len(texs) else len(data)
        if not 0 < t["size"] <= end - t["offset"]:
            t["size"] = end - t["offset"]
    return texs


def gnf_to_dds(data: bytes, t: dict):
    """Return (dds bytes, note)."""
    if t["fmt_id"] not in GNM_FMT:
        return None, f"gnm_format_{t['fmt_id']}_unsupported"
    fmt, elem, blk = GNM_FMT[t["fmt_id"]]
    if t["tile"] != 13:
        return None, f"tilemode_{t['tile']}_unsupported"
    cube = t["type"] == 11
    faces = 6 if cube else 1
    src = data[t["offset"]:t["offset"] + t["size"]]
    pos, out, mips_ok = 0, [], 0
    for face in range(faces):
        for lvl in range(t["mips"]):
            w, h = max(1, t["w"] >> lvl), max(1, t["h"] >> lvl)
            pw = max(1, t["pitch"] >> lvl)
            bw, bh = (w + blk - 1) // blk, (h + blk - 1) // blk
            pb = (pw + blk - 1) // blk
            img, used = untile_1d_thin(src[pos:], bw, bh, pb, elem)
            if img is None:
                break
            out.append(img)
            pos += used
            if face == 0:
                mips_ok = lvl + 1
        if mips_ok == 0:
            break
    if mips_ok == 0:
        return None, "data_too_short"
    if cube and len(out) != 6 * t["mips"]:
        cube, out = False, out[:1]
        mips_ok = 1
    note = "ok" if mips_ok == t["mips"] else f"mips_{mips_ok}_of_{t['mips']}"
    return dds_header(fmt, t["w"], t["h"], mips_ok, cube) + b"".join(out), note


# ---------------------------------------------------------------- output
class Writer:
    def __init__(self, out: Path, png: bool):
        self.out, self.png, self.rows = out, png, []
        self.pil = None
        if png:
            try:
                from PIL import Image  # noqa: F401
                self.pil = True
            except ImportError:
                print("Pillow not installed; --png skipped (pkg install python-pillow)")

    def put(self, rel: Path, data: bytes, kind: str, note: str = ""):
        path = self.out / rel
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_bytes(data)
        if self.pil and rel.suffix == ".dds":
            note = (note + " " + self.to_png(path)).strip()
        self.rows.append((rel.as_posix(), kind, len(data), note))

    def to_png(self, path: Path) -> str:
        from PIL import Image
        try:
            with Image.open(path) as im:
                im.save(path.with_suffix(".png"))
            return "png"
        except Exception as exc:  # noqa: BLE001
            return f"png_fail:{type(exc).__name__}"


def leaf_kind(data: bytes) -> str:
    m = data[:4]
    if m == b"DDS ":
        return "dds"
    if m == b"GNF ":
        return "gnf"
    if m in (b"tmd0", b"tmo1"):
        return m.decode()
    if bundle_entries(data) is not None:
        return "bundle"
    return "bin"


def emit_leaf(wr: Writer, base: Path, name: str, data: bytes, entry_names=None):
    kind = leaf_kind(data)
    if kind == "dds":
        wr.put(base / f"{name}.dds", data, "dds")
    elif kind == "gnf":
        emit_gnf(wr, base, name, data, entry_names)
    elif kind == "bundle":
        entries = bundle_entries(data)
        for i, entry in enumerate(entries):
            label = f"{i:03d}"
            if entry_names and len(entry_names) == len(entries):
                label += "_" + safe(entry_names[i])
            emit_leaf(wr, base / name, label, entry)
    elif kind in ("tmd0", "tmo1"):
        wr.put(base / f"{name}.{kind}", data, kind)
    else:
        wr.put(base / f"{name}.bin", data, "bin", data[:16].hex())


def emit_gnf(wr: Writer, base: Path, name: str, data: bytes, entry_names=None):
    wr.put(base / f"{name}.gnf", data, "gnf")
    texs = parse_gnf(data) or []
    for i, t in enumerate(texs):
        label = f"{name}_{i:02d}"
        if entry_names and len(entry_names) == len(texs):
            label += "_" + safe(entry_names[i])
        dds, note = gnf_to_dds(data, t)
        desc = (f"fmt={t['fmt_id']} {t['w']}x{t['h']} pitch={t['pitch']} "
                f"mips={t['mips']} tile={t['tile']} type={t['type']} {note}")
        if dds:
            wr.put(base / f"{label}.dds", dds, "gnf->dds", desc)
        else:
            wr.rows.append(((base / label).as_posix(), "gnf_skip", 0, desc))


def walk(fh, wr: Writer, start: int, size: int, base: Path, depth: int = 0,
         entry_names=None):
    kids = parse_node(fh, start, size) if depth < 10 else None
    if kids is None:
        fh.seek(start)
        emit_leaf(wr, base.parent, base.name, fh.read(size), entry_names)
        return
    names: list[str] = []
    if kids and kids[0][1] and kids[0][1] <= 0x10000:
        fh.seek(start + kids[0][0])
        blob = fh.read(kids[0][1])
        if blob[:4] not in (b"DDS ", b"GNF ", b"tmd0", b"tmo1") and parse_node(
                fh, start + kids[0][0], kids[0][1]) is None:
            names = names_from(blob)
    for i, (o, s) in enumerate(kids):
        if s == 0:
            continue
        label = f"{i:02d}"
        if names and i == 0:
            wr.put(base / "00_names.txt", "\n".join(names).encode(), "names")
            continue
        live = [k for k in kids[1:] if k[1]]
        if names and len(live) == 1:
            walk(fh, wr, start + o, s, base / label, depth + 1, names)
            continue
        if names and 0 < i <= len(names):
            label += "_" + safe(names[i - 1])
        walk(fh, wr, start + o, s, base / label, depth + 1)


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__,
                                 formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("source", type=Path)
    ap.add_argument("output", type=Path)
    ap.add_argument("--png", action="store_true")
    args = ap.parse_args()
    src = args.source.expanduser().resolve()
    out = args.output.expanduser().resolve()
    if src.is_file():
        files, root = [src], src.parent
    elif src.is_dir():
        files = sorted(p for p in src.rglob("*") if p.suffix.lower() == ".cat")
        root = src
    else:
        ap.error(f"not found: {src}")
    if out == root:
        ap.error("choose an output folder different from the source")
    wr = Writer(out, args.png)
    errors = []
    for n, p in enumerate(files, 1):
        rel = p.relative_to(root)
        try:
            with p.open("rb") as fh:
                walk(fh, wr, 0, p.stat().st_size, rel.with_suffix(""))
        except (OSError, struct.error, ValueError) as exc:
            errors.append(f"{rel}: {exc}")
        print(f"{n}/{len(files)} {rel}", flush=True)
    out.mkdir(parents=True, exist_ok=True)
    with (out / "manifest.csv").open("w", newline="") as fh:
        w = csv.writer(fh)
        w.writerow(["path", "kind", "bytes", "note"])
        w.writerows(wr.rows)
    if errors:
        (out / "errors.txt").write_text("\n".join(errors) + "\n")
    kinds: dict[str, int] = {}
    for r in wr.rows:
        kinds[r[1]] = kinds.get(r[1], 0) + 1
    print("done:", ", ".join(f"{k}={v}" for k, v in sorted(kinds.items())),
          f"errors={len(errors)}")
    print(f"manifest: {out / 'manifest.csv'}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
