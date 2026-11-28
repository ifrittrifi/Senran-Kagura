# Laporan Diagnostik UV — bg00.cat

Tanggal pencatatan: 2026-11-29
Status sumber: read-only; skrip menyatakan CAT sumber tidak dimodifikasi.

## Sumber dan hasil eksekusi

Sumber:
`GameData/Model/Field/bg00.cat`

Ukuran: 69,568,256 byte.

Skrip: `senran_uv_diagnostic_export.py`

Interpretasi uji (belum menjadi dokumentasi format final):
- UV1: pasangan uint16 pada offset record +0x18, dibagi 1023.
- UV0: pasangan int16 pada offset record +0x14, dibagi 1024.
- Normal: XYZ signed int8 pada +0x0C, dinormalisasi menjadi unit vector.

## Block 4

- Segitiga: 24,336
- Vertex: 28,392
- Indeks: 73,008
- Rentang indeks: 0x24F420–0x272E80 (146,016 byte)
- Awal vertex: 0x272EE0
- Stride: 28 byte
- Indeks maksimum: 28,391
- Indeks di luar rentang: 0
- OBJ UV1: `block4_uv1.obj`
- OBJ UV0 signed: `block4_uv0_signed.obj`

## Block 5

- Segitiga: 46,032
- Vertex: 33,291
- Indeks: 138,096
- Rentang indeks: 0x335290–0x378970 (276,192 byte)
- Awal vertex: 0x3789D0
- Stride: 28 byte
- Indeks maksimum: 33,290
- Indeks di luar rentang: 0
- OBJ UV1: `block5_uv1.obj`
- OBJ UV0 signed: `block5_uv0_signed.obj`

## Artefak yang dihasilkan

Skrip melaporkan berhasil membuat empat OBJ diagnostik:
1. `block4_uv1.obj`
2. `block4_uv0_signed.obj`
3. `block5_uv1.obj`
4. `block5_uv0_signed.obj`

Laporan skrip:
`GameData/Model/Field/senran_uv_diagnostic_export_report.txt`

Output lengkap terminal telah disimpan pengguna di:
`~/SENRAN_COMPLETION/UV/uv_diagnostic_full.txt`

## Interpretasi dan batasan

- Pemeriksaan ini mengonfirmasi ekspor empat varian OBJ berhasil dijalankan dan tidak menemukan indeks di luar rentang pada dua blok.
- Penamaan UV0/UV1, skala pembagian, dan normal adalah interpretasi skrip untuk pengujian, bukan spesifikasi format terkonfirmasi.
- Belum dilakukan inspeksi visual komparatif atas empat OBJ dengan tekstur yang cocok.
- Empat OBJ dan output terminal belum disalin ke repository; laporan ini mengarsipkan angka hasil yang disampaikan dari terminal.
- Jangan menganggap atribut tersebut berlaku universal untuk semua CAT atau semua jenis model.


## Status pengumpulan artefak lokal (2026-11-29)

Pengguna berhasil menyalin empat OBJ, laporan skrip, dan log terminal lengkap ke:
`~/SENRAN_COMPLETION/UV/`

Listing Termux menunjukkan:
- `block4_uv0_signed.obj`: 3.8 MB
- `block4_uv1.obj`: 3.9 MB
- `block5_uv0_signed.obj`: 5.4 MB
- `block5_uv1.obj`: 5.4 MB
- `senran_uv_diagnostic_export_report.txt`: 920 byte
- `uv_diagnostic_full.txt`: 1.2 KB
- Total direktori: sekitar 19 MB.

File OBJ dan laporan sumber tetap privat di perangkat pengguna dan tidak diunggah ke repository publik karena merupakan turunan aset game. SHA-256 belum dihitung; integritas file akan diverifikasi pada langkah berikutnya.
