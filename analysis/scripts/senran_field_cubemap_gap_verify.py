#!/usr/bin/env python3
"""Read-only verification: are the 96 large Field gaps DDS cubemap faces?

Hypothesis (from the size pattern, not yet proven on bytes):
  gap + estimated_payload == 6 x single-surface payload
  e.g. 163,840 + 32,768 = 196,608 = 6 x 32,768 (256x256 BC1 cube)
       655,360 + 131,072 = 6 x 131,072        (512x512 BC1 cube)
       218,520 + 43,704  = 6 x 43,704         (256x256 BC1 cube, full mips)
The earlier scanner never read dwCaps2 (header +0x70), so a cubemap was sized
as one face and the remaining five faces were reported as a "gap".

This script:
  1. Re-reads dwCaps/dwCaps2 (and DX10 miscFlag/arraySize) for every candidate.
  2. Recomputes payload size with cube faces / array layers / volume depth.
  3. Recomputes every candidate-to-candidate gap and the tail to EOF.
  4. Re-checks the 96 old regions individually (resolved / still open).
  5. Hashes each cube face to show identical faces (e.g. bg70/bg_int_B).
  6. Dumps the CAT top-level header (first 0x200 bytes) of every file and
     lists header u32 values that equal a known tmd0/DDS offset, as the
     starting point for the CAT container specification.

Nothing is extracted and no CAT is modified.

Usage (Termux):
  python senran_field_cubemap_gap_verify.py "/storage/emulated/0/GAMES/PC/SENRAN KAGURA Burst Re Newal/GameData/Model/Field"
"""
from __future__ import annotations

import argparse
import hashlib
import struct
import sys
from collections import Counter
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from senran_cat_dds_signature_scan import scan_file  # noqa: E402

OLD_LIMIT = 65536
DDSCAPS2_CUBEMAP = 0x200
DDSCAPS2_FACES = 0xFC00
DDSCAPS2_VOLUME = 0x200000
DX10_MISC_TEXTURECUBE = 0x4
HEADER_DUMP_BYTES = 0x200

# DXGI formats that commonly appear; bytes per 4x4 block or per pixel.
DXGI_BLOCK = {70: 8, 71: 8, 72: 8, 79: 8, 80: 8, 81: 8,      # BC1, BC4
              73: 16, 74: 16, 75: 16, 76: 16, 77: 16, 78: 16,  # BC2, BC3
              82: 16, 83: 16, 84: 16, 94: 16, 95: 16, 96: 16,  # BC5, BC6H
              97: 16, 98: 16, 99: 16}                          # BC7
DXGI_PIXEL = {28: 4, 29: 4, 87: 4, 88: 4, 91: 4, 10: 8, 2: 16, 61: 1, 49: 2}


def u32(data: bytes, offset: int) -> int:
    return struct.unpack_from("<I", data, offset)[0]


def surface_bytes(item: dict, width: int, height: int) -> int | None:
    fmt = item["format_name"]
    if fmt.startswith("RGB/other"):
        bits = item.get("rgb_bits") or 0
        if bits not in (8, 16, 24, 32):
            return None
        return width * height * bits // 8
    block = None
    if fmt in {"BC1/DXT1", "BC4"}:
        block = 8
    elif fmt in {"BC2/DXT3", "BC3/DXT5", "BC5"}:
        block = 16
    elif fmt == "DX10 extended header":
        dxgi = (item.get("dx10") or {}).get("dxgi_format")
        if dxgi in DXGI_BLOCK:
            block = DXGI_BLOCK[dxgi]
        elif dxgi in DXGI_PIXEL:
            return width * height * DXGI_PIXEL[dxgi]
        else:
            return None
    else:
        return None
    return max(1, (width + 3) // 4) * max(1, (height + 3) // 4) * block


def layout(item: dict) -> tuple[int, int, str]:
    """Return (layers, depth, kind) from caps2 / DX10 header."""
    caps2 = item["caps2"]
    dx10 = item.get("dx10")
    if dx10:
        arr = max(1, dx10.get("array_size") or 1)
        if dx10.get("misc_flag", 0) & DX10_MISC_TEXTURECUBE:
            return 6 * arr, 1, f"cube(dx10,array={arr})"
        if dx10.get("resource_dimension") == 4:
            return 1, max(1, item["depth"]), "volume(dx10)"
        return arr, 1, "2d" if arr == 1 else f"array({arr})"
    if caps2 & DDSCAPS2_CUBEMAP:
        faces = bin(caps2 & DDSCAPS2_FACES).count("1") or 6
        return faces, 1, f"cube({faces} faces)"
    if caps2 & DDSCAPS2_VOLUME:
        return 1, max(1, item["depth"]), "volume"
    return 1, 1, "2d"


def payload_layout(item: dict) -> tuple[int | None, int | None, str]:
    """Return (total payload bytes, bytes per layer, kind)."""
    layers, depth, kind = layout(item)
    per_layer = 0
    for level in range(max(1, item["mip_count"])):
        w = max(1, item["width"] >> level)
        h = max(1, item["height"] >> level)
        d = max(1, depth >> level)
        s = surface_bytes(item, w, h)
        if s is None:
            return None, None, kind
        per_layer += s * d
    return per_layer * layers, per_layer, kind


def enrich(path: Path, candidates: list[dict]) -> None:
    with path.open("rb") as fh:
        for item in candidates:
            fh.seek(item["offset"])
            hdr = fh.read(128)
            item["caps1"] = u32(hdr, 108)
            item["caps2"] = u32(hdr, 112)
            item["rgb_bits"] = u32(hdr, 88)


def face_hashes(path: Path, start: int, per_layer: int, layers: int) -> list[str]:
    out = []
    with path.open("rb") as fh:
        for i in range(layers):
            fh.seek(start + i * per_layer)
            out.append(hashlib.sha256(fh.read(per_layer)).hexdigest()[:16])
    return out


def find_all(path: Path, magic: bytes, chunk: int = 4 << 20) -> list[int]:
    hits, carry, base = [], b"", 0
    with path.open("rb") as fh:
        while True:
            block = fh.read(chunk)
            if not block:
                break
            buf = carry + block
            start = base - len(carry)
            pos = buf.find(magic)
            while pos >= 0:
                if not hits or hits[-1] != start + pos:
                    hits.append(start + pos)
                pos = buf.find(magic, pos + 1)
            base += len(block)
            carry = buf[-(len(magic) - 1):]
    return hits


def audit_file(path: Path, root: Path) -> dict:
    size, cands = scan_file(path)
    enrich(path, cands)
    rel = path.relative_to(root).as_posix()
    rows, old_regions, cubes = [], [], []
    residual = Counter()
    explained = 0

    for idx, item in enumerate(cands):
        total, per_layer, kind = payload_layout(item)
        start = item["offset"] + item["header_bytes"]
        nxt = cands[idx + 1]["offset"] if idx + 1 < len(cands) else size
        item.update(total=total, per_layer=per_layer, kind=kind, start=start)

        # Old (single-face) model, used to re-identify the 96 old regions.
        old_total = per_layer if per_layer is not None else None
        if (old_total is not None and idx + 1 < len(cands)
                and nxt - (start + old_total) > OLD_LIMIT):
            old_regions.append((idx, item, nxt - (start + old_total)))

        if total is None:
            residual["unsupported"] += 1
            continue
        gap = nxt - (start + total)
        explained += item["header_bytes"] + min(total, max(0, nxt - start))
        if gap < 0:
            residual["overlap"] += 1
        elif gap == 0:
            residual["0"] += 1
        elif gap <= OLD_LIMIT:
            residual["1..65536"] += 1
        else:
            residual[">65536"] += 1
            rows.append((idx, item, gap, idx + 1 >= len(cands)))

        if kind.startswith("cube") or kind.startswith("array"):
            layers = total // per_layer if per_layer else 0
            hashes = face_hashes(path, start, per_layer, layers) if per_layer else []
            cubes.append((idx, item, hashes))

    tmd = find_all(path, b"tmd0")
    with path.open("rb") as fh:
        head = fh.read(HEADER_DUMP_BYTES)
    return {
        "rel": rel, "size": size, "cands": cands, "rows": rows,
        "old": old_regions, "cubes": cubes, "residual": residual,
        "explained": explained, "tmd": tmd, "head": head,
    }


def header_section(r: dict) -> list[str]:
    head = r["head"]
    known = {}
    for off in r["tmd"]:
        known[off] = "tmd0"
    for c in r["cands"]:
        known[c["offset"]] = "DDS"
    lines = [f"[{r['rel']}] size={r['size']} tmd0_count={len(r['tmd'])} "
             f"first_tmd0={hex(r['tmd'][0]) if r['tmd'] else '-'} "
             f"dds_count={len(r['cands'])} "
             f"first_dds={hex(r['cands'][0]['offset']) if r['cands'] else '-'}"]
    for row in range(0, len(head), 16):
        chunk = head[row:row + 16]
        hx = " ".join(f"{b:02X}" for b in chunk)
        asc = "".join(chr(b) if 32 <= b < 127 else "." for b in chunk)
        lines.append(f"  {row:04X}: {hx:<47}  {asc}")
    hits = []
    for pos in range(0, len(head) - 3, 4):
        v = u32(head, pos)
        if v and v in known:
            hits.append(f"+0x{pos:X}=0x{v:X}({known[v]})")
    lines.append("  header_u32_matching_known_offsets: " + (", ".join(hits) or "none"))
    tm = r["tmd"][:24]
    lines.append("  tmd0_offsets: " + ", ".join(hex(x) for x in tm)
                 + (" ..." if len(r["tmd"]) > 24 else ""))
    return lines


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__,
                                 formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("field_dir", type=Path)
    ap.add_argument("-o", "--output", type=Path)
    ap.add_argument("--max-files", type=int, default=0)
    args = ap.parse_args()

    root = args.field_dir.expanduser().resolve()
    if not root.is_dir():
        ap.error(f"Field directory not found: {root}")
    out = (args.output.expanduser().resolve() if args.output
           else root / "senran_field_cubemap_gap_verify.txt")
    files = sorted((p for p in root.rglob("*")
                    if p.is_file() and p.suffix.lower() == ".cat"),
                   key=lambda p: p.as_posix().lower())
    if args.max_files > 0:
        files = files[:args.max_files]

    results, errors = [], []
    for n, p in enumerate(files, 1):
        try:
            results.append(audit_file(p, root))
        except (OSError, ValueError, struct.error) as exc:
            errors.append(f"{p.name}: {exc}")
        if n % 10 == 0:
            print(f"{n}/{len(files)}", flush=True)

    kinds, residual = Counter(), Counter()
    old_total = old_resolved = 0
    for r in results:
        residual.update(r["residual"])
        for c in r["cands"]:
            kinds[c["kind"]] += 1

    L = [
        "SENRAN KAGURA - FIELD CUBEMAP GAP VERIFICATION + CAT HEADER DUMP",
        "MODE: READ ONLY; nothing extracted, no CAT modified.",
        f"Field directory: {root}",
        f"CAT files scanned: {len(results)}",
        f"Errors: {len(errors)}",
        f"DDS candidates: {sum(len(r['cands']) for r in results)}",
        "",
        "RESOURCE KIND (from dwCaps2 / DX10)",
        "-" * 72,
    ] + [f"{k}: {v}" for k, v in sorted(kinds.items())] + [
        "",
        "RESIDUAL GAP AFTER CUBE/ARRAY-AWARE SIZING (incl. last DDS -> EOF)",
        "-" * 72,
    ] + [f"{k}: {residual[k]}" for k in ("0", "1..65536", ">65536", "overlap", "unsupported")]

    L += ["", "OLD 96 REGIONS RE-CHECKED", "-" * 72]
    for r in results:
        for idx, item, old_gap in r["old"]:
            old_total += 1
            nxt = r["cands"][idx + 1]["offset"]
            new_gap = None if item["total"] is None else nxt - (item["start"] + item["total"])
            ok = new_gap is not None and 0 <= new_gap <= OLD_LIMIT
            old_resolved += ok
            L.append(f"{r['rel']} cand={idx} off=0x{item['offset']:X} "
                     f"{item['format_name']} {item['width']}x{item['height']} "
                     f"mips={item['mip_count']} caps2=0x{item['caps2']:X} kind={item['kind']} "
                     f"old_gap={old_gap} new_gap={new_gap} -> {'RESOLVED' if ok else 'OPEN'}")
    L.insert(L.index("OLD 96 REGIONS RE-CHECKED") + 2,
             f"old regions found: {old_total}; resolved by cube/array sizing: {old_resolved}")

    L += ["", "REMAINING GAPS > 65536 AFTER NEW SIZING", "-" * 72]
    for r in results:
        for idx, item, gap, to_eof in r["rows"]:
            L.append(f"{r['rel']} cand={idx} off=0x{item['offset']:X} "
                     f"{item['format_name']} kind={item['kind']} gap={gap}"
                     f"{' (to EOF)' if to_eof else ''}")

    L += ["", "CUBE / ARRAY FACE HASHES (sha256[:16] per face)", "-" * 72]
    for r in results:
        for idx, item, hashes in r["cubes"]:
            dup = len(hashes) - len(set(hashes))
            L.append(f"{r['rel']} cand={idx} off=0x{item['offset']:X} "
                     f"{item['width']}x{item['height']} mips={item['mip_count']} "
                     f"{item['kind']} identical_faces={dup}")
            L.append("    " + " ".join(hashes))

    L += ["", "BYTE COVERAGE BY DDS (header+payload) PER CAT", "-" * 72]
    for r in results:
        pct = 100.0 * r["explained"] / r["size"] if r["size"] else 0
        L.append(f"{r['rel']}: {r['explained']}/{r['size']} ({pct:.2f}%)")

    L += ["", "CAT TOP-LEVEL HEADER DUMP (first 0x200 bytes)", "=" * 72]
    for r in results:
        L += header_section(r) + [""]

    if errors:
        L += ["ERRORS", "-" * 72] + errors
    out.write_text("\n".join(L) + "\n", encoding="utf-8")
    print(f"Report: {out}")
    print(f"Old regions {old_total}, resolved {old_resolved}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
