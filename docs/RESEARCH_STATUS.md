# Status Teknis — SENRAN KAGURA Burst Re:Newal

Pembaruan: 2026-11-29

## Posisi proyek

**Tahap 2: analisis dan validasi format aset — berlangsung.**

Penelitian awal container dan geometri telah menghasilkan pemetaan TMD, validasi blok, ekspor OBJ Block 4–5, pemeriksaan topologi, inventaris GameData, empat ekspor UV diagnostik, dan pengarsipan arsip OBJ pada repository utama. Seluruh hasil OBJ kini berada bersama dalam satu folder `obj/archives/`, dengan tiga ZIP terpisah sesuai kelompok arsip; tidak ada file `.obj` lepas atau subfolder arsip terpencar. Ketiga ZIP dibangun ulang memakai profil seragam `zip -X -9` dengan seluruh anggota di root ZIP; hasil ekstraksi dibandingkan byte demi byte sebelum arsip baru menggantikan arsip lama. Belum ada implementasi runtime Switch, build NRO, boot game, atau gameplay yang terverifikasi.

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

### Arsip OBJ yang dikonsolidasikan

Dua arsip OBJ terdahulu dan satu arsip UV sekarang disimpan bersama di `obj/archives/`; seluruh checksum terpusat di `obj/archives/SHA256SUMS.txt`.

Arsip sumber `obj.zip` berisi empat OBJ UV diagnostik dan satu laporan skrip. Kelimanya kini dikemas kembali sebagai satu arsip khusus `obj/archives/bg00_block4_5_uv_diagnostics.zip`. Workflow memverifikasi `unzip -t`, memastikan daftar isi tepat lima file, mengekstrak ulang, membandingkan setiap file byte demi byte, dan memverifikasi SHA-256 ZIP. Setelah itu empat file `.obj` lepas dan laporan lepas dihapus dari repository. Folder hanya menyimpan ZIP, checksum, dan README penjelas.

| File | Ukuran |
|---|---:|
| `block4_uv0_signed.obj` | 3,882,235 byte |
| `block4_uv1.obj` | 3,992,311 byte |
| `block5_uv0_signed.obj` | 5,607,966 byte |
| `block5_uv1.obj` | 5,605,805 byte |
| `senran_uv_diagnostic_export_report.txt` | 920 byte |

SHA-256 ZIP mentah sebelum dihapus: `1ac568e03c3b9afee6044f9a6b6235c14b686669e81eefe942b4aa71b01a7115`. Daftar isi ZIP dicatat di `analysis/reports/incoming_obj_archive_inventory.md`.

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

Interpretasi UV1 uint16 di +0x18, UV0 int16 di +0x14, dan normal int8 di +0x0C masih hipotesis.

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
- Dua arsip OBJ lama berada langsung di `obj/`; empat varian UV berada di dalam ZIP khusus pada `obj/uv_diagnostics/`. Tidak ada file `.obj` lepas di pohon repository.
- Inventaris GameData: 6,231 CAT (~16.36 GiB), 111 AWB, 140 ACB, 5 USM, 7 LDS, dan 3,211 BIN.
- Tidak ditemukannya ekstensi GXT/DDS/TMD terpisah tidak membuktikan format tersebut tidak tertanam dalam CAT.

## Diagnostik lanjutan yang disiapkan

Skrip `analysis/scripts/senran_bg00_attribute_stats.py` telah ditambahkan. Skrip membaca `bg00.cat` secara read-only dan menghasilkan `senran_bg00_attribute_stats.txt` berisi rentang, kuantil, proporsi kandidat UV dalam beberapa rentang, panjang normal mentah, kanal byte warna, serta batas posisi untuk Block 4–5. Skrip belum dijalankan pada instalasi pengguna; hasil statistik belum tersedia dan tidak boleh dianggap sebagai validasi format.

## Pekerjaan yang masih terbuka

1. Jalankan skrip statistik atribut pada `bg00.cat`, arsipkan laporannya, lalu inspeksi visual empat OBJ UV dengan tekstur yang sesuai.
2. Validasi UV dan atribut vertex pada sampel aset tambahan.
3. Petakan material dan referensi tekstur dalam CAT.
4. Identifikasi struktur model, skeleton, animasi, dan level.
5. Spesifikasikan container dan implementasikan parser yang dapat diuji.
6. Bangun pipeline ekstraksi dan konversi aset untuk runtime Switch.
7. Tetapkan runtime/engine dan implementasikan renderer, input, audio, filesystem, serta resource management.
8. Integrasikan aset dan sistem gameplay.
9. Build NRO, uji boot/menu, uji pemuatan level, lalu uji gameplay.

## Batas interpretasi

- Kandidat stride 28 byte belum menjadi spesifikasi universal.
- Penamaan field atribut masih hipotesis sampai tervalidasi lintas aset.
- Statistik topologi/proximity tidak boleh digunakan sendiri untuk menyimpulkan kerusakan mesh.
- Build NRO bukan bukti gameplay berhasil.
- Sumber game tetap read-only; jangan menyimpan aset proprietary atau executable game di repositori publik tanpa hak redistribusi.
