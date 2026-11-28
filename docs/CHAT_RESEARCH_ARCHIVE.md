# Arsip Penelitian dari Percakapan — SENRAN KAGURA Burst Re:Newal

Dokumen ini menggabungkan inventaris materi yang pernah dikirim atau dibahas pengguna melalui chat dengan hasil analisis yang tercatat. Cakupan arsip tidak dibatasi pada file yang sudah ada di repositori. Urutan di bawah mengikuti urutan tahapan kerja yang dapat direkonstruksi dari riwayat yang tersedia; tanggal pasti tidak dicantumkan bila tidak diketahui.

## Cara membaca status

- **SOURCE_FROM_CHAT** — teks, dump, angka, pengamatan, atau tautan yang diberikan pengguna dalam chat.
- **USER_REPORT_OR_ARTIFACT** — laporan atau arsip yang pengguna unggah/bagikan melalui tautan.
- **GENERATED_SCRIPT** — skrip yang dibuat untuk menjalankan pemeriksaan.
- **ANALYSIS_RESULT** — hasil yang dihitung atau ditafsirkan dari data.
- **HYPOTHESIS** — interpretasi sementara yang belum terkonfirmasi.
- **NOT_ARCHIVED** — diketahui pernah ada/dibagikan, tetapi isi asli belum tersedia di repositori utama.

## 1. Urutan penelitian yang dapat direkonstruksi

### Tahap 1 — Pembacaan awal CAT dan dump header
**Jenis:** SOURCE_FROM_CHAT + ANALYSIS_RESULT

- Sasaran awal yang tercatat: `GameData/Model/Field/bg00.cat`.
- Pengguna mengirim dump hexadecimal, termasuk cuplikan di sekitar offset `0x100`.
- Pembahasan mencakup tabel nilai 64-bit pada header dan interpretasi nilai offset/ukuran relatif.
- Cuplikan chat yang tersedia sekarang tidak memuat seluruh dump mentah; jangan merekonstruksi byte yang hilang dari perkiraan.

**Status:** struktur awal sudah diteliti sebagian; dump mentah lengkap belum terarsip verbatim.

### Tahap 2 — Pemetaan TMD dan section
**Jenis:** USER_REPORT_OR_ARTIFACT + ANALYSIS_RESULT

Artefak/tautan yang dibagikan:
- `senran_tmd_map.txt`
- `senran_tmd_map_stage2.txt`
- `senran_tmd_map_stage3.txt`
- `senran_tmd_sections.txt`

Tahapan ini membangun pemetaan struktur dan section TMD secara bertahap. Pertahankan setiap versi karena perubahan antartahap merupakan bagian dari jejak analisis.

**Status:** laporan teksnya tercatat di repositori pada `analysis/reports/`.

### Tahap 3 — Validasi blok dan pemeriksaan blok 3
**Jenis:** USER_REPORT_OR_ARTIFACT + ANALYSIS_RESULT

Artefak yang tercatat:
- `senran_blocks_validation.txt`
- `senran_block3_check.txt`
- `senran_block3_check_v2.txt`

Tahap ini memeriksa batas dan validitas data blok. Blok 3 tercatat mulai pada offset `0x157900`.

**Status:** laporan teks telah dimigrasikan; data CAT sumber tetap berada di perangkat pengguna.

### Tahap 4 — Analisis geometri blok 4 dan 5
**Jenis:** SOURCE_FROM_CHAT + USER_REPORT_OR_ARTIFACT + ANALYSIS_RESULT

Pengguna membagikan:
- `block4_5.zip`
- `senran_vertex_attributes.txt`
- `senran_block4_5_vertex_probe.txt`
- Tautan `obj.zip`, yang secara eksplisit dijelaskan pengguna sebagai model 3D, bukan file teks.

Catatan struktur `bg00.cat`:
- Ukuran file tercatat: 69,568,256 byte.
- Blok 4: base `0x24F200`, batas `0x335100`.
- Blok 5: base `0x335100`, batas `0x45C400`.
- Kandidat stride vertex: 28 byte.
- Blok 4: 24,336 segitiga, 28,392 vertex, dan 73,008 indeks.
- Blok 5: 46,032 segitiga, 33,291 vertex, dan 138,096 indeks.
- Kandidat lokasi awal indeks: `base + u32(base+0x70)`.
- Kandidat akhir indeks: `base + u32(base+0x78)`.
- Kandidat awal vertex: `base + u32(base+0x90)`.
- Jumlah vertex tercatat pada `u32(base+0xDC)`; jumlah segitiga pada `u32(base+0xCC)`.

**Status:** laporan teks telah dimigrasikan. ZIP dan OBJ yang dibagikan belum terverifikasi tersimpan di repositori utama.

### Tahap 5 — Interpretasi atribut vertex dan UV
**Jenis:** GENERATED_SCRIPT + ANALYSIS_RESULT + HYPOTHESIS

Kandidat layout 28 byte:
- `+0x00`: XYZ, tiga float32.
- `+0x0C`: kandidat normal, tiga int8.
- `+0x0F`: byte belum diketahui.
- `+0x10`: kandidat RGBA, empat uint8.
- `+0x14`: kandidat UV0, dua int16 (belum pasti).
- `+0x18`: kandidat UV1, dua uint16.

Hasil probe yang tercatat:
- Blok 4, UV1 uint16 pada `+0x18`: 28,392 pasangan unik, rentang 0–946.
- Blok 4, UV0 uint16 pada `+0x14`: hanya 7 pasangan unik, rentang 0–1023; interpretasi unsigned dianggap lemah.
- Blok 5, UV0 pada `+0x14`: 214 pasangan unik, beberapa nilai hingga 65,493; interpretasi int16 menjadi kandidat.
- Blok 5, UV1: 33,291 pasangan unik, rentang 0–1022.
- Interpretasi normal masih kandidat, belum dibuktikan.

Skrip terkait:
- `probe_vertex_attributes.py`
- `senran_uv_diagnostic_export.py`

Skrip ekspor UV membuat:
- `block4_uv1.obj`
- `block4_uv0_signed.obj`
- `block5_uv1.obj`
- `block5_uv0_signed.obj`

Pengguna menjalankan skrip pada perangkat Android/Termux. Lokasi output yang tercatat:
`/storage/emulated/0/GAMES/PC/SENRAN KAGURA Burst Re Newal/GameData/Model/Field/`

**Status:** skrip dan laporan sudah ada di repositori; file OBJ hasil eksekusi lokal belum tercatat sebagai arsip repo.

### Tahap 6 — Seam, topologi, dan struktur komponen
**Jenis:** USER_REPORT_OR_ARTIFACT + GENERATED_SCRIPT + ANALYSIS_RESULT

Artefak:
- `senran_block4_5_topology_v2_report.txt`
- `senran_component_structure_audit.txt`
- Hasil pemeriksaan seam blok 4–5.

Catatan hasil:
- Blok 4: 4,056 komponen; setiap komponen tercatat memiliki 7 vertex dan 6 segitiga.
- Blok 5: 1,233 komponen; distribusi yang tercatat mencakup 959 komponen berisi 21 vertex, 137 berisi 25 vertex, dan 137 berisi 71 vertex.
- Audit sebelumnya tidak menemukan segitiga berluas nol, segitiga dengan indeks berulang, atau vertex yang tidak terpakai.
- Pemeriksaan seam mencatat 24,336 boundary edge/vertex pada blok 4 dan 18,084 pada blok 5.
- Uji proximity boundary-to-boundary dan boundary-to-all-vertices hanya diagnostik. Persentase titik yang berdekatan tidak membuktikan adanya celah atau keharusan menyatukan blok.

Pengamatan pengguna:
- Area yang diperiksa merupakan perbukitan, bukan bidang datar.
- Pengguna menyatakan geometri tampak menyatu dengan baik.

**Status:** laporan dan skrip terkait sudah dimigrasikan. Pengamatan visual pengguna disimpan sebagai SOURCE_FROM_CHAT, bukan pengukuran numerik.

### Tahap 7 — Inventaris aset GameData
**Jenis:** GENERATED_SCRIPT + USER_REPORT_OR_ARTIFACT + ANALYSIS_RESULT

Artefak:
- `senran_gamedata_asset_inventory.py`
- `senran_gamedata_asset_inventory.txt`
- `senran_gamedata_asset_inventory_summary.txt`
- `senran_field_asset_inventory.py`

Angka inventaris yang tercatat:
- CAT: 6,231 file, 16,749 MiB (sekitar 16.36 GiB).
- AWB: 111 file, 1,219 MiB.
- ACB: 140 file, 352 MiB.
- USM: 5 file, 273 MiB.
- LDS: 7 file, 44 MiB.
- BIN: 3,211 file, 23 MiB.
- Tidak ditemukan ekstensi terpisah GXT, DDS, atau TMD dalam inventaris yang dibahas. Ini tidak membuktikan data tersebut tidak ada; aset dapat tersimpan di dalam container.

**Status:** skrip dan ringkasan telah dimigrasikan. Laporan penuh sekitar 2.1 MB belum berhasil dipindahkan; perlu dibuat ulang secara lokal atau ditransfer melalui cara lain.

## 2. Indeks artefak yang diketahui

### Skrip di `analysis/scripts/`
- `probe_vertex_attributes.py`
- `senran_block4_5_seam_check.py`
- `senran_block4_5_topology_v2.py`
- `senran_component_structure_audit.py`
- `senran_field_asset_inventory.py`
- `senran_gamedata_asset_inventory.py`
- `senran_uv_diagnostic_export.py`

### Laporan di `analysis/reports/`
- `senran_block3_check.txt`
- `senran_block3_check_v2.txt`
- `senran_block4_5_topology_v2_report.txt`
- `senran_block4_5_vertex_probe.txt`
- `senran_blocks_validation.txt`
- `senran_component_structure_audit.txt`
- `senran_tmd_map.txt`
- `senran_tmd_map_stage2.txt`
- `senran_tmd_map_stage3.txt`
- `senran_tmd_sections.txt`
- `senran_vertex_attributes.txt`
- `senran_gamedata_asset_inventory_summary.txt`

### Dokumentasi
- `README.md`
- `docs/RESEARCH_STATUS.md`
- `docs/CHAT_RESEARCH_ARCHIVE.md`
- `docs/RESEARCH_TIMELINE.md`

## 3. Materi chat atau lampiran yang belum terarsip lengkap

- Dump hexadecimal mentah lengkap yang ditempel langsung ke chat: hanya sebagian cuplikan tersedia dalam konteks saat ini.
- `obj.zip`: pernah dibagikan melalui tautan; isi biner belum diverifikasi tersimpan di repo.
- `block4_5.zip`: pernah dibagikan melalui tautan; belum dipindahkan.
- Output OBJ hasil ekspor lokal: belum tercatat di repo.
- Laporan penuh `senran_gamedata_asset_inventory.txt`: belum dipindahkan; ringkasannya tersedia.
- Percakapan atau lampiran lama yang tidak lagi tersedia dalam konteks aktif: tidak boleh dianggap sudah terarsip.

## 4. Batasan dan aturan preservasi

1. Jangan mengarang ulang dump mentah yang tidak tersedia.
2. Pertahankan teks sumber pengguna secara verbatim jika dapat dipulihkan.
3. Bedakan sumber pengguna, laporan, skrip, hasil analisis, dan hipotesis.
4. Jangan menyimpulkan format atribut vertex final sebelum validasi lintas aset.
5. Jangan menyimpulkan dua blok harus tersambung hanya dari uji jarak titik.
6. File game asli tetap read-only.
7. Jangan commit file game proprietary, dump CAT lengkap, tekstur, atau arsip aset mentah tanpa memastikan hak redistribusi.
8. Jangan menghapus repositori kerja lama sebelum audit migrasi selesai.

## 5. Kesimpulan status arsip

Repositori utama telah berisi sebagian besar skrip dan laporan teks penelitian yang diketahui. Arsip chat ini mengatur temuan sesuai urutan tahapan dan mencatat materi yang belum lengkap. Status keseluruhan **belum 100% lengkap**, karena beberapa file biner, output lokal, laporan inventaris penuh, dan dump mentah lengkap belum tersedia untuk verifikasi.
