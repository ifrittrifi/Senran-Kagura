#!/usr/bin/env python3
"""Read-only cross-CAT audit for DDS payload gaps containing material identifiers.

Scans CAT files below GameData/Model/Field using the existing DDS header scanner.
It never extracts DDS payloads and never modifies original CAT files.
"""
from __future__ import annotations

import argparse
import hashlib
import re
from collections import Counter, defaultdict
from pathlib import Path

from senran_cat_dds_signature_scan import scan_file

NAME_PATTERN = re.compile(rb"([A-Za-z][A-Za-z0-9_]{2,}),")


def compressed_payload_size(item: dict) -> int | None:
    fmt = item["format_name"]
    if fmt == "BC1/DXT1":
        block_bytes = 8
    elif fmt == "BC3/DXT5":
        block_bytes = 16
    elif fmt == "DX10 extended header":
        dx10 = item.get("dx10") or {}
        if dx10.get("dxgi_format") != 98:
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


def extract_identifiers(gap: bytes) -> list[str]:
    found = []
    for match in NAME_PATTERN.finditer(gap):
        try:
            value = match.group(1).decode("ascii")
        except UnicodeDecodeError:
            continue
        if value.startswith("bg") or value in {"non_add", "non_mul"}:
            found.append(value)
    return list(dict.fromkeys(found))


def audit_file(path: Path, root: Path, max_gap_bytes: int):
    size, candidates = scan_file(path)
    findings = []
    skipped = 0
    with path.open("rb") as stream:
        for previous, following in zip(candidates, candidates[1:]):
            payload = compressed_payload_size(previous)
            if payload is None:
                skipped += 1
                continue
            gap_start = previous["offset"] + previous["header_bytes"] + payload
            gap_end = following["offset"]
            gap_size = gap_end - gap_start
            if gap_size <= 0:
                if gap_size < 0:
                    skipped += 1
                continue
            if gap_size > max_gap_bytes:
                skipped += 1
                continue
            stream.seek(gap_start)
            gap = stream.read(gap_size)
            if len(gap) != gap_size:
                skipped += 1
                continue
            identifiers = extract_identifiers(gap)
            if identifiers:
                findings.append({
                    "previous": previous,
                    "following": following,
                    "gap_start": gap_start,
                    "gap_end": gap_end,
                    "gap_size": gap_size,
                    "sha256": hashlib.sha256(gap).hexdigest(),
                    "identifiers": identifiers,
                })
    return {
        "path": path.relative_to(root).as_posix(),
        "size": size,
        "candidate_count": len(candidates),
        "findings": findings,
        "skipped": skipped,
    }


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("field_dir", type=Path, help="GameData/Model/Field directory")
    parser.add_argument("-o", "--output", type=Path,
                        help="Output report (default: senran_field_material_texture_audit.txt in field_dir)")
    parser.add_argument("--max-files", type=int, default=0,
                        help="Optional file limit for a quick test; 0 scans all CAT files")
    parser.add_argument("--max-gap-bytes", type=int, default=65536,
                        help="Ignore gaps larger than this size (default: 65536)")
    args = parser.parse_args()

    root = args.field_dir.expanduser().resolve()
    if not root.is_dir():
        parser.error(f"Field directory not found: {root}")
    output = args.output.expanduser().resolve() if args.output else root / "senran_field_material_texture_audit.txt"
    files = sorted((p for p in root.rglob("*") if p.is_file() and p.suffix.lower() == ".cat"),
                   key=lambda p: p.as_posix().lower())
    if args.max_files > 0:
        files = files[:args.max_files]

    results = []
    errors = []
    for index, path in enumerate(files, 1):
        try:
            result = audit_file(path, root, args.max_gap_bytes)
            results.append(result)
            if index % 50 == 0:
                print(f"Scanned {index}/{len(files)} CAT files...")
        except (OSError, ValueError, struct.error) as exc:
            errors.append(f"{path.relative_to(root).as_posix()}: {exc}")

    total_candidates = sum(x["candidate_count"] for x in results)
    all_findings = [(x["path"], f) for x in results for f in x["findings"]]
    identifier_counts = Counter(name for _, f in all_findings for name in f["identifiers"])
    hash_groups = defaultdict(list)
    for path, finding in all_findings:
        hash_groups[finding["sha256"]].append((path, finding))

    lines = [
        "SENRAN KAGURA - FIELD DDS / MATERIAL METADATA CROSS-CAT AUDIT",
        "MODE: READ ONLY; CAT payloads were not extracted and source files were not modified.",
        f"Field directory: {root}",
        f"CAT files scanned: {len(results)}",
        f"CAT scan errors: {len(errors)}",
        f"Validated DDS candidates: {total_candidates}",
        f"Gaps containing material-like identifiers: {len(all_findings)}",
        f"Unique identifiers: {len(identifier_counts)}",
        f"Skipped candidate gaps (unsupported format, overlap, or size limit): {sum(x['skipped'] for x in results)}",
        "",
        "IDENTIFIER FREQUENCY",
        "-" * 72,
    ]
    for name, count in sorted(identifier_counts.items()):
        lines.append(f"{name}\t{count}")
    lines += ["", "GAP FINDINGS", "=" * 72]
    for path, finding in all_findings:
        prev, nxt = finding["previous"], finding["following"]
        lines += [
            "",
            f"[{path}]",
            f"previous_candidate_offset=0x{prev['offset']:X} ({prev['format_name']} {prev['width']}x{prev['height']})",
            f"following_candidate_offset=0x{nxt['offset']:X} ({nxt['format_name']} {nxt['width']}x{nxt['height']})",
            f"gap_range=0x{finding['gap_start']:X}..0x{finding['gap_end']:X}",
            f"gap_bytes={finding['gap_size']}",
            f"sha256={finding['sha256']}",
            "identifiers=" + ", ".join(finding["identifiers"]),
        ]
    duplicate_groups = [items for items in hash_groups.values() if len(items) > 1]
    lines += ["", "BYTE-IDENTICAL GAP GROUPS", "-" * 72]
    if not duplicate_groups:
        lines.append("No byte-identical metadata gaps found.")
    else:
        for items in duplicate_groups:
            lines.append(f"sha256={items[0][1]['sha256']}")
            for path, finding in items:
                lines.append(f"  {path} gap_bytes={finding['gap_size']} identifiers={','.join(finding['identifiers'])}")
    if errors:
        lines += ["", "ERRORS", "-" * 72, *errors]
    lines += ["", "No DDS texture payload was extracted.", "No original CAT file was modified.", ""]
    output.parent.mkdir(parents=True, exist_ok=True)
    output.write_text("\n".join(lines), encoding="utf-8")
    print(f"CAT files scanned: {len(results)}")
    print(f"Validated DDS candidates: {total_candidates}")
    print(f"Gaps with identifiers: {len(all_findings)}")
    print(f"Unique identifiers: {len(identifier_counts)}")
    print(f"Report: {output}")
    return 0 if not errors else 1


if __name__ == "__main__":
    import struct
    raise SystemExit(main())
