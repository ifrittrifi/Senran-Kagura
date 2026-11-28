#!/usr/bin/env python3
"""Read-only probe of byte gaps between embedded DDS payloads in a CAT file.

The script reads the CAT and the text report produced by
senran_cat_dds_signature_scan.py. It does not extract texture payloads or
modify the source CAT. Only bytes between a calculated DDS payload end and
the next reported DDS header are written to the diagnostic text report.
"""
from __future__ import annotations

import argparse
import hashlib
import re
from pathlib import Path


def parse_candidates(report_text: str) -> list[dict]:
    pattern = re.compile(
        r"\[DDS CANDIDATE (\d+)\]\s*\n(.*?)(?=\n\[DDS CANDIDATE|\nNo texture payload|\Z)",
        re.S,
    )
    candidates = []
    for match in pattern.finditer(report_text):
        block = match.group(2)

        def one(pattern: str, cast=str):
            found = re.search(pattern, block)
            if not found:
                raise ValueError(f"Missing field in candidate {match.group(1)}: {pattern}")
            return cast(found.group(1))

        candidate = {
            "number": int(match.group(1)),
            "offset": one(r"offset=(0x[0-9A-Fa-f]+)", lambda x: int(x, 16)),
            "width": one(r"dimensions=(\d+)x\d+", int),
            "height": one(r"dimensions=\d+x(\d+)", int),
            "format": one(r"format=([^\n]+)"),
            "mips": one(r"mip_count=(\d+)", int),
            "header_bytes": one(r"header_bytes=(\d+)", int),
        }
        dxgi = re.search(r"dxgi_format=(\d+)", block)
        candidate["dxgi_format"] = int(dxgi.group(1)) if dxgi else None
        candidates.append(candidate)
    if not candidates:
        raise ValueError("No DDS candidates found in scan report.")
    return candidates


def block_compressed_size(width: int, height: int, bytes_per_block: int, mips: int) -> int:
    total = 0
    for level in range(max(1, mips)):
        w = max(1, width >> level)
        h = max(1, height >> level)
        total += max(1, (w + 3) // 4) * max(1, (h + 3) // 4) * bytes_per_block
    return total


def payload_size(candidate: dict) -> int:
    fmt = candidate["format"]
    if fmt == "BC1/DXT1":
        block_bytes = 8
    elif fmt == "BC3/DXT5":
        block_bytes = 16
    elif fmt == "DX10 extended header":
        # DXGI_FORMAT_BC7_UNORM (98) uses 16 bytes per 4x4 block.
        if candidate["dxgi_format"] != 98:
            raise ValueError(
                f"Unsupported DX10 DXGI format {candidate['dxgi_format']} "
                f"at candidate {candidate['number']}"
            )
        block_bytes = 16
    else:
        raise ValueError(f"Unsupported format {fmt!r} at candidate {candidate['number']}")
    return block_compressed_size(
        candidate["width"], candidate["height"], block_bytes, candidate["mips"]
    )


def ascii_view(data: bytes) -> str:
    return "".join(chr(byte) if 32 <= byte <= 126 else "." for byte in data)


def main() -> int:
    parser = argparse.ArgumentParser(
        description="Inspect only inter-payload gaps between DDS candidates in a CAT (read-only)."
    )
    parser.add_argument("cat_file", type=Path, help="Path to the original CAT file")
    parser.add_argument(
        "--scan-report",
        type=Path,
        help="DDS scan text report (default: senran_cat_dds_signature_scan.txt beside CAT)",
    )
    parser.add_argument(
        "-o", "--output", type=Path,
        help="Output report (default: senran_dds_gap_probe.txt beside CAT)",
    )
    args = parser.parse_args()

    cat_path = args.cat_file
    report_path = args.scan_report or cat_path.parent / "senran_cat_dds_signature_scan.txt"
    output_path = args.output or cat_path.parent / "senran_dds_gap_probe.txt"

    if not cat_path.is_file():
        parser.error(f"CAT file not found: {cat_path}")
    if not report_path.is_file():
        parser.error(f"Scan report not found: {report_path}")

    report_text = report_path.read_text(encoding="utf-8")
    candidates = parse_candidates(report_text)
    reported_size_match = re.search(r"File size: (\d+) bytes", report_text)
    reported_size = int(reported_size_match.group(1)) if reported_size_match else None
    actual_size = cat_path.stat().st_size

    lines = [
        "SENRAN KAGURA - DDS INTER-PAYLOAD GAP PROBE",
        "MODE: READ ONLY; source CAT was not modified.",
        f"Source: {cat_path}",
        f"Scan report: {report_path}",
        f"File size: {actual_size} bytes",
    ]
    if reported_size is not None and reported_size != actual_size:
        lines.append(
            f"WARNING: scan report size ({reported_size}) differs from current CAT size."
        )

    gaps_found = 0
    overlaps = 0
    with cat_path.open("rb") as source:
        for current, following in zip(candidates, candidates[1:]):
            payload = payload_size(current)
            payload_end = current["offset"] + current["header_bytes"] + payload
            gap_start = payload_end
            gap_end = following["offset"]
            gap_size = gap_end - gap_start

            if gap_size == 0:
                continue
            if gap_size < 0:
                overlaps += 1
                lines.extend([
                    "",
                    f"[OVERLAP: candidate {current['number']} -> {following['number']}]",
                    f"calculated_payload_end=0x{payload_end:X}",
                    f"next_header=0x{gap_end:X}",
                    f"overlap_bytes={-gap_size}",
                ])
                continue

            gaps_found += 1
            source.seek(gap_start)
            gap = source.read(gap_size)
            if len(gap) != gap_size:
                raise IOError(
                    f"Short read for gap after candidate {current['number']}: "
                    f"expected {gap_size}, got {len(gap)}"
                )
            lines.extend([
                "",
                f"[GAP {gaps_found}: candidate {current['number']} -> {following['number']}]",
                f"previous_payload_end=0x{gap_start:X}",
                f"next_header=0x{gap_end:X}",
                f"gap_bytes={gap_size}",
                f"sha256={hashlib.sha256(gap).hexdigest()}",
                "hex_and_ascii:",
            ])
            for offset in range(0, len(gap), 16):
                chunk = gap[offset:offset + 16]
                hex_part = " ".join(f"{byte:02X}" for byte in chunk)
                lines.append(f"{offset:04X}: {hex_part:<47}  {ascii_view(chunk)}")

    lines.extend([
        "",
        f"Candidates: {len(candidates)}",
        f"Non-empty gaps inspected: {gaps_found}",
        f"Calculated overlaps: {overlaps}",
        "No texture payload was extracted.",
        "No source bytes were changed.",
    ])
    output_path.write_text("\n".join(lines) + "\n", encoding="utf-8")
    print("\n".join(lines[:8]))
    print(f"\nFull gap report: {output_path}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
