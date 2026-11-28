# Status Teknis — SENRAN KAGURA Burst Re:Newal

Pembaruan: 2026-11-29

## Posisi proyek

**Tahap 2: analisis dan validasi format aset — berlangsung.**

Penelitian awal container dan geometri telah menghasilkan pemetaan TMD, validasi blok, ekspor OBJ Block 4–5, pemeriksaan topologi, inventaris GameData, dan empat ekspor UV diagnostik. Belum ada implementasi runtime Switch, build NRO, boot game, atau gameplay yang terverifikasi.

## Hasil terukur

### Container dan geometri

- Target: `GameData/Model/Field/bg00.cat`.
- Ukuran: 69,568,256 byte.
- Block 3: base 0x157900.
- Block 4: base 0x24F200; batas 0x335100.
- Block 5: base 0x335100; batas 0x45C400.
- Block 4: 28,392 vertex, 24,336 segitiga, 73,008 indeks.
- Block 5: 33,291 vertex, 46,032 segitiga, 138,096 indeks.
- Kandidat stride vertex: 28 byte.
- Tiga float32 pertama pada record digunakan sebagai XYZ pada ekspor OBJ.
- Pemeriksaan indeks uint16 tidak menemukan indeks di luar rentang pada data yang diuji.

### Diagnostik UV terbaru

Skrip `senran_uv_diagnostic_export.py` berhasil dijalankan pada `bg00.cat` dan melaporkan bahwa sumber CAT tidak dimodifikasi.

| Properti | Block 4 | Block 5 |
|---|---:|---:|
| Segitiga | 24,336 | 46,032 |
| Vertex | 28,392 | 33,291 |
| Indeks | 73,008 | 138,096 |
| Rentang indeks | 0x24F420–0x272E80 | 0x335290–0x378970 |
| Ukuran rentang indeks | 146,016 byte | 276,192 byte |
| Awal vertex | 0x272EE0 | 0x3789D0 |
| Stride | 28 byte | 28 byte |
| Indeks maksimum | 28,391 | 33,290 |
| Indeks di luar rentang | 0 | 0 |

Empat OBJ diagnostik berhasil dibuat dan kemudian dikumpulkan dalam folder lokal `~/SENRAN_COMPLETION/UV/` bersama laporan skrip dan log terminal lengkap. Listing Termux melaporkan total sekitar 19 MB:
- `block4_uv1.obj`
- `block4_uv0_signed.obj`
- `block5_uv1.obj`
- `block5_uv0_signed.obj`

Interpretasi skrip:
- UV1 kandidat: pasangan uint16 pada +0x18, dibagi 1023.
- UV0 kandidat: pasangan int16 pada +0x14, dibagi 1024.
- Normal kandidat: XYZ signed int8 pada +0x0C, dinormalisasi ke unit length.

Interpretasi tersebut adalah hipotesis pengujian, bukan dokumentasi format yang sudah dikonfirmasi. Artefak lokal tidak diunggah ke repository publik karena berasal dari aset game; laporan angka hasil tersimpan pada `analysis/reports/bg00_uv_diagnostic_2026-11-29.md`. Output terminal lengkap disimpan lokal pengguna di `~/SENRAN_COMPLETION/UV/uv_diagnostic_full.txt`.

### Atribut vertex

Kandidat layout record 28 byte:
- +0x00: XYZ float32 × 3.
- +0x0C: kandidat normal int8 × 3.
- +0x0F: byte belum diketahui.
- +0x10: kandidat RGBA uint8 × 4.
- +0x14: kandidat UV0 int16 × 2.
- +0x18: kandidat UV1 uint16 × 2.

**Belum final:** semantik normal, warna, UV, skala UV, dan konsistensi layout lintas jenis aset.

### Topologi

- Block 4: 4,056 komponen; setiap komponen yang terukur berisi 7 vertex dan 6 segitiga.
- Block 5: 1,233 komponen: 959 berisi 21 vertex, 137 berisi 25 vertex, dan 137 berisi 71 vertex.
- Pemeriksaan terdahulu tidak menemukan segitiga zero-area, indeks berulang dalam segitiga, atau vertex tidak terpakai.
- Boundary edge/vertex: Block 4 sebanyak 24,336; Block 5 sebanyak 18,084.
- Uji proximity bersifat diagnostik dan tidak membuktikan seam terbuka.
- Pengamatan visual menyatakan area berupa perbukitan dan geometri tampak menyatu; ini bukan pengukuran numerik.

### Aset dan inventaris

- OBJ Block 4: 28,392 vertex dan 24,336 face.
- OBJ Block 5: 33,291 vertex dan 46,032 face.
- Keduanya tersedia dalam arsip field_bg00_block4_5_obj_exports.zip; hash lengkap tercatat pada laporan manifest aset.
- Inventaris GameData: 6,231 CAT (~16.36 GiB), 111 AWB, 140 ACB, 5 USM, 7 LDS, dan 3,211 BIN.
- Tidak ditemukannya ekstensi GXT/DDS/TMD terpisah tidak membuktikan format tersebut tidak tertanam dalam CAT.

## Pekerjaan yang masih terbuka

1. Inspeksi visual dan perbandingan empat OBJ UV dengan tekstur yang sesuai.
2. Validasi UV dan atribut vertex pada sampel aset tambahan.
3. Petakan material dan referensi tekstur dalam CAT.
4. Identifikasi struktur model, skeleton, animasi, dan level.
5. Spesifikasikan container dan implementasikan parser yang dapat diuji.
6. Bangun pipeline ekstraksi dan konversi aset untuk runtime Switch.
7. Tetapkan runtime/engine dan implementasikan renderer, input, audio, filesystem, serta resource management.
8. Integrasikan aset dan sistem gameplay.
9. Build NRO, uji boot/menu, uji pemuatan level, lalu uji gameplay.

## Data tambahan yang belum tersedia di repository

- Empat OBJ UV diagnostik, laporan skrip `senran_uv_diagnostic_export_report.txt`, dan `uv_diagnostic_full.txt` telah dikumpulkan di `~/SENRAN_COMPLETION/UV/` (listing lokal: total sekitar 19 MB).
- Artefak tersebut sengaja tidak diunggah ke repository publik; metadata dan hasil ukur dicatat dalam laporan teknis. Checksum SHA-256 masih perlu dihitung untuk verifikasi integritas.
- Dump hex mentah lengkap untuk rentang yang pernah diperiksa belum tersedia; cuplikan yang ada tidak boleh diperluas dengan byte perkiraan.

## Batas interpretasi

- Kandidat stride 28 byte belum menjadi spesifikasi universal.
- Penamaan field atribut masih hipotesis sampai tervalidasi lintas aset.
- Statistik topologi/proximity tidak boleh digunakan sendiri untuk menyimpulkan kerusakan mesh.
- Build NRO bukan bukti gameplay berhasil.
- Sumber game tetap read-only; jangan menyimpan aset proprietary atau executable game di repositori publik.
