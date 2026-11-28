#!/usr/bin/env python3
"""Read-only detailed audit of DDS candidate gaps skipped by the Field scanner.

The report classifies every consecutive DDS-candidate pair whose intervening
region could not be fully evaluated by the current supported payload-size
model. It does not extract textures or modify CAT files.

For unsupported formats, the exact payload end is unknown: the report labels
the bytes after the header and before the next candidate as an unresolved
region, not as a proven metadata gap.
"""
from __future__ import annotations

import argparse
import struct
from collections import Counter, defaultdict
from pathlib import Path

from senran_cat_dds_signature_scan import scan_file


def payload_size(item: dict) -> int | None:
    """Estimate a single 2D surface's BC mip-chain size for supported formats."""
    fmt = item["format_name"]
    if fmt == "RGB/other (24 bpp)":
        # Field CAT evidence shows tightly packed RGB24 surfaces: observed
        # payload lengths match width * height * 3 for every mip level,
        # including 1x256 -> 768 bytes and 512x512 with 4 mips -> 1,044,480.
        # Do not apply DWORD row padding unless the file's pitch proves it.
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
        # DXGI_FORMAT_BC7_UNORM (98), Texture2D (3), one array element only.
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


def describe(item: dict, index: int) -> str:
    return (
        f"candidate={index} offset=0x{item['offset']:X} "
        f"format={item['format_name']} fourCC={item['fourcc']!r} "
        f"dimensions={item['width']}x{item['height']} mips={item['mip_count']} "
        f"header_bytes={item['header_bytes']}"
    )


def audit_file(path: Path, root: Path, max_gap_bytes: int) -> dict:
    file_size, candidates = scan_file(path)
    findings = []
    counts = Counter()

    for index, (previous, following) in enumerate(zip(candidates, candidates[1:])):
        size = payload_size(previous)
        payload_start = previous["offset"] + previous["header_bytes"]
        next_offset = following["offset"]

        base = {
            "left_index": index,
            "right_index": index + 1,
            "previous": previous,
            "following": following,
            "payload_start": payload_start,
            "next_offset": next_offset,
            "estimated_payload_bytes": size,
        }

        if size is None:
            reason = "unsupported_format_or_resource"
            # Payload boundary is unknown; this is only the unresolved interval.
            base["region_start"] = payload_start
            base["region_end"] = next_offset
            base["region_bytes"] = max(0, next_offset - payload_start)
            base["boundary_status"] = "unknown_payload_end"
        else:
            payload_end = payload_start + size
            gap_size = next_offset - payload_end
            if gap_size < 0:
                reason = "payload_overlaps_next_candidate"
                base["region_start"] = payload_start
                base["region_end"] = payload_end
                base["region_bytes"] = size
                base["boundary_status"] = "calculated_payload_crosses_next_header"
            elif gap_size > max_gap_bytes:
                reason = "gap_exceeds_size_limit"
                base["region_start"] = payload_end
                base["region_end"] = next_offset
                base["region_bytes"] = gap_size
                base["boundary_status"] = "payload_end_calculated"
            elif gap_size == 0:
                continue
            else:
                # This is an evaluable gap; it is not part of the skipped set.
                continue

        base["reason"] = reason
        counts[reason] += 1
        findings.append(base)

    return {
        "path": path.relative_to(root).as_posix(),
        "file_bytes": file_size,
        "candidate_count": len(candidates),
        "findings": findings,
        "counts": counts,
    }


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("field_dir", type=Path, help="GameData/Model/Field directory")
    parser.add_argument("-o", "--output", type=Path,
                        help="Output report (default: senran_field_skipped_dds_gap_audit.txt in field_dir)")
    parser.add_argument("--max-files", type=int, default=0,
                        help="Optional file limit for a quick test; 0 scans all CAT files")
    parser.add_argument("--max-gap-bytes", type=int, default=65536,
                        help="Maximum gap size to inspect (default: 65536)")
    args = parser.parse_args()

    root = args.field_dir.expanduser().resolve()
    if not root.is_dir():
        parser.error(f"Field directory not found: {root}")
    if args.max_gap_bytes < 0:
        parser.error("--max-gap-bytes must be zero or greater")

    output = (args.output.expanduser().resolve() if args.output
              else root / "senran_field_skipped_dds_gap_audit.txt")
    files = sorted(
        (p for p in root.rglob("*") if p.is_file() and p.suffix.lower() == ".cat"),
        key=lambda p: p.as_posix().lower(),
    )
    if args.max_files > 0:
        files = files[:args.max_files]

    results = []
    errors = []
    for number, path in enumerate(files, 1):
        try:
            results.append(audit_file(path, root, args.max_gap_bytes))
            if number % 50 == 0:
                print(f"Scanned {number}/{len(files)} CAT files...")
        except (OSError, ValueError, struct.error) as exc:
            errors.append(f"{path.relative_to(root).as_posix()}: {exc}")

    reason_totals = Counter()
    for result in results:
        reason_totals.update(result["counts"])

    lines = [
        "SENRAN KAGURA - FIELD SKIPPED DDS GAP DETAIL AUDIT",
        "MODE: READ ONLY; no DDS payload extracted and no CAT source modified.",
        f"Field directory: {root}",
        f"CAT files scanned: {len(results)}",
        f"CAT scan errors: {len(errors)}",
        f"Validated DDS candidates: {sum(x['candidate_count'] for x in results)}",
        f"Skipped candidate transitions detailed: {sum(reason_totals.values())}",
        f"Maximum inspectable gap bytes: {args.max_gap_bytes}",
        "",
        "REASON SUMMARY",
        "-" * 72,
    ]
    for reason in (
        "unsupported_format_or_resource",
        "payload_overlaps_next_candidate",
        "gap_exceeds_size_limit",
    ):
        lines.append(f"{reason}: {reason_totals[reason]}")

    lines += [
        "",
        "DETAILS",
        "=" * 72,
    ]
    for result in results:
        for finding in result["findings"]:
            previous = finding["previous"]
            following = finding["following"]
            lines += [
                "",
                f"[{result['path']}]",
                f"reason={finding['reason']}",
                f"candidate_pair={finding['left_index']}->{finding['right_index']}",
                "previous=" + describe(previous, finding["left_index"]),
                "following=" + describe(following, finding["right_index"]),
                f"region_status={finding['boundary_status']}",
                f"region=0x{finding['region_start']:X}..0x{finding['region_end']:X}",
                f"region_bytes={finding['region_bytes']}",
                f"estimated_payload_bytes={finding['estimated_payload_bytes']}",
            ]
            if finding["estimated_payload_bytes"] is None:
                lines.append("NOTE: payload size/end is unknown; region is NOT a proven metadata gap.")
            elif finding["boundary_status"] == "calculated_payload_crosses_next_header":
                lines.append("NOTE: calculated payload crosses the next candidate header; size/format model may be wrong.")
            else:
                lines.append("NOTE: payload end was calculated, but the remaining gap exceeded the configured inspection limit.")

    if errors:
        lines += ["", "ERRORS", "-" * 72, *errors]
    lines += [
        "",
        "This audit reports skipped candidate transitions; it does not prove their contents are textures or metadata.",
        "DX10 BC7 size estimation is limited to a single 2D array element.",
        "No DDS payload was extracted. No source CAT file was modified.",
        "",
    ]
    output.parent.mkdir(parents=True, exist_ok=True)
    output.write_text("\n".join(lines), encoding="utf-8", newline="\n")

    print(f"CAT files scanned: {len(results)}")
    print(f"Skipped transitions detailed: {sum(reason_totals.values())}")
    for reason, count in reason_totals.items():
        print(f"{reason}: {count}")
    print(f"CAT scan errors: {len(errors)}")
    print(f"Report: {output}")
    return 0 if not errors else 1


if __name__ == "__main__":
    raise SystemExit(main())
