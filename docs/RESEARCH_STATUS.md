# Status Teknis — SENRAN KAGURA Burst Re:Newal


## Posisi proyek

**Tahap 3: runtime dasar di Switch (viewer) — berlangsung.** Bagian awal dokumen ini adalah catatan riset historis; temuan terbaru ada di bagian akhir.

Penelitian awal container dan geometri telah menghasilkan pemetaan TMD, validasi blok, ekspor OBJ Block 4–5, pemeriksaan topologi, inventaris GameData, empat ekspor UV diagnostik, dan pengarsipan arsip OBJ pada repository utama. Arsip OBJ yang dulu disimpan di `obj/archives/` telah dihapus (lihat bagian Arsip OBJ). Status terkini (2026-11-29): viewer NRO berjalan di Switch dan aset utama terbaca; gameplay belum ada — lihat bagian-bagian di bawah dan [roadmap](PORTING_ROADMAP.md).

## Hasil terukur

### Container dan geometri

- Target: `GameData/Model/Field/bg00.cat`.
- Ukuran: 69,568,256 byte.
- Block 3: base 0x157900.
- Block 4: base 0x24F200; batas 0x335100.
- Block 5: base 0x335100; batas 0x45C400.
- Block 4: 28,392 vertex, 24,336 segitiga, 73,008 indeks.
- Block 5: 33,291 vertex, 46,032 segitiga, 138,096 indeks.
- Kandidat stride vertex: 28 byte.
- Tiga float32 pertama pada record digunakan sebagai XYZ pada ekspor OBJ.
- Pemeriksaan indeks uint16 tidak menemukan indeks di luar rentang pada data yang diuji.

### Arsip OBJ (dihapus)

Arsip OBJ di `obj/archives/` dihapus pada 2026-11-29 karena berisi geometri game (aset proprietary) di repo publik; OBJ kini dibuat ulang kapan saja dengan `analysis/scripts/senran_tmd0_to_obj.py` dari file tmd0 milik pengguna. Daftar isi arsip lama tetap tercatat di [incoming_obj_archive_inventory.md](../analysis/reports/incoming_obj_archive_inventory.md).

### Diagnostik UV terbaru

Skrip `senran_uv_diagnostic_export.py` berhasil dijalankan pada `bg00.cat` dan melaporkan bahwa sumber CAT tidak dimodifikasi.

| Properti | Block 4 | Block 5 |
|---|---:|---:|
| Segitiga | 24,336 | 46,032 |
| Vertex | 28,392 | 33,291 |
| Indeks | 73,008 | 138,096 |
| Rentang indeks | 0x24F420–0x272E80 | 0x335290–0x378970 |
| Ukuran rentang indeks | 146,016 byte | 276,192 byte |
| Awal vertex | 0x272EE0 | 0x3789D0 |
| Stride | 28 byte | 28 byte |
| Indeks maksimum | 28,391 | 33,290 |
| Indeks di luar rentang | 0 | 0 |

Interpretasi UV1 uint16 di +0x18, UV0 int16 di +0x14, dan normal int8 di +0x0C masih hipotesis.

### Atribut vertex

Kandidat layout record 28 byte:
- +0x00: XYZ float32 × 3.
- +0x0C: kandidat normal int8 × 3.
- +0x0F: byte belum diketahui.
- +0x10: kandidat RGBA uint8 × 4.
- +0x14: kandidat UV0 int16 × 2.
- +0x18: kandidat UV1 uint16 × 2.

Sampel Block 3 pada `0x17E1C0` memiliki 30,576 record; stride 28 byte paling konsisten dengan batas XYZ yang diuji. Pada sampel itu, +0x14 uint16 hanya memiliki 7 pasangan unik dalam 0–1023, sedangkan +0x18 memiliki 28,392 pasangan unik dalam 0–946. Ini mendukung pengujian dua channel UV, tetapi belum menetapkan skala atau semantiknya.

**Belum final:** semantik normal, warna, UV, skala UV, dan konsistensi layout lintas jenis aset.

### Topologi

- Block 4: 4,056 komponen; setiap komponen yang terukur berisi 7 vertex dan 6 segitiga.
- Block 5: 1,233 komponen: 959 berisi 21 vertex, 137 berisi 25 vertex, dan 137 berisi 71 vertex.
- Pemeriksaan terdahulu tidak menemukan segitiga zero-area, indeks berulang dalam segitiga, atau vertex tidak terpakai.
- Boundary edge/vertex: Block 4 sebanyak 24,336; Block 5 sebanyak 18,084.
- Uji proximity bersifat diagnostik dan tidak membuktikan seam terbuka.
- Pengamatan visual menyatakan area berupa perbukitan dan geometri tampak menyatu; ini bukan pengukuran numerik.

### Aset dan inventaris

- OBJ Block 4: 28,392 vertex dan 24,336 face.
- OBJ Block 5: 33,291 vertex dan 46,032 face.
- Arsip ZIP OBJ dihapus dari repo (lihat bagian Arsip OBJ).
- Inventaris GameData: 6,231 CAT (~16.36 GiB), 111 AWB, 140 ACB, 5 USM, 7 LDS, dan 3,211 BIN.
- Tidak ditemukannya ekstensi GXT/DDS/TMD terpisah tidak membuktikan format tersebut tidak tertanam dalam CAT.

## Diagnostik lanjutan yang disiapkan

Skrip `analysis/scripts/senran_bg00_attribute_stats.py` berhasil dijalankan pada `bg00.cat` secara read-only. Laporan lengkap diarsipkan di [bg00_attribute_stats.txt](../analysis/reports/bg00_attribute_stats.txt). Offset +0x18 menghasilkan pasangan dalam [0,1] untuk 100% vertex kedua blok dan menjadi kandidat UV lintas blok yang paling konsisten. Offset +0x14 berbeda tajam antara Block 4 dan Block 5. Statistik kanal +0x10 tidak mendukung interpretasi RGBA biasa, sedangkan kandidat normal +0x0C masih belum pasti. Temuan ini belum memvalidasi semantik atribut; inspeksi visual dan pencocokan tekstur/material tetap diperlukan.

Pemindai [senran_cat_dds_signature_scan.py](../analysis/scripts/senran_cat_dds_signature_scan.py) telah dijalankan pada `bg00.cat` secara read-only. Hasilnya: 102 kandidat header DDS (85 BC1/DXT1, 15 BC3/DXT5, 2 DX10). Audit ukuran payload menemukan 86/101 batas antarkandidat cocok persis; 15 batas memiliki ruang tambahan 796–1.328 byte dan tidak menunjukkan overlap. Laporan scan, [audit batas payload](../analysis/reports/senran_dds_payload_boundary_validation.md), [probe lengkap 15 gap](../analysis/reports/senran_dds_gap_probe.txt), dan [audit struktur gap](../analysis/reports/senran_dds_gap_structure_audit.md) telah diarsipkan. Probe menemukan nama material/tekstur ASCII dan flag blend di dalam gap (antara lain `bg00_ground_mask`, `bg00_treeleaf01`, `bg00_plant01`, `bg00_water00_nml`, `non_add`, `non_mul`). Ini mengubah status gap dari ruang tambahan belum diketahui menjadi metadata material/tekstur terdeteksi; audit lanjutan menemukan 70 identifier unik dalam 15 gap (3–27 identifier per gap), serta pola daftar string dan rentang byte biner yang berulang. Gap 3 dan Gap 13 terbukti identik byte demi byte (984 byte; SHA-256 `cf4762b0e235b26c7aad13bbafe59352ce69e303e1edccc2f76ce6b7981ae9f7`), mendukung reuse record metadata. Semantik field dan relasi setiap nama ke kandidat DDS/mesh tetap belum final. Tekstur tidak diekstrak.



## Audit DDS dan metadata material lintas seluruh CAT Field

Pemindaian read-only lintas folder `GameData/Model/Field` selesai pada 96 file CAT tanpa kesalahan pemindaian. Laporan lengkap: [senran_field_material_texture_audit.txt](../analysis/reports/senran_field_material_texture_audit.txt).

Hasil:
- 6.648 kandidat header DDS tervalidasi.
- 497 gap di antara kandidat DDS mengandung identifier material-like.
- 3.078 identifier unik terdeteksi.
- 117 gap kandidat dilewati karena format payload belum didukung, overlap, atau melewati batas ukuran yang dikonfigurasi. Angka ini harus dipertahankan sebagai cakupan yang belum diperiksa, bukan dianggap gap kosong.
- Dari 497 gap yang tercatat terdapat 431 hash SHA-256 unik; 48 kelompok hash muncul lebih dari sekali dan 36 kelompok terbukti berulang lintas file CAT.

Contoh reuse lintas CAT yang terukur:
- `bg11.cat` dan `bg73.cat`: 8 kelompok gap identik byte demi byte.
- `bg51.cat` dan `bg67.cat`: 4 kelompok.
- `bg52.cat` dan `bg68.cat`: 4 kelompok.
- `bg57.cat`, `bg57_00.cat`, `bg57_01.cat`, dan `bg58.cat`: beberapa kelompok metadata langit/bulan/awan identik.
- `bg69.cat`/`bg_int_A.cat`, `bg70.cat`/`bg_int_B.cat`, `bg71.cat`/`bg_int_C.cat`, dan `bg72.cat`/`bg_int_D.cat` juga memiliki gap metadata identik.

Hash yang sama membuktikan byte gap tersebut identik, tetapi tidak membuktikan seluruh file CAT identik, tidak membuktikan bahwa DDS di sekitar gap juga identik, dan belum menentukan apakah file-file tersebut adalah salinan, varian, atau pengguna ulang library material. Identifier yang berulang juga belum dipasangkan dengan tekstur atau mesh tertentu. Tidak ada payload DDS diekstrak dan CAT sumber tidak diubah.

Implikasi analisis: kelompok CAT dengan gap identik menjadi prioritas untuk dibandingkan pada level header DDS, offset, ukuran payload, daftar identifier, serta struktur model. Prioritas pertama adalah memeriksa pasangan `bg11/bg73`, `bg51/bg67`, `bg52/bg68`, dan keluarga `bg57`; setelah itu pasangan `bg_int_*`. 117 gap yang dilewati perlu ditinjau terpisah setelah batas dukungan format dan ukuran scanner dievaluasi.

Rincian 36 kelompok hash lintas CAT dan konteks offset DDS telah dirangkum dalam [audit reuse metadata](../analysis/reports/senran_field_material_reuse_audit.md).

Analisis offset lanjutan mengidentifikasi 7 gap sejajar tepat pada bg71/bg_int_C dan 4 pada bg72/bg_int_D. Perbandingan lokal read-only kini selesai: bg71/bg_int_C cocok pada 128/128 header, fingerprint payload, dan gap; bg72/bg_int_D cocok pada 130/130 untuk ketiga kategori tersebut. Semua kandidat yang dibandingkan valid terhadap batas dan format payload yang didukung. Ini bukti kuat reuse/duplikasi seluruh rentang DDS yang terdeteksi pada pasangan tersebut, tetapi bukan bukti seluruh CAT identik. Laporan: [hasil perbandingan pasangan](../analysis/reports/senran_cat_pair_dds_compare_priority.txt); konteks offset: [laporan keselarasan offset](../analysis/reports/senran_cat_pair_offset_alignment.md); alat: [script pembanding](../analysis/scripts/senran_cat_pair_dds_compare.py).

Perbandingan DDS lokal read-only untuk lima pasangan tambahan telah selesai tanpa error (10 CAT): bg51/bg67 cocok 103/103 untuk header, payload, dan gap; bg52/bg68 cocok 90/90; bg11/bg73 memiliki 79 payload yang cocok dari 79 vs 82 kandidat; bg69/bg_int_A memiliki 55 payload cocok dari 71 vs 74; bg70/bg_int_B memiliki 100 payload cocok dari 159 vs 149. Dua pasangan pertama menunjukkan kecocokan penuh pada urutan yang sama, sedangkan tiga pasangan lain memperlihatkan sisipan/perbedaan komposisi. Laporan lengkap: [senran_cat_pair_dds_compare_secondary.txt](../analysis/reports/senran_cat_pair_dds_compare_secondary.txt).

## Pekerjaan yang masih terbuka

1. Audit 117 gap yang dilewati scanner karena format belum didukung, overlap, atau batas ukuran; keluarga bg57 sudah dibandingkan.
2. Audit 117 gap yang dilewati (format belum didukung, overlap, atau batas ukuran), tanpa menganggapnya sebagai data kosong.
3. Petakan identifier material ke DDS dan mesh/area, lalu validasi kandidat DX10 (`dxgi_format=98`) serta format/mipmap yang belum pasti.
4. ~~Identifikasi tekstur terrain yang cocok, lalu inspeksi empat OBJ UV diagnostik secara lokal.~~ Selesai dengan cara lain: UV0/UV1 dipastikan lewat overlay pada tekstur asli (lihat bagian material tmd0).
5. Validasi UV dan atribut vertex pada sampel aset tambahan.
6. Identifikasi struktur model, skeleton, animasi, dan level.
7. Spesifikasikan container dan implementasikan parser yang dapat diuji.
8. Bangun pipeline ekstraksi dan konversi aset untuk runtime Switch.
9. Tetapkan runtime/engine dan implementasikan renderer, input, audio, filesystem, serta resource management.
10. Integrasikan aset dan sistem gameplay.
11. Build NRO, uji boot/menu, uji pemuatan level, lalu uji gameplay.

## Batas interpretasi

- Kandidat stride 28 byte belum menjadi spesifikasi universal.
- Penamaan field atribut masih hipotesis sampai tervalidasi lintas aset.
- Statistik topologi/proximity tidak boleh digunakan sendiri untuk menyimpulkan kerusakan mesh.
- Build NRO bukan bukti gameplay berhasil.
- Sumber game tetap read-only; jangan menyimpan aset proprietary atau executable game di repositori publik tanpa hak redistribusi.

## Perbandingan DDS keluarga bg57 — selesai

Tiga pasangan keluarga bg57 telah dibandingkan tanpa error (empat CAT): bg57/bg57_00 memiliki 48 payload identik terselaraskan dari 56↔55 payload valid; bg57/bg57_01 memiliki 23 dari 56↔36; bg57/bg58 memiliki 30 dari 56↔40. Kandidat dan urutan berbeda, sehingga hasil menunjukkan reuse parsial, bukan salinan penuh. Laporan: [senran_cat_pair_dds_compare_bg57_family.txt](../analysis/reports/senran_cat_pair_dds_compare_bg57_family.txt).

Pekerjaan berikutnya adalah memvalidasi kalkulasi RGB24 yang baru ditambahkan, lalu menginvestigasi 96 gap besar dan mengorelasikan identifier material dengan DDS dan mesh. Seluruh hasil keluarga bg57 berasal dari folder Field; belum ada pembuktian terkait reuse kostum/karakter.

## Tahap aktif: audit gap DDS yang dilewati

Alat baru [senran_field_skipped_dds_gap_audit.py](../analysis/scripts/senran_field_skipped_dds_gap_audit.py) telah ditambahkan. Alat ini merinci pasangan kandidat yang tidak dapat diperiksa penuh, menyertakan alasan, offset, ukuran rentang, format, dimensi, dan mip count. Kategori utama: format/resource belum didukung, payload terhitung overlap kandidat berikutnya, dan gap melampaui batas ukuran. Rentang untuk format yang belum didukung ditandai sebagai unresolved; bukan gap metadata yang sudah terbukti.

Audit baru memperluas kalkulasi payload ke BC1–BC5 dan DX10 BC7 Texture2D satu elemen. Karena cakupan format lebih luas daripada scanner material awal, total hasil klasifikasi dapat berbeda dari 117 skip sebelumnya. Hasil nyata belum tersedia sampai skrip dijalankan terhadap direktori Field lokal.


## Hasil audit gap DDS Field

Status berubah dari menunggu eksekusi menjadi **selesai dan diarsipkan**. Pemindaian mencakup 96 CAT tanpa error, 6.648 kandidat DDS tervalidasi, dan 106 transisi kandidat yang dirinci: 96 gap di atas batas inspeksi 65.536 byte, 10 format/resource belum didukung, dan 0 overlap payload. Kasus unsupported tetap unresolved karena akhir payload tidak diketahui. Laporan: [senran_field_skipped_dds_gap_audit.txt](../analysis/reports/senran_field_skipped_dds_gap_audit.txt).


## Hasil fingerprint dan penyesuaian kalkulasi RGB24

Laporan fingerprint aktual memproses 106 rentang tanpa read error dan menemukan 25 kelompok hash berulang. Sepuluh rentang yang sebelumnya unresolved ternyata cocok persis dengan panjang payload RGB24 tightly packed berdasarkan dimensi dan mip header: 4 × 768 byte (1×256), 4 × 196.608 byte (256×256), dan 2 × 1.044.480 byte (512×512, empat mip). Skrip audit kini mendukung hitungan RGB24 dan rerun aktual telah memverifikasi hasilnya: 96 transisi masih tercatat, semuanya gap di atas 65.536 byte; 0 unsupported dan 0 overlap. Fokus aktif selanjutnya adalah mengidentifikasi 96 gap besar dan mengorelasikan hash dengan kandidat DDS/material. Laporan: [fingerprint](../analysis/reports/senran_field_gap_byte_fingerprint_audit.txt) dan [analisis temuan](../analysis/reports/senran_field_gap_byte_fingerprint_findings.md).


## Hasil rerun audit RGB24

Rerun terhadap 96 CAT Field selesai tanpa error. Dari 6.648 kandidat DDS tervalidasi, tersisa 96 transisi yang semuanya memiliki payload end terhitung dan gap di atas batas inspeksi 65.536 byte. Kategori unsupported turun dari 10 menjadi 0 setelah dukungan RGB24; overlap tetap 0. Laporan: [senran_field_skipped_dds_gap_audit_rgb24.txt](../analysis/reports/senran_field_skipped_dds_gap_audit_rgb24.txt). Laporan lama tetap disimpan sebagai jejak audit historis. 96 gap belum boleh dianggap metadata atau tekstur tanpa analisis lanjutan.


## Pola ukuran gap besar

Analisis lanjutan atas 96 gap menemukan 92/96 berukuran tepat 5× estimasi payload kandidat BC1 sebelumnya: 82 gap 163.840 byte, 9 gap 655.360 byte, dan 1 gap 218.520 byte. Empat gap lainnya sedikit lebih besar dari rasio 5×. Ini mempersempit prioritas pemeriksaan, tetapi belum membuktikan struktur atau jenis data di dalam gap. Tahap aktif: pecah rentang berukuran dominan menjadi lima subrentang untuk uji hash, lalu periksa empat pengecualian. [Laporan pola ukuran](../analysis/reports/senran_field_gap_size_pattern_analysis.md).


## Tahap aktif: hash lima subrentang gap

## Hasil audit hash lima subrentang

Hasil aktual sudah diterima: 96/96 gap diproses tanpa error, 480 subrentang di-hash, 169 hash unik, 119 hash berulang lintas slot, dan 24 kelompok hash berulang pada masing-masing posisi slot. Dua belas gap di keluarga `bg70`/ `bg_int_B` menunjukkan slot 4 dan 5 identik. Empat tail berukuran 888–1.332 byte memiliki hash unik. Temuan memperkuat indikasi reuse blok byte, tetapi belum menetapkan batas tekstur atau jenis resource. Laporan: [temuan fingerprint lima subrentang](../analysis/reports/senran_field_gap_fiveway_subrange_hash_findings.md).


Skrip [senran_field_gap_fiveway_subrange_hash_audit.py](../analysis/scripts/senran_field_gap_fiveway_subrange_hash_audit.py) telah disiapkan. Skrip membaca offset dari laporan audit RGB24, memvalidasi panjang dan batas file, lalu menghitung SHA-256 lima jendela per gap serta tail bila ada. Belum ada klaim hasil karena skrip belum dijalankan pada data CAT lokal. Setelah laporan hasil diterima, bandingkan hash berdasarkan posisi slot, lintas gap, dan dalam gap yang sama.


### Tahap lanjutan: pencocokan payload 32 KiB lintas format

Skrip read-only telah disiapkan untuk memperluas pencarian dari BC1 256×256 satu mip ke payload tepat 32 KiB dari BC1–BC5, BC7 Texture2D satu elemen, dan RGB24 tightly packed. Hanya payload yang batas akhirnya tervalidasi yang akan dibandingkan. Self-test dan pemindaian CAT lokal belum dijalankan; status berlangsung. Batas penting: RGB24 belum memodelkan pitch/row padding, BC7 hanya satu elemen Texture2D, dan pencarian masih hanya untuk payload penuh berukuran 32 KiB. [Rencana](../analysis/reports/senran_field_gap_32k_all_format_payload_match_plan.md) · [skrip](../scripts/senran_field_gap_32k_all_format_payload_match_audit.py).

### Hasil audit pencocokan subrentang dengan payload DDS BC1

Self-test dan pemindaian lokal selesai. Dari 96 gap, 85 memenuhi syarat untuk slot 32.768 byte; 139 hash irisan gap dibandingkan dengan 82 hash payload BC1/DXT1 256×256 satu mip. Tidak ada kecocokan SHA-256 persis. Kesimpulan dibatasi pada subset format/dimensi/mipmap tersebut; gap belum teridentifikasi dan riset struktur tetap berlangsung. [Analisis temuan](../analysis/reports/senran_field_gap_bc1_payload_match_findings.md) · [laporan mentah](../analysis/reports/senran_field_gap_bc1_payload_match_audit.txt) · [skrip](../analysis/scripts/senran_field_gap_bc1_payload_match_audit.py).

### Hasil audit pencocokan payload 32 KiB lintas format

Laporan lokal menunjukkan 96 CAT Field dipindai, 6.648 kandidat DDS diperiksa, dan 96 catatan gap diparsing; 85 gap memenuhi syarat untuk lima slot 32 KiB. Sebanyak 139 hash irisan gap unik dibandingkan dengan 214 payload tepat 32 KiB (89 hash payload unik). Tidak ada kecocokan SHA-256 persis. Catatan penting: walau skrip mendukung model BC1–BC5, BC7 terbatas, dan RGB24, laporan hanya berisi 214 payload BC1/DXT1. Jadi belum ada bukti aktual bahwa payload dari format lain berhasil dicakup pada ukuran ini. Tidak ada bagian ERRORS pada laporan; jumlah file dan catatan yang diproses sesuai target. Gap belum teridentifikasi dan riset tetap berlangsung. [Laporan mentah](../analysis/reports/senran_field_gap_32k_all_format_payload_match_audit.txt) · [temuan](../analysis/reports/senran_field_gap_32k_all_format_payload_match_findings.md).

### Tahap berikutnya: sliding-window payload 32 KiB

Skrip read-only telah disiapkan untuk membandingkan slot gap 32 KiB dengan jendela 32 KiB di dalam setiap payload tervalidasi yang ukurannya minimal 32 KiB. Jendela digeser setiap 4 KiB; ini memperluas pengujian ke payload lebih besar, tetapi tidak menguji seluruh offset byte dan tidak mencakup fragmen di bawah 32 KiB. Self-test dan pemindaian CAT lokal belum dijalankan. Status penelitian tetap berlangsung. [Rencana](../analysis/reports/senran_field_gap_32k_sliding_payload_match_plan.md) · [skrip](../analysis/scripts/senran_field_gap_32k_sliding_payload_match_audit.py).


## Pemeriksaan skrip sliding-window 32 KiB

Logika skrip ditinjau; self-test diperluas untuk menguji pencarian jendela pada offset +4 KiB dan validasi batas terhadap kandidat header berikutnya. Self-test belum dijalankan, sehingga belum ada klaim lulus. Pemindaian 96 CAT Field masih menunggu eksekusi lokal. Metode memeriksa setiap 4 KiB, bukan semua offset byte. [Skrip](../scripts/senran_field_gap_32k_sliding_payload_match_audit.py) · [rencana](../analysis/reports/senran_field_gap_32k_sliding_payload_match_plan.md).


## Hasil audit sliding-window payload 32 KiB

Audit lokal memproses 96 CAT Field dan 96 catatan gap; 85 gap memenuhi syarat dan menghasilkan 139 hash irisan unik. Sebanyak 5.597 payload tervalidasi berukuran minimal 32 KiB menghasilkan 884.260 jendela 32 KiB pada interval 4 KiB (502.991 hash jendela unik). Format yang tercatat: BC1/DXT1 5.180, BC2/DXT3 11, BC3/DXT5 328, DX10 extended header 69, dan RGB/other 24 bpp 9. Tidak ditemukan kecocokan SHA-256 (0 hash gap dan 0 kemunculan irisan cocok); ERRORS: None. Ini memperluas cakupan aktual dibanding audit exact-size, tetapi hanya menguji offset kelipatan 4 KiB dan fragmen 32 KiB. Gap belum teridentifikasi. [Laporan mentah](../analysis/reports/senran_field_gap_32k_sliding_payload_match_audit.txt) · [temuan](../analysis/reports/senran_field_gap_32k_sliding_payload_match_findings.md).

## Fokus penelitian setelah sliding-window

Pencarian exact-match 32 KiB pada langkah 4 KiB tidak menemukan kecocokan. Tahap identifikasi 96 gap tetap berlangsung. Prioritas berikutnya adalah analisis subrentang yang lebih kecil dan pemeriksaan struktur byte/identifier pada gap terpilih; hasil nol tidak boleh ditafsirkan sebagai bukti bahwa gap bukan resource.
## Hipotesis baru: 96 gap besar = face cubemap DDS

Scanner lama tidak membaca `dwCaps2` (+0x70). Aritmetika laporan cocok persis dengan cubemap 6 face: 163.840 + 32.768 = 6 × 32.768; 655.360 + 131.072 = 6 × 131.072; 218.520 + 43.704 = 6 × 43.704. Ini juga menjelaskan rasio 5×, lima subrentang, slot 4/5 identik pada `bg70`/`bg_int_B`, dan nol kecocokan dengan payload 2D. Status: **hipotesis kuat, belum terbukti pada byte**. Alat verifikasi read-only [senran_field_cubemap_gap_verify.py](../analysis/scripts/senran_field_cubemap_gap_verify.py) sekaligus mengeluarkan dump header CAT 96 file sebagai awal spesifikasi container. Self-test sintetis lulus; pemindaian lokal menunggu eksekusi di Termux. [Rencana](../analysis/reports/senran_field_cubemap_gap_hypothesis_plan.md).

## Hasil verifikasi cubemap — 96 gap besar TERIDENTIFIKASI

Pemindaian lokal 96 CAT Field, 0 error, 6.648 kandidat DDS. `dwCaps2` = 0xFE00 (cubemap 6 face) pada 300 kandidat; 6.348 kandidat 2D. **96/96 region lama RESOLVED** (residu gap 0) setelah payload dihitung 6 face. Tidak ada lagi gap > 65.536 byte; residu: 6.063 transisi = 0 byte, 585 transisi 1–65.536 byte (kandidat header/metadata container), 0 overlap, 0 unsupported. 12 cubemap memiliki 1 pasang face identik (kasus slot 4/5 `bg70`/`bg_int_B`). Catatan: cubemap kecil (mis. 16×16) sebelumnya ikut terhitung sebagai "gap metadata" < 64 KiB; angka 497 gap ber-identifier perlu dihitung ulang dengan ukuran cube. Laporan: [senran_field_cubemap_gap_verify.txt](../analysis/reports/senran_field_cubemap_gap_verify.txt).

## Struktur container CAT (awal spesifikasi)

Dari dump header 96 file:
- Luar (0x0): `+0x00 u32 1`, `+0x04 u32 count`, `+0x08 u32 0`, lalu `offsets[count]` di +0x0C dan `sizes[count]` setelahnya. Contoh bg00: count 1, offset 0x100, size = ukuran file − 0x100.
- Dalam (0x100): `+0x04 u32 count` (5 pada 88/96 file), `offsets[count]` di +0x14, `sizes[count]` setelahnya; offset[i] + size[i] = offset[i+1], akhir entri terakhir = ukuran node. Contoh bg00: entri 0 (0xEAFF00, berisi tmd0), 1 (0x1300), 2 (0xC8100), 3 (0x13200), 4 (0x32CC000, paket DDS).
- 11 CAT Field tanpa DDS (bg12, bg13, bg16, bg19, bg20, bg22, bg25, bg26, bg14_01, bg14_02, bg00_divide, proto_BG00): format tekstur lain atau tanpa tekstur — perlu diperiksa lewat pohon container.

Alat rekursif [senran_cat_container_tree.py](../analysis/scripts/senran_cat_container_tree.py) memetakan seluruh node (offset, ukuran, posisi tabel, magic leaf). Self-test sintetis lulus; pemindaian lokal GameData/Model menunggu eksekusi.

## Pohon container GameData/Model — run v1

4.038 CAT, 0 error, seluruh top-level terbaca sebagai container. Struktur berulang: node `type=1` (tabel di +0x0C) membungkus node `type=0` (tabel di +0x14) yang anak pertamanya adalah record nama. Bagian Field bg00: [0] model `tmd0`, [1] `tmo1` ×16, [2] data `03 00 00 00` (kandidat collision/navmesh), [3] `tmo1`, [4] paket tekstur. Run v1 salah memilih tabel +0x08 pada node tekstur (hanya membaca record nama 0x100 byte), sehingga DDS tidak muncul sebagai leaf. Walker diperbaiki: memilih layout tabel dengan cakupan byte terbesar, mencatat `type` (+0x00) dan 32 byte awal tiap leaf. [Laporan v1](../analysis/reports/senran_model_cat_container_tree_v1.txt).

## Pohon container v2 — format tekstur teridentifikasi

4.038 CAT, 0 error. Aturan container: `type=1` tabel +0x0C, `type=0` tabel +0x14 dengan anak pertama daftar nama (`nama,\r\n`).
- **Bundle tekstur** (5.967 leaf): `+0x00 hdr = 0x0C + 4×count`, `+0x04 count`, `+0x08 total`, `+0x0C offsets[count]` relatif ke akhir header. Isi: file `DDS ` lengkap (Field/Costume) atau record lain.
- **GNF (tekstur PS4 Orbis)**: 772 di Playable, 84 di Field (mis. bg12 dan CAT Field tanpa DDS), 7 Obj, 4 Item. Header `GNF `, `0xF8`, versi 2, jumlah tekstur, descriptor T# 32 byte, data mulai 0x100. Contoh descriptor: format GNM 35 (BC1), tile mode 13 (1D thin), type 9 (2D). Tekstur karakter Playable mayoritas GNF → butuh untiling.
- Leaf lain: `mtl.csv` (daftar material `.bin`), record `03 00 00 00 …` (kandidat collision/data stage), `tmo1` (kandidat animasi/motion).

Alat ekstraksi pertama [senran_cat_extract.py](../analysis/scripts/senran_cat_extract.py): menulis DDS/GNF/tmd0/tmo1/bin ke folder output dengan nama dari daftar nama, untiling GNF tile mode 13 (Morton 8×8) ke DDS, opsi PNG via Pillow. Self-test sintetis (untiling BC1 64×32) lulus. [Laporan v2](../analysis/reports/senran_model_cat_container_tree_v2.txt).

## Ekstraksi teruji pada data asli

- `Field/bg00.cat`: 102 DDS (semua terkonversi ke PNG), 16 tmd0, 17 tmo1, 6 data collision bernama (`bg00_touch_kabe/switch/water/yuka`, varian `dress_`), 20 daftar nama.
- `Playable/hr00`, `Playable/hr20`: model rambut (tmd0 261.104 byte) + tekstur. hr20 memakai GNF; untiling tile mode 13 menghasilkan gambar identik dengan versi DDS hr00 (diffuse dan normal map benar). Perbaikan: `dw0` descriptor GNF adalah offset byte (bukan ×256) dari awal data; tekstur GNF kini diberi nama dari daftar nama.

Status: pipeline ekstraksi tekstur (DDS + GNF 1D-thin) **berfungsi**. Belum diuji: GNF tile mode lain (2D macro tiling), GNF dengan mip > 1, cubemap GNF.

## Format mesh tmd0 — terkonfirmasi pada model rambut hr00

Field header: +0x68 tabel submesh (record 16 byte: jumlah segitiga, ?, segitiga awal, 0), +0x70 index buffer (uint16 triangle list), +0x90 vertex buffer (sampai akhir tmd0), +0xC8 jumlah submesh, +0xCC jumlah segitiga, +0xD8 id format vertex, +0xDC jumlah vertex. Cocok dengan bg00 Block 4 (24.336 segitiga = +0xCC, 28.392 vertex = +0xDC) dan rambut hr00 (5.146 segitiga, 5.590 vertex, index maks 5.589).
- Format 2 (skinned, stride 40): +0x00 xyz float32, +0x0C bobot tulang u8×3, +0x10 indeks tulang u8×3, +0x14/+0x18/+0x1C normal/tangent/binormal u8×3, +0x20 warna RGBA, +0x24 UV uint16×2 / 1024.
- Format 4 (statis, stride 28): UV di +0x18 (uint16 / 1024).
UV hr00 di-overlay ke tekstur `pl00_hair00_EE` dan jatuh tepat pada area rambut (bukti visual). Alat: [senran_tmd0_to_obj.py](../analysis/scripts/senran_tmd0_to_obj.py).

## Verifikasi GNF bg26 (72 tekstur + mip chain)

File GNF bg26 (13,4 MB, 72 tekstur BC1/BC3 hingga 2048×2048, sebagian 8 mip) dikonversi 72/72 ok dengan kode terbaru; ukuran mip chain terhitung (padding tile 8×8 blok per level) sama persis dengan `dw7` descriptor (mis. BC1 512² 8 mip = 0x2B000, BC3 256² 8 mip = 0x16400). Kegagalan `data_too_short` pada run pertama berasal dari versi lama (offset ×256). Hasil visual: langit, lantai, ornamen benar.

## Konversi tmd0 → OBJ pada data asli

bg26 (`bg06_00`: 176.126 vertex, 137.566 segitiga, 19 submesh; `bg06_00_a`, `bg06_00_o`) dan hr20 (rambut, 5.590 vertex) terkonversi tanpa error indeks. Stride 28 (statis) dan 40 (skinned) konsisten dengan ukuran buffer. Koreksi: +0xD8 bukan id format vertex (nilai 2/4/8/76 teramati); stride diturunkan dari ukuran buffer.

## Runtime milestone 1 — viewer stage berjalan di Switch

`senran-viewer` 0.1.1 (EGL + OpenGL 4.3 core, Mesa 20.1 / NV120) berjalan di Switch dan memuat CAT langsung dari SD: 13 CAT Field (bg00–bg10, bg00_divide, bg01_01) — seluruh tmd0 termuat, **0 gagal** (contoh bg00: 16 mesh, 407.895 vertex, 380.505 segitiga; bg03: 33 mesh, 579.102 vertex). Belum bertekstur; pewarnaan dari normal geometri. [Log](../analysis/reports/switch_viewer_v0.1.1_log.txt).

Langkah berikut: binding submesh → material → tekstur. Petunjuk dari header tmd0: +0x40 berisi 3 referensi u16 per submesh (`0x6xxx`, `0x3xxx`, `0x1xxx`; 12 bit indeks + 4 bit tipe), +0x48 record material 20 byte (hash, tag shader `BGS0`/`HRH0`/`CSB0`, dua pasang start/count, 0xFFFFFFFF), +0x50 parameter float. Hash material belum cocok dengan CRC32/FNV/DJB2/SDBM/Murmur3 dari nama tekstur/material.

## Material dan tekstur tmd0 — terpetakan (bg00, 16 model)

- Grup tekstur ke-i di bagian tekstur CAT ↔ tmd0 ke-i (bg00: 16 ↔ 16). Urutan nama dalam grup = urutan entri bundle = indeks tabel tekstur tmd0 (16/16 cocok).
- +0x40: 3 referensi u16 per submesh (`tipe<<12 | indeks`); tipe 6 = indeks material, tipe 3 = indeks submesh, tipe 1 = 0.
- +0x48: record material 20 byte: hash, tag shader (`BGS0`, `BGS3`, `BGG3`, `MT00`, `MTA3`, `FLS0`, `VFG0`, `WTR0`, `HRH0`, `CSB0`), u16 slotStart, u16 slotCount, u16 paramStart, u16 paramCount, 0xFFFFFFFF.
- +0x50: parameter material (u32, float32) per entri.
- +0x78: tabel tekstur 12 byte (hash, u16 indeks, u16 lebar, u16 tinggi, u16 flag); +0x88: slot 12 byte (hash, u16 indeks tekstur, 1, 0xFFFF, 0). Slot pertama material = diffuse; slot kedua umumnya `_mul`/`non_add`.
- +0x06 u16 = mask atribut vertex: bit3 bobot+indeks tulang (8 B), bit4 normal (4 B), bit10 tangent+binormal (8 B), warna (4 B), lalu UV0 (s16/1024, bisa > 1 untuk tekstur berulang), bit5 UV1 (atlas `_mul`), bit6 UV2. Terbukti: 0x50B7 → stride 28, 0x50F7 → 32, 0x50BF → 36, 0x749F → 40; overlay UV0 pada atlas `bg00_komono01` dan UV1 pada `bg00_komono01_mul` tepat.

Viewer 0.2.0 memakai pemetaan ini untuk menampilkan stage bertekstur (DDS dan GNF).

## GameData/Binary/shader

Hanya berisi tabel parameter: `filed_param.bin` (40.792 byte, 99 entri parameter stage — kandidat cahaya/fog per stage), `hair_color_param.bin`, `hair_object_param.bin`. Shader terkompilasi tidak ada di folder ini; diduga tertanam di `SKBurstReNewal.exe` sebagai blob DXBC. Alat: [senran_exe_shader_extract.py](../analysis/scripts/senran_exe_shader_extract.py).

## Shader PC (DXBC di dalam exe) — 439 blob, dibaca dengan disassembler sendiri

`senran_exe_shader_extract.py` menemukan 439 shader DXBC (SM4, vs/ps) di `SKBurstReNewal.exe`; [dxbc_disasm.py](../analysis/scripts/dxbc_disasm.py) membongkar RDEF/ISGN/OSGN/SHEX. Blob dan hasil disassembly tidak disimpan di repo (milik pengembang game).
- Constant buffer umum: `Constants` (ViewProject/View/Project, EyePos), `Param` (`m_ModelMatrix`, `m_Param[8]` = parameter material tmd0 dikemas per float4, `m_AlphaParam`), `Color` (cahaya, fog, `m_SasParameter`), `Outline` (`m_UVOffset/2`, `m_UVScale/2`, `m_RendOffset`, `m_BendPower`), `Bones` (1020 float4).
- **Aliran (MTA\*)**, mis. VS #46: `t = 1 + m_SasParameter.x`; `uv0 += t·(P1.x, −P1.y)`; lapisan 2 `t·(P1.z, −P1.w)`; P1 = parameter material 4–7. Air terjun bg00 (0, −0,2, 0, −0,1) → mengalir ke +v.
- **Air (WTR\*)**: VS #374 `uvA = uv − P1.xy`, `uvB = (uv.x − P1.x, uv.y − 0,1·P1.y)`; PS #227 mengambil dua normal map (`waterNormal0/1`) dengan skala `m_BendPower.y`, distorsi layar `m_BendPower.z·0,01` × `maskMap`. P1 untuk air tidak memakai waktu di shader → dihitung CPU dari parameter bertanda 9001 (nilai integer 0/9000/18000/27000 di bg00); rumus pastinya ada di exe.
- Shader tanpa `sincos`/waktu untuk tumbuhan: gerak angin (`m_BendPower`, `m_RendOffset`) juga diberikan CPU.

## Analisis exe (SKBurstReNewal.exe, PE32+ x86-64, 8,2 MB) — awal

Bagian: `.text` 0x406B89 byte (VA 0x140001000), `.rdata` 0x2F6DB0, `.data` 0x57A00. Exe tidak disimpan di repo.
- Tag shader material ada sebagai string (`BGG0–2`, `BGS0/1`, `CSB0`, `FLS0`, `HRH0`, `MT00/01/10/11`, `MTA0/1`, `VFG0`, `WTR0`).
- Renderer membandingkan tag `WTR0` dan `FLW0` (0x14013C628, 0x14013C95A, 0x14013CB57, 0x140142427) untuk pass khusus air (mengatur viewport/rentang depth sendiri lewat 0x140289F60).
- Nilai 9000/18000/27000 juga muncul di kode input (POV DirectInput 0x1402C66E9) — tidak terkait. Penanganan parameter material ber-id 9001 belum ditemukan (tidak ada konstanta 0x2329 langsung; kemungkinan id dipecah, mis. 9·1000 + 1).

## Skeleton dan animasi — terpetakan (pl00: wajah, rambut, kostum Ninja 00_00, Motion/Player/pl00_act)

**Skeleton (di tmd0)**: setelah tabel slot (rata 16 byte) ada N matriks inverse-bind (64 B, column-major) lalu N record tulang 24 B: hash u32, translasi lokal bind f32×3, parent i32, 0. Kostum: 134 tulang; wajah 74; rambut 65. Wajah dan rambut punya root sendiri (identitas) yang menempel ke tulang kepala tubuh (indeks 8 pada kostum; ditemukan lewat 3 tulang wajah yang hash-nya sama dengan tubuh).
**Vertex skinned** (mask bit3): +0x0C bobot u8×4 (jumlah 255), +0x10 indeks tulang u8×4.
**Draw group** (+0x28, jumlah +0xA8, 56 B): bbox, +24 jumlah ref, +32 ref pertama, +40 offset tag status (`NTRL`, `BRK0–3`, `BRKS`, `BAKU`, `HIN`, `INF4`). Aliran ref: `0x6nnn` set material, `0x3nnn` gambar submesh, `0x1nnn` akhir. Status normal = grup ber-`NTRL` atau tanpa tag kerusakan (kostum 00_00: 16 dari 73 submesh).
**tmo1**: +0x0C pembagi translasi (1000), +0x18 info (u16 frame, u16 jumlah tulang ter-track), +0x38 tabel hash tulang, +0x40/+0x48 jumlah/tabel kanal (16 B: key awal, 0, jumlah key, frame akhir), +0x50/+0x58 jumlah/data key (u16 frame, i16 nilai). 9 kanal per tulang: translasi xyz (/1000, ditambahkan ke bind), rotasi xyz (× 2π/65535), skala xyz (/100). Konstanta dan urutan Euler dari exe (evaluator 0x1402A8760, matriks 0x140083D10): untuk vektor kolom R = Rz·Ry·Rx, lokal = T·R·S. `pl00_act.cat`: 133 gerakan bernama (`pl00_ntrl00`, `pl00_run`, `pl00_atk_*`, ...).
Verifikasi: skinning C++ (viewer) = prototipe Python sampai 4 desimal; pose `pl00_ntrl00` frame 0 dengan wajah dan rambut menempel tepat di kepala.

## Visibilitas bagian model (`Motion/Player/plNN_act_vis.cat`)

Setiap entri: f32 jumlah frame, u32 jumlah bagian (= jumlah draw group model target), 8 byte, lalu satu byte (0/1) per frame per bagian. Entri `*_wpNN` untuk senjata, `*_hd` untuk kepala, `ct_face_defa/tear/tere/tere_tear` dan `headact_*` untuk wajah (7 bagian = 7 draw group wajah pl00). Wajah default (`ct_face_defa`): grup 0–1 tampil; grup 2–3 (blush), 4 (air mata), 5–6 (garis mata tertutup "><") disembunyikan.
Indeks 16/32-bit: model > 65.536 vertex (mask bit 0x800, mis. bg12) memakai indeks uint32.

## Tag draw group kostum — koreksi

Token tag terbagi dua: **status pakaian** `NTRL` (utuh) / `BRK0`–`BRK3` / `BRKS` (terlepas), dan **varian ukuran tubuh** `BAKU` / `HIN` (tanpa token ukuran = dipakai semua ukuran). Tampilan normal = grup tanpa token status atau ber-`NTRL`, plus grup tanpa token ukuran atau dengan ukuran karakter. Kostum Ninja 00_00 menyimpan torso hanya dalam varian `BAKU` dan `HIN`; aturan lama (sembunyikan BAKU/HIN) menyebabkan torso kosong. Ukuran per karakter belum dipetakan (kandidat: `Binary/Param`); viewer default `BAKU`, bisa diganti.

## Material stage: lightmap dan blend terrain (viewer 0.5.0)

Nama resource shader DXBC memberi arti slot material:
- **BGS*/BGG*** (PS #62): `colorMap, speculerMap, multiMap, addMap`. Warna = colorMap(uv0) × (multiMap + addMap)(uv1) × warna vertex + spekular. Alpha test: buang jika a ≤ `m_Param[0].w` (param ke-3).
- **MT0*/MT1*** (PS #57): tambahan `colorMap2` (uv2), `blendMap` (uv1), `speculerMap2`. Bobot lapis A: w = max(a0 − (1 − blend.x), 0) × alpha vertex; warna = A·w + B·(1 − w).
- Vertex: warna RGBA8 tepat sebelum uv0; uv1 (bit 0x20) = UV lightmap 0–1; uv2 (bit 0x40) = UV lapis kedua.
- `non_mul` putih / `non_add` hitam = placeholder tanpa lightmap. Lightmap tersimpan gelap (rata-rata ~0.28); viewer memakai skala 2.0 sampai exposure post-process ditemukan.

## Iris wajah per kostum (pl34)

Model wajah pl34 punya 9 draw group, tetapi entri `ct_face_defa` di `_vis.cat` hanya 7 bagian. Group 7 bertag `UNI` (iris biasa) dan group 8 bertag `NNJ` (iris shinobi, tekstur `pl34_eye_tensin`). Entri tensin (9 bagian) frame 0 = `1 1 0 0 0 0 0 1 0`. Aturan viewer: group di luar tabel vis mengikuti tag; `NNJ` tampil untuk kostum Ninja, `UNI` untuk kostum lain.

## Status pakaian dan file rambut (viewer 0.5.2)

- Kostum Ninja 00_00 memuat dua set lengkap: `NTRL` (tekstur `clothes00`) dan `BRK0` (`clothes00_brk0`). Kulit badan/kaki (`skin00`, group 45, tag `BRK0 BRK1 BRK2 BRK3 BRKS`) dan pakaian dalam (`bura00`) hanya ada di set BRK, jadi `BRK0` dipakai sebagai default (status bertarung utuh). Status sekarang dipilih saat menggambar (klik analog kanan: NTRL/BRK0–BRK3/BRKS).
- 20 folder rambut menyimpan file dengan nama lain (contoh `hr67/hr00_H.cat`, juga hr20, hr22–24, hr27–32, hr69–71, hr74–79); viewer mengambil `*_H.cat` pertama di folder `hrNN`.

## Catatan 0.5.4

- Kostum pl08 (Ninja 08_00) hanya punya varian ukuran `HIN`; viewer memilih varian yang tersedia per model.
- Material `ADSC` (halo bulan/matahari, contoh bg57 `bg57_moon01` di atas latar hitam): digambar aditif. Slot: colorMap, speculerMap (hitam), multiMap (putih), addMap (hitam).

## Tekstur pakaian dalam (bura)

Kostum menyimpan `bura00_00_EE` sebagai placeholder 4×4 dengan alpha 0, sehingga bagian bra/pakaian dalam (contoh pl25 group 18/20, BRK0) terbuang oleh alpha test. Tekstur aslinya ada di `Model/Costume/Bura/00_00_H.cat` (desain 00, warna 00). Viewer 0.5.6 ikut memindai CAT itu untuk resolusi tekstur berdasarkan nama.

## Binary/Param/Player (awal)

- `plbodyscl.bin`: header 16 byte + 16 offset nama tulang (`offset, hips_AS00, hips_AS01, lback, uback, thorax, neck, head, bust_R00, bust_L00, elbow_*_AS00, groin_*_AS00, knee_*_AS00`), lalu per karakter pl00–pl69 (70 entri) 16 × {f32 offset[3], f32 scale[3]} = 384 byte mulai 0x44. Contoh: pl00 tinggi 0.94, pl25 1.06, pl24 bust 0.65/0.65/0.60. Viewer 0.5.8 menerapkan skala seluruh badan; skala per tulang menunggu algoritma hash nama tulang (belum cocok dengan CRC32/FNV/djb2/sdbm/x65599/OAAT).
- `cosinfo.bin`: header (1, 0, 70, 290); 70 record karakter × 56 byte, lalu 290 entri × 8 byte (per kostum). Arti field belum dipetakan.

## Animasi node stage dan matahari (viewer 0.6.0)

- Field CAT: tmo1 di `00/01/00` = satu motion per model, urutan sama dengan daftar tmd0 (tmo1 terakhir di `00/03/00` = kamera). Contoh bg16: `05_bg16_01` (model skinned, mask 0x74B7) punya 60 frame / 20 tulang; yang lain kosong (128 byte). Viewer memutar motion ini berulang untuk model stage yang ber-skin.
- `SUN0` (bg19 `bg19_sun`, RGB putih dengan gradasi alpha) digambar aditif.

## Interpolasi rotasi tmo1

Kanal rotasi i16 (×2π/65535) berputar di ±32768. Interpolasi linear harus lewat busur terpendek; pl09 punya 405 pasangan key yang melewati batas (88 motion), sebelumnya menyebabkan tangan/tulang berputar penuh satu frame (berkedip). Diperbaiki di viewer 0.6.1.

## Hash nama tulang (dari exe)

Hash = CRC-32 tabel standar (poly 0xEDB88320, tabel di VA 0x14060FCC0), nilai awal = panjang nama, tanpa XOR akhir. Terverifikasi pada skeleton pl00: `ido` 0x99DC9C9C (tulang 0), `offset` 0x3E91886E (1), `root` 0xB8D2B110 (2), `hips` 0xD0C5E164, `head` 0x09D5BED7 (8), `bust_R00` 0x7B5699EA (64), `bust_L00` 0x6DEE1790 (65). Kode: CAdvPlayer (0x140021E30). Viewer 0.6.4 menerapkan semua entri `plbodyscl.bin` per tulang (offset lokal + skala) pada badan.

## Collision stage `touch_*.bin` (awal, bg00)

Di setiap Field CAT `00/02/00`: `touch_yuka` (lantai), `touch_kabe` (tembok), `touch_water`, `touch_switch`, plus varian `dress_*`. `bg00_touch_yuka.bin` (281732 byte):
- Header: u32 3, u32 5, u32 4755 (indeks vertex maksimum), 10 × u32 hash, lalu tabel sel/grid (u32 offset + u32 tipe) dan daftar awal segitiga per sel (u16, kelipatan 3).
- Indeks segitiga: u16 × 3 × 4333 mulai 55180 (diakhiri padding 2 byte).
- Vertex: f32 × 3 × 4756 mulai 81180, Y ke atas, satuan sama dengan model stage. Normal rata-rata |y| 0.97 (lantai). Area x ±70, z −28..100.
- Sisa setelah vertex (143480 byte): belum dipetakan (kemungkinan atribut per segitiga / grid).

## Audit karakter otomatis (senran_chara_audit.py, data lengkap pengguna)

- pl00–pl21, pl23–pl38: lengkap; motion default menggerakkan semua tulang utama (tulang tambahan kostum seperti fisika rok tidak dianimasikan, wajar).
- pl42–43, pl50–69: tanpa motion sendiri; `plcmn_act.cat` hanya menggerakkan 37 tulang (tinggi berpose 0.97 m, lengan T-pose). Viewer 0.6.5 memakai `pl00_act.cat`.
- pl50–69: kostum FreeCos hanya punya status NTRL/BRK3/BRKS; tanpa entri vis wajah (default group 0–1).
- pl22, pl39–41, pl44–49: tidak ada kostum bernomor sendiri di Model/Costume (dilewati).
- pl25: wajah 8 group, tabel vis 7, group ke-8 tanpa tag (disembunyikan).
- pl08: hanya ukuran HIN; pl35: tanpa BRK0 (NTRL).

## Kurva animasi material (terverifikasi)

tmd0 +0x60 = array key material, jumlah di +0xC4; tiap key 8 byte: u16 frame, u16 flag (2 / 0x103), f32 nilai. Record parameter material (u32 id, 4 byte nilai): id 0 = konstanta float; id > 0 = jumlah key, nilai = indeks key pertama (u32). Contoh:
- bg00 WTR0 (16_bg00_15_a): p4..p7 = kurva 9001 key (start 0 / 9001 / 18002 / 27003), per frame, 0 → −1 / −8 / +1 / −6 dalam 9000 frame.
- bg19 WTR0: p4..p7 = 2 key, 0 → −1 / −8 / +1 / −6 dalam 5000 frame (data sama, disimpan ringkas).
- bg19 air terjun NRSC p5: 0 → −10 dalam 5000 frame; bg16 lava NRSC p5: 0 → +1 dalam 1000; asap 0 → −1 dalam 1000; bg57 halo bulan ADSC p5: 0 → +1 dalam 500.
Semua kurva berakhir pada bilangan bulat (uv berulang mulus). Shader: NRS*/ADS*/ADT* VS (#247/#329/#64) `uv0 − m_Param[1].xy`; WTR0 PS #234 `normal(t2, (uv − P1.xy)·9)`, `normal(t3, (uv − P1.zw)·9)`. Satuan frame = 60 per detik.

Belum: FLS0 (flow map, waktu dari m_SasParameter.x × p0, siklus p2/p4) dan NEO*; nilai m_SasParameter dari CPU belum ditemukan.
