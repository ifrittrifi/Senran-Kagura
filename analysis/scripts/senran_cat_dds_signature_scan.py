#!/usr/bin/env python3
"""Read-only scanner for embedded DDS headers inside SENRAN KAGURA CAT files.

The scanner does not extract, rename, or modify any source asset. It reports
validated DDS header candidates and their byte offsets so that texture data
can be investigated with explicit boundaries in a later step.

Usage:
  python senran_cat_dds_signature_scan.py "/path/to/bg00.cat"
  python senran_cat_dds_signature_scan.py "/path/to/bg00.cat" -o report.txt
"""
import argparse
import struct
from pathlib import Path

MAGIC = b"DDS "
CHUNK_SIZE = 4 * 1024 * 1024
DDSD_REQUIRED = 0x1 | 0x2 | 0x4 | 0x1000
FOURCC_NAMES = {
    b"DXT1": "BC1/DXT1",
    b"DXT3": "BC2/DXT3",
    b"DXT5": "BC3/DXT5",
    b"ATI1": "BC4",
    b"BC4U": "BC4",
    b"ATI2": "BC5",
    b"BC5U": "BC5",
    b"DX10": "DX10 extended header",
}


def u32(data, offset):
    return struct.unpack_from("<I", data, offset)[0]


def inspect_header(header, file_size):
    if len(header) < 128 or header[:4] != MAGIC:
        return None

    header_size = u32(header, 4)
    flags = u32(header, 8)
    height = u32(header, 12)
    width = u32(header, 16)
    pitch_or_linear = u32(header, 20)
    depth = u32(header, 24)
    mip_count = u32(header, 28)
    pf_size = u32(header, 76)
    pf_flags = u32(header, 80)
    fourcc = bytes(header[84:88])
    rgb_bits = u32(header, 88)

    # Strict structural checks reduce false positives from arbitrary "DDS " text.
    if header_size != 124 or pf_size != 32:
        return None
    if not (flags & DDSD_REQUIRED) == DDSD_REQUIRED:
        return None
    if width < 1 or height < 1 or width > 32768 or height > 32768:
        return None

    dx10 = None
    if fourcc == b"DX10":
        if len(header) < 148:
            return None
        dx10 = {
            "dxgi_format": u32(header, 128),
            "resource_dimension": u32(header, 132),
            "misc_flag": u32(header, 136),
            "array_size": u32(header, 140),
            "misc_flags2": u32(header, 144),
        }

    if fourcc == b"\x00\x00\x00\x00":
        format_name = f"RGB/other ({rgb_bits} bpp)"
    else:
        format_name = FOURCC_NAMES.get(fourcc, fourcc.decode("ascii", "replace"))

    return {
        "width": width,
        "height": height,
        "flags": flags,
        "pitch_or_linear": pitch_or_linear,
        "depth": depth,
        "mip_count": mip_count if mip_count else 1,
        "pf_flags": pf_flags,
        "fourcc": fourcc.decode("ascii", "replace"),
        "format_name": format_name,
        "dx10": dx10,
        "header_bytes": 148 if dx10 else 128,
        "remaining_bytes": max(0, file_size),
    }


def scan_file(path):
    size = path.stat().st_size
    matches = []
    seen = set()
    carry = b""
    scanned = 0

    with path.open("rb") as stream:
        while True:
            chunk = stream.read(CHUNK_SIZE)
            if not chunk:
                break

            buffer = carry + chunk
            base_offset = scanned - len(carry)
            search_from = 0

            while True:
                index = buffer.find(MAGIC, search_from)
                if index < 0:
                    break

                absolute_offset = base_offset + index
                search_from = index + 1
                if absolute_offset in seen:
                    continue
                seen.add(absolute_offset)

                resume_at = stream.tell()
                stream.seek(absolute_offset)
                header = stream.read(148)
                stream.seek(resume_at)

                parsed = inspect_header(header, size - absolute_offset)
                if parsed:
                    parsed["offset"] = absolute_offset
                    parsed["available_bytes_after_header"] = max(
                        0, size - absolute_offset - parsed["header_bytes"]
                    )
                    matches.append(parsed)

            scanned += len(chunk)
            carry = buffer[-3:]

    return size, matches


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("cat_file", help="CAT file to scan; source is read-only")
    parser.add_argument("-o", "--output", help="Report path; default beside CAT file")
    args = parser.parse_args()

    source = Path(args.cat_file).expanduser()
    if not source.is_file():
        raise SystemExit(f"ERROR: CAT file not found: {source}")

    output = Path(args.output).expanduser() if args.output else (
        source.resolve().parent / "senran_cat_dds_signature_scan.txt"
    )

    size, matches = scan_file(source)
    lines = [
        "SENRAN KAGURA - EMBEDDED DDS SIGNATURE SCAN",
        "MODE: READ ONLY; source CAT was not modified.",
        f"Source: {source.resolve()}",
        f"File size: {size} bytes",
        f"Validated DDS header candidates: {len(matches)}",
        "",
        "Candidates are header matches only. Payload boundaries, compression,",
        "mip layout, and association with a model/material are not yet proven.",
        "",
    ]

    for index, item in enumerate(matches, 1):
        lines += [
            f"[DDS CANDIDATE {index}]",
            f"offset=0x{item['offset']:X} ({item['offset']})",
            f"dimensions={item['width']}x{item['height']}",
            f"format={item['format_name']}",
            f"fourCC={item['fourcc']!r}; pixel_format_flags=0x{item['pf_flags']:X}",
            f"mip_count={item['mip_count']}; depth={item['depth']}",
            f"pitch_or_linear_size={item['pitch_or_linear']}",
            f"header_bytes={item['header_bytes']}; bytes_after_header={item['available_bytes_after_header']}",
        ]
        if item["dx10"]:
            dx = item["dx10"]
            lines.append(
                "DX10: dxgi_format={dxgi_format}, resource_dimension={resource_dimension}, "
                "misc_flag=0x{misc_flag:X}, array_size={array_size}, "
                "misc_flags2=0x{misc_flags2:X}".format(**dx)
            )
        lines.append("")

    if not matches:
        lines += [
            "No structurally valid DDS header signature was found.",
            "This does not prove the CAT contains no textures; they may use another",
            "container, compression, or encoding, or the header may be stored elsewhere.",
            "",
        ]

    lines += [
        "No texture payload was extracted.",
        "No source bytes were changed.",
        "",
    ]
    report = "\n".join(lines)
    output.parent.mkdir(parents=True, exist_ok=True)
    output.write_text(report, encoding="utf-8", newline="\n")
    print(report)
    print(f"Report: {output}")


if __name__ == "__main__":
    main()
