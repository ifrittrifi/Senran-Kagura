#!/usr/bin/env python3
"""Read-only SHA-256 comparison of five equal subranges inside large Field CAT gaps.

The script consumes the archived RGB24 gap-audit text report and reads only the
reported byte ranges from the original CAT files. It never extracts DDS data
and never modifies source CAT files.
"""
from __future__ import annotations

import argparse
import hashlib
import re
from collections import defaultdict
from pathlib import Path


def parse_findings(report_text: str) -> list[dict]:
    matches = list(re.finditer(r"(?m)^\[([^\]\r\n]+\.cat)\]\s*$", report_text))
    findings = []
    for pos, match in enumerate(matches):
        end_pos = matches[pos + 1].start() if pos + 1 < len(matches) else len(report_text)
        block = report_text[match.end():end_pos]
        region = re.search(r"(?m)^region=0x([0-9A-Fa-f]+)\.\.0x([0-9A-Fa-f]+)\s*$", block)
        size = re.search(r"(?m)^region_bytes=(\d+)\s*$", block)
        unit = re.search(r"(?m)^estimated_payload_bytes=(\d+)\s*$", block)
        pair = re.search(r"(?m)^candidate_pair=(\d+)->(\d+)\s*$", block)
        if not (region and size and unit and pair):
            continue
        findings.append({
            "file": match.group(1),
            "start": int(region.group(1), 16),
            "end": int(region.group(2), 16),
            "region_bytes": int(size.group(1)),
            "unit_bytes": int(unit.group(1)),
            "pair": f"{pair.group(1)}->{pair.group(2)}",
        })
    return findings


def hash_range(handle, start: int, length: int) -> str:
    handle.seek(start)
    digest = hashlib.sha256()
    remaining = length
    while remaining:
        chunk = handle.read(min(1024 * 1024, remaining))
        if not chunk:
            raise OSError(f"Unexpected EOF at 0x{handle.tell():X}")
        digest.update(chunk)
        remaining -= len(chunk)
    return digest.hexdigest()


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("field_dir", type=Path, help="GameData/Model/Field directory")
    parser.add_argument("audit_report", type=Path, help="senran_field_skipped_dds_gap_audit_rgb24.txt")
    parser.add_argument("-o", "--output", type=Path,
                        default=Path("senran_field_gap_fiveway_subrange_hash_audit.txt"))
    parser.add_argument("--max-records", type=int, default=0,
                        help="Optional limit for a quick test; 0 processes all findings")
    args = parser.parse_args()

    root = args.field_dir.expanduser().resolve()
    report_path = args.audit_report.expanduser().resolve()
    output = args.output.expanduser().resolve()
    if not root.is_dir():
        parser.error(f"Field directory not found: {root}")
    if not report_path.is_file():
        parser.error(f"Audit report not found: {report_path}")

    findings = parse_findings(report_path.read_text(encoding="utf-8", errors="replace"))
    if args.max_records > 0:
        findings = findings[:args.max_records]
    if not findings:
        parser.error("No valid gap records found in the supplied audit report")

    errors = []
    records = []
    slot_hashes = defaultdict(list)
    all_chunk_hashes = defaultdict(list)
    tail_hashes = defaultdict(list)

    for number, item in enumerate(findings, 1):
        path = (root / item["file"]).resolve()
        # Prevent report paths from escaping the selected Field directory.
        if root not in path.parents:
            errors.append(f"{item['file']}: path escapes Field directory")
            continue
        if item["end"] - item["start"] != item["region_bytes"]:
            errors.append(f"{item['file']} {item['pair']}: reported region length mismatch")
            continue
        if item["unit_bytes"] <= 0 or item["region_bytes"] < 5 * item["unit_bytes"]:
            errors.append(f"{item['file']} {item['pair']}: gap shorter than five estimated payload units")
            continue
        if not path.is_file():
            errors.append(f"{item['file']}: CAT file not found")
            continue

        try:
            file_size = path.stat().st_size
            if item["end"] > file_size:
                raise OSError(f"range end 0x{item['end']:X} exceeds file size 0x{file_size:X}")
            chunks = []
            with path.open("rb") as handle:
                for slot in range(5):
                    start = item["start"] + slot * item["unit_bytes"]
                    digest = hash_range(handle, start, item["unit_bytes"])
                    chunks.append(digest)
                    entry = {
                        "file": item["file"],
                        "pair": item["pair"],
                        "slot": slot + 1,
                        "offset": start,
                        "bytes": item["unit_bytes"],
                        "sha256": digest,
                    }
                    slot_hashes[slot + 1].append(entry)
                    all_chunk_hashes[digest].append(entry)

                remainder = item["region_bytes"] - 5 * item["unit_bytes"]
                tail = None
                if remainder:
                    tail_start = item["start"] + 5 * item["unit_bytes"]
                    tail_digest = hash_range(handle, tail_start, remainder)
                    tail = {
                        "offset": tail_start,
                        "bytes": remainder,
                        "sha256": tail_digest,
                    }
                    tail_hashes[tail_digest].append({
                        "file": item["file"], "pair": item["pair"], **tail
                    })

            records.append({
                **item,
                "chunks": chunks,
                "tail": tail,
                "exact_five_units": remainder == 0,
            })
        except OSError as exc:
            errors.append(f"{item['file']} {item['pair']}: {exc}")

        if number % 25 == 0:
            print(f"Processed {number}/{len(findings)} gap records...")

    repeated_all = {h: entries for h, entries in all_chunk_hashes.items() if len(entries) > 1}
    repeated_slots = {
        slot: {h: entries for h, entries in groups.items() if len(entries) > 1}
        for slot, groups in (
            (slot, _group_by_hash(entries)) for slot, entries in slot_hashes.items()
        )
    }
    within_gap_repeats = []
    for record in records:
        groups = defaultdict(list)
        for index, digest in enumerate(record["chunks"], 1):
            groups[digest].append(index)
        for digest, slots in groups.items():
            if len(slots) > 1:
                within_gap_repeats.append((record, digest, slots))

    lines = [
        "SENRAN KAGURA - FIELD GAP FIVE-WAY SUBRANGE HASH AUDIT",
        "MODE: READ ONLY; reads reported CAT ranges only; no extraction or source modification.",
        f"Field directory: {root}",
        f"Input audit report: {report_path}",
        f"Gap records parsed: {len(findings)}",
        f"Gap records successfully processed: {len(records)}",
        f"Read/parse errors: {len(errors)}",
        f"Five-unit exact divisions: {sum(r['exact_five_units'] for r in records)}",
        f"Five-unit divisions with remainder: {sum(not r['exact_five_units'] for r in records)}",
        f"Five-unit subranges hashed: {len(records) * 5}",
        f"Unique subrange hashes: {len(all_chunk_hashes)}",
        f"Hashes repeated across any subrange slots: {len(repeated_all)}",
        f"Repeated hashes within the same gap record: {len(within_gap_repeats)}",
        f"Unique non-empty tail hashes: {len(tail_hashes)}",
        "",
        "REPEATED HASHES WITHIN THE SAME SLOT POSITION",
        "=" * 72,
    ]
    for slot in sorted(repeated_slots):
        groups = repeated_slots[slot]
        lines.append(f"Slot {slot}: {len(groups)} repeated hash groups")
        for digest, entries in sorted(groups.items(), key=lambda x: (-len(x[1]), x[0])):
            lines.append(f"  sha256={digest} occurrences={len(entries)}")
            for entry in entries:
                lines.append(f"    {entry['file']} pair={entry['pair']} offset=0x{entry['offset']:X}")

    lines += ["", "REPEATED HASHES ACROSS ANY SLOT POSITIONS", "=" * 72]
    for digest, entries in sorted(repeated_all.items(), key=lambda x: (-len(x[1]), x[0])):
        lines.append(f"sha256={digest} occurrences={len(entries)}")
        for entry in entries:
            lines.append(
                f"  {entry['file']} pair={entry['pair']} slot={entry['slot']} "
                f"offset=0x{entry['offset']:X} bytes={entry['bytes']}"
            )

    lines += ["", "WITHIN-GAP REPEATED CHUNKS", "=" * 72]
    if not within_gap_repeats:
        lines.append("No identical chunk hashes were found in multiple slots of the same gap.")
    for record, digest, slots in within_gap_repeats:
        lines.append(
            f"{record['file']} pair={record['pair']} slots={','.join(map(str, slots))} sha256={digest}"
        )

    lines += ["", "NON-EMPTY TAILS AFTER FIVE ESTIMATED UNITS", "=" * 72]
    for record in records:
        if record["tail"]:
            tail = record["tail"]
            lines.append(
                f"{record['file']} pair={record['pair']} bytes={tail['bytes']} "
                f"offset=0x{tail['offset']:X} sha256={tail['sha256']}"
            )

    lines += ["", "PER-GAP FIVE-CHUNK HASHES", "=" * 72]
    for record in records:
        lines.append(
            f"{record['file']} pair={record['pair']} region=0x{record['start']:X}..0x{record['end']:X} "
            f"bytes={record['region_bytes']} unit={record['unit_bytes']} "
            f"exact_five_units={record['exact_five_units']}"
        )
        for slot, digest in enumerate(record["chunks"], 1):
            lines.append(f"  slot{slot} sha256={digest}")
        if record["tail"]:
            lines.append(f"  tail bytes={record['tail']['bytes']} sha256={record['tail']['sha256']}")

    if errors:
        lines += ["", "ERRORS", "=" * 72, *errors]
    lines += [
        "",
        "Interpretation warning: equal-sized windows are analytical slices, not proven texture/resource boundaries.",
        "Matching SHA-256 values prove byte identity of the compared windows only.",
        "No DDS was extracted. No CAT source file was modified.",
        "",
    ]
    output.parent.mkdir(parents=True, exist_ok=True)
    output.write_text("\n".join(lines), encoding="utf-8", newline="\n")

    print(f"Gap records parsed: {len(findings)}")
    print(f"Gap records processed: {len(records)}")
    print(f"Read/parse errors: {len(errors)}")
    print(f"Five-unit exact divisions: {sum(r['exact_five_units'] for r in records)}")
    print(f"Repeated hashes across subranges: {len(repeated_all)}")
    print(f"Repeated hashes within same gap: {len(within_gap_repeats)}")
    print(f"Report: {output}")
    return 0 if not errors else 1


def _group_by_hash(entries: list[dict]) -> dict[str, list[dict]]:
    grouped = defaultdict(list)
    for entry in entries:
        grouped[entry["sha256"]].append(entry)
    return grouped


if __name__ == "__main__":
    raise SystemExit(main())
