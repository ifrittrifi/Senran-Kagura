# SENRAN KAGURA Burst Re:Newal — Porting Research

Repositori utama untuk mengumpulkan skrip, laporan, dan hasil reverse-engineering aset SENRAN KAGURA Burst Re:Newal (PC) sebagai dasar pekerjaan porting.

## Struktur

- `analysis/scripts/` — skrip diagnostik, inventaris, dan ekspor. Skrip analisis membaca aset sumber secara read-only.
- `analysis/reports/` — laporan inventaris, pemetaan blok/TMD, pemeriksaan vertex, UV, topologi, dan struktur komponen.
- `docs/` — catatan status dan batasan interpretasi.

## Status penelitian

### Container dan geometri

- `GameData/Model/Field/bg00.cat` telah dianalisis sebagian.
- Ukuran file yang tercatat: 69,568,256 byte.
- Blok 3 dimulai pada offset `0x157900`; blok 4 pada `0x24F200`; blok 5 pada `0x335100`.
- Blok 4: 24,336 segitiga dan 28,392 vertex.
- Blok 5: 46,032 segitiga dan 33,291 vertex.
- Kandidat stride vertex: 28 byte. XYZ pada offset +0x00 terbaca sebagai float32.
- Interpretasi atribut setelah XYZ (normal, warna, UV) masih berupa hipotesis dan belum menjadi spesifikasi final.

### Atribut dan topologi

- Indeks geometri blok 4 dan 5 telah diperiksa sebagai uint16; jumlah indeks sesuai jumlah segitiga dan tidak ditemukan indeks di luar rentang pada pemeriksaan sebelumnya.
- Ekspor OBJ diagnostik dibuat dengan dua interpretasi UV alternatif.
- Audit topologi menunjukkan banyak komponen geometri terpisah; hal ini tidak otomatis berarti aset rusak.
- Uji kedekatan antarblok hanya bersifat diagnostik. Jarak titik saja tidak cukup untuk menyimpulkan bahwa dua blok harus tersambung.

### Inventaris GameData

Inventaris sebelumnya mencatat sekitar 6.231 file CAT (sekitar 16.7 GiB), 111 AWB, 140 ACB, 5 USM, 7 LDS, dan 3.211 BIN. Ekstensi file saja tidak membuktikan bahwa data tekstur atau model tidak ada; data dapat tertanam di dalam container CAT.

## Prinsip kerja

1. File game asli tetap read-only.
2. Jangan commit file game asli, dump CAT lengkap, tekstur proprietary, atau arsip aset yang tidak memiliki izin redistribusi.
3. Simpan skrip, laporan teks, dokumentasi, dan hasil diagnostik yang dibuat sendiri.
4. Labeli interpretasi format yang belum pasti sebagai hipotesis.
5. Catat input, perintah, dan hasil agar pemeriksaan dapat diulang.

## Tahap berikutnya

1. Jalankan inventaris khusus `GameData/Model/Field/`.
2. Pilih CAT lingkungan yang paling relevan untuk dianalisis.
3. Petakan struktur container, tabel model, material, dan referensi tekstur.
4. Validasi interpretasi vertex/UV melalui beberapa aset dan hasil visualisasi.
5. Setelah format aset lebih jelas, rancang jalur konversi untuk porting.

## Migrasi dari CHDMAN

Skrip dan laporan teks penelitian SENRAN dari repositori kerja CHDMAN dipindahkan ke direktori `analysis/`. Arsip ZIP alat dan file biner tidak disalin karena bukan laporan analisis inti dan perlu ditinjau terpisah.
