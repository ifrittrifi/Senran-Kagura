# Catatan Status Penelitian

Tanggal pembaruan: 2026-11-29

Repositori ini menjadi lokasi utama penelitian dan persiapan porting SENRAN KAGURA Burst Re:Newal (PC). Skrip dan laporan teks yang berhasil dimigrasikan berada di `analysis/`.

## Capaian terverifikasi

- `GameData/Model/Field/bg00.cat` telah dianalisis sebagian; ukuran tercatat 69,568,256 byte.
- Blok 3 mulai di `0x157900`, blok 4 di `0x24F200`, dan blok 5 di `0x335100`.
- Blok 4: 24,336 segitiga, 28,392 vertex, dan 73,008 indeks.
- Blok 5: 46,032 segitiga, 33,291 vertex, dan 138,096 indeks.
- Kandidat stride vertex 28 byte; tiga float32 pertama digunakan sebagai XYZ pada ekspor OBJ.
- Pemeriksaan indeks sebelumnya tidak menemukan indeks di luar rentang.
- Audit komponen/topologi dan pengamatan visual telah dicatat; hasil diagnostik tidak otomatis membuktikan mesh rusak atau harus disambung.
- Inventaris GameData penuh `senran_gamedata_asset_inventory.txt` sudah dipulihkan ke `analysis/reports/` (2,173,573 byte), bersama ringkasannya.
- ZIP Library `field_bg00_block4_5_obj_exports.zip` berisi block4.obj, block5.obj, dan laporan ekspor. Kedua OBJ telah diverifikasi.
- Riwayat Termux berhasil diperiksa melalui GitHub Actions. Ringkasan pemulihan ada di `analysis/reports/termux_history_recovery.md`.
- Dua laporan inspeksi awal dari Library juga telah dimigrasikan: `analysis/reports/senran_kagura_report.txt` dan `analysis/reports/senran_kagura_inspection.txt`.

## Status UV dan materi mentah

- Skrip `senran_uv_diagnostic_export.py` diunduh dan dijalankan menurut riwayat Termux.
- Empat nama output yang diperiksa: `block4_uv1.obj`, `block4_uv0_signed.obj`, `block5_uv1.obj`, dan `block5_uv0_signed.obj`. Pengguna menegaskan file tersebut belum dikirim melalui chat. Output perintah `ls` tidak terekam, sehingga keberadaan lokalnya belum dapat dipastikan. Status: belum diserahkan/diarsipkan di repo.
- Output terminal lengkap UV belum ditemukan; history menyimpan perintah, bukan stdout/stderr.
- Dump hex mentah lengkap yang ditempel melalui chat belum tersedia utuh. Cuplikan yang tersedia tetap disimpan di `chat_raw_bg00_hex_excerpt.txt`.
- `senran_tmd_sections.txt` tetap tersedia dan memuat tabel header serta pemetaan section. Jangan menyatakan seluruh data header hilang hanya karena dump mentah chat tidak lengkap.

## Batasan interpretasi

- Layout vertex 28 byte masih kandidat yang perlu validasi lintas aset.
- Penamaan field normal, warna, UV0, dan UV1 belum seluruhnya dikonfirmasi.
- Proximity dan component audit bersifat diagnostik, bukan bukti otomatis adanya seam/celah.
- Tidak ditemukannya ekstensi GXT/DDS/TMD terpisah tidak membuktikan data tersebut tidak tertanam di CAT.
- Belum ada klaim bahwa hasil penelitian sudah menjadi port yang dapat dijalankan di Nintendo Switch.

## Dokumentasi kanonis

- `docs/CHAT_RESEARCH_ARCHIVE.md`: materi yang dibagikan/dibahas dalam chat.
- `docs/RESEARCH_TIMELINE.md`: urutan tahapan penelitian.
- `analysis/reports/chat_shared_artifact_index.txt`: indeks artefak tanpa entri duplikat.
- `analysis/reports/chat_recovered_assets_manifest.txt`: manifest pemulihan aset.
- `analysis/reports/termux_history_recovery.md`: temuan baru dari riwayat Termux.
- `README.md`: pengantar proyek dan tautan dokumentasi.

## Tahap berikutnya

1. Bila empat OBJ UV masih ada di perangkat, salin ke lokasi arsip dan sertakan daftar ukuran serta SHA-256.
2. Bila output terminal UV masih dapat direproduksi, simpan ulang stdout/stderr dengan `tee`.
3. Jalankan `analysis/scripts/senran_bg00_known_hex_export.py` untuk membuat ekspor ulang rentang 0x100, 0x3C0, 0x500, 0x25800, dan 0x157900. Hasil baru harus dibedakan dari kutipan chat lama; file sumber dibaca read-only.
4. Lanjutkan validasi UV/material/tekstur lintas beberapa aset sebelum membuat konverter.
5. Audit migrasi ZIP CHDMAN secara terpisah; jangan hapus repositori lama sebelum verifikasi selesai.

## Kebijakan data

1. File game asli tetap read-only.
2. Jangan commit file game asli, dump CAT penuh, tekstur proprietary, atau arsip aset tanpa izin redistribusi.
3. Simpan skrip dan laporan diagnostik buatan sendiri.
4. Tandai interpretasi format yang belum pasti sebagai hipotesis.
5. Catat input, perintah, dan output secara terpisah.
6. Jangan memasukkan environment, token, atau kredensial ke repositori maupun artefak Actions publik.
