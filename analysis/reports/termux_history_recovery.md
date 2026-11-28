# Pemulihan Riwayat Termux — SENRAN KAGURA Burst Re:Newal

Tanggal arsip diperiksa: 2026-11-29
Sumber: artefak GitHub Actions `termux-history-archive-audit`, run 46181250835.
Arsip asal: `SENRAN_TERMUX_HISTORY_ARCHIVE.zip` di root repositori.

## 1. Hasil ekstraksi

ZIP berhasil diekstrak oleh GitHub Actions. Isinya:
- `termux_command_history.txt` — 78,424 byte.
- `termux_session_info.txt` — 65,010 byte.
- `senran_text_file_inventory.txt` — 84 byte.

Riwayat perintah memiliki 2.161 baris logis setelah pemulihan pemisah baris literal `\\n`; nomor riwayat shell yang terlihat mencakup 37–536. Ini adalah snapshot riwayat satu sesi Termux, bukan transkrip seluruh sesi sejak awal proyek. File sesi juga berisi informasi lingkungan; jangan menyalin atau mempublikasikan nilai environment mentah.

Inventaris file hanya memuat path file inventaris itu sendiri. Karena itu, inventaris ini **tidak** membuktikan file output lain tidak ada di perangkat.

## 2. Jejak kerja SENRAN yang terkonfirmasi oleh riwayat

Urutan nomor perintah yang relevan (nomor berasal dari riwayat shell):
- 440–466: pemeriksaan awal struktur GameData, ukuran file, header dan dump byte untuk beberapa aset.
- 467–475: pembuatan/pemanggilan pemindai SENRAN dan parser TMD tahap 2–3.
- 476–483: pemeriksaan Block 3, atribut vertex, serta ekspor OBJ Block 3.
- 493–500: pemeriksaan blok, penyimpanan `senran_blocks_validation.txt`.
- 501–503: ekspor Block 4–5 menjadi `block4.obj`, `block5.obj`, dan laporan ekspor.
- 505–508: pengambilan dan eksekusi `probe_vertex_attributes.py`.
- 509–517: pengambilan dan eksekusi `senran_uv_diagnostic_export.py`, lalu pemeriksaan nama empat OBJ UV.
- 519–521: seam check dan pembacaan laporannya.
- 523–527: topology v2 dan component structure audit.
- 529–534: inventaris GameData dan Field.
- 535–536: pembuatan folder pemulihan dan ekspor riwayat perintah.

Riwayat juga memuat isi beberapa skrip Python yang ditempel melalui heredoc, terutama parser TMD, pemeriksaan Block 3, pemeriksaan vertex, dan ekspor Block 3/4–5. Ini merupakan jejak kode/perintah, bukan bukti bahwa seluruh output terminal dari eksekusi tersebut ikut terekam.

Perintah sebelum kelompok SENRAN mencakup pekerjaan lain (misalnya pemeriksaan berkas NFS/audio). Perintah tersebut sengaja tidak dimasukkan ke kronologi penelitian SENRAN.

## 3. Koreksi status artefak

| Artefak | Status setelah audit |
|---|---|
| `senran_gamedata_asset_inventory.txt` | Sudah dipulihkan ke `analysis/reports/`; jangan lagi disebut belum termigrasi. |
| `block4.obj` dan `block5.obj` | Keduanya ada di ZIP Library `field_bg00_block4_5_obj_exports.zip`; jangan disebut hilang. |
| Empat OBJ diagnostik UV | Riwayat menunjukkan skrip dijalankan dan perintah `ls -lh` untuk keempat nama dilakukan. Pengguna menegaskan file tersebut belum dikirim ke chat. Output `ls` tidak terekam, sehingga keberadaan lokalnya belum dapat dipastikan dari arsip ini. Status: belum diserahkan/diarsipkan di repo, bukan terbukti hilang. |
| Output terminal penuh UV | Belum ditemukan. Riwayat membuktikan perintah dijalankan, tetapi tidak menyimpan stdout/stderr. |
| Dump hex mentah lengkap dari chat | Belum ditemukan secara utuh. Hanya cuplikan yang sudah dicatat di `chat_raw_bg00_hex_excerpt.txt`; laporan TMD tetap tersedia dan bukan pengganti dump chat verbatim. |
| Inventaris file Termux | Hanya satu path inventaris tercatat; tidak cukup untuk menyatakan semua hasil lokal sudah terdaftar. |

## 4. Kekurangan yang masih nyata

1. Output terminal lengkap `senran_uv_diagnostic_export.py` (stdout/stderr) belum ada.
2. Dump hex mentah lengkap yang pernah ditempel ke chat belum ada secara utuh.
3. Empat OBJ UV belum diserahkan ke repositori utama. Riwayat hanya menunjukkan pemeriksaan nama file, bukan hasil `ls`.
4. Inventaris lokal lengkap perlu dibuat ulang bila diperlukan; file inventaris di ZIP ini hanya menunjuk dirinya sendiri.

## 5. Aturan pengarsipan setelah pemulihan

- Jangan menganggap riwayat perintah sebagai rekaman output terminal.
- Jangan menganggap perintah `ls` membuktikan file ada tanpa outputnya.
- Jangan menggandakan laporan yang sudah ada; tambahkan koreksi pada satu dokumen kanonis.
- Pertahankan skrip, laporan, dan angka yang sudah ada tanpa mengubah interpretasi hipotesis menjadi fakta.
- Jangan memasukkan environment, token, path pribadi yang tidak diperlukan, atau data game asli ke artefak publik.
- File game asli tetap read-only.

## 6. Hash arsip asal

SHA-256 arsip asal dicatat dalam artefak workflow `archive_sha256.txt`.
Artefak pemeriksaan memiliki masa simpan terbatas di GitHub Actions; laporan
ini menjadi catatan hasil audit yang menetap di repositori.

## 7. Dua laporan inspeksi awal yang ditemukan di Library

Pencarian Library tambahan menemukan dua file teks yang belum dimigrasikan
ke repositori utama:
- `senran_kagura_report.txt` — 241,136 byte, 4,223 baris; snapshot root,
  tree GameData, dan daftar file/ukuran.
- `senran_kagura_inspection.txt` — 389,984 byte, 6,766 baris; identifikasi
  executable, struktur folder, daftar ukuran, dan pemeriksaan awal sejumlah
  file. Baris 6,765 mencatat `bg00.cat` 69,568,256 byte dan
  `bg00_divide.cat` 46,100,048 byte.

Keduanya merupakan laporan berbeda, bukan duplikat penuh. Keduanya masih
tersimpan di Library percakapan; belum disalin ke repositori GitHub.
Pencarian dengan nama file dari riwayat tidak menemukan arsip terpisah
untuk `senran_kagura_headers.txt`, `senran_kagura_structure.txt`,
`senran_kagura_deep_inspection.txt`, `senran_kagura_next.txt`, atau
`senran_kagura_tmd_check.txt`. Tidak ditemukannya file tersebut dalam
pencarian bukan bukti file lokalnya hilang.

## 8. Langkah pemulihan lanjutan

1. Dua laporan Library di atas perlu dimigrasikan ke `analysis/reports/`
   setelah bytes aslinya dimaterialisasi dan diverifikasi.
2. Jika file lokal masih tersedia, ekspor ulang output UV dan dump hex
   dengan pencatatan stdout/stderr serta SHA-256.
3. Jangan mengisi laporan yang tidak ditemukan dengan hasil perkiraan.

## 6. Hash arsip asal

SHA-256 arsip asal dicatat dalam artefak workflow `archive_sha256.txt`. Artefak pemeriksaan memiliki masa simpan terbatas di GitHub Actions; laporan ini menjadi catatan hasil audit yang menetap di repositori.
