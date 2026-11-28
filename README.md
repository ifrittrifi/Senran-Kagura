# SENRAN KAGURA Burst Re:Newal — Porting Research

Repositori utama untuk mengumpulkan skrip, laporan, dan hasil reverse-engineering aset SENRAN KAGURA Burst Re:Newal (PC) sebagai dasar pekerjaan porting.

## Struktur

- `analysis/scripts/` — skrip diagnostik, inventaris, dan ekspor. Skrip analisis membaca aset sumber secara read-only, termasuk `senran_bg00_known_hex_export.py` untuk mengekspor ulang rentang hex yang pernah diperiksa.
- `analysis/reports/` — laporan inventaris, pemetaan blok/TMD, pemeriksaan vertex, UV, topologi, dan struktur komponen.
- `docs/` — status penelitian, linimasa, dan arsip data yang pernah dibagikan melalui chat.

## Dokumentasi utama

- [Arsip penelitian dari percakapan](docs/CHAT_RESEARCH_ARCHIVE.md) — data, tautan, hasil pengujian, dan materi chat yang belum lengkap.
- [Linimasa penelitian](docs/RESEARCH_TIMELINE.md) — urutan tahapan penelitian dari pembacaan CAT hingga inventaris GameData.
- [Status penelitian](docs/RESEARCH_STATUS.md) — capaian, batasan interpretasi, dan pekerjaan berikutnya.
- [Indeks artefak chat](analysis/reports/chat_shared_artifact_index.txt) — daftar kanonis artefak dan status pemulihan.
- [Pemulihan riwayat Termux](analysis/reports/termux_history_recovery.md) — temuan audit riwayat perintah melalui GitHub Actions.

## Ringkasan teknis saat ini

### Container dan geometri

- `GameData/Model/Field/bg00.cat` telah dianalisis sebagian.
- Ukuran file tercatat: 69,568,256 byte.
- Blok 3 dimulai pada offset `0x157900`; blok 4 pada `0x24F200`; blok 5 pada `0x335100`.
- Blok 4: 24,336 segitiga dan 28,392 vertex.
- Blok 5: 46,032 segitiga dan 33,291 vertex.
- Kandidat stride vertex: 28 byte. XYZ pada offset +0x00 terbaca sebagai float32.
- Interpretasi atribut setelah XYZ (normal, warna, UV) masih berupa hipotesis dan belum menjadi spesifikasi final.

### Atribut dan topologi

- Indeks geometri blok 4 dan 5 telah diperiksa sebagai uint16; jumlah indeks sesuai jumlah segitiga dan tidak ditemukan indeks di luar rentang pada pemeriksaan sebelumnya.
- Skrip ekspor OBJ diagnostik UV telah dijalankan menurut riwayat Termux; empat output UV belum diserahkan ke repositori utama dan keberadaan lokalnya belum dapat dipastikan dari output riwayat.
- Audit topologi menunjukkan banyak komponen geometri terpisah; hal ini tidak otomatis berarti aset rusak.
- Uji kedekatan antarblok hanya bersifat diagnostik. Jarak titik saja tidak cukup untuk menyimpulkan bahwa dua blok harus tersambung.

### Inventaris GameData

Inventaris sebelumnya mencatat sekitar 6.231 file CAT (sekitar 16.7 GiB), 111 AWB, 140 ACB, 5 USM, 7 LDS, dan 3,211 BIN. Ekstensi file saja tidak membuktikan bahwa data tekstur atau model tidak ada; data dapat tertanam di dalam container CAT.

## Prinsip kerja

1. File game asli tetap read-only.
2. Jangan commit file game asli, dump CAT lengkap, tekstur proprietary, atau arsip aset yang tidak memiliki izin redistribusi.
3. Simpan skrip, laporan teks, dokumentasi, dan hasil diagnostik yang dibuat sendiri.
4. Labeli interpretasi format yang belum pasti sebagai hipotesis.
5. Catat input, perintah, dan hasil agar pemeriksaan dapat diulang.

## Status porting

Pekerjaan yang terdokumentasi saat ini masih pada tahap analisis dan pemetaan aset. Belum ada klaim bahwa game sudah berhasil berjalan sebagai port Nintendo Switch.

## Migrasi dari CHDMAN

Skrip dan laporan teks penelitian SENRAN dari repositori kerja CHDMAN dipindahkan ke direktori `analysis/`. Arsip ZIP dan file biner tidak disalin otomatis karena perlu ditinjau relevansi, isi, dan hak redistribusinya.
