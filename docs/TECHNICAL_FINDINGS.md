# Temuan Teknis — SENRAN KAGURA Burst Re:Newal

## Target dan cakupan

Analisis berfokus pada aset versi PC, terutama GameData/Model/Field/bg00.cat. Sumber asli diperlakukan read-only.

## Pemetaan bg00.cat

- Ukuran file: 69,568,256 byte.
- Block 3 base: 0x157900.
- Block 4 base: 0x24F200; batas: 0x335100.
- Block 5 base: 0x335100; batas: 0x45C400.

Field relatif yang digunakan dalam parser awal:
- Index start: base + u32(base + 0x70).
- Index end: base + u32(base + 0x78).
- Vertex start: base + u32(base + 0x90).
- Vertex count: u32(base + 0xDC).
- Triangle count tercatat pada u32(base + 0xCC).

Field tersebut adalah hasil pemetaan awal untuk container yang diuji dan tetap perlu validasi lintas aset.

## Geometri Block 4–5

| Properti | Block 4 | Block 5 |
|---|---:|---:|
| Vertex | 28,392 | 33,291 |
| Segitiga | 24,336 | 46,032 |
| Indeks | 73,008 | 138,096 |
| Rentang indeks | 0x24F420–0x272E80 | 0x335290–0x378970 |
| Ukuran rentang indeks | 146,016 byte | 276,192 byte |
| Vertex start | 0x272EE0 | 0x3789D0 |
| Kandidat stride | 28 byte | 28 byte |
| Indeks maksimum | 28,391 | 33,290 |
| Indeks di luar rentang | 0 | 0 |

Indeks dibaca sebagai uint16 pada pemeriksaan yang tercatat; tidak ditemukan indeks di luar rentang.

## Diagnostik UV

Skrip ekspor diagnostik menghasilkan empat varian OBJ untuk dua blok; arsipnya pernah disimpan di `obj/archives/` dan telah dihapus. Arsip OBJ di `obj/archives/` dihapus pada 2026-11-29 karena berisi geometri game (aset proprietary) di repo publik; OBJ kini dibuat ulang kapan saja dengan `analysis/scripts/senran_tmd0_to_obj.py` dari file tmd0 milik pengguna.
- `block4_uv1.obj`
- `block4_uv0_signed.obj`
- `block5_uv1.obj`
- `block5_uv0_signed.obj`

Interpretasi yang diuji oleh skrip:
- UV1 kandidat: pasangan uint16 pada offset record +0x18, dibagi 1023.
- UV0 kandidat: pasangan int16 pada offset record +0x14, dibagi 1024.
- Normal kandidat: tiga komponen signed int8 pada +0x0C, dinormalisasi menjadi unit vector.

Nilai ini adalah interpretasi eksperimen, bukan spesifikasi format yang terkonfirmasi. Belum ada inspeksi visual komparatif terhadap tekstur yang cocok dan belum dibuktikan bahwa layout tersebut berlaku untuk aset lain.

Rincian angka dan output terminal: [laporan diagnostik UV](../analysis/reports/bg00_uv_diagnostic.md).

## Diagnostik statistik atribut lanjutan

Skrip `analysis/scripts/senran_bg00_attribute_stats.py` berhasil dijalankan pada `bg00.cat` secara read-only. Laporan lengkap diarsipkan pada [bg00_attribute_stats.txt](../analysis/reports/bg00_attribute_stats.txt).

Temuan terukur:
- Offset +0x18 sebagai pasangan uint16 dibagi 1023 menghasilkan seluruh pasangan UV dalam rentang [0,1] pada Block 4 dan Block 5 (100% vertex untuk masing-masing blok). Ini kandidat UV paling konsisten lintas kedua blok, tetapi belum terbukti benar tanpa pencocokan tekstur dan inspeksi visual.
- Offset +0x14 sebagai pasangan int16 dibagi 1024 berada dalam [0,1] untuk seluruh vertex Block 4, tetapi distribusinya pada Block 5 mencakup nilai negatif hingga sekitar -3.69; hanya 11.52% pasangan berada seluruhnya dalam [-1,1]. Ini dapat mencerminkan UV tiled/mirrored atau interpretasi field yang berbeda; belum dapat diputuskan.
- Panjang vektor tiga signed-byte pada +0x0C memiliki median 0.970 pada Block 4 dan 1.076 pada Block 5, dengan rentang yang cukup lebar. Normalisasi saja tidak membuktikan bahwa field tersebut benar-benar normal.
- Kanal R, G, dan B pada +0x10 selalu 255 di kedua blok; kanal A bervariasi pada Block 4 tetapi selalu 0 pada Block 5. Interpretasi RGBA biasa tidak didukung oleh statistik ini dan field +0x10 harus dianggap belum diketahui.
- Posisi XYZ dan jumlah vertex/indeks lolos pemeriksaan skrip; indeks maksimum masing-masing 28,391 dan 33,290.

Statistik menyaring hipotesis, bukan menetapkan spesifikasi format. Validasi lanjutan (kini selesai lewat overlay UV pada tekstur asli, lihat RESEARCH_STATUS) memerlukan inspeksi empat varian OBJ dan pencocokan dengan tekstur/material yang benar.

## Riset tekstur CAT

Pemindaian read-only pada `bg00.cat` menemukan 102 kandidat header DDS: 85 BC1/DXT1, 15 BC3/DXT5, dan 2 header DX10 (512×512; `dxgi_format=98`). Audit ukuran payload menghitung panjang mip chain dari blok 4×4: 86 dari 101 pasangan kandidat berurutan berakhir tepat pada offset header berikutnya; 15 pasangan lainnya memiliki ruang tambahan 796–1.328 byte. Tidak ada overlap terhitung. Ini mendukung bahwa sebagian besar kandidat merupakan payload block-compressed nyata, tetapi ruang tambahan belum dipetakan dan relasi ke material/mesh belum diketahui. Lihat [laporan scan](../analysis/reports/senran_cat_dds_signature_scan.txt), [validasi batas payload](../analysis/reports/senran_dds_payload_boundary_validation.md), dan [probe metadata pada 15 gap](../analysis/reports/senran_dds_gap_probe.txt). Skrip read-only: [senran_cat_dds_signature_scan.py](../analysis/scripts/senran_cat_dds_signature_scan.py).

## Metadata material yang ditemukan pada ruang antar-payload DDS

Probe read-only terhadap 15 ruang tambahan menemukan string ASCII yang konsisten berupa daftar nama tekstur/material dan flag blend, bukan sekadar padding nol. Contohnya:

- Terrain/permukaan: `bg00_ground_mask`, `bg00_ground_mul`, `bg00_iwa01`, `bg00_kabe01`, `bg00_kaidan02`, `bg00_mizu03`, `bg00_yuka01`.
- Vegetasi: `bg00_treeleaf01`, `bg00_treevista01`, `bg00_tuta02`, `bg00_kusa02`, `bg00_kusa03`, `bg00_plant01`.
- Objek/lingkungan: `bg00_wood01`, `bg00_hashi01`, `bg00_komono01`, `bg00_enkei01`.
- Air/normal map: `bg00_water01_taki01`, `bg00_water00_nml`, `bg00_water01_nml`.
- Flag berulang: `non_add` dan `non_mul`; suffix `_mul`, `_spc`, `_nml`, dan `_flw` juga muncul.

Ini bukti langsung bahwa struktur CAT menyimpan metadata referensi material/tekstur di sekitar payload DDS. Pengulangan daftar yang sama pada beberapa gap (misalnya `bg00_treeleaf01`) dapat menunjukkan tabel/record material yang digunakan bersama. Namun semantik field, batas record, urutan channel, serta relasi tepat setiap nama dengan kandidat DDS dan mesh belum dipastikan. Nama-nama tersebut adalah identifier yang ditemukan di file, bukan hasil ekstraksi tekstur.

Ringkasan: 15 gap diperiksa; 0 overlap payload terhitung; ukuran gap 796–1.328 byte. Laporan byte lengkap: [senran_dds_gap_probe.txt](../analysis/reports/senran_dds_gap_probe.txt). CAT tetap read-only dan tidak ada payload tekstur yang diekstrak.

## Audit struktur metadata pada 15 gap DDS

Laporan byte lengkap kini diringkas dalam [audit struktur gap](../analysis/reports/senran_dds_gap_structure_audit.md), menggunakan parser read-only yang mengolah laporan teks probe (tanpa membaca atau mengubah CAT). Audit menemukan 70 identifier ASCII unik dalam 15 gap; setiap gap memuat 3–27 nama/flag. String berupa daftar dipisahkan koma dan CRLF. Gap pertama menempatkan daftar mulai pada offset lokal 0x240, sementara byte non-zero lain berada di bagian awal dan akhir gap. Gap 3 (kandidat 37→38) dan Gap 13 (92→93) identik byte demi byte: masing-masing 984 byte dengan SHA-256 `cf4762b0e235b26c7aad13bbafe59352ce69e303e1edccc2f76ce6b7981ae9f7`. Ini mendukung reuse record metadata. Gap 2 dan 12 juga memuat daftar `bg00_treeleaf01`, `bg00_treeleaf01_mul`, dan `non_add`, tetapi tidak identik secara byte.

Pola tersebut mendukung adanya struktur metadata berulang yang mencakup tabel string dan data biner. Namun, arti field biner belum diketahui; belum ada bukti yang cukup untuk menyebutnya indeks tekstur, offset, atau material slot. Nama pada gap juga belum dipasangkan dengan DDS sebelum atau sesudahnya. Langkah berikutnya adalah membandingkan pola biner pada gap dengan daftar string sama, lalu menguji kandidat nilai sebagai offset/ukuran terhadap batas file dan struktur CAT lain.

Skrip ringkasan: [senran_dds_gap_structure_audit.py](../analysis/scripts/senran_dds_gap_structure_audit.py). Laporan probe asli tetap tersedia di [senran_dds_gap_probe.txt](../analysis/reports/senran_dds_gap_probe.txt).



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

Rincian seluruh 36 kelompok gap identik lintas CAT, termasuk SHA-256, ukuran, offset kandidat DDS sebelum/sesudah, dan identifier: [audit reuse metadata lintas CAT](../analysis/reports/senran_field_material_reuse_audit.md).

Analisis offset gap identik menunjukkan 7 kelompok bg71/bg_int_C dan 4 kelompok bg72/bg_int_D memiliki offset kandidat DDS sebelum/sesudah yang sama persis. Pasangan lain memperlihatkan delta offset tetap atau beberapa klaster delta. Detailnya: [analisis keselarasan offset](../analysis/reports/senran_cat_pair_offset_alignment.md). Temuan ini belum membuktikan payload DDS atau seluruh CAT identik.

## Perbandingan header dan payload DDS lintas pasangan CAT

Laporan lokal read-only untuk lima pasangan tambahan tersedia di [senran_cat_pair_dds_compare_secondary.txt](../analysis/reports/senran_cat_pair_dds_compare_secondary.txt). Seluruh 10 file CAT dipindai tanpa error; semua kandidat yang dihitung sebagai payload valid berada dalam batas dan format yang didukung scanner.

| Pasangan | Kandidat | Payload identik yang terselaraskan | Rincian |
|---|---:|---:|---|
| bg11 ↔ bg73 | 79 ↔ 82 | 79 | Dua blok urutan (33 dan 46); tiga kandidat tambahan muncul di bg73 di antara blok. |
| bg51 ↔ bg67 | 103 ↔ 103 | 103 | Header, fingerprint payload, dan gap sesudah kandidat cocok 103/103 pada ordinal yang sama. |
| bg52 ↔ bg68 | 90 ↔ 90 | 90 | Header, fingerprint payload, dan gap sesudah kandidat cocok 90/90 pada ordinal yang sama. |
| bg69 ↔ bg_int_A | 71 ↔ 74 | 55 | Kecocokan tersebar pada 14 blok urutan; jumlah kandidat berbeda dan banyak perbedaan ukuran/mipmap. |
| bg70 ↔ bg_int_B | 159 ↔ 149 | 100 | Kecocokan tersebar pada 14 blok urutan; terdapat sisipan, penghapusan, dan penggantian. |

Temuan paling kuat adalah bg51/bg67 dan bg52/bg68: seluruh header, payload, serta gap setelah payload identik secara ordinal. bg11/bg73 berbagi semua 79 payload dari file pertama dalam dua blok berurutan, sementara bg73 memiliki tiga kandidat tambahan di tengah urutan. bg69/bg_int_A dan bg70/bg_int_B hanya berbagi subset payload yang terselaraskan; keduanya harus diperlakukan sebagai varian dengan komposisi berbeda sampai pemetaan material menjelaskan perbedaannya. Hash payload yang sama membuktikan byte payload yang dihitung identik, bukan identitas keseluruhan CAT atau kesetaraan fungsi material.

Untuk bg69/bg_int_A, beberapa kandidat dengan dimensi sama memiliki panjang mip chain berbeda (contohnya 512×512 dengan 10 mip pada bg69 dan kandidat tidak berpadanan pada bg_int_A; sejumlah 1024×1024/2048×2048 juga berbeda mip/payload). Untuk bg70/bg_int_B, laporan memperlihatkan rentang sisipan/penghapusan yang cukup besar. Ini alasan tambahan untuk tidak menyamakan kedua pasangan parsial sebagai salinan identik.

Tidak ada DDS diekstrak dan file CAT sumber tidak diubah. Perbandingan hanya mencakup BC1–BC5 dan DX10 BC7 yang didukung scanner; format yang tidak didukung atau kandidat yang gagal validasi batas tidak boleh dianggap telah dibandingkan.

## Sampel atribut Block 3

Laporan [senran_block3_check_v2.txt](../analysis/reports/senran_block3_check_v2.txt) memetakan kandidat awal vertex Block 3 pada `0x17E1C0` sampai `0x24F200`, dengan 30,576 record. Uji stride menunjukkan 28 byte paling konsisten dengan XYZ dan bounds yang diukur. Laporan [senran_vertex_attributes.txt](../analysis/reports/senran_vertex_attributes.txt) memeriksa record 28 byte tersebut:
- Offset +0x14 sebagai pasangan uint16 berada pada 0–1023 dan hanya memiliki 7 pasangan unik pada sampel Block 3.
- Offset +0x18 sebagai pasangan uint16 berada pada 0–946 dan memiliki 28,392 pasangan unik.
- Byte +0x10..+0x13 menunjukkan RGB selalu 255 dan kanal terakhir hanya memiliki tiga nilai (0, 127, 255); ini tidak mendukung asumsi warna RGBA biasa.
- Kandidat normal pada +0x0C memiliki panjang mentah rata-rata sekitar 0.982, tetapi tetap belum menjadi bukti semantik.

Sampel Block 3 memperkuat bahwa +0x14 dan +0x18 sama-sama layak diuji sebagai channel UV, bukan alasan untuk menetapkan skala atau format final. Perilaku +0x14 pada Block 5 yang menghasilkan nilai signed negatif dapat mencerminkan UV tiled/mirrored atau perbedaan layout; perlu dibandingkan dengan tekstur yang cocok.

## Kandidat layout vertex

| Offset | Kandidat data | Keyakinan |
|---|---|---|
| +0x00 | XYZ float32 × 3 | Tinggi untuk ekspor geometri yang diuji |
| +0x0C | Normal int8 × 3 | Belum dikonfirmasi |
| +0x0F | Byte tambahan | Tidak diketahui |
| +0x10 | RGBA uint8 × 4 | Belum dikonfirmasi |
| +0x14 | UV0 int16 × 2 | Kandidat; perlu validasi |
| +0x18 | UV1 uint16 × 2 | Kandidat; perlu validasi |

## Topologi dan komponen

- Block 4: 4,056 komponen; tiap komponen terukur berisi 7 vertex dan 6 segitiga.
- Block 5: 1,233 komponen; distribusi 959 × 21 vertex, 137 × 25 vertex, 137 × 71 vertex.
- Tidak ditemukan zero-area triangle, repeated index dalam segitiga, atau vertex tak terpakai pada audit terdahulu.
- Boundary edge/vertex: Block 4 24,336; Block 5 18,084.
- Proximity Block 4 ke Block 5: 0% pada ambang <=0.001; 0.01% pada <=0.01; 7.01% pada <=0.05.
- Proximity Block 5 ke Block 4: 0% pada <=0.001; 0.01% pada <=0.01; 9.40% pada <=0.05.
- Kedekatan vertex bukan bukti bahwa dua blok harus digabung atau memiliki seam terbuka.

## Inventaris GameData

| Ekstensi | Jumlah | Ukuran tercatat |
|---|---:|---:|
| CAT | 6,231 | ~16.36 GiB |
| AWB | 111 | ~1,218.624 MiB |
| ACB | 140 | ~352.015 MiB |
| USM | 5 | ~273.458 MiB |
| LDS | 7 | ~44.077 MiB |
| BIN | 3,211 | ~23.390 MiB |

Ekstensi terpisah GXT, DDS, dan TMD tidak ditemukan pada pemindaian tersebut. Data tekstur atau struktur model masih mungkin tertanam di container CAT.

## Artefak geometri

Arsip `obj/archives/bg00_block4_5_mesh_exports.zip` (sudah dihapus dari repo; Arsip OBJ di `obj/archives/` dihapus pada 2026-11-29 karena berisi geometri game (aset proprietary) di repo publik; OBJ kini dibuat ulang kapan saja dengan `analysis/scripts/senran_tmd0_to_obj.py` dari file tmd0 milik pengguna.) dahulu berisi:
- block4.obj — 1,470,709 byte; 28,392 vertex; 24,336 face.
- block5.obj — 2,062,632 byte; 33,291 vertex; 46,032 face.
- senran_block4_5_export_report.txt.

SHA-256:
- block4.obj: 9467c80b1c4fdadc5cce18c125b42bdfc977f2273aef0cfa96488455037d6e6b
- block5.obj: d53cd6d58bf008777dc1cb6e34f21cb1909cf089de7e011611f32901241f21e4

## Hal yang belum diketahui

1. Layout atribut vertex universal untuk seluruh tipe aset.
2. Skala, orientasi, dan channel UV yang benar.
3. Struktur material dan relasi tekstur.
4. Format model karakter, skeleton, animasi, collision, dan level.
5. Kompresi dan dependency antar-container.
6. Format perantara dan runtime terbaik untuk target Switch.

## Referensi laporan rinci

- [Laporan diagnostik UV bg00.cat](../analysis/reports/bg00_uv_diagnostic.md)
- [Laporan pemindaian signature DDS](../analysis/reports/senran_cat_dds_signature_scan.txt), [validasi batas payload](../analysis/reports/senran_dds_payload_boundary_validation.md), dan [skrip probe gap](../analysis/scripts/senran_dds_gap_probe.py)
- [senran_tmd_map.txt](../analysis/reports/senran_tmd_map.txt), [senran_tmd_map_stage2.txt](../analysis/reports/senran_tmd_map_stage2.txt), [senran_tmd_map_stage3.txt](../analysis/reports/senran_tmd_map_stage3.txt), [senran_tmd_sections.txt](../analysis/reports/senran_tmd_sections.txt)
- [senran_blocks_validation.txt](../analysis/reports/senran_blocks_validation.txt), [senran_block3_check.txt](../analysis/reports/senran_block3_check.txt), [senran_block3_check_v2.txt](../analysis/reports/senran_block3_check_v2.txt)
- [senran_vertex_attributes.txt](../analysis/reports/senran_vertex_attributes.txt), [senran_block4_5_vertex_probe.txt](../analysis/reports/senran_block4_5_vertex_probe.txt)
- [senran_block4_5_topology_v2_report.txt](../analysis/reports/senran_block4_5_topology_v2_report.txt), [senran_component_structure_audit.txt](../analysis/reports/senran_component_structure_audit.txt)
- [senran_gamedata_asset_inventory.txt](../analysis/reports/senran_gamedata_asset_inventory.txt), [senran_gamedata_asset_inventory_summary.txt](../analysis/reports/senran_gamedata_asset_inventory_summary.txt)


## Perbandingan header dan payload DDS pada pasangan CAT prioritas

Laporan lokal [senran_cat_pair_dds_compare_priority.txt](../analysis/reports/senran_cat_pair_dds_compare_priority.txt) membandingkan dua pasangan CAT secara read-only. Hasilnya:

| Pasangan | Ukuran file masing-masing | Kandidat DDS | Payload valid | Header identik pada urutan sama | Fingerprint payload identik | Gap setelah payload identik |
|---|---:|---:|---:|---:|---:|---:|
| `bg71.cat` ↔ `bg_int_C.cat` | 44,330,240 byte | 128 vs 128 | 128 vs 128 | 128/128 | 128/128 | 128/128 |
| `bg72.cat` ↔ `bg_int_D.cat` | 52,131,072 byte | 130 vs 130 | 130 vs 130 | 130/130 | 130/130 | 130/130 |

Semua record cocok dalam satu blok urutan penuh mulai indeks 0. Dengan demikian, seluruh kandidat DDS yang didukung dan lolos pemeriksaan batas pada kedua pasangan memiliki header, fingerprint payload (dimensi, format, mip count, ukuran, SHA-256), dan gap berikutnya yang identik pada ordinal yang sama. Ini merupakan bukti sangat kuat bahwa kedua pasangan berbagi data tekstur DDS beserta metadata/gap terkait secara byte-identik pada cakupan yang dipindai.

**Batas kesimpulan:** hasil ini tidak membuktikan seluruh file CAT identik. Perbandingan hanya mencakup header kandidat DDS yang dikenali, payload format BC1–BC5 dan DX10 BC7 yang dihitung, serta rentang gap setelah payload. Bagian CAT di luar rentang tersebut, struktur model/geometri, dan referensi runtime belum dibandingkan. Tidak ada tekstur diekstrak dan CAT sumber tidak diubah.

## Perbandingan DDS keluarga bg57

Perbandingan read-only tiga pasangan keluarga bg57 selesai pada empat CAT tanpa error. Laporan lengkap: [senran_cat_pair_dds_compare_bg57_family.txt](../analysis/reports/senran_cat_pair_dds_compare_bg57_family.txt).

| Pasangan | Kandidat DDS | Payload didukung dan valid | Payload identik terselaraskan |
|---|---:|---:|---:|
| bg57 ↔ bg57_00 | 57 ↔ 56 | 56 ↔ 55 | 48 |
| bg57 ↔ bg57_01 | 57 ↔ 37 | 56 ↔ 36 | 23 |
| bg57 ↔ bg58 | 57 ↔ 41 | 56 ↔ 40 | 30 |

Ketiga pasangan memiliki jumlah kandidat berbeda dan kecocokan payload tersebar dalam beberapa blok urutan; perbandingan ordinal penuh dilewati. Ini menunjukkan reuse subset tekstur/payload dalam keluarga, bukan duplikasi CAT secara utuh. Beberapa kandidat tambahan, hilang, atau berbeda dimensi/mipmap terlihat pada rentang mismatch. Kandidat berformat RGB/other 24 bpp ditandai tidak valid untuk perhitungan payload scanner dan tidak ikut dihitung sebagai payload identik. Hasil ini hanya membuktikan byte payload yang berhasil di-hash identik pada pasangan yang terselaraskan; belum menunjukkan fungsi material, hubungan ke objek tertentu, atau bahwa aset tersebut adalah kostum/karakter. Tidak ada payload diekstrak dan file CAT sumber tidak diubah.

## Audit rinci gap DDS yang sebelumnya dilewati

Skrip [senran_field_skipped_dds_gap_audit.py](../analysis/scripts/senran_field_skipped_dds_gap_audit.py) ditambahkan untuk memeriksa ulang setiap transisi kandidat DDS berurutan di seluruh `GameData/Model/Field`. Skrip mengelompokkan kasus menjadi format/resource belum didukung, payload terhitung melintasi header kandidat berikutnya, dan gap melebihi batas ukuran pemeriksaan. Untuk format yang belum didukung, akhir payload tidak diketahui; rentang yang dicatat hanya wilayah unresolved dari akhir header sampai kandidat berikutnya dan tidak boleh disebut gap metadata.

Perhitungan payload pada audit rinci mencakup BC1, BC2, BC3, BC4, BC5, serta DX10 BC7 untuk satu elemen Texture2D. Ini lebih luas daripada pemindai material awal yang menghitung BC1, BC3, dan DX10 BC7 saja, sehingga jumlah kasus yang diklasifikasikan ulang dapat berbeda dari angka 117 terdahulu. Skrip hanya melaporkan struktur dan offset; tidak mengekstrak DDS dan tidak mengubah CAT. Laporan aktual menunggu dijalankan pada direktori Field lokal.


## Audit rinci gap DDS Field yang sebelumnya dilewati

Laporan hasil pemindaian aktual tersedia di [senran_field_skipped_dds_gap_audit.txt](analysis/reports/senran_field_skipped_dds_gap_audit.txt). Audit mencakup 96 file CAT tanpa kesalahan pemindaian, 6.648 kandidat DDS tervalidasi, dan 106 transisi kandidat yang sebelumnya tidak dapat diperiksa penuh. Rinciannya: 96 gap melebihi batas inspeksi 65.536 byte, 10 kandidat berformat/resource belum didukung, dan 0 kasus payload terhitung overlap dengan kandidat berikutnya. Rentang untuk 10 kasus format/resource tak didukung memiliki akhir payload tidak diketahui; rentang tersebut bukan gap metadata yang terbukti. Audit bersifat read-only: tidak mengekstrak DDS dan tidak mengubah CAT. Setelah kalkulasi RGB24 ditambahkan dan audit dijalankan ulang, hasil terbaru memuat 96 transisi: 0 unsupported, 0 overlap, dan seluruh 96 merupakan gap di atas 65.536 byte. Laporan terbaru: [senran_field_skipped_dds_gap_audit_rgb24.txt](../analysis/reports/senran_field_skipped_dds_gap_audit_rgb24.txt).


## Fingerprint rentang unresolved DDS Field dan temuan RGB24

Laporan fingerprint [senran_field_gap_byte_fingerprint_audit.txt](../analysis/reports/senran_field_gap_byte_fingerprint_audit.txt) memproses 106 rentang tanpa read error dan menemukan 25 kelompok hash berulang. Temuan penting: seluruh 10 kasus yang sebelumnya diklasifikasikan unsupported memiliki kandidat `RGB/other (24 bpp)` dengan panjang rentang yang cocok persis dengan payload RGB24 tightly packed (`width × height × 3` per mip): empat rentang 1×256 = 768 byte, empat rentang 256×256 = 196.608 byte, dan dua rentang 512×512 empat mip = 1.044.480 byte. Ini sangat mendukung interpretasi sebagai payload RGB24 untuk kasus-kasus tersebut, bukan rentang metadata. Microsoft mendokumentasikan contoh R8G8B8 256×256 sebesar 196.608 byte ([DDS Texture Example](https://learn.microsoft.com/en-us/windows/win32/direct3ddds/dds-file-layout-for-textures)). Skrip audit diperbarui untuk menghitung RGB24 packed dan rerun aktual telah mengonfirmasi 10 kasus tersebut tidak lagi masuk kategori unsupported. Hasil terbaru: 96 gap besar, 0 unsupported, 0 overlap. Ukuran RGB24 cocok dengan panjang payload untuk kasus yang diuji; ini tidak membuktikan semua tekstur RGB24 game selalu tanpa row padding.

Hash berulang terkuat mencakup 12 kemunculan rentang 163.840 byte pada bg70/bg_int_B/bg_int_B00; empat kemunculan 768 byte pada keluarga bg57; serta tiga kemunculan 196.608 byte pada bg59/bg61/bg74. Identitas hash membuktikan kesamaan byte rentang, bukan kesamaan fungsi tekstur/material atau keseluruhan CAT. Sebanyak 96 gap besar masih belum teridentifikasi. Analisis terperinci: [senran_field_gap_byte_fingerprint_findings.md](senran_field_gap_byte_fingerprint_findings.md).


## Pola ukuran 96 gap besar setelah rerun RGB24

Analisis laporan menemukan 82/96 gap berukuran 163.840 byte, 9/96 berukuran 655.360 byte, dan satu gap 218.520 byte. Ketiga kelompok tersebut tepat 5× estimasi payload BC1 sebelumnya; total 92/96 gap (95,83%) memiliki rasio tepat 5×. Empat lainnya sedikit di atas rasio tersebut. Seluruh 96 kandidat sebelumnya BC1/DXT1; kandidat berikutnya 92 BC1 dan 4 BC3. Ini petunjuk ukuran, bukan bukti bahwa gap berisi lima tekstur/salinan/mipmap. Laporan: [senran_field_gap_size_pattern_analysis.md](../analysis/reports/senran_field_gap_size_pattern_analysis.md).


## Rencana hash lima subrentang untuk 96 gap

## Hasil audit hash lima subrentang pada 96 gap

Audit lokal berhasil memproses 96/96 gap tanpa kesalahan. Dari 480 subrentang ditemukan 169 hash unik; 119 hash tercatat berulang lintas posisi slot. Setiap posisi slot memiliki 24 kelompok hash berulang. Temuan paling menonjol: pada 12 gap di `bg70.cat`, `bg_int_B.cat`, dan `bg_int_B00.cat`, slot 4 dan 5 identik byte demi byte (SHA-256 `630e1633b57aaa77d8e45c8e266207035ecc8f22d95c0257b9760bd24499373b`). Empat tail memiliki hash unik. Ini bukti reuse byte pada irisan yang dibandingkan, bukan bukti batas tekstur/resource. Detail: [analisis fingerprint lima subrentang](../analysis/reports/senran_field_gap_fiveway_subrange_hash_findings.md) dan [laporan mentah](../analysis/reports/senran_field_gap_fiveway_subrange_hash_audit.txt).


Skrip read-only [senran_field_gap_fiveway_subrange_hash_audit.py](../analysis/scripts/senran_field_gap_fiveway_subrange_hash_audit.py) dibuat untuk membaca 96 rentang dari laporan audit RGB24 dan menghitung SHA-256 atas lima jendela berukuran sama, masing-masing sebesar estimasi payload kandidat BC1 sebelumnya. Jika ada sisa byte, sisa tersebut di-hash sebagai tail terpisah. Hash yang sama hanya membuktikan kesamaan byte pada jendela yang dibandingkan; pembagian lima bagian ini bukan batas tekstur yang sudah terbukti. Skrip belum dijalankan pada CAT milik pengguna; hasil aktual menunggu eksekusi lokal.


## Rencana perluasan pencocokan payload 32 KiB lintas format

Setelah audit BC1 256×256 satu mip tidak menemukan kecocokan persis, skrip lanjutan disiapkan untuk membandingkan slot gap 32 KiB dengan semua payload tepat 32 KiB dari BC1–BC5, DX10 BC7 Texture2D satu elemen, dan RGB24 tightly packed yang tervalidasi batasnya. Cakupan ini lebih luas pada format dan kombinasi dimensi/mipmap, tetapi tetap tidak menguji kecocokan parsial atau payload dengan ukuran lain. Model RGB24 belum memperhitungkan pitch/row padding; BC7 tetap dibatasi. Skrip belum dijalankan pada CAT lokal. [Rencana audit](../analysis/reports/senran_field_gap_32k_all_format_payload_match_plan.md) · [skrip](../scripts/senran_field_gap_32k_all_format_payload_match_audit.py).

## Hasil pencocokan gap dengan payload DDS BC1

Audit lokal memproses 96 Field CAT tanpa error. Sebanyak 85 gap memenuhi syarat untuk slot 32.768 byte; 139 hash irisan gap unik dibandingkan dengan 82 hash payload DDS BC1/DXT1 256×256 satu mip. Tidak ditemukan kecocokan SHA-256 persis (0 irisan cocok). Hasil ini tidak mendukung salinan persis untuk subset payload yang diuji, tetapi tidak menyingkirkan kemungkinan fragmen, format/dimensi/mipmap lain, atau data grafis lain. Audit read-only; CAT asli tidak diubah. [Analisis temuan](../analysis/reports/senran_field_gap_bc1_payload_match_findings.md) · [laporan mentah](../analysis/reports/senran_field_gap_bc1_payload_match_audit.txt).

## Hasil pencocokan gap dengan payload DDS 32 KiB lintas format

Laporan lokal memproses 96 CAT Field dan 96 catatan gap; 85 gap memenuhi syarat untuk lima slot 32 KiB. Sebanyak 139 hash irisan gap unik dibandingkan dengan 214 payload DDS berukuran tepat 32 KiB (89 hash payload unik). Tidak ditemukan kecocokan SHA-256 persis: 0 hash gap cocok dan 0 kemunculan irisan cocok. Walaupun model audit mencakup BC1–BC5, DX10 BC7 Texture2D satu elemen, dan RGB24 tightly packed, laporan hanya mencatat 214 payload BC1/DXT1; tidak ada payload 32 KiB dari format lain yang masuk hitungan. Karena itu hasil ini memperluas uji BC1 ke berbagai lokasi/dimensi yang memenuhi ukuran 32 KiB, tetapi belum memberikan cakupan aktual lintas format. Hasil tidak menyingkirkan kecocokan parsial, payload dengan ukuran lain, format yang tidak terdeteksi, atau data non-DDS. Laporan tidak memuat bagian ERRORS; jumlah CAT dan gap yang diproses sesuai target. Audit read-only, CAT asli tidak diubah. [Laporan mentah](../analysis/reports/senran_field_gap_32k_all_format_payload_match_audit.txt) · [skrip](../scripts/senran_field_gap_32k_all_format_payload_match_audit.py) · [rencana](../analysis/reports/senran_field_gap_32k_all_format_payload_match_plan.md).

## Tahap berikutnya: pencocokan sliding-window 32 KiB

Karena audit exact-size sebelumnya hanya menemukan payload BC1/DXT1, skrip baru disiapkan untuk mencari setiap slot gap 32 KiB di dalam payload tervalidasi yang berukuran minimal 32 KiB. Jendela payload di-hash pada interval 4 KiB, sehingga pengujian tidak lagi mensyaratkan ukuran total payload tepat 32 KiB dan dapat menangkap sebagian fragmen payload yang sejajar dengan interval tersebut. Ini tetap exact-match untuk rentang 32 KiB, bukan pencocokan parsial yang lebih pendek. Skrip belum dijalankan di CAT lokal. [Rencana](senran_field_gap_32k_sliding_payload_match_plan.md) · [skrip](../scripts/senran_field_gap_32k_sliding_payload_match_audit.py).


## Pemeriksaan kode audit sliding-window 32 KiB

Skrip sliding-window ditinjau dan self-test-nya diperluas untuk mencakup deteksi jendela 32 KiB pada offset +4 KiB serta penolakan payload yang melewati kandidat header DDS berikutnya. Ini memperkuat pengujian logika skrip, tetapi belum merupakan hasil eksekusi: self-test dan pemindaian pada CAT lokal masih menunggu. Metode tetap memakai langkah 4 KiB, sehingga offset lain dapat terlewat. [Skrip](../analysis/scripts/senran_field_gap_32k_sliding_payload_match_audit.py) · [rencana](../analysis/reports/senran_field_gap_32k_sliding_payload_match_plan.md).


## Hasil audit sliding-window payload 32 KiB

Audit lokal memproses 96 CAT Field dan 96 catatan gap; 85 gap memenuhi syarat dan menghasilkan 139 hash irisan unik. Sebanyak 5.597 payload tervalidasi berukuran minimal 32 KiB menghasilkan 884.260 jendela 32 KiB pada interval 4 KiB (502.991 hash jendela unik). Format yang tercatat: BC1/DXT1 5.180, BC2/DXT3 11, BC3/DXT5 328, DX10 extended header 69, dan RGB/other 24 bpp 9. Tidak ditemukan kecocokan SHA-256 (0 hash gap dan 0 kemunculan irisan cocok); ERRORS: None. Ini memperluas cakupan aktual dibanding audit exact-size, tetapi hanya menguji offset kelipatan 4 KiB dan fragmen 32 KiB. Gap belum teridentifikasi. [Laporan mentah](../analysis/reports/senran_field_gap_32k_sliding_payload_match_audit.txt) · [temuan](../analysis/reports/senran_field_gap_32k_sliding_payload_match_findings.md).