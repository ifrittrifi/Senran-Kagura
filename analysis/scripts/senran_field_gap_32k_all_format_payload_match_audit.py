#!/usr/bin/env python3
"""Match 32 KiB Field gap slices against all validated DDS payloads of 32 KiB.

Read-only. Supports BC1-BC5, single-element 2D DX10 BC7, and tightly packed
RGB24 using the project's current size model. Only payloads whose calculated
end does not cross the next DDS header or CAT file boundary are hashed.
No texture extraction or CAT modification is performed.
"""
from __future__ import annotations

import argparse
import hashlib
import re
import struct
import tempfile
from collections import Counter, defaultdict
from pathlib import Path

from senran_cat_dds_signature_scan import scan_file

TARGET_BYTES = 32768
CHUNK = 1024 * 1024


def sha256_range(stream, start: int, length: int) -> str:
    if start < 0 or length < 0:
        raise ValueError("negative range")
    stream.seek(start)
    digest = hashlib.sha256()
    remaining = length
    while remaining:
        data = stream.read(min(CHUNK, remaining))
        if not data:
            raise OSError(f"short read at 0x{stream.tell():X}")
        digest.update(data)
        remaining -= len(data)
    return digest.hexdigest()


def payload_size(item: dict) -> int | None:
    fmt = item["format_name"]
    if fmt == "RGB/other (24 bpp)":
        return sum(
            max(1, item["width"] >> level)
            * max(1, item["height"] >> level) * 3
            for level in range(max(1, item["mip_count"]))
        )
    if fmt in {"BC1/DXT1", "BC4"}:
        block_bytes = 8
    elif fmt in {"BC2/DXT3", "BC3/DXT5", "BC5"}:
        block_bytes = 16
    elif fmt == "DX10 extended header":
        dx10 = item.get("dx10") or {}
        if (dx10.get("dxgi_format") != 98
                or dx10.get("resource_dimension") != 3
                or dx10.get("array_size") != 1):
            return None
        block_bytes = 16
    else:
        return None

    total = 0
    for level in range(max(1, item["mip_count"])):
        width = max(1, item["width"] >> level)
        height = max(1, item["height"] >> level)
        total += max(1, (width + 3) // 4) * max(1, (height + 3) // 4) * block_bytes
    return total


def parse_gap_report(text: str) -> list[dict]:
    headers = list(re.finditer(r"(?m)^\[([^\]\r\n]+\.cat)\]\s*$", text))
    rows = []
    for i, header in enumerate(headers):
        end = headers[i + 1].start() if i + 1 < len(headers) else len(text)
        block = text[header.end():end]
        region = re.search(r"(?m)^region=0x([0-9A-Fa-f]+)\.\.0x([0-9A-Fa-f]+)\s*$", block)
        size = re.search(r"(?m)^region_bytes=(\d+)\s*$", block)
        unit = re.search(r"(?m)^estimated_payload_bytes=(\d+)\s*$", block)
        pair = re.search(r"(?m)^candidate_pair=(\d+)->(\d+)\s*$", block)
        if region and size and unit and pair:
            rows.append({
                "file": header.group(1),
                "start": int(region.group(1), 16),
                "end": int(region.group(2), 16),
                "bytes": int(size.group(1)),
                "unit": int(unit.group(1)),
                "pair": f"{pair.group(1)}->{pair.group(2)}",
            })
    return rows


def collect_gap_slices(root: Path, rows: list[dict]):
    slices = defaultdict(list)
    errors = []
    eligible = 0
    for row in rows:
        if row["unit"] != TARGET_BYTES or row["bytes"] < 5 * TARGET_BYTES:
            continue
        path = (root / row["file"]).resolve()
        if root not in path.parents:
            errors.append(f"{row['file']} {row['pair']}: path escapes Field directory")
            continue
        if row["end"] - row["start"] != row["bytes"] or not path.is_file():
            errors.append(f"{row['file']} {row['pair']}: invalid range or missing CAT")
            continue
        if row["end"] > path.stat().st_size:
            errors.append(f"{row['file']} {row['pair']}: gap exceeds CAT size")
            continue
        eligible += 1
        with path.open("rb") as stream:
            for slot in range(5):
                start = row["start"] + slot * TARGET_BYTES
                digest = sha256_range(stream, start, TARGET_BYTES)
                slices[digest].append({
                    "file": row["file"], "pair": row["pair"],
                    "slot": slot + 1, "offset": start,
                })
    return slices, eligible, errors


def scan_payloads(root: Path):
    payloads = defaultdict(list)
    format_counts = Counter()
    files_scanned = candidates_seen = supported_valid = 0
    errors = []
    files = sorted(
        (p for p in root.rglob("*") if p.is_file() and p.suffix.lower() == ".cat"),
        key=lambda p: p.as_posix().lower(),
    )
    for path in files:
        try:
            file_size, candidates = scan_file(path)
            files_scanned += 1
            with path.open("rb") as stream:
                for index, item in enumerate(candidates):
                    candidates_seen += 1
                    size = payload_size(item)
                    if size != TARGET_BYTES:
                        continue
                    start = item["offset"] + item["header_bytes"]
                    end = start + size
                    next_offset = candidates[index + 1]["offset"] if index + 1 < len(candidates) else file_size
                    if end > next_offset or end > file_size:
                        continue
                    supported_valid += 1
                    fmt = item["format_name"]
                    format_counts[fmt] += 1
                    digest = sha256_range(stream, start, size)
                    payloads[digest].append({
                        "file": path.relative_to(root).as_posix(),
                        "header_offset": item["offset"],
                        "payload_start": start,
                        "payload_end": end,
                        "format": fmt,
                        "fourcc": item["fourcc"],
                        "width": item["width"],
                        "height": item["height"],
                        "mips": item["mip_count"],
                        "bytes": size,
                    })
        except (OSError, ValueError, struct.error) as exc:
            errors.append(f"{path.relative_to(root).as_posix()}: {exc}")
    return payloads, files_scanned, candidates_seen, supported_valid, format_counts, errors


def run_self_test() -> int:
    test_items = [
        ({"format_name": "BC1/DXT1", "width": 256, "height": 256, "mip_count": 1}, 32768),
        ({"format_name": "BC3/DXT5", "width": 128, "height": 256, "mip_count": 1}, 32768),
        ({"format_name": "BC4", "width": 256, "height": 256, "mip_count": 1}, 32768),
        ({"format_name": "BC5", "width": 128, "height": 128, "mip_count": 1}, 16384),
        ({"format_name": "RGB/other (24 bpp)", "width": 128, "height": 64, "mip_count": 1}, 24576),
        ({"format_name": "DX10 extended header", "width": 128, "height": 256, "mip_count": 1,
          "dx10": {"dxgi_format": 98, "resource_dimension": 3, "array_size": 1}}, 32768),
    ]
    for item, expected in test_items:
        actual = payload_size(item)
        assert actual == expected, (item, actual, expected)
    assert payload_size({
        "format_name": "DX10 extended header", "width": 128, "height": 128,
        "mip_count": 1,
        "dx10": {"dxgi_format": 98, "resource_dimension": 3, "array_size": 2},
    }) is None
    data = bytes(range(256)) * 128
    with tempfile.TemporaryFile() as stream:
        stream.write(b"prefix" + data + b"suffix")
        assert sha256_range(stream, 6, len(data)) == hashlib.sha256(data).hexdigest()
    print("SELF-TEST: PASS (BC1-BC5/RGB24/BC7 sizing, DX10 array rejection, range hashing)")
    return 0


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("field_dir", nargs="?", type=Path)
    parser.add_argument("gap_audit_report", nargs="?", type=Path)
    parser.add_argument("-o", "--output", type=Path,
                        default=Path("senran_field_gap_32k_all_format_payload_match_audit.txt"))
    parser.add_argument("--self-test", action="store_true")
    args = parser.parse_args()
    if args.self_test:
        return run_self_test()
    if args.field_dir is None or args.gap_audit_report is None:
        parser.error("field_dir and gap_audit_report are required unless --self-test is used")
    root = args.field_dir.expanduser().resolve()
    report = args.gap_audit_report.expanduser().resolve()
    output = args.output.expanduser().resolve()
    if not root.is_dir():
        parser.error(f"Field directory not found: {root}")
    if not report.is_file():
        parser.error(f"Gap audit report not found: {report}")
    rows = parse_gap_report(report.read_text(encoding="utf-8", errors="replace"))
    if not rows:
        parser.error("No detailed gap records found; use senran_field_skipped_dds_gap_audit_rgb24.txt")

    slices, eligible, errors = collect_gap_slices(root, rows)
    payloads, files_scanned, candidates_seen, valid_count, format_counts, scan_errors = scan_payloads(root)
    errors.extend(scan_errors)
    matched = [(digest, occ, payloads[digest]) for digest, occ in slices.items() if digest in payloads]

    lines = [
        "SENRAN KAGURA - FIELD GAP 32 KiB / ALL SUPPORTED DDS FORMAT PAYLOAD MATCH AUDIT",
        "MODE: READ ONLY; exact SHA-256 comparison of 32,768-byte gap slices and validated DDS payloads.",
        "Supported models: BC1-BC5, DX10 BC7 Texture2D array_size=1, and tightly packed RGB24.",
        f"Field CAT files scanned: {files_scanned}",
        f"DDS candidates inspected: {candidates_seen}",
        f"Gap records parsed: {len(rows)}",
        f"Gap records eligible for five 32 KiB slices: {eligible}",
        f"Unique gap-slice hashes: {len(slices)}",
        f"Validated DDS payloads exactly 32 KiB: {valid_count}",
        f"Unique validated DDS payload hashes: {len(payloads)}",
        "Payload counts by format:",
    ]
    for fmt, count in sorted(format_counts.items()):
        lines.append(f"  {fmt}: {count}")
    lines += [
        f"Gap-slice hashes matching at least one DDS payload: {len(matched)}",
        f"Total matching gap-slice occurrences: {sum(len(occ) for _, occ, _ in matched)}",
        "",
        "MATCHED RANGES",
        "=" * 76,
    ]
    if not matched:
        lines.append("No exact SHA-256 matches found.")
    for digest, occurrences, records in sorted(matched):
        lines.append(f"sha256={digest}")
        for occ in occurrences:
            lines.append(f"  GAP {occ['file']} pair={occ['pair']} slot={occ['slot']} offset=0x{occ['offset']:X}")
        for rec in records:
            lines.append(
                f"  DDS {rec['file']} header=0x{rec['header_offset']:X} "
                f"payload=0x{rec['payload_start']:X}..0x{rec['payload_end']:X} "
                f"{rec['format']} {rec['width']}x{rec['height']} mips={rec['mips']}"
            )
    lines += ["", "UNMATCHED GAP SLICE HASHES", "=" * 76]
    for digest, occurrences in sorted(slices.items()):
        if digest not in payloads:
            lines.append(f"sha256={digest} occurrences={len(occurrences)}")
    if errors:
        lines += ["", "ERRORS", "=" * 76, *errors]
    lines += [
        "",
        "Interpretation: an exact match proves byte identity only for the compared 32 KiB ranges.",
        "No match does not rule out partial payload matches, other payload lengths, unsupported resources, or unrecognized encodings.",
        "RGB24 sizing assumes tightly packed rows as observed in the current Field evidence; per-file pitch/row padding is not modeled.",
        "BC7 is limited to DXGI format 98, Texture2D, one array element. Other DX10 resources are excluded.",
        "No DDS files were extracted; no original CAT files were modified.",
        "",
    ]
    output.parent.mkdir(parents=True, exist_ok=True)
    output.write_text("\n".join(lines), encoding="utf-8", newline="\n")
    print(f"Field CAT files scanned: {files_scanned}")
    print(f"DDS candidates inspected: {candidates_seen}")
    print(f"Gap records parsed: {len(rows)}")
    print(f"Eligible gap records: {eligible}")
    print(f"Validated DDS payloads exactly 32 KiB: {valid_count}")
    print(f"Exact hash matches: {len(matched)}")
    print(f"Errors: {len(errors)}")
    print(f"Report: {output}")
    return 0 if not errors else 1


if __name__ == "__main__":
    raise SystemExit(main())
