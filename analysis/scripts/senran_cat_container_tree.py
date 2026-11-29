#!/usr/bin/env python3
"""Read-only CAT container tree walker (SENRAN KAGURA Burst Re:Newal PC).

Observed in the Field header dump (96/96 files):
  outer  +0x00 u32 1, +0x04 u32 count, +0x08 u32 0,
         offsets[count] then sizes[count] (offset list at +0x0C)
         e.g. bg00: count=1, offset=0x100, size=file_size-0x100
  inner  (at 0x100) +0x04 u32 count (5 in 88/96 files),
         offsets[count] at +0x14, sizes[count] right after;
         offset[i] + size[i] == offset[i+1], last end == node size.
The offset-list position differs, so this walker tries every list position
in the first 0x40 bytes and accepts the first one whose offsets/sizes chain
consistently inside the node. Children are walked recursively.

Output per file: node tree with offset, size, list position, child count and
leaf magic (first 4 bytes + hex). Large child lists are collapsed to a magic
histogram. Nothing is extracted and no CAT is modified.

Usage (Termux):
  python senran_cat_container_tree.py "<GameData>/Model"
  python senran_cat_container_tree.py "<GameData>/Model/Field/bg00.cat"
"""
from __future__ import annotations

import argparse
import struct
from collections import Counter
from pathlib import Path

MAX_DEPTH = 8
MAX_COUNT = 65536
SHOW_CHILDREN = 12
KNOWN = {b"DDS ": "DDS", b"tmd0": "tmd0", b"BGS0": "BGS0"}


def u32(b: bytes, o: int) -> int:
    return struct.unpack_from("<I", b, o)[0]


def magic_label(head: bytes) -> str:
    m = head[:4]
    if m in KNOWN:
        return KNOWN[m]
    if len(m) == 4 and all(48 <= c < 123 for c in m):
        return "ascii:" + m.decode("ascii")
    return "hex:" + head[:8].hex()


def try_container(fh, start: int, size: int):
    """Return (list_pos, [(off, size), ...], u32 at +0) or None."""
    if size < 0x20:
        return None
    fh.seek(start)
    head = fh.read(min(size, 0x40))
    if len(head) < 0x10 or head[:4] in KNOWN:
        return None
    count = u32(head, 4)
    if not 1 <= count <= MAX_COUNT:
        return None
    need = 8 * count
    best = None
    for pos in range(0x08, 0x40, 4):
        if pos + need > size:
            break
        fh.seek(start + pos)
        raw = fh.read(need)
        if len(raw) < need:
            break
        offs = struct.unpack_from(f"<{count}I", raw, 0)
        sizes = struct.unpack_from(f"<{count}I", raw, 4 * count)
        table_end = pos + need
        ok, prev_end, covered = True, 0, 0
        for o, s in zip(offs, sizes):
            if o == 0 and s == 0:
                continue
            if o < table_end or o < prev_end or o + s > size or s == 0:
                ok = False
                break
            prev_end = o + s
            covered += s
        # Prefer the table layout that accounts for the most bytes.
        if ok and covered and (best is None or covered > best[0]):
            best = (covered, pos, list(zip(offs, sizes)), u32(head, 0))
    if best:
        return best[1], best[2], best[3]
    return None


def walk(fh, start: int, size: int, depth: int, lines: list, stats: Counter, label: str):
    pad = "  " * depth
    cont = try_container(fh, start, size) if depth < MAX_DEPTH else None
    if cont:
        pos, kids, kind = cont
        lines.append(f"{pad}{label} @0x{start:X} size=0x{size:X} CONTAINER "
                     f"type={kind} count={len(kids)} list@+0x{pos:X}")
        stats[f"container(type={kind},list@+0x{pos:X})"] += 1
        hist = Counter()
        for i, (o, s) in enumerate(kids):
            if o == 0 and s == 0:
                if i < SHOW_CHILDREN:
                    lines.append(f"{pad}  [{i}] empty")
                continue
            sub = []
            walk(fh, start + o, s, depth + 1, sub, stats, f"[{i}]")
            hist[sub[0].split(" | ")[0].split(" ")[-1]
                 if "CONTAINER" not in sub[0] else "CONTAINER"] += 1
            if i < SHOW_CHILDREN:
                lines.extend(sub)
        if len(kids) > SHOW_CHILDREN:
            lines.append(f"{pad}  ... {len(kids) - SHOW_CHILDREN} more; kinds: "
                         + ", ".join(f"{k}={v}" for k, v in hist.most_common(8)))
        return
    fh.seek(start)
    head = fh.read(32)
    lab = magic_label(head)
    stats["leaf:" + lab.split(":")[0] + (":" + lab[6:] if lab.startswith("ascii") else "")] += 1
    lines.append(f"{pad}{label} @0x{start:X} size=0x{size:X} {lab} | {head.hex(' ')}")


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__,
                                 formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("path", type=Path, help="a .cat file or a directory")
    ap.add_argument("-o", "--output", type=Path)
    args = ap.parse_args()

    src = args.path.expanduser().resolve()
    if src.is_file():
        files, root = [src], src.parent
    elif src.is_dir():
        files = sorted((p for p in src.rglob("*")
                        if p.is_file() and p.suffix.lower() == ".cat"),
                       key=lambda p: p.as_posix().lower())
        root = src
    else:
        ap.error(f"not found: {src}")
    out = (args.output.expanduser().resolve() if args.output
           else (root / "senran_cat_container_tree.txt"))

    stats, errors, body = Counter(), [], []
    not_container = []
    for n, p in enumerate(files, 1):
        rel = p.relative_to(root).as_posix()
        size = p.stat().st_size
        try:
            with p.open("rb") as fh:
                lines: list[str] = []
                walk(fh, 0, size, 0, lines, stats, rel)
            if "CONTAINER" not in lines[0]:
                not_container.append(lines[0])
            body += lines + [""]
        except (OSError, struct.error) as exc:
            errors.append(f"{rel}: {exc}")
        if n % 200 == 0:
            print(f"{n}/{len(files)}", flush=True)

    head = [
        "SENRAN KAGURA - CAT CONTAINER TREE",
        "MODE: READ ONLY; nothing extracted, no CAT modified.",
        f"Source: {src}",
        f"CAT files: {len(files)}",
        f"Errors: {len(errors)}",
        f"Top level not parsed as container: {len(not_container)}",
        "",
        "NODE STATISTICS",
        "-" * 72,
    ] + [f"{k}: {v}" for k, v in stats.most_common()] + [""]
    if not_container:
        head += ["TOP LEVEL NOT CONTAINER", "-" * 72] + not_container[:200] + [""]
    if errors:
        head += ["ERRORS", "-" * 72] + errors + [""]
    out.write_text("\n".join(head + ["TREES", "=" * 72] + body) + "\n", encoding="utf-8")
    print(f"Report: {out}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
