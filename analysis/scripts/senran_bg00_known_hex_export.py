#!/usr/bin/env python3
"""Re-export known bg00.cat hex ranges for SENRAN KAGURA research.

READ ONLY: the source CAT is opened in binary read mode and never modified.
This produces a NEW reproducible dump; it does not claim to restore the
verbatim full hex dump previously pasted into chat.
"""
from pathlib import Path
import argparse
import re

DEFAULT_SOURCE = (
    "/storage/emulated/0/GAMES/PC/SENRAN KAGURA Burst Re Newal/"
    "GameData/Model/Field/bg00.cat"
)
DEFAULT_OUTPUT = (
    "/storage/emulated/0/Download/senran_bg00_known_hex_ranges.txt"
)
RANGES = [
    (0x100, 256, "range from earlier chat hex excerpt"),
    (0x3C0, 320, "second range from earlier inspection command"),
    (0x500, 128, "TMD check sample"),
    (0x25800, 128, "TMD check sample"),
    (0x157900, 128, "Block 3 base sample"),
]


def hexdump(data: bytes, base: int) -> list[str]:
    rows = []
    for i in range(0, len(data), 16):
        chunk = data[i:i + 16]
        hex_part = " ".join(f"{b:02X}" for b in chunk)
        ascii_part = "".join(chr(b) if 32 <= b <= 126 else "." for b in chunk)
        rows.append(f"{base + i:08X}: {hex_part:<47}  |{ascii_part}|")
    return rows


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--source", default=DEFAULT_SOURCE)
    parser.add_argument("--output", default=DEFAULT_OUTPUT)
    args = parser.parse_args()

    source = Path(args.source)
    output = Path(args.output)
    if not source.is_file():
        raise SystemExit(f"ERROR: source CAT not found: {source}")

    size = source.stat().st_size
    report = [
        "SENRAN KAGURA — BG00.CAT KNOWN-RANGE HEX RE-EXPORT",
        "NEW READ-ONLY EXPORT; NOT THE ORIGINAL FULL CHAT DUMP",
        f"Source: {source}",
        f"Source size: {size} bytes",
        "",
    ]

    with source.open("rb") as f:
        for offset, length, note in RANGES:
            report += [
                f"===== OFFSET 0x{offset:X} | LENGTH {length} | {note} ====="
            ]
            if offset >= size:
                report.append("OUT OF FILE")
                report.append("")
                continue
            f.seek(offset)
            data = f.read(min(length, size - offset))
            report.extend(hexdump(data, offset))
            report.append(f"Bytes read: {len(data)}")
            report.append("")

        f.seek(0)
        data = f.read()
    report.append("===== ASCII MARKER SCAN: tmd0 =====")
    markers = [m.start() for m in re.finditer(b"tmd0", data)]
    report.append(f"Count: {len(markers)}")
    report.extend(f"0x{pos:X}" for pos in markers[:500])
    if len(markers) > 500:
        report.append(f"... {len(markers) - 500} additional markers omitted")
    report.append("")
    report.append("Source CAT was opened read-only and was not modified.")

    output.parent.mkdir(parents=True, exist_ok=True)
    output.write_text("\n".join(report) + "\n", encoding="utf-8")
    print("\n".join(report))
    print(f"\nSaved: {output}")


if __name__ == "__main__":
    main()
