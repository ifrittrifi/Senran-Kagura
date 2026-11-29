# SENRAN KAGURA Burst Re:Newal — Nintendo Switch Port

Proyek reverse-engineering format aset dan pengembangan port **SENRAN KAGURA Burst Re:Newal versi PC** untuk Nintendo Switch.

## Status proyek

<badge color="warning">EKSTRAKSI ASET BERFUNGSI · VIEWER STAGE BERJALAN DI SWITCH (TANPA TEKSTUR)</badge>

Fokus aktif adalah memahami struktur data pada file CAT, terutama 96 rentang besar di antara kandidat payload DDS pada direktori `GameData/Model/Field`. Analisis geometri awal, inventaris GameData, pemindaian DDS lintas CAT, perbandingan aset antar-CAT, dan beberapa eksperimen fingerprint telah dilakukan.

**Port belum memiliki runtime Switch yang terverifikasi.** Pipeline konversi aset untuk runtime, implementasi engine, build NRO, boot, pemuatan level, dan gameplay di Nintendo Switch belum dikerjakan atau belum memiliki bukti pengujian.

## Capaian riset

### Geometri dan atribut vertex

- Container yang diperiksa secara mendalam: `GameData/Model/Field/bg00.cat` (69.568.256 byte).
- Block 3 mulai pada `0x157900`, Block 4 pada `0x24F200`, dan Block 5 pada `0x335100`.
- Block 4: 28.392 vertex, 24.336 segitiga, dan 73.008 indeks.
- Block 5: 33.291 vertex, 46.032 segitiga, dan 138.096 indeks.
- Kandidat stride vertex 28 byte; tiga nilai float32 pertama digunakan sebagai posisi XYZ pada ekspor diagnostik.
- Pemeriksaan indeks uint16 Block 4–5 tidak menemukan indeks di luar rentang.
- Empat OBJ diagnostik UV telah dibuat. Offset `+0x18` merupakan kandidat UV paling konsisten pada dua blok tersebut, tetapi semantik UV, normal, dan warna belum menjadi spesifikasi final.

### Pemindaian dan perbandingan CAT Field

- Pemindaian read-only mencakup 96 file CAT Field dan menemukan 6.648 kandidat DDS tervalidasi.
- Terdapat 497 gap ber-identifier dengan 3.078 identifier unik.
- Perbandingan lintas CAT menemukan reuse byte pada sejumlah kelompok file. Contohnya, bg71/bg_int_C cocok pada 128/128 kandidat dan bg72/bg_int_D pada 130/130 untuk header, fingerprint payload, dan gap yang dibandingkan. Hasil pasangan lain menunjukkan kombinasi kecocokan penuh maupun reuse parsial.
- Kesamaan hash membuktikan kesamaan byte pada rentang yang dibandingkan; hal itu tidak otomatis membuktikan seluruh CAT identik atau menjelaskan fungsi datanya.

### Investigasi 96 gap besar

Audit lanjutan mengklasifikasikan ulang 106 transisi yang sebelumnya unresolved: 96 gap melebihi batas inspeksi 65.536 byte, 10 kasus format/resource yang sebelumnya belum didukung, dan tidak ada overlap payload pada hasil audit tersebut. Setelah dukungan kalkulasi RGB24 ditambahkan, 10 kasus itu tidak lagi berstatus unsupported; 96 gap besar tetap belum teridentifikasi.

Eksperimen pencocokan payload berikutnya telah selesai:

- Fingerprint lima subrentang: 96 gap diproses; ditemukan pengulangan hash pada sejumlah rentang.
- Pencocokan slot 32 KiB terhadap payload DDS BC1/DXT1 256×256 satu mip: tidak ditemukan kecocokan SHA-256.
- Pencocokan exact-size 32 KiB: 139 hash irisan gap dibandingkan dengan 214 payload berukuran tepat 32 KiB; tidak ditemukan kecocokan.
- Sliding-window 32 KiB: 5.597 payload tervalidasi berukuran minimal 32 KiB menghasilkan 884.260 jendela pada interval 4 KiB. Tidak ditemukan kecocokan SHA-256.

**Terkonfirmasi:** 96/96 gap besar adalah 5 face tambahan cubemap DDS (`dwCaps2` = 0xFE00; 300 cubemap di Field). [Laporan](analysis/reports/senran_field_cubemap_gap_verify.txt). Tahap aktif: spesifikasi container CAT bersarang ([alat](analysis/scripts/senran_cat_container_tree.py)).

Hasil tanpa kecocokan hanya berlaku untuk rentang, ukuran, format, dan metode yang diuji. Sliding-window tersebut tidak memeriksa setiap offset byte dan tidak menguji fragmen yang lebih pendek dari 32 KiB. Karena itu, **identifikasi isi dan fungsi 96 gap masih BERLANGSUNG**.

## Arsip OBJ

Seluruh hasil OBJ yang dipertahankan berada di `obj/archives/` dalam tiga ZIP terpisah sesuai kelompoknya. Ketiga ZIP menggunakan profil pembuatan seragam `zip -X -9`, anggota ZIP berada di root tanpa folder pembungkus, dan checksum dicatat dalam `obj/archives/SHA256SUMS.txt`. Arsip diuji integritasnya dan hasil ekstraksi diverifikasi sebelum salinan mentah yang tidak diperlukan dibersihkan.

Lihat [inventaris arsip OBJ](analysis/reports/incoming_obj_archive_inventory.md) dan [folder arsip OBJ](obj/archives/).

## Dokumentasi utama

- [Peta GameData dan status per folder](docs/GAMEDATA_MAP.md)
- [Roadmap porting sampai pengujian gameplay](docs/PORTING_ROADMAP.md)
- [Status teknis dan hasil riset](docs/RESEARCH_STATUS.md)
- [Temuan teknis dan batasan interpretasi](docs/TECHNICAL_FINDINGS.md)
- [Linimasa riset](docs/RESEARCH_TIMELINE.md)
- [Audit metadata material lintas CAT Field](analysis/reports/senran_field_material_texture_audit.txt)
- [Audit reuse metadata lintas CAT](analysis/reports/senran_field_material_reuse_audit.md)
- [Perbandingan pasangan DDS prioritas](analysis/reports/senran_cat_pair_dds_compare_priority.txt)
- [Perbandingan pasangan DDS lanjutan](analysis/reports/senran_cat_pair_dds_compare_secondary.txt)
- [Perbandingan DDS keluarga bg57](analysis/reports/senran_cat_pair_dds_compare_bg57_family.txt)
- [Temuan audit fingerprint sliding-window 32 KiB](analysis/reports/senran_field_gap_32k_sliding_payload_match_findings.md)
- [Laporan mentah sliding-window 32 KiB](analysis/reports/senran_field_gap_32k_sliding_payload_match_audit.txt)
- [Diagnostik UV bg00.cat](analysis/reports/bg00_uv_diagnostic.md)
- [Statistik atribut bg00.cat](analysis/reports/bg00_attribute_stats.txt)

## Struktur repositori

- `analysis/scripts/` — skrip pemindaian, parser, pembanding, dan diagnostik; skrip audit terhadap data game dirancang read-only.
- `analysis/reports/` — laporan mentah, hasil pengukuran, fingerprint, dan analisis.
- `docs/` — status teknis, temuan, linimasa, dan roadmap porting.
- `obj/archives/` — arsip OBJ, README pengarsipan, dan manifest checksum.
- `assets/` — aset dokumentasi, termasuk label status roadmap.

## Legenda status roadmap

| Status | Arti |
|---|---|
| ![SELESAI](assets/status-selesai-teks.svg) | Berhasil sesuai cakupan dan bukti yang tercatat. |
| ![GAGAL](assets/status-gagal.svg) | Pengujian gagal dan hasilnya telah diverifikasi. |
| ![BERLANGSUNG](assets/status-berlangsung-kuning.svg) | Sedang dikerjakan atau baru selesai sebagian. |
| ![DITUNDA](assets/status-ditunda-putih.svg) | Pekerjaan dihentikan sementara berdasarkan keputusan/prioritas. |
| ![BELUM DIKERJAKAN](assets/status-belum-dikerjakan.svg) | Belum dikerjakan. |

## Prinsip teknis dan pengarsipan

1. File game sumber diperlakukan read-only; skrip analisis tidak boleh mengubah CAT asli.
2. Pisahkan hasil pengukuran, interpretasi sementara, dan hipotesis. Jangan menyebut dugaan sebagai format yang sudah terkonfirmasi.
3. File laporan penting, skrip yang masih digunakan, checksum, dan aset diagnostik dipertahankan dalam struktur arsip yang jelas.
4. File mentah yang dikirim untuk analisis diperiksa dan diarsipkan terlebih dahulu. Salinan mentah/duplikat hanya dihapus setelah arsip diverifikasi.
5. Jangan mengunggah executable, container game penuh, tekstur, audio, atau aset proprietary tanpa hak redistribusi.
6. Perubahan status roadmap harus didukung hasil yang dapat diperiksa. Selesainya satu eksperimen tidak berarti seluruh tahap riset telah selesai.

## Batas status dan pekerjaan berikutnya

Tahap analisis format aset masih berlangsung. Pekerjaan berikutnya mencakup investigasi lebih lanjut atas 96 gap besar, korelasi identifier material dengan DDS dan mesh, validasi tekstur serta atribut vertex pada sampel tambahan, dan pemetaan model karakter, skeleton, animasi, serta data level.

Sesudah prasyarat format aset cukup dipahami, pekerjaan dapat berlanjut ke pipeline ekstraksi/konversi, pemilihan dan implementasi runtime, integrasi aset dan sistem game, build NRO, pengujian boot/menu, pemuatan level, gameplay, optimasi, dan regresi.

**Belum ada build NRO, boot game, atau gameplay di Nintendo Switch yang terverifikasi.** Keberhasilan analisis atau ekspor OBJ tidak boleh dianggap sebagai bukti bahwa game sudah berjalan di Switch.
