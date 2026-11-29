# Linimasa Teknis — SENRAN KAGURA Burst Re:Newal

Urutan berikut mencerminkan tahapan kerja yang memiliki bukti teknis. Urutan tahap disajikan tanpa tanggal pada judul dan nama artefak.

| Urutan | Tahap | Hasil |
|---:|---|---|
| 1 | Identifikasi struktur instalasi dan GameData | Laporan struktur direktori, executable, dan ukuran aset. |
| 2 | Pembacaan container CAT | Pemeriksaan header, rentang byte, dan struktur container. |
| 3 | Pemetaan TMD dan section | Peta TMD tahap 1–3 serta tabel section. |
| 4 | Pemetaan blok | Identifikasi batas Block 3, 4, dan 5 pada bg00.cat. |
| 5 | Validasi Block 3 | Pemeriksaan geometri dan ekspor OBJ diagnostik. |
| 6 | Ekspor geometri Block 4–5 | block4.obj dan block5.obj berhasil dibuat; vertex dan face dihitung. |
| 7 | Probe atribut vertex | Kandidat stride 28 byte dan kandidat field XYZ, normal, warna, UV. |
| 8 | Diagnostik UV awal | Probe nilai UV pada offset +0x14 dan +0x18 dilakukan. |
| 9 | Ekspor empat varian UV OBJ | Skrip berhasil membuat empat OBJ; indeks di luar rentang: 0 pada kedua blok. |
| 10 | Pengarsipan arsip OBJ lama | Dua ZIP ekspor OBJ dipindahkan dari CHDMAN ke folder `obj/`; ZIP lolos uji integritas dan SHA-256 tercatat. |
| 11 | Pengarsipan diagnostik UV | Empat OBJ dan laporan skrip dikemas menjadi ZIP diagnostik; arsip mentah dihapus setelah verifikasi. |
| 12 | Pemeriksaan seam dan topologi | Boundary, komponen, indeks, dan proximity diperiksa. |
| 13 | Inventaris GameData | Jumlah file dan ukuran per ekstensi dicatat. |
| 14 | Konsolidasi hasil teknis | Temuan terukur, hipotesis, dan pekerjaan terbuka dipisahkan dalam dokumentasi. |
| 15 | Diagnostik statistik atribut | Skrip read-only dijalankan pada CAT; laporan statistik diarsipkan dan hasilnya dicatat dalam temuan teknis. |
| 16 | Konsolidasi direktori OBJ (arsip kemudian dihapus 2026-11-29) | Semua ZIP dipusatkan di `obj/archives/`; tiga arsip dibangun ulang dengan opsi `zip -X -9` yang seragam, anggota ZIP berada di root, checksum terpusat, dan tidak ada file OBJ lepas. |
| 17 | Pemindai signature DDS dalam CAT | Skrip read-only ditambahkan dan diuji pada data sintetis; pemindaian `bg00.cat` menemukan 102 kandidat DDS. |
| 18 | Validasi ukuran payload DDS | 86 dari 101 batas antarkandidat cocok persis dengan ukuran header + payload BC terhitung; 15 batas memiliki ruang tambahan 796–1.328 byte, tanpa overlap terhitung. Laporan validasi diarsipkan. |
| 19 | Probe ruang tambahan DDS | Skrip read-only dijalankan pada `bg00.cat`; 15 gap diperiksa, tidak ada overlap, dan ditemukan string nama material/tekstur serta flag blend. Laporan lengkap diarsipkan. |
| 20 | Identifikasi awal metadata material | Nama seperti `bg00_ground_mask`, `bg00_treeleaf01`, `bg00_plant01`, `bg00_water00_nml`, serta flag `non_add`/`non_mul` ditemukan di dalam gap. Struktur record dan korelasi dengan DDS/mesh masih perlu dipetakan. |
| 21 | Audit struktur gap DDS | 15 gap diringkas; 70 identifier unik ditemukan. Offset string dan rentang byte non-zero dipetakan; Gap 3 dan 13 terbukti identik byte demi byte (984 byte), mendukung reuse record; semantik field biner belum dikonfirmasi. |

| 22 | Pemindaian metadata material lintas CAT Field | Selesai untuk cakupan scanner saat ini | 96 CAT dipindai tanpa error; 6.648 kandidat DDS tervalidasi, 497 gap ber-identifier, 3.078 identifier unik, dan 117 gap dilewati karena batas dukungan/overlap/ukuran. 48 kelompok hash gap berulang, 36 lintas file. Laporan lengkap diarsipkan. |

Rincian seluruh kelompok hash lintas CAT dicatat dalam [audit reuse metadata](../analysis/reports/senran_field_material_reuse_audit.md).

| 23 | Analisis keselarasan offset metadata lintas CAT | Selesai | 7 gap bg71/bg_int_C dan 4 gap bg72/bg_int_D memiliki offset kandidat DDS sebelum/sesudah yang sama persis; pasangan lain menunjukkan delta tetap/berkelompok. |
| 24 | Perbandingan header dan payload DDS pasangan prioritas | Selesai untuk dua pasangan | bg71/bg_int_C: 128/128 header, fingerprint payload, dan gap identik pada urutan sama. bg72/bg_int_D: 130/130 untuk ketiganya. Semua payload kandidat yang diuji valid terhadap batas/format didukung; bukan bukti seluruh CAT identik. Laporan diarsipkan. |
| 25 | Perbandingan header/payload lima pasangan CAT tambahan | Selesai tanpa error | bg51/bg67 cocok 103/103 dan bg52/bg68 cocok 90/90 pada header/payload/gap; bg11/bg73 cocok 79 payload dalam dua blok; bg69/bg_int_A cocok 55 payload; bg70/bg_int_B cocok 100 payload. Laporan diarsipkan; keluarga bg57 kemudian diselesaikan pada tahap 26. |

Laporan lengkap perbandingan lima pasangan tambahan: [senran_cat_pair_dds_compare_secondary.txt](../analysis/reports/senran_cat_pair_dds_compare_secondary.txt).

## Interpretasi saat ini

Analisis geometri lingkungan telah mencapai ekspor OBJ untuk Block 4–5, pemeriksaan awal atribut/topologi, pembuatan empat varian UV diagnostik, dan pengarsipan seluruh keluaran OBJ sebagai ZIP terpisah per kelompok. Pemindaian `bg00.cat` menemukan 102 kandidat DDS; 86 dari 101 batas antarkandidat cocok persis dengan ukuran payload terhitung. Pemindaian 96 CAT Field berikutnya menemukan 6.648 kandidat DDS dan 497 gap ber-identifier. Lima belas ruang tambahan kini terbukti memuat metadata nama material/tekstur dan flag blend; struktur field serta relasi material/mesh ke kandidat DDS masih perlu dipetakan. Audit struktur menemukan 70 identifier unik dan pola string berulang pada beberapa gap. Interpretasi UV dan normal masih hipotesis; pencocokan tekstur dan inspeksi visual belum dilakukan.

## Tahap lanjutan

1. Validasi ulang kalkulasi RGB24 pada 10 kasus yang sebelumnya unresolved.
2. Identifikasi 96 gap besar melalui korelasi hash, kandidat DDS tetangga, dan identifier material.
3. Cari tabel material/model pada CAT lain dan korelasikan identifier dengan kandidat DDS dan mesh.
4. ~~Inspeksi visual empat OBJ UV dan bandingkan dengan tekstur yang cocok.~~ Selesai lewat overlay UV pada tekstur asli.
5. Validasi atribut vertex dan UV lintas aset.
6. Pemetaan model, skeleton, animasi, dan level.
4. Spesifikasi format dan parser container.
5. Ekstraksi serta konversi aset ke format runtime.
6. Penentuan runtime/engine dan implementasi sistem dasar Switch.
7. Integrasi satu vertical slice: satu level, karakter, kamera, input, dan interaksi.
8. Build NRO dan pengujian peluncuran.
9. Pengujian menu, loading, level, karakter, UI, audio, dan animasi.
10. Pengujian gameplay dari awal stage sampai selesai/gagal.
11. Optimasi, uji regresi, dan stabilisasi.

Lihat [roadmap lengkap sampai gameplay](PORTING_ROADMAP.md).

| 26 | Perbandingan header/payload DDS keluarga bg57 | Selesai tanpa error | Tiga pasangan pada empat CAT: bg57/bg57_00 memiliki 48 payload identik terselaraskan; bg57/bg57_01 memiliki 23; bg57/bg58 memiliki 30. Semua hasil menunjukkan reuse parsial dengan kandidat/urutan berbeda, bukan duplikasi CAT penuh. Laporan diarsipkan. |

Laporan lengkap: [senran_cat_pair_dds_compare_bg57_family.txt](../analysis/reports/senran_cat_pair_dds_compare_bg57_family.txt).

| 27 | Audit rinci gap DDS yang dilewati | Selesai; laporan diarsipkan | Pemindaian 96 CAT tanpa error, 6.648 kandidat DDS tervalidasi, 106 transisi dirinci: 96 gap di atas 65.536 byte, 10 format/resource belum didukung, 0 overlap payload. Rentang unsupported tetap unresolved, bukan gap metadata terkonfirmasi. |

Skrip: [senran_field_skipped_dds_gap_audit.py](../analysis/scripts/senran_field_skipped_dds_gap_audit.py).


Laporan: [senran_field_skipped_dds_gap_audit.txt](../analysis/reports/senran_field_skipped_dds_gap_audit.txt).


| 28 | Fingerprint rentang unresolved DDS Field | Selesai; laporan diarsipkan | 106 rentang diproses tanpa read error; ditemukan 25 kelompok hash berulang. Sepuluh kasus unsupported cocok persis dengan panjang payload RGB24 packed (4×768, 4×196.608, 2×1.044.480 byte). Skrip audit diperbarui; rerun klasifikasi menunggu. 96 gap besar masih perlu identifikasi. |

Laporan: [senran_field_gap_byte_fingerprint_audit.txt](../analysis/reports/senran_field_gap_byte_fingerprint_audit.txt). Analisis: [senran_field_gap_byte_fingerprint_findings.md](../analysis/reports/senran_field_gap_byte_fingerprint_findings.md).


| 29 | Rerun audit gap DDS dengan dukungan RGB24 | Selesai; laporan diarsipkan | Pemindaian 96 CAT tanpa error, 6.648 kandidat DDS tervalidasi. Hasil: 96 gap di atas 65.536 byte, 0 unsupported, 0 overlap. Sepuluh kasus sebelumnya unsupported berhasil diklasifikasikan melalui kalkulasi RGB24; 96 gap besar tetap perlu diteliti. |

Laporan: [senran_field_skipped_dds_gap_audit_rgb24.txt](../analysis/reports/senran_field_skipped_dds_gap_audit_rgb24.txt).


| 30 | Analisis pola ukuran 96 gap besar | Selesai; analisis metadata laporan diarsipkan | 92/96 gap berukuran tepat 5× estimasi payload kandidat BC1 sebelumnya; 4 lainnya mendekati rasio tersebut. Temuan hanya petunjuk ukuran, bukan identifikasi isi. Tahap selanjutnya menguji hash subrentang dan empat pengecualian. |

Laporan: [senran_field_gap_size_pattern_analysis.md](../analysis/reports/senran_field_gap_size_pattern_analysis.md).


| 31 | Persiapan audit hash lima subrentang gap | Skrip tersedia; menunggu eksekusi lokal | Skrip read-only disiapkan untuk menghitung SHA-256 lima jendela berukuran estimasi payload per gap, serta tail jika ada. Belum ada hasil aktual; pembagian jendela tidak diasumsikan sebagai batas resource. |

Skrip: [senran_field_gap_fiveway_subrange_hash_audit.py](../analysis/scripts/senran_field_gap_fiveway_subrange_hash_audit.py).


| 32 | Audit hash lima subrentang pada 96 gap | Selesai; hasil diarsipkan | 96/96 gap diproses tanpa error; 480 subrentang, 169 hash unik, dan 12 gap memiliki slot 4/5 identik. Reuse byte lintas file terdeteksi, tetapi batas tekstur/resource belum terbukti. |

Analisis: [senran_field_gap_fiveway_subrange_hash_findings.md](../analysis/reports/senran_field_gap_fiveway_subrange_hash_findings.md). Laporan mentah: [senran_field_gap_fiveway_subrange_hash_audit.txt](../analysis/reports/senran_field_gap_fiveway_subrange_hash_audit.txt).


| 33 | Persiapan pencocokan slot gap dengan payload DDS BC1 | Selesai | Skrip read-only disiapkan untuk mencocokkan hash slot 32.768 byte dari gap dengan payload BC1/DXT1 256×256 satu mip yang tervalidasi. |

Skrip: [senran_field_gap_bc1_payload_match_audit.py](../analysis/scripts/senran_field_gap_bc1_payload_match_audit.py). Rencana: [dokumen audit](../analysis/reports/senran_field_gap_bc1_payload_match_audit_plan.md).

| 35 | Persiapan pencocokan payload 32 KiB lintas format | Skrip tersedia; menunggu self-test dan pemindaian lokal | Cakupan diperluas ke BC1–BC5, DX10 BC7 Texture2D satu elemen, dan RGB24 tightly packed untuk payload tepat 32 KiB. Hanya payload dengan batas valid yang akan di-hash. Belum ada hasil aktual. |

Skrip: [senran_field_gap_32k_all_format_payload_match_audit.py](../analysis/scripts/senran_field_gap_32k_all_format_payload_match_audit.py). Rencana: [senran_field_gap_32k_all_format_payload_match_plan.md](../analysis/reports/senran_field_gap_32k_all_format_payload_match_plan.md).

| 34 | Eksekusi pencocokan slot gap dengan payload DDS BC1 | Selesai; laporan diarsipkan | 96 CAT dipindai tanpa error; 85 gap memenuhi syarat; 139 hash irisan dibandingkan dengan 82 hash payload BC1/DXT1 256×256 satu mip. Tidak ada kecocokan SHA-256 persis. Batas pengujian tidak mencakup format, dimensi, atau mipmap lain. |

Analisis: [senran_field_gap_bc1_payload_match_findings.md](../analysis/reports/senran_field_gap_bc1_payload_match_findings.md). Laporan mentah: [senran_field_gap_bc1_payload_match_audit.txt](../analysis/reports/senran_field_gap_bc1_payload_match_audit.txt).

| 36 | Eksekusi pencocokan gap 32 KiB dengan payload DDS | Selesai untuk subset payload tepat 32 KiB; investigasi gap berlanjut | 96 CAT Field dipindai; 6.648 kandidat DDS diperiksa; 96 gap diparsing; 85 memenuhi syarat; 139 hash irisan dibandingkan dengan 214 payload tepat 32 KiB (89 hash unik). Tidak ada kecocokan SHA-256. Laporan hanya mencatat BC1/DXT1, sehingga dukungan model format lain belum terkonfirmasi dalam hasil aktual. |

Temuan: [senran_field_gap_32k_all_format_payload_match_findings.md](../analysis/reports/senran_field_gap_32k_all_format_payload_match_findings.md). Laporan mentah: [senran_field_gap_32k_all_format_payload_match_audit.txt](../analysis/reports/senran_field_gap_32k_all_format_payload_match_audit.txt).

| 37 | Persiapan pencocokan sliding-window payload 32 KiB | Skrip dan rencana tersedia; menunggu self-test dan pemindaian lokal | Jendela 32 KiB di dalam payload tervalidasi berukuran minimal 32 KiB akan di-hash setiap 4 KiB, lalu dibandingkan dengan slot gap. Self-test diperluas untuk menguji deteksi offset +4 KiB dan penolakan payload yang melampaui kandidat header berikutnya; belum dijalankan. Metode tidak mencakup seluruh offset byte atau fragmen lebih pendek dari 32 KiB. |

Skrip: [senran_field_gap_32k_sliding_payload_match_audit.py](../scripts/senran_field_gap_32k_sliding_payload_match_audit.py). Rencana: [senran_field_gap_32k_sliding_payload_match_plan.md](../analysis/reports/senran_field_gap_32k_sliding_payload_match_plan.md).


| 38 | Eksekusi pencocokan sliding-window payload 32 KiB | Selesai untuk cakupan langkah 4 KiB; identifikasi gap berlanjut | 96 CAT, 85 gap eligible, 139 hash irisan unik, 5.597 payload tervalidasi minimal 32 KiB, 884.260 jendela, 502.991 hash jendela unik. Format mencakup BC1, BC2, BC3, DX10 extended-header, dan RGB24. Tidak ada kecocokan SHA-256; tidak menguji semua offset byte atau fragmen lebih pendek dari 32 KiB. |

Temuan: [senran_field_gap_32k_sliding_payload_match_findings.md](../analysis/reports/senran_field_gap_32k_sliding_payload_match_findings.md). Laporan mentah: [senran_field_gap_32k_sliding_payload_match_audit.txt](../analysis/reports/senran_field_gap_32k_sliding_payload_match_audit.txt).

## Pembaruan 2026-11-29

- 96 gap besar teridentifikasi sebagai cubemap; container CAT, tekstur DDS/GNF, tmd0, material, skeleton, dan animasi tmo1 terbaca.
- Viewer NRO berjalan di Switch (stage bertekstur, air bergerak); karakter beranimasi pada build 0.4.0.
- Arsip OBJ di `obj/archives/` dihapus pada 2026-11-29 karena berisi geometri game (aset proprietary) di repo publik; OBJ kini dibuat ulang kapan saja dengan `analysis/scripts/senran_tmd0_to_obj.py` dari file tmd0 milik pengguna.
