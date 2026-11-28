# Catatan status penelitian

Tanggal pembaruan dokumentasi: 2026-11-29

Repositori ini menjadi lokasi utama pekerjaan penelitian dan persiapan porting SENRAN KAGURA Burst Re:Newal (PC). Skrip dan laporan teks penelitian yang berhasil dimigrasikan ditempatkan di direktori `analysis/`.

## Arsip dan kronologi

- `docs/CHAT_RESEARCH_ARCHIVE.md` menginventarisasi data yang pernah dikirim/dibahas melalui chat, termasuk materi yang belum berhasil dipulihkan sebagai file.
- `docs/RESEARCH_TIMELINE.md` menyusun tahapan penelitian dari pembacaan CAT awal sampai inventaris GameData.
- `README.md` berisi ringkasan proyek dan tautan struktur dokumentasi.

## Capaian teknis yang tercatat

- `GameData/Model/Field/bg00.cat` dianalisis sebagian.
- Ukuran file tercatat 69,568,256 byte.
- Blok 3 dimulai pada `0x157900`; blok 4 pada `0x24F200`; blok 5 pada `0x335100`.
- Blok 4: 24,336 segitiga dan 28,392 vertex.
- Blok 5: 46,032 segitiga dan 33,291 vertex.
- Kandidat stride vertex 28 byte; XYZ pada offset +0x00 terbaca sebagai tiga float32.
- Indeks blok 4 dan 5 diperiksa sebagai kandidat uint16 dan tidak ditemukan indeks di luar rentang pada pemeriksaan terdahulu.
- Audit komponen menunjukkan banyak komponen geometri terpisah; ini tidak otomatis berarti mesh rusak.
- Inventaris GameData mencatat 6,231 CAT, 111 AWB, 140 ACB, 5 USM, 7 LDS, dan 3,211 BIN.

## Batasan interpretasi

- Kandidat layout vertex 28 byte belum sepenuhnya dikonfirmasi.
- Penamaan field seperti normal, warna, UV0, dan UV1 masih perlu validasi lintas aset.
- Hasil proximity dan component audit tidak boleh dianggap bukti pasti adanya sambungan atau kerusakan mesh.
- Tidak ditemukannya ekstensi GXT/DDS/TMD terpisah tidak membuktikan data tersebut tidak tertanam dalam container.
- Belum ada klaim bahwa hasil penelitian ini sudah menjadi port yang dapat dijalankan di Nintendo Switch.

## Materi yang belum lengkap di repositori

- Dump hexadecimal mentah lengkap dari chat.
- `obj.zip` dan `block4_5.zip` yang pernah dibagikan.
- Output OBJ hasil ekspor lokal.
- Laporan penuh `senran_gamedata_asset_inventory.txt` sekitar 2.1 MB; skrip pembuatnya dan ringkasan telah dimigrasikan.
- Isi lampiran atau pesan lama yang tidak lagi tersedia untuk diverifikasi.

## Kebijakan data

1. File game asli tetap read-only.
2. Jangan commit file game asli, dump CAT lengkap, tekstur proprietary, atau arsip aset yang tidak memiliki izin redistribusi.
3. Simpan skrip, laporan teks, dokumentasi, dan output diagnostik yang dibuat sendiri.
4. Labeli interpretasi format yang belum pasti sebagai hipotesis.
5. Catat input, perintah, dan hasil agar pemeriksaan dapat diulang.
6. Jangan menghapus repositori lama sampai audit dan verifikasi migrasi selesai.

## Tahap teknis berikutnya

1. Jalankan inventaris khusus `GameData/Model/Field/`.
2. Pilih CAT lingkungan yang paling relevan untuk dianalisis.
3. Petakan struktur container, tabel model, material, dan referensi tekstur.
4. Validasi interpretasi vertex/UV melalui beberapa aset dan visualisasi.
5. Setelah format aset lebih jelas, rancang jalur konversi untuk porting.
