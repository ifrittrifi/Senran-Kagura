#!/usr/bin/env python3
"""Find exact 32 KiB gap slices inside any 32 KiB window of validated DDS payloads.

Read-only. Scans Field CAT files, computes supported payload lengths using the
existing all-format audit model, validates each payload boundary, then hashes
32 KiB windows every 4 KiB through each payload. No CAT data is modified.
"""
from __future__ import annotations

import argparse
import hashlib
import struct
from collections import Counter, defaultdict
from pathlib import Path

from senran_cat_dds_signature_scan import scan_file
from senran_field_gap_32k_all_format_payload_match_audit import (
    TARGET_BYTES, collect_gap_slices, parse_gap_report, payload_size, sha256_range,
)

WINDOW_STEP = 4096


def scan_payload_windows(root: Path):
    windows = defaultdict(list)
    files = sorted(
        (p for p in root.rglob("*") if p.is_file() and p.suffix.lower() == ".cat"),
        key=lambda p: p.as_posix().lower(),
    )
    files_scanned = candidates_seen = payloads_valid = windows_hashed = 0
    format_payloads = Counter()
    errors = []
    for path in files:
        try:
            file_size, candidates = scan_file(path)
            files_scanned += 1
            with path.open("rb") as stream:
                for index, item in enumerate(candidates):
                    candidates_seen += 1
                    size = payload_size(item)
                    if size is None or size < TARGET_BYTES:
                        continue
                    start = item["offset"] + item["header_bytes"]
                    end = start + size
                    next_offset = candidates[index + 1]["offset"] if index + 1 < len(candidates) else file_size
                    if end > next_offset or end > file_size:
                        continue
                    payloads_valid += 1
                    fmt = item["format_name"]
                    format_payloads[fmt] += 1
                    last_start = end - TARGET_BYTES
                    for offset in range(start, last_start + 1, WINDOW_STEP):
                        digest = sha256_range(stream, offset, TARGET_BYTES)
                        windows[digest].append({
                            "file": path.relative_to(root).as_posix(),
                            "header_offset": item["offset"],
                            "window_start": offset,
                            "window_end": offset + TARGET_BYTES,
                            "format": fmt,
                            "width": item["width"],
                            "height": item["height"],
                            "mips": item["mip_count"],
                            "payload_bytes": size,
                        })
                        windows_hashed += 1
        except (OSError, ValueError, struct.error) as exc:
            errors.append(f"{path.relative_to(root).as_posix()}: {exc}")
    return windows, files_scanned, candidates_seen, payloads_valid, windows_hashed, format_payloads, errors


def self_test():
    import tempfile
    from tempfile import TemporaryDirectory

    data = bytes(range(256)) * 256
    with tempfile.TemporaryFile() as stream:
        stream.write(b"prefix" + data + b"suffix")
        assert sha256_range(stream, 6, TARGET_BYTES) == hashlib.sha256(data[:TARGET_BYTES]).hexdigest()
        assert sha256_range(stream, 6 + WINDOW_STEP, TARGET_BYTES) == hashlib.sha256(data[WINDOW_STEP:WINDOW_STEP + TARGET_BYTES]).hexdigest()

    assert payload_size({"format_name":"BC1/DXT1","width":512,"height":256,"mip_count":1}) == 65536
    assert payload_size({"format_name":"BC3/DXT5","width":256,"height":256,"mip_count":1}) == 65536
    assert payload_size({"format_name":"RGB/other (24 bpp)","width":128,"height":128,"mip_count":1}) == 49152

    # Exercise the actual scanner: a marker at +4 KiB must be found, while
    # a payload crossing the next candidate header must be rejected.
    global scan_file
    original_scan_file = scan_file
    try:
        with TemporaryDirectory() as temp_dir:
            root = Path(temp_dir)
            sample = root / "sample.cat"
            marker = bytes(range(256)) * 128
            blob = bytearray(65536)
            blob[WINDOW_STEP:WINDOW_STEP + TARGET_BYTES] = marker
            sample.write_bytes(blob)

            scan_file = lambda path: (len(blob), [{
                "offset": 0, "header_bytes": 0, "format_name": "BC1/DXT1",
                "width": 512, "height": 256, "mip_count": 1,
            }])
            result = scan_payload_windows(root)
            windows, scanned, candidates, valid, count, formats, errors = result
            marker_hash = hashlib.sha256(marker).hexdigest()
            assert scanned == 1 and candidates == 1 and valid == 1
            assert count == 9 and not errors
            assert any(item["window_start"] == WINDOW_STEP for item in windows[marker_hash])
            assert formats["BC1/DXT1"] == 1

            scan_file = lambda path: (len(blob), [
                {"offset": 0, "header_bytes": 0, "format_name": "BC1/DXT1",
                 "width": 512, "height": 256, "mip_count": 1},
                {"offset": 32768, "header_bytes": 128, "format_name": "BC1/DXT1",
                 "width": 256, "height": 256, "mip_count": 1},
            ])
            result = scan_payload_windows(root)
            assert result[3] == 0  # first payload would overlap the next header
    finally:
        scan_file = original_scan_file

    print("SELF-TEST: PASS (range hashing, 4 KiB window detection, payload-boundary rejection, BC1/BC3/RGB24 sizing)")
    return 0


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("field_dir", nargs="?", type=Path)
    parser.add_argument("gap_audit_report", nargs="?", type=Path)
    parser.add_argument("-o", "--output", type=Path, default=Path("senran_field_gap_32k_sliding_payload_match_audit.txt"))
    parser.add_argument("--self-test", action="store_true")
    args = parser.parse_args()
    if args.self_test:
        return self_test()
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
        parser.error("No detailed gap records found; use the RGB24 gap audit report")
    gap_slices, eligible, gap_errors = collect_gap_slices(root, rows)
    payload_windows, files_scanned, candidates, valid_payloads, window_count, format_counts, scan_errors = scan_payload_windows(root)
    errors = gap_errors + scan_errors
    matches = [(h, occ, payload_windows[h]) for h, occ in gap_slices.items() if h in payload_windows]
    lines = [
        "SENRAN KAGURA - FIELD GAP 32 KiB / SLIDING DDS PAYLOAD WINDOW MATCH AUDIT",
        "MODE: READ ONLY; exact SHA-256 comparison against 32 KiB payload windows at 4 KiB intervals.",
        f"Field CAT files scanned: {files_scanned}",
        f"DDS candidates inspected: {candidates}",
        f"Gap records parsed: {len(rows)}",
        f"Eligible gap records: {eligible}",
        f"Unique gap-slice hashes: {len(gap_slices)}",
        f"Validated payloads >= 32 KiB: {valid_payloads}",
        f"Payload windows hashed: {window_count}",
        f"Unique payload-window hashes: {len(payload_windows)}",
        "Validated payloads by format:",
    ]
    for fmt, count in sorted(format_counts.items()):
        lines.append(f"  {fmt}: {count}")
    lines += [
        f"Gap-slice hashes matching payload windows: {len(matches)}",
        f"Matching gap-slice occurrences: {sum(len(x[1]) for x in matches)}",
        "", "MATCHED RANGES", "=" * 76,
    ]
    if not matches:
        lines.append("No exact SHA-256 matches found.")
    for digest, gap_occ, payload_occ in sorted(matches):
        lines.append(f"sha256={digest}")
        for g in gap_occ:
            lines.append(f"  GAP {g['file']} pair={g['pair']} slot={g['slot']} offset=0x{g['offset']:X}")
        for p in payload_occ:
            lines.append(
                f"  DDS {p['file']} header=0x{p['header_offset']:X} "
                f"window=0x{p['window_start']:X}..0x{p['window_end']:X} "
                f"{p['format']} {p['width']}x{p['height']} mips={p['mips']} "
                f"payload_bytes={p['payload_bytes']}"
            )
    lines += ["", "ERRORS", "=" * 76]
    lines.extend(errors if errors else ["None"])
    lines += [
        "", "Interpretation: exact matches prove byte identity for the compared 32 KiB windows only.",
        "No match does not rule out partial matches shorter than 32 KiB, unaligned offsets below the 4 KiB step, unsupported formats, or non-DDS resources.",
        "Payload size models inherit the limitations documented in the all-format 32 KiB audit, including tightly packed RGB24 and restricted DX10 BC7.",
        "No DDS files were extracted; no original CAT files were modified.", "",
    ]
    output.parent.mkdir(parents=True, exist_ok=True)
    output.write_text("\n".join(lines), encoding="utf-8", newline="\n")
    print(f"Field CAT files scanned: {files_scanned}")
    print(f"DDS candidates inspected: {candidates}")
    print(f"Eligible gap records: {eligible}")
    print(f"Validated payloads >= 32 KiB: {valid_payloads}")
    print(f"Payload windows hashed: {window_count}")
    print(f"Exact matches: {len(matches)}")
    print(f"Errors: {len(errors)}")
    print(f"Report: {output}")
    return 0 if not errors else 1


if __name__ == "__main__":
    raise SystemExit(main())
