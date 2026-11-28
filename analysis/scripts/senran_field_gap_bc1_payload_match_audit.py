#!/usr/bin/env python3
"""Match five-way gap subranges against validated 256x256 BC1 DDS payloads.

Read-only: hashes only reported gap slices and candidate BC1 payload byte ranges.
No DDS extraction and no CAT modification.
"""
from __future__ import annotations

import argparse
import hashlib
import re
import struct
import tempfile
from collections import defaultdict
from pathlib import Path

from senran_cat_dds_signature_scan import scan_file

CHUNK = 1024 * 1024
TARGET_BYTES = 256 * 256 // 2  # BC1: 4x4 blocks, 8 bytes per block = 32,768


def sha256_range(stream, start: int, length: int) -> str:
    stream.seek(start)
    digest = hashlib.sha256()
    remaining = length
    while remaining:
        chunk = stream.read(min(CHUNK, remaining))
        if not chunk:
            raise OSError(f"short read at 0x{stream.tell():X}")
        digest.update(chunk)
        remaining -= len(chunk)
    return digest.hexdigest()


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


def bc1_payload_size(item: dict) -> int | None:
    if item["format_name"] != "BC1/DXT1":
        return None
    total = 0
    for level in range(max(1, item["mip_count"])):
        w = max(1, item["width"] >> level)
        h = max(1, item["height"] >> level)
        total += max(1, (w + 3) // 4) * max(1, (h + 3) // 4) * 8
    return total


def scan_bc1_payloads(root: Path) -> tuple[dict[str, list[dict]], int, int, list[str]]:
    matches = defaultdict(list)
    files_scanned = candidates_seen = 0
    errors = []
    files = sorted((p for p in root.rglob("*") if p.is_file() and p.suffix.lower() == ".cat"),
                   key=lambda p: p.as_posix().lower())
    for path in files:
        try:
            file_size, candidates = scan_file(path)
            files_scanned += 1
            with path.open("rb") as stream:
                for index, item in enumerate(candidates):
                    candidates_seen += 1
                    if (item["format_name"] != "BC1/DXT1"
                            or item["width"] != 256 or item["height"] != 256
                            or item["mip_count"] != 1):
                        continue
                    length = bc1_payload_size(item)
                    start = item["offset"] + item["header_bytes"]
                    end = start + length
                    next_offset = candidates[index + 1]["offset"] if index + 1 < len(candidates) else file_size
                    if length != TARGET_BYTES or end > next_offset or end > file_size:
                        continue
                    digest = sha256_range(stream, start, length)
                    matches[digest].append({
                        "file": path.relative_to(root).as_posix(),
                        "header_offset": item["offset"],
                        "payload_start": start,
                        "payload_end": end,
                        "bytes": length,
                    })
        except (OSError, ValueError, struct.error) as exc:
            errors.append(f"{path.relative_to(root).as_posix()}: {exc}")
    return matches, files_scanned, candidates_seen, errors


def run_self_test() -> int:
    data = bytes(range(256)) * 128
    with tempfile.TemporaryFile() as f:
        f.write(b"prefix" + data + b"suffix")
        digest = sha256_range(f, 6, len(data))
    assert digest == hashlib.sha256(data).hexdigest()
    assert TARGET_BYTES == 32768
    print("SELF-TEST: PASS (range hashing and BC1 256x256 payload size)")
    return 0


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("field_dir", nargs="?", type=Path)
    parser.add_argument("gap_audit_report", nargs="?", type=Path)
    parser.add_argument("-o", "--output", type=Path,
                        default=Path("senran_field_gap_bc1_payload_match_audit.txt"))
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
        parser.error(f"Five-way report not found: {report}")

    rows = parse_gap_report(report.read_text(encoding="utf-8", errors="replace"))
    if not rows:
        parser.error("No detailed gap records found; supply senran_field_skipped_dds_gap_audit_rgb24.txt, not the five-way hash summary")
    subranges = defaultdict(list)
    errors = []
    eligible_gap_records = sum(1 for row in rows if row["unit"] == TARGET_BYTES and row["bytes"] >= 5 * TARGET_BYTES)
    for row in rows:
        path = (root / row["file"]).resolve()
        if root not in path.parents:
            errors.append(f"{row['file']} {row['pair']}: path escapes Field directory")
            continue
        if row["end"] - row["start"] != row["bytes"] or row["unit"] != TARGET_BYTES:
            continue
        if row["bytes"] < 5 * TARGET_BYTES or not path.is_file():
            continue
        if row["end"] > path.stat().st_size:
            errors.append(f"{row['file']} {row['pair']}: gap exceeds file size")
            continue
        with path.open("rb") as stream:
            for slot in range(5):
                start = row["start"] + slot * TARGET_BYTES
                digest = sha256_range(stream, start, TARGET_BYTES)
                subranges[digest].append({
                    "file": row["file"], "pair": row["pair"],
                    "slot": slot + 1, "offset": start,
                })

    payloads, files_scanned, candidates_seen, scan_errors = scan_bc1_payloads(root)
    errors.extend(scan_errors)
    lines = [
        "SENRAN KAGURA - FIELD GAP / BC1 DDS PAYLOAD MATCH AUDIT",
        "MODE: READ ONLY; hashes reported 32,768-byte gap slices and validated BC1 payloads only.",
        f"Field CAT files scanned: {files_scanned}",
        f"DDS candidates inspected: {candidates_seen}",
        f"Gap records parsed: {len(rows)}",
        f"Gap records eligible for 32,768-byte slots: {eligible_gap_records}",
        f"Unique gap-slice hashes: {len(subranges)}",
        f"Unique validated 256x256 BC1 payload hashes: {len(payloads)}",
        f"Gap-slice hashes matching at least one DDS payload: {sum(1 for h in subranges if h in payloads)}",
        f"Total gap-slice occurrences matching DDS payloads: {sum(len(v) for h,v in subranges.items() if h in payloads)}",
        "",
        "MATCHED GAP SLICES AND DDS PAYLOADS",
        "=" * 76,
    ]
    matched = [(h, occ, payloads[h]) for h, occ in subranges.items() if h in payloads]
    if not matched:
        lines.append("No exact SHA-256 matches found.")
    for digest, occurrences, payload_records in sorted(matched, key=lambda x: (x[0])):
        lines.append(f"sha256={digest}")
        for occ in occurrences:
            lines.append(f"  GAP {occ['file']} pair={occ['pair']} slot={occ['slot']} offset=0x{occ['offset']:X}")
        for rec in payload_records:
            lines.append(f"  DDS {rec['file']} header=0x{rec['header_offset']:X} payload=0x{rec['payload_start']:X}..0x{rec['payload_end']:X}")
    lines += ["", "UNMATCHED GAP SLICE SUMMARY", "=" * 76]
    for digest, occurrences in sorted(subranges.items()):
        if digest not in payloads:
            lines.append(f"sha256={digest} occurrences={len(occurrences)}")
    if errors:
        lines += ["", "ERRORS", "=" * 76, *errors]
    lines += [
        "",
        "Interpretation: an exact match proves byte identity between the 32,768-byte slice and a validated DDS payload range.",
        "It does not prove that every gap slice is a standalone texture or that unmatched slices are not textures.",
        "Only BC1/DXT1 256x256 single-mip DDS payloads are searched in this pass.",
        "No DDS files were extracted; no original CAT files were modified.",
        "",
    ]
    output.parent.mkdir(parents=True, exist_ok=True)
    output.write_text("\n".join(lines), encoding="utf-8", newline="\n")
    print(f"Field CAT files scanned: {files_scanned}")
    print(f"DDS candidates inspected: {candidates_seen}")
    print(f"Gap records parsed: {len(rows)}")
    print(f"Gap records eligible for 32,768-byte slots: {eligible_gap_records}")
    print(f"Gap-slice hashes matching at least one DDS payload: {sum(1 for h in subranges if h in payloads)}")
    print(f"Errors: {len(errors)}")
    print(f"Report: {output}")
    return 0 if not errors else 1


if __name__ == "__main__":
    raise SystemExit(main())
