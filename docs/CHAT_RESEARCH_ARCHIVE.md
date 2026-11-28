# Arsip Penelitian dari Percakapan — SENRAN KAGURA Burst Re:Newal

Dokumen ini merangkum data chat, artefak, dan hasil analisis yang relevan. Daftar nama file yang lengkap dikelola satu kali di `analysis/reports/chat_shared_artifact_index.txt`; dokumen ini berfokus pada substansi dan status, agar isi tidak berulang.

## Klasifikasi

- **SOURCE_FROM_CHAT** — dump, angka, pengamatan, atau tautan yang dikirim pengguna.
- **USER_ARTIFACT** — file atau arsip yang dibagikan pengguna.
- **GENERATED_SCRIPT** — skrip pemeriksaan/ekspor.
- **ANALYSIS_RESULT** — hasil ukur atau hasil parser.
- **HYPOTHESIS** — interpretasi sementara.
- **NOT_ARCHIVED** — materi yang belum tersedia utuh di repositori utama.


## 1A. Dua laporan inspeksi awal yang dipulihkan

Dua laporan teks lama yang ditemukan di Library percakapan kini juga telah
dipindahkan ke repositori utama sebagai file terpisah:
- `analysis/reports/senran_kagura_report.txt` — snapshot root directory,
  tree GameData, dan daftar file/ukuran (4.223 baris).
- `analysis/reports/senran_kagura_inspection.txt` — identifikasi executable,
  struktur folder, daftar ukuran, dan pemeriksaan awal header (6.766 baris).

Keduanya bukan salinan penuh satu sama lain. Laporan inventaris awal ini
dilengkapi oleh inventaris ekstensi GameData yang lebih baru; jangan
menganggap laporan lama sebagai pengganti inventaris tersebut.

## 1. Pembacaan awal CAT dan TMD

Target utama yang dibahas adalah `GameData/Model/Field/bg00.cat`. Pengguna mengirim cuplikan hex sekitar offset `0x100`; cuplikan yang masih tersedia berhenti pada offset `0x120`. Tabel UINT64 header dan pemetaan section tersedia lebih luas di `senran_tmd_sections.txt`; nilai chat yang masih dicatat secara eksplisit meliputi `+0x28 = 0xE0` dan `+0x30 = 0`.

Pemetaan TMD dikerjakan bertahap. Laporan tahap 1, 2, 3 dan section tetap dipertahankan sebagai jejak perubahan, bukan diduplikasi menjadi satu versi yang menghapus riwayat.

**Status:** peta TMD dan laporan section tersedia di `analysis/reports/`. Dump hex mentah lengkap yang pernah ditempel sebagai chat belum tersedia secara utuh.

## 2. Validasi blok dan Block 3

Riwayat Termux mengonfirmasi pembuatan/pemanggilan skrip scan, parser TMD tahap 2–3, pemeriksaan Block 3, pemeriksaan atribut vertex, dan ekspor OBJ Block 3. Laporan validasi dan Block 3 telah dimigrasikan ke `analysis/reports/`.

Block 3 tercatat mulai pada offset `0x157900`. Detail struktur dan angka hasil validasi tetap merujuk laporan masing-masing; jangan menyalin tabel angka ke beberapa dokumen jika tidak diperlukan.

## 3. Geometri Block 4 dan Block 5

Data `bg00.cat` yang tercatat:
- Ukuran file: 69,568,256 byte.
- Block 4: base `0x24F200`, batas `0x335100`.
- Block 5: base `0x335100`, batas `0x45C400`.
- Kandidat stride vertex: 28 byte.
- Block 4: 24,336 segitiga, 28,392 vertex, 73,008 indeks.
- Block 5: 46,032 segitiga, 33,291 vertex, 138,096 indeks.
- Kandidat awal indeks: `base + u32(base+0x70)`.
- Kandidat akhir indeks: `base + u32(base+0x78)`.
- Kandidat awal vertex: `base + u32(base+0x90)`.
- Jumlah vertex: `u32(base+0xDC)`; jumlah segitiga tercatat pada `u32(base+0xCC)`.

**Pemulihan OBJ yang benar:**
- ZIP Library `field_bg00_block4_5_obj_exports.zip` berisi `block4.obj`, `block5.obj`, dan laporan ekspor.
- Block 4: 28,392 vertex, 24,336 face.
- Block 5: 33,291 vertex, 46,032 face.
- SHA-256 kedua OBJ tercatat di `analysis/reports/chat_recovered_assets_manifest.txt`.

Jangan lagi menyatakan `block5.obj` belum ditemukan. Artefak ini ditemukan di ZIP Library. ZIP CHDMAN bernama `field_bg00_block4_5_mesh_exports.zip` adalah arsip berbeda dan isi internalnya belum diverifikasi ulang. `field_model_obj_exports.zip` adalah hasil pemulihan historis `obj.zip` di CHDMAN.

## 4. Atribut vertex dan UV

Kandidat layout record 28 byte:
- `+0x00`: XYZ, tiga float32.
- `+0x0C`: kandidat normal, tiga int8.
- `+0x0F`: byte belum diketahui.
- `+0x10`: kandidat RGBA, empat uint8.
- `+0x14`: kandidat UV0, dua int16 (belum pasti).
- `+0x18`: kandidat UV1, dua uint16.

Hasil probe yang dicatat:
- Block 4 UV1 uint16 di `+0x18`: 28,392 pasangan unik, rentang 0–946.
- Block 4 UV0 uint16 di `+0x14`: 7 pasangan unik, rentang 0–1023; unsigned dianggap interpretasi lemah.
- Block 5 UV0 di `+0x14`: 214 pasangan unik, sebagian nilai sampai 65,493; signed int16 menjadi kandidat.
- Block 5 UV1: 33,291 pasangan unik, rentang 0–1022.

Riwayat Termux merekam unduhan dan eksekusi `senran_uv_diagnostic_export.py` serta perintah untuk memeriksa empat nama OBJ UV. Pengguna menegaskan empat file itu belum dikirim melalui chat. Output `ls` tidak tersimpan dalam history, jadi keberadaan lokal dan ukuran file tidak dapat dipastikan dari arsip ini.

**Status:** empat OBJ UV belum diserahkan/diarsipkan di repo. Ini bukan bukti bahwa file tidak ada di perangkat. Output terminal lengkap skrip UV juga belum tersedia; history hanya menyimpan perintah, bukan stdout/stderr.

## 5. Seam, topologi, dan komponen

Hasil yang tercatat:
- Block 4: 4,056 komponen, masing-masing 7 vertex dan 6 segitiga.
- Block 5: 1,233 komponen; distribusi 959 komponen berisi 21 vertex, 137 berisi 25 vertex, dan 137 berisi 71 vertex.
- Audit tidak menemukan segitiga zero-area, indeks berulang dalam segitiga, atau vertex tidak terpakai pada pemeriksaan terdahulu.
- Boundary edge/vertex: Block 4 sebanyak 24,336; Block 5 sebanyak 18,084.
- Uji proximity hanya diagnostik dan tidak membuktikan seam terbuka atau kebutuhan menyatukan blok.

Pengguna menjelaskan area yang diperiksa berupa perbukitan, bukan bidang datar, dan menyatakan geometri tampak menyatu dengan baik. Ini disimpan sebagai pengamatan pengguna, bukan ukuran numerik.

## 6. Inventaris GameData

Laporan penuh `senran_gamedata_asset_inventory.txt` telah dipulihkan utuh ke `analysis/reports/` (2,173,573 byte). Jangan lagi menyatakan laporan penuh belum dimigrasikan.

Ringkasan ekstensi yang tercatat:
- CAT: 6,231 file, sekitar 16.36 GiB.
- AWB: 111 file, sekitar 1,219 MiB.
- ACB: 140 file, sekitar 352 MiB.
- USM: 5 file, sekitar 273 MiB.
- LDS: 7 file, sekitar 44 MiB.
- BIN: 3,211 file, sekitar 23 MiB.

Tidak ditemukannya ekstensi GXT/DDS/TMD terpisah tidak membuktikan bahwa format tersebut tidak ada di dalam container CAT.

## 7. Pemulihan riwayat Termux

Arsip `SENRAN_TERMUX_HISTORY_ARCHIVE.zip` berhasil diproses oleh GitHub Actions. Temuan dan batasannya dicatat di `analysis/reports/termux_history_recovery.md`.

Riwayat mengonfirmasi tahapan scan/TMD, validasi Block 3, ekspor Block 4–5, probe atribut, diagnostik UV, seam check, topology v2, component audit, dan inventaris. Snapshot ini mencakup perintah shell bernomor 37–536 dan sebagian isi skrip heredoc. Ada pula perintah untuk pekerjaan lain di luar SENRAN; bagian tersebut tidak dimasukkan ke kronologi proyek ini.

Riwayat perintah bukan rekaman terminal lengkap. Ia tidak memulihkan stdout/stderr lama atau dump hex yang tidak disimpan.

## 8. Materi yang masih belum lengkap

1. Dump hex mentah lengkap yang pernah ditempel langsung ke chat.
2. Output terminal lengkap dari `senran_uv_diagnostic_export.py`.
3. Empat OBJ UV belum diserahkan ke repositori utama; keberadaan lokal belum terkonfirmasi dari output history.
4. Inventaris file lokal Termux yang lengkap; arsip ini hanya mencatat path file inventaris itu sendiri.

## 9. Aturan preservasi

- Jangan mengarang ulang byte hex, output, atau ukuran yang tidak tersedia.
- Pisahkan sumber pengguna, skrip, output terminal, hasil analisis, dan hipotesis.
- Pertahankan laporan TMD bertahap sebagai jejak penelitian.
- Jangan menyimpulkan layout vertex final sebelum validasi lintas aset.
- File game asli tetap read-only.
- Jangan commit aset proprietary atau dump CAT penuh tanpa memastikan hak redistribusi.
- Jangan menghapus repositori CHDMAN sebelum audit migrasi selesai.
- Jangan menyimpan environment, token, atau kredensial dalam repositori maupun artefak publik.
