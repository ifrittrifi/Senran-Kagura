#!/usr/bin/env python3
# SENRAN KAGURA Burst Re:Newal - Field asset inventory
# READ ONLY: scans file metadata and reads only the first 128 bytes of each .cat.
# It does not modify or extract any original game asset.

import argparse
import os
from collections import Counter, defaultdict
from datetime import datetime
from pathlib import Path

HEADER_SIZE = 128
REPORT_NAME = "senran_field_asset_inventory.txt"


def human_size(value):
    units = ("B", "KiB", "MiB", "GiB", "TiB")
    amount = float(value)
    for unit in units:
        if amount < 1024 or unit == units[-1]:
            return f"{amount:.2f} {unit}"
        amount /= 1024


def resolve_folder(argument):
    if argument:
        folder = Path(argument).expanduser()
        if folder.is_dir():
            return folder.resolve()
        raise SystemExit(f"Folder tidak ditemukan: {folder}")

    candidates = [
        Path.cwd() / "GameData" / "Model" / "Field",
        Path.cwd() / "Field",
        Path.cwd(),
    ]
    for candidate in candidates:
        if candidate.is_dir() and candidate.name.lower() == "field":
            return candidate.resolve()
    raise SystemExit(
        "Folder GameData/Model/Field tidak ditemukan.\n"
        "Jalankan dari folder utama game atau berikan path:\n"
        "python senran_field_asset_inventory.py \"/path/ke/GameData/Model/Field\""
    )


def hex_dump(data):
    lines = []
    for offset in range(0, len(data), 16):
        chunk = data[offset:offset + 16]
        hex_part = " ".join(f"{byte:02X}" for byte in chunk)
        ascii_part = "".join(chr(byte) if 32 <= byte <= 126 else "." for byte in chunk)
        lines.append(f"  {offset:04X}: {hex_part:<47}  |{ascii_part}|")
    return "\n".join(lines)


def main():
    parser = argparse.ArgumentParser(
        description="Inventaris read-only aset GameData/Model/Field."
    )
    parser.add_argument(
        "folder", nargs="?",
        help="Path folder Field; default mencari GameData/Model/Field dari direktori aktif."
    )
    parser.add_argument(
        "-o", "--output",
        help="Path laporan output; default senran_field_asset_inventory.txt di folder Field."
    )
    args = parser.parse_args()

    root = resolve_folder(args.folder)
    output = Path(args.output).expanduser().resolve() if args.output else root / REPORT_NAME

    files = []
    for current, dirs, names in os.walk(root):
        dirs.sort()
        for name in sorted(names):
            path = Path(current) / name
            try:
                if path.resolve() == output:
                    continue
                if path.is_file():
                    files.append(path)
            except OSError:
                continue

    files.sort(key=lambda p: str(p.relative_to(root)).lower())

    ext_counts = Counter()
    ext_sizes = defaultdict(int)
    cat_files = []
    total_size = 0
    errors = []

    for path in files:
        try:
            size = path.stat().st_size
            ext = path.suffix.lower() or "[tanpa ekstensi]"
            ext_counts[ext] += 1
            ext_sizes[ext] += size
            total_size += size
            if path.suffix.lower() == ".cat":
                cat_files.append((path, size))
        except OSError as exc:
            errors.append(f"{path}: {exc}")

    lines = []
    add = lines.append
    add("SENRAN KAGURA BURST RE:NEWAL - FIELD ASSET INVENTORY")
    add("=" * 68)
    add("MODE: READ ONLY")
    add("Aset asli tidak diubah. Untuk setiap .cat hanya 128 byte pertama yang dibaca.")
    add(f"Waktu laporan: {datetime.now().astimezone().isoformat(timespec='seconds')}")
    add(f"Folder: {root}")
    add("")
    add("RINGKASAN")
    add("-" * 68)
    add(f"Jumlah file: {len(files)}")
    add(f"Jumlah file .cat: {len(cat_files)}")
    add(f"Total ukuran: {human_size(total_size)} ({total_size} bytes)")
    add("")
    add("RINGKASAN BERDASARKAN EKSTENSI")
    add("-" * 68)
    add(f"{'Ekstensi':<22} {'Jumlah':>10} {'Ukuran':>16}")
    for ext, count in sorted(ext_counts.items(), key=lambda item: (-ext_sizes[item[0]], item[0])):
        add(f"{ext:<22} {count:>10} {human_size(ext_sizes[ext]):>16}")
    add("")
    add("DAFTAR SELURUH FILE")
    add("-" * 68)
    for path in files:
        try:
            size = path.stat().st_size
            add(f"{path.relative_to(root)}\t{size}\t{human_size(size)}")
        except OSError as exc:
            add(f"{path.relative_to(root)}\tERROR: {exc}")
    add("")
    add("DAFTAR FILE CAT (URUTAN UKURAN TERBESAR)")
    add("-" * 68)
    for path, size in sorted(cat_files, key=lambda item: (-item[1], str(item[0]).lower())):
        add(f"{path.relative_to(root)}\t{size}\t{human_size(size)}")
    add("")
    add("HEADER 128 BYTE PERTAMA SETIAP FILE CAT")
    add("=" * 68)

    for index, (path, size) in enumerate(sorted(cat_files, key=lambda item: str(item[0]).lower()), 1):
        relative = path.relative_to(root)
        add("")
        add(f"[CAT {index}/{len(cat_files)}] {relative}")
        add(f"Ukuran: {size} bytes ({human_size(size)})")
        try:
            with path.open("rb") as stream:
                header = stream.read(HEADER_SIZE)
            add(f"Byte terbaca: {len(header)}")
            add(hex_dump(header) if header else "  [FILE KOSONG]")
            printable = "".join(chr(b) if 32 <= b <= 126 else "." for b in header)
            add(f"ASCII: {printable}")
        except OSError as exc:
            add(f"ERROR membaca header: {exc}")

    if errors:
        add("")
        add("ERROR METADATA")
        add("-" * 68)
        add("\n".join(errors))

    report = "\n".join(lines) + "\n"
    output.parent.mkdir(parents=True, exist_ok=True)
    output.write_text(report, encoding="utf-8")
    print("Selesai. Tidak ada aset game yang diubah.")
    print(f"Folder diperiksa : {root}")
    print(f"Jumlah file      : {len(files)}")
    print(f"Jumlah CAT       : {len(cat_files)}")
    print(f"Laporan          : {output}")


if __name__ == "__main__":
    main()
