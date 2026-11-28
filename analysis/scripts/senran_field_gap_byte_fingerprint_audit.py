#!/usr/bin/env python3
"""Read-only byte fingerprint audit for unresolved DDS regions in Field CAT files.

Consumes the detailed gap report produced by
senran_field_skipped_dds_gap_audit.py and reads only the listed byte ranges.
It never extracts DDS files and never writes to CAT sources.
"""
from __future__ import annotations

import argparse
import hashlib
import math
import re
from collections import Counter, defaultdict
from pathlib import Path

SECTION_RE = re.compile(r"^\[([^\]]+\.cat)\]$", re.M)
FIELD_RE = {
    "reason": re.compile(r"^reason=(.+)$", re.M),
    "region": re.compile(r"^region=0x([0-9A-Fa-f]+)\.\.0x([0-9A-Fa-f]+)$", re.M),
    "pair": re.compile(r"^candidate_pair=(.+)$", re.M),
    "status": re.compile(r"^region_status=(.+)$", re.M),
    "previous": re.compile(r"^previous=(.+)$", re.M),
    "following": re.compile(r"^following=(.+)$", re.M),
}


def extract_matches(pattern: re.Pattern, text: str):
    m = pattern.search(text)
    return m.groups() if m else None


def printable_runs(data: bytes, minimum: int = 5):
    runs = []
    current = bytearray()
    for value in data:
        if 32 <= value <= 126:
            current.append(value)
        else:
            if len(current) >= minimum:
                runs.append(current.decode("ascii", "replace"))
            current.clear()
    if len(current) >= minimum:
        runs.append(current.decode("ascii", "replace"))
    return runs


def fingerprint(path: Path, start: int, end: int):
    length = end - start
    digest = hashlib.sha256()
    counts = [0] * 256
    zero_count = 0
    printable_count = 0
    runs = []
    run = bytearray()
    first = bytearray()
    tail = bytearray()
    with path.open("rb") as stream:
        stream.seek(start)
        remaining = length
        while remaining:
            chunk = stream.read(min(1024 * 1024, remaining))
            if not chunk:
                raise EOFError(f"unexpected EOF at 0x{stream.tell():X}")
            remaining -= len(chunk)
            digest.update(chunk)
            if len(first) < 64:
                first.extend(chunk[:64 - len(first)])
            tail.extend(chunk)
            if len(tail) > 64:
                del tail[:-64]
            for b in chunk:
                counts[b] += 1
                zero_count += (b == 0)
                printable_count += (32 <= b <= 126)
                if 32 <= b <= 126:
                    run.append(b)
                else:
                    if len(run) >= 5 and len(runs) < 200:
                        runs.append(run.decode("ascii", "replace"))
                    run.clear()
        if len(run) >= 5 and len(runs) < 200:
            runs.append(run.decode("ascii", "replace"))
    entropy = 0.0
    if length:
        for count in counts:
            if count:
                p = count / length
                entropy -= p * math.log2(p)
    top = sorted(enumerate(counts), key=lambda x: (-x[1], x[0]))[:8]
    return {
        "size": length, "sha256": digest.hexdigest(),
        "zero_pct": 100.0 * zero_count / length if length else 0.0,
        "printable_pct": 100.0 * printable_count / length if length else 0.0,
        "entropy": entropy, "top": top,
        "first": bytes(first).hex(" "),
        "last": bytes(tail).hex(" "),
        "strings": runs,
    }


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("field_dir", type=Path, help="GameData/Model/Field directory")
    ap.add_argument("detail_report", type=Path, help="Existing skipped DDS gap detail report")
    ap.add_argument("-o", "--output", type=Path, required=True, help="Output TXT path")
    args = ap.parse_args()

    root = args.field_dir.expanduser().resolve()
    report_path = args.detail_report.expanduser().resolve()
    output = args.output.expanduser().resolve()
    if not root.is_dir():
        ap.error(f"Field directory not found: {root}")
    if not report_path.is_file():
        ap.error(f"Detail report not found: {report_path}")

    report = report_path.read_text(encoding="utf-8", errors="replace")
    headers = list(SECTION_RE.finditer(report))
    records = []
    for i, header in enumerate(headers):
        end_pos = headers[i + 1].start() if i + 1 < len(headers) else len(report)
        block = report[header.end():end_pos]
        reason = extract_matches(FIELD_RE["reason"], block)
        region = extract_matches(FIELD_RE["region"], block)
        pair = extract_matches(FIELD_RE["pair"], block)
        status = extract_matches(FIELD_RE["status"], block)
        previous = extract_matches(FIELD_RE["previous"], block)
        following = extract_matches(FIELD_RE["following"], block)
        if not (reason and region and pair and status):
            continue
        records.append({
            "file": header.group(1),
            "reason": reason[0],
            "start": int(region[0], 16),
            "end": int(region[1], 16),
            "pair": pair[0],
            "status": status[0],
            "previous": previous[0] if previous else "n/a",
            "following": following[0] if following else "n/a",
        })

    results = []
    errors = []
    for rec in records:
        source = root / rec["file"]
        if not source.is_file():
            errors.append(f"{rec['file']} pair {rec['pair']}: CAT file missing")
            continue
        if rec["start"] < 0 or rec["end"] < rec["start"] or rec["end"] > source.stat().st_size:
            errors.append(f"{rec['file']} pair {rec['pair']}: invalid range 0x{rec['start']:X}..0x{rec['end']:X}")
            continue
        try:
            fp = fingerprint(source, rec["start"], rec["end"])
            results.append((rec, fp))
        except (OSError, EOFError) as exc:
            errors.append(f"{rec['file']} pair {rec['pair']}: {exc}")

    by_hash = defaultdict(list)
    for rec, fp in results:
        by_hash[fp["sha256"]].append(rec)

    lines = [
        "SENRAN KAGURA - FIELD DDS UNRESOLVED REGION BYTE FINGERPRINT AUDIT",
        "MODE: READ ONLY; hashes/statistics only; no DDS extraction; CAT files unchanged.",
        f"Field directory: {root}",
        f"Input detail report: {report_path}",
        f"Regions parsed: {len(records)}",
        f"Regions fingerprinted: {len(results)}",
        f"Read errors: {len(errors)}",
        "",
        "IMPORTANT: gap_exceeds_size_limit regions begin after an estimated supported payload.",
        "unsupported_format_or_resource regions have UNKNOWN payload ends and may contain texture data.",
        "Byte statistics do not establish whether a region is metadata, texture payload, padding, or another resource.",
        "",
        "SUMMARY BY REASON",
    ]
    for reason in ("gap_exceeds_size_limit", "unsupported_format_or_resource", "payload_overlaps_next_candidate"):
        group = [(r, f) for r, f in results if r["reason"] == reason]
        lines.append(f"{reason}: {len(group)}")
        if group:
            sizes = Counter(f["size"] for _, f in group)
            lines.append("  sizes: " + ", ".join(f"{size} bytes x {count}" for size, count in sorted(sizes.items())))
    lines += ["", "REPEATED IDENTICAL REGION HASHES"]
    repeated = [(h, items) for h, items in by_hash.items() if len(items) > 1]
    lines.append(f"Repeated hash groups: {len(repeated)}")
    for digest, items in sorted(repeated, key=lambda x: (-len(x[1]), x[0])):
        lines.append(f"SHA256={digest} occurrences={len(items)} size={items[0]['end']-items[0]['start']}")
        for item in items:
            lines.append(f"  {item['file']} pair={item['pair']} reason={item['reason']} range=0x{item['start']:X}..0x{item['end']:X}")

    lines += ["", "REGION DETAILS"]
    for rec, fp in results:
        lines += [
            "",
            f"[{rec['file']}] pair={rec['pair']} reason={rec['reason']}",
            f"range=0x{rec['start']:X}..0x{rec['end']:X} bytes={fp['size']} boundary={rec['status']}",
            f"sha256={fp['sha256']}",
            f"zero_bytes={fp['zero_pct']:.2f}% printable_ascii={fp['printable_pct']:.2f}% entropy={fp['entropy']:.4f} bits/byte",
            "top_bytes=" + ", ".join(f"0x{b:02X}:{n}" for b, n in fp["top"]),
            f"first_64={fp['first']}",
            f"last_64={fp['last']}",
            "previous=" + rec["previous"],
            "following=" + rec["following"],
        ]
        if fp["strings"]:
            lines.append("printable_strings=" + " | ".join(fp["strings"]))
        else:
            lines.append("printable_strings=(none >= 5 chars)")

    if errors:
        lines += ["", "ERRORS", *errors]
    lines += ["", "No CAT source bytes were modified.", ""]
    output.parent.mkdir(parents=True, exist_ok=True)
    output.write_text("\n".join(lines), encoding="utf-8", newline="\n")
    print(f"Regions parsed: {len(records)}")
    print(f"Regions fingerprinted: {len(results)}")
    print(f"Read errors: {len(errors)}")
    print(f"Repeated identical region hash groups: {len(repeated)}")
    print(f"Report: {output}")
    return 0 if not errors else 1


if __name__ == "__main__":
    raise SystemExit(main())
