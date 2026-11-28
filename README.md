# SENRAN KAGURA Burst Re:Newal — Nintendo Switch Port

Proyek reverse-engineering aset dan pengembangan port **SENRAN KAGURA Burst Re:Newal versi PC** untuk Nintendo Switch.

## Status saat ini

**TAHAP ANALISIS DAN VALIDASI FORMAT ASET.** Struktur awal container `GameData/Model/Field/bg00.cat`, geometri Block 3–5, kandidat atribut vertex, topologi, dan inventaris GameData telah diperiksa. Seluruh hasil OBJ disimpan bersama di `obj/archives/` sebagai tiga ZIP terpisah sesuai kelompoknya. Ketiga ZIP dibangun dengan profil seragam `zip -X -9`, anggota ZIP berada di root tanpa folder pembungkus, dan checksum dikelola dalam satu manifest.

Statistik atribut read-only telah dijalankan dan diarsipkan. Pemindaian DDS pada `bg00.cat` menemukan 102 kandidat header; audit ukuran payload menunjukkan 86 dari 101 batas antarkandidat cocok persis dengan ukuran payload BC terhitung. Offset +0x18 merupakan kandidat UV paling konsisten pada Block 4–5 (seluruh pasangan berada dalam [0,1]); offset +0x14 dan field normal/warna masih belum terkonfirmasi. Semua interpretasi tetap memerlukan pemetaan material dan validasi visual dengan tekstur.

Belum ada implementasi runtime Switch, build NRO, boot game, atau gameplay yang terverifikasi.

## Legenda status roadmap

![SELESAI](assets/status-selesai-teks.svg) Berhasil sesuai cakupan yang tercatat · ![GAGAL](assets/status-gagal.svg) Gagal berdasarkan hasil uji · ![BERLANGSUNG](assets/status-berlangsung-kuning.svg) Sedang dikerjakan · ![DITUNDA](assets/status-ditunda-putih.svg) Dihentikan sementara atas keputusan/prioritas. ![BELUM](assets/status-belum-abuputih.svg) menandai tahap yang belum dimulai. Label status menggunakan teks berwarna tanpa border putih.

## Temuan teknis utama

- `bg00.cat`: 69,568,256 byte.
- Block 3 mulai pada `0x157900`; Block 4 pada `0x24F200`; Block 5 pada `0x335100`.
- Block 4: 28,392 vertex, 24,336 segitiga, 73,008 indeks.
- Block 5: 33,291 vertex, 46,032 segitiga, 138,096 indeks.
- Kandidat stride vertex: 28 byte; tiga nilai float32 pertama digunakan sebagai posisi XYZ.
- Pemeriksaan indeks uint16 tidak menemukan indeks di luar rentang pada Block 4–5.
- Arsip ekspor OBJ lama berada di `obj/archives/bg00_block4_5_mesh_exports.zip` dan `obj/archives/field_model_obj_exports.zip`.
- Empat OBJ diagnostik UV dan laporan skrip dikemas dalam `obj/archives/bg00_block4_5_uv_diagnostics.zip`; checksum ZIP tersedia di folder yang sama.
- File ZIP mentah `obj.zip` telah dihapus setelah lima file penting berhasil diekstrak, diverifikasi, dan diarsipkan.
- Offset +0x18 sebagai UV1 uint16, +0x14 sebagai UV0 int16, dan +0x0C sebagai normal int8 masih interpretasi uji, bukan spesifikasi final.
- Layout material, tekstur, skeleton, dan animasi belum seluruhnya tervalidasi.

## Dokumentasi inti

- [Status teknis](docs/RESEARCH_STATUS.md)
- [Urutan progress dan roadmap sampai gameplay](docs/PORTING_ROADMAP.md)
- [Linimasa analisis aset](docs/RESEARCH_TIMELINE.md)
- [Temuan teknis dan batasan format](docs/TECHNICAL_FINDINGS.md)
- [Laporan diagnostik UV bg00.cat](analysis/reports/bg00_uv_diagnostic.md)
- [Laporan statistik atribut bg00.cat](analysis/reports/bg00_attribute_stats.txt)
- [Riset format tekstur CAT](analysis/reports/texture_format_research.md)
- [Laporan signature DDS tertanam pada bg00.cat](analysis/reports/senran_cat_dds_signature_scan.txt)
- [Validasi batas payload DDS](analysis/reports/senran_dds_payload_boundary_validation.md)
- [Probe byte 15 ruang tambahan DDS](analysis/reports/senran_dds_gap_probe.txt)
- [Audit struktur gap dan frekuensi identifier material](analysis/reports/senran_dds_gap_structure_audit.md)
- [Laporan audit DDS dan metadata material lintas 96 CAT Field](analysis/reports/senran_field_material_texture_audit.txt)
- [Audit kelompok gap identik dan reuse metadata lintas CAT](analysis/reports/senran_field_material_reuse_audit.md)
- [Analisis keselarasan offset DDS antar-CAT](analysis/reports/senran_cat_pair_offset_alignment.md)
- [Hasil perbandingan header/payload DDS pasangan CAT prioritas](analysis/reports/senran_cat_pair_dds_compare_priority.txt) — bg71/bg_int_C cocok 128/128 dan bg72/bg_int_D cocok 130/130 untuk header, fingerprint payload, serta gap setelah payload.
- [Hasil perbandingan DDS pasangan CAT lanjutan](analysis/reports/senran_cat_pair_dds_compare_secondary.txt) — bg51/bg67 cocok 103/103 dan bg52/bg68 cocok 90/90 untuk header, payload, serta gap; bg11/bg73 memiliki 79 payload cocok dengan 3 kandidat tambahan di bg73; bg69/bg_int_A cocok 55 payload dan bg70/bg_int_B cocok 100 payload dalam beberapa blok urutan.
- [Pemindai metadata material lintas CAT Field](analysis/scripts/senran_field_material_texture_audit.py) — telah dijalankan pada 96 CAT; hasilnya 6.648 kandidat DDS tervalidasi dan 497 gap ber-identifier.
- [Inventaris arsip OBJ yang diterima](analysis/reports/incoming_obj_archive_inventory.md)
- [Arsip OBJ](obj/archives/)

- [Hasil perbandingan DDS keluarga bg57](analysis/reports/senran_cat_pair_dds_compare_bg57_family.txt) — 48 payload identik bg57/bg57_00, 23 bg57/bg57_01, dan 30 bg57/bg58; ketiga pasangan menunjukkan reuse parsial dengan susunan/kandidat berbeda.

## Struktur repositori

- `analysis/scripts/` — parser, pemeriksaan struktur, inventaris, dan ekspor diagnostik; termasuk [skrip statistik atribut BG00 read-only](analysis/scripts/senran_bg00_attribute_stats.py) dan [pemindai signature DDS dalam CAT](analysis/scripts/senran_cat_dds_signature_scan.py), serta [probe byte di antara payload DDS](analysis/scripts/senran_dds_gap_probe.py) dan [audit struktur gap](analysis/scripts/senran_dds_gap_structure_audit.py), serta [pemindai metadata material lintas CAT Field](analysis/scripts/senran_field_material_texture_audit.py) dan [pembanding header/payload DDS antar-CAT](analysis/scripts/senran_cat_pair_dds_compare.py), serta [audit rinci gap DDS yang sebelumnya dilewati](analysis/scripts/senran_field_skipped_dds_gap_audit.py).
- `analysis/reports/` — hasil pengukuran, pemetaan container, geometri, atribut vertex, topologi, dan inventaris.
- `docs/` — status, temuan teknis, linimasa, dan roadmap porting.
- `obj/archives/` — seluruh ZIP OBJ berada di satu folder; README dan satu manifest checksum mencakup ketiga arsip.

## Audit gap DDS yang belum tercakup\n\nSkrip [senran_field_skipped_dds_gap_audit.py](analysis/scripts/senran_field_skipped_dds_gap_audit.py) ditambahkan untuk menginventaris setiap pasangan kandidat DDS yang sebelumnya dilewati, mengelompokkan penyebabnya, dan mencatat offset serta ukuran rentang yang belum dapat dipastikan. Skrip ini read-only; untuk format yang belum didukung, rentang setelah header dilaporkan sebagai wilayah belum terurai, bukan dianggap gap metadata atau payload yang batasnya sudah diketahui. Hasil pemindaian lokal belum tersedia.\n\n## Prinsip pengarsipan dan teknis

1. File game sumber diperlakukan read-only.
2. File mentah yang dikirim untuk analisis diperiksa dan diarsipkan; setelah arsip diverifikasi, salinan mentah/duplikat yang tidak diperlukan dihapus.
3. Pertahankan data penting: hasil ukur, laporan, checksum, skrip yang masih dipakai, dan aset diagnostik yang dibutuhkan untuk validasi.
4. File penting boleh diganti nama atau dipindahkan ke struktur folder yang lebih rapi tanpa mengubah isinya.
5. Jangan mengunggah executable, container game penuh, tekstur, audio, atau aset proprietary tanpa hak redistribusi.
6. Pisahkan hasil terukur dari hipotesis format dan jangan menaikkan status tahap tanpa bukti yang dapat diuji.

## Batas status

Repositori saat ini berisi hasil analisis, alat pemeriksaan aset, arsip ZIP OBJ yang terpisah per kelompok, dan dokumentasi diagnostik UV. Belum tersedia implementasi runtime port, build NRO, atau hasil uji game berjalan di Nintendo Switch.



## Laporan audit Field terbaru

Laporan audit rinci gap DDS yang sebelumnya dilewati tersedia di [analysis/reports/senran_field_skipped_dds_gap_audit.txt](analysis/reports/senran_field_skipped_dds_gap_audit.txt). Audit mencakup 96 CAT, 6.648 kandidat DDS tervalidasi, dan 106 transisi yang dirinci. Tidak ada kesalahan pemindaian; 96 gap melebihi batas inspeksi, 10 format/resource belum didukung, dan 0 payload overlap. Rentang format tak didukung belum dapat dipastikan sebagai gap metadata.
