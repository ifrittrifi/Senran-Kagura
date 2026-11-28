# Arsip Penelitian dari Percakapan — SENRAN KAGURA Burst Re:Newal

Dokumen ini mencatat materi penelitian yang diketahui pernah dikirim atau dibahas langsung oleh pengguna dalam percakapan, tidak terbatas pada file yang sudah ada di repositori CHDMAN. Ini adalah inventaris rekonstruksi berdasarkan riwayat percakapan yang masih tersedia; bukan klaim bahwa seluruh byte dump atau lampiran lama telah berhasil dipulihkan.

## 1. Materi sumber yang dikirim pengguna melalui chat

### Dump dan pemeriksaan container
- Dump hexadecimal dari `GameData/Model/Field/bg00.cat`, termasuk cuplikan sekitar offset `0x100`.
- Data header dan tabel uint64 untuk blok-blok CAT, termasuk nilai relatif seperti `+0x28`, `+0x30`, dan offset/ukuran blok.
- Rangkaian pemetaan TMD yang dikirim bertahap melalui tautan GitHub:
  - `senran_tmd_map.txt`
  - `senran_tmd_map_stage2.txt`
  - `senran_tmd_map_stage3.txt`
  - `senran_tmd_sections.txt`

### Geometri dan model
- `senran_vertex_attributes.txt` dan hasil pemeriksaan atribut vertex.
- Tautan `obj.zip` yang pengguna jelaskan berisi model 3D, bukan teks.
- Tautan `block4_5.zip` untuk data blok 4 dan 5.
- Informasi bahwa model area perbukitan menyatu dengan baik dan bukan permukaan tanah datar.

### Laporan diagnostik yang diberikan atau diunggah pengguna
- `senran_blocks_validation.txt`
- `senran_block3_check_v2.txt`
- `senran_block4_5_vertex_probe.txt`
- `senran_block4_5_topology_v2_report.txt`
- `senran_component_structure_audit.txt`
- `senran_gamedata_asset_inventory.txt`
- `senran_uv_diagnostic_export.py` dan output OBJ diagnostik yang dijalankan di perangkat pengguna.
- Hasil pemeriksaan seam blok 4–5.

## 2. Temuan teknis yang tercatat dalam percakapan

### bg00.cat
- Ukuran file tercatat 69,568,256 byte.
- Blok 4: base `0x24F200`, batas `0x335100`.
- Blok 5: base `0x335100`, batas `0x45C400`.
- Kandidat stride vertex 28 byte.
- Blok 4: 24,336 segitiga dan 28,392 vertex.
- Blok 5: 46,032 segitiga dan 33,291 vertex.
- Indeks kandidat uint16; pemeriksaan terdahulu tidak menemukan indeks di luar rentang.
- XYZ pada offset +0x00 ditafsirkan sebagai tiga float32.
- Interpretasi normal, warna, UV0, dan UV1 masih kandidat, belum spesifikasi final.

### Pemeriksaan geometri
- Audit komponen mencatat 4,056 komponen di blok 4, masing-masing 7 vertex dan 6 segitiga.
- Blok 5 tercatat memiliki 1,233 komponen dengan beberapa ukuran komponen dominan.
- Pemeriksaan sebelumnya tidak menemukan segitiga berluas nol atau vertex tak terpakai.
- Hasil uji kedekatan batas blok bukan bukti pasti bahwa kedua blok harus tersambung.

### Inventaris GameData
- Catatan inventaris: 6,231 file CAT (~16,749 MiB), 111 AWB, 140 ACB, 5 USM, 7 LDS, dan 3,211 BIN.
- Tidak ditemukannya ekstensi .dds/.gxt/.tmd terpisah tidak membuktikan bahwa aset tersebut tidak ada; data bisa berada di dalam container.

## 3. Lokasi arsip terkait di repositori

- Skrip: `analysis/scripts/`
- Laporan: `analysis/reports/`
- Ringkasan status: `docs/RESEARCH_STATUS.md`

## 4. Materi yang masih perlu dipulihkan atau diverifikasi

Status di bawah berarti materi diketahui pernah disebut atau dibagikan, tetapi byte asli/isi lengkapnya belum diverifikasi tersimpan di repositori utama.

- Dump hexadecimal mentah yang dikirim langsung di chat: perlu dicocokkan dengan riwayat chat penuh; cuplikan yang tersedia di konteks saat ini tidak cukup untuk merekonstruksi semua baris.
- `obj.zip`: tautan pernah diberikan; file biner/model tidak tercatat sebagai file di repositori utama.
- `block4_5.zip`: belum dipindahkan ke repositori utama.
- Output OBJ hasil ekspor di perangkat pengguna: belum tercatat sebagai file di repositori utama.
- Laporan penuh `senran_gamedata_asset_inventory.txt`: sumber CHDMAN berukuran sekitar 2.1 MB dan belum berhasil dipindahkan; skrip pembuat ulang dan ringkasan statistik sudah ada di repositori utama.
- Data dan tautan dari percakapan lama yang tidak lagi tersedia dalam konteks aktif: harus diperiksa dari riwayat percakapan atau dikirim ulang bila ingin mengarsipkan isi mentahnya secara persis.

## 5. Aturan pengarsipan

1. Jangan mengarang ulang dump mentah yang tidak tersedia.
2. Pertahankan teks sumber pengguna secara verbatim bila dapat dipulihkan.
3. Tandai setiap item sebagai `SOURCE_FROM_CHAT`, `USER_UPLOADED_REPORT`, `GENERATED_SCRIPT`, atau `ANALYSIS_RESULT`.
4. Catat tautan asal, nama file, tanggal/tahap, dan status verifikasi.
5. Jangan mengunggah aset game proprietary mentah tanpa memastikan hak redistribusinya.
6. Jangan menghapus repositori lama sampai audit dan verifikasi migrasi selesai.

## 6. Status

Arsip ini adalah inventaris awal materi chat yang berhasil dikenali, bukan pernyataan bahwa seluruh riwayat percakapan telah dipulihkan. Item yang belum tersedia harus tetap ditandai belum terarsip, bukan dianggap selesai.
