#!/usr/bin/env python3
"""Read-only comparison of embedded DDS headers and payloads across CAT pairs.

This tool compares selected CAT files using the project's validated DDS scanner.
It hashes supported DDS headers/payloads and the byte gaps between consecutive
payloads. It never extracts DDS files or modifies source CAT files.

Usage:
  python senran_cat_pair_dds_compare.py "/path/to/GameData/Model/Field" \
    --pairs "bg71.cat:bg_int_C.cat,bg72.cat:bg_int_D.cat" -o report.txt
"""
from __future__ import annotations

import argparse
import difflib
import hashlib
import struct
from pathlib import Path

from senran_cat_dds_signature_scan import scan_file

CHUNK = 1024 * 1024


def payload_size(item: dict) -> int | None:
    fmt = item["format_name"]
    if fmt == "BC1/DXT1" or fmt == "BC4":
        block_bytes = 8
    elif fmt in {"BC2/DXT3", "BC3/DXT5", "BC5"}:
        block_bytes = 16
    elif fmt == "DX10 extended header":
        dx10 = item.get("dx10") or {}
        if dx10.get("dxgi_format") == 98:  # BC7 UNORM
            block_bytes = 16
        else:
            return None
    else:
        return None

    total = 0
    for level in range(max(1, item["mip_count"])):
        width = max(1, item["width"] >> level)
        height = max(1, item["height"] >> level)
        total += max(1, (width + 3) // 4) * max(1, (height + 3) // 4) * block_bytes
    return total


def hash_range(stream, start: int, length: int) -> str:
    digest = hashlib.sha256()
    stream.seek(start)
    remaining = length
    while remaining:
        chunk = stream.read(min(CHUNK, remaining))
        if not chunk:
            raise OSError(f"short read at 0x{start:X}; expected {length} bytes")
        digest.update(chunk)
        remaining -= len(chunk)
    return digest.hexdigest()


def inspect_cat(path: Path) -> dict:
    file_size, candidates = scan_file(path)
    records = []
    with path.open("rb") as stream:
        for index, item in enumerate(candidates):
            size = payload_size(item)
            payload_start = item["offset"] + item["header_bytes"]
            payload_end = payload_start + size if size is not None else None
            next_offset = candidates[index + 1]["offset"] if index + 1 < len(candidates) else file_size
            valid = size is not None and payload_end <= next_offset and payload_end <= file_size
            header_hash = hash_range(stream, item["offset"], item["header_bytes"])
            payload_hash = hash_range(stream, payload_start, size) if valid else None
            gap_hash = hash_range(stream, payload_end, next_offset - payload_end) if valid and next_offset > payload_end else (
                hashlib.sha256(b"").hexdigest() if valid and next_offset == payload_end else None
            )
            records.append({
                "index": index,
                "offset": item["offset"],
                "width": item["width"],
                "height": item["height"],
                "format": item["format_name"],
                "fourcc": item["fourcc"],
                "mips": item["mip_count"],
                "header_bytes": item["header_bytes"],
                "payload_bytes": size,
                "payload_valid_to_next": bool(valid),
                "header_sha256": header_hash,
                "payload_sha256": payload_hash,
                "following_gap_bytes": next_offset - payload_end if valid else None,
                "following_gap_sha256": gap_hash,
            })
    return {"path": path.name, "file_bytes": file_size, "records": records}


def fingerprint(record: dict):
    if not record["payload_valid_to_next"]:
        return ("INVALID", record["index"], record["offset"])
    return (
        record["width"], record["height"], record["format"], record["fourcc"],
        record["mips"], record["payload_bytes"], record["payload_sha256"],
    )


def compare_pair(left: dict, right: dict) -> list[str]:
    a, b = left["records"], right["records"]
    lines = [
        "",
        f"PAIR: {left['path']} <=> {right['path']}",
        f"file_bytes: {left['file_bytes']} vs {right['file_bytes']}",
        f"validated_DDS_candidates: {len(a)} vs {len(b)}",
        f"supported_and_boundary_valid_payloads: {sum(x['payload_valid_to_next'] for x in a)} vs {sum(x['payload_valid_to_next'] for x in b)}",
    ]

    fa = [fingerprint(x) for x in a]
    fb = [fingerprint(x) for x in b]
    matcher = difflib.SequenceMatcher(a=fa, b=fb, autojunk=False)
    matching = [block for block in matcher.get_matching_blocks() if block.size]
    matched = sum(block.size for block in matching)
    lines.append(f"aligned_identical_payload_records: {matched}")
    lines.append("matching_sequence_blocks (left_index,right_index,count):")
    if matching:
        for block in matching:
            lines.append(f"  {block.a},{block.b},{block.size}")
    else:
        lines.append("  none")

    if len(a) == len(b):
        header_equal = sum(x["header_sha256"] == y["header_sha256"] for x, y in zip(a, b))
        payload_equal = sum(fingerprint(x) is not None and fingerprint(x) == fingerprint(y) for x, y in zip(a, b))
        gap_equal = sum(
            x["following_gap_sha256"] is not None
            and x["following_gap_sha256"] == y["following_gap_sha256"]
            for x, y in zip(a, b)
        )
        lines += [
            f"same_ordinal_header_hashes: {header_equal}/{len(a)}",
            f"same_ordinal_payload_fingerprints: {payload_equal}/{len(a)}",
            f"same_ordinal_following_gap_hashes: {gap_equal}/{len(a)}",
        ]
    else:
        lines.append("same_ordinal_* comparisons: skipped because candidate counts differ")

    lines.append("first_mismatches_or_unmatched_records:")
    shown = 0
    for tag, i1, i2, j1, j2 in matcher.get_opcodes():
        if tag == "equal":
            continue
        lines.append(f"  {tag}: left[{i1}:{i2}] right[{j1}:{j2}]")
        for side, records, start, end in (("L", a, i1, i2), ("R", b, j1, j2)):
            for rec in records[start:min(end, start + 3)]:
                lines.append(
                    f"    {side} idx={rec['index']} off=0x{rec['offset']:X} "
                    f"{rec['format']} {rec['width']}x{rec['height']} "
                    f"mips={rec['mips']} payload={rec['payload_bytes']} "
                    f"valid={rec['payload_valid_to_next']} "
                    f"payload_sha={rec['payload_sha256']}"
                )
        shown += 1
        if shown >= 12:
            lines.append("  ... additional mismatch blocks omitted")
            break
    return lines


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("field_dir", type=Path, help="GameData/Model/Field directory")
    parser.add_argument("--pairs", default="bg71.cat:bg_int_C.cat,bg72.cat:bg_int_D.cat",
                        help="Comma-separated CAT pairs, each written left.cat:right.cat")
    parser.add_argument("-o", "--output", type=Path, required=True, help="Output report path")
    args = parser.parse_args()

    root = args.field_dir.expanduser().resolve()
    if not root.is_dir():
        parser.error(f"Field directory not found: {root}")

    pairs = []
    for raw in args.pairs.split(","):
        names = raw.strip().split(":")
        if len(names) != 2 or not all(names):
            parser.error(f"Invalid pair: {raw}")
        pairs.append(names)

    cache = {}
    lines = [
        "SENRAN KAGURA - CAT PAIR DDS HEADER/PAYLOAD COMPARISON",
        "MODE: READ ONLY; no DDS files extracted and no CAT source modified.",
        f"Field directory: {root}",
        "Payload hashes are computed only for supported BC formats (BC1-BC5) and DX10 BC7.",
        "Unsupported or boundary-overlapping candidates are marked invalid and are not payload-hashed.",
    ]
    errors = []
    for left_name, right_name in pairs:
        results = []
        for name in (left_name, right_name):
            if name not in cache:
                path = root / name
                if not path.is_file():
                    errors.append(f"NOT FOUND: {path}")
                    continue
                try:
                    cache[name] = inspect_cat(path)
                except (OSError, ValueError, struct.error) as exc:
                    errors.append(f"{name}: {exc}")
                    continue
            results.append(cache[name])
        if len(results) == 2:
            lines.extend(compare_pair(results[0], results[1]))

    if errors:
        lines += ["", "ERRORS", *errors]
    lines += ["", "No texture payloads were extracted; source CAT files were not modified.", ""]
    output = args.output.expanduser().resolve()
    output.parent.mkdir(parents=True, exist_ok=True)
    output.write_text("\n".join(lines), encoding="utf-8", newline="\n")
    print(f"Pairs requested: {len(pairs)}")
    print(f"CAT files scanned: {len(cache)}")
    print(f"Errors: {len(errors)}")
    print(f"Report: {output}")
    return 0 if not errors else 1


if __name__ == "__main__":
    raise SystemExit(main())
