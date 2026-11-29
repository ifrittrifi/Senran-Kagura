# Roadmap Porting — SENRAN KAGURA Burst Re:Newal ke Nintendo Switch

Dokumen ini menjadi urutan kerja utama dari analisis aset sampai pengujian gameplay. Status hanya berubah setelah bukti teknis tersedia.

## Ringkasan posisi

<badge color="warning">TAHAP 2 — BERLANGSUNG</badge>

**Fokus saat ini:** analisis dan validasi format aset, terutama investigasi 96 gap besar pada file CAT di direktori Field.

### Status proyek

- ![BERLANGSUNG](../assets/status-berlangsung-kuning.svg) **Sedang dikerjakan** — analisis payload dan struktur 96 gap besar; menyiapkan pencocokan slot 32 KiB dengan payload DDS lintas format.
- ![SELESAI](../assets/status-selesai-teks.svg) **Sudah diselesaikan** — inventaris GameData, ekspor geometri Block 4–5, pemeriksaan topologi awal, pengarsipan tiga ZIP OBJ, pemindaian 96 CAT Field, audit fingerprint, analisis pola ukuran, dan uji pencocokan slot dengan payload BC1 terbatas.
- ![BELUM DIKERJAKAN](../assets/status-belum-dikerjakan.svg) — konversi aset untuk runtime Switch, implementasi runtime/engine, build NRO, pengujian boot, dan gameplay.
- ![DITUNDA](../assets/status-ditunda-putih.svg) **Ditunda** — digunakan hanya untuk pekerjaan yang secara eksplisit dihentikan sementara; saat ini belum ada tahap utama yang diberi status ini.
- ![GAGAL](../assets/status-gagal.svg) **Gagal** — belum ada kegagalan teknis yang terkonfirmasi pada tahap utama.

### Legenda status

| Label | Arti |
|---|---|
| ![SELESAI](../assets/status-selesai-teks.svg) | Berhasil sesuai cakupan dan bukti yang tercatat. |
| ![GAGAL](../assets/status-gagal.svg) | Pengujian gagal dan hasilnya telah diverifikasi. |
| ![BERLANGSUNG](../assets/status-berlangsung-kuning.svg) | Sedang dikerjakan atau baru selesai sebagian. |
| ![DITUNDA](../assets/status-ditunda-putih.svg) | Pernah direncanakan/dimulai, tetapi dihentikan sementara. |
| ![BELUM DIKERJAKAN](../assets/status-belum-dikerjakan.svg) | Belum dikerjakan; tidak memakai label warna. |

### Capaian penting

- **Geometri:** Block 4 dan Block 5 berhasil diekspor ke OBJ; pemeriksaan indeks awal tidak menemukan indeks di luar rentang.
- **Arsip:** seluruh keluaran OBJ tersimpan dalam tiga ZIP di `obj/archives/`; arsip diuji dan checksum dicatat.
- **Field CAT:** 96 file dipindai tanpa error; ditemukan 6.648 kandidat DDS tervalidasi dan 3.078 identifier unik pada 497 gap ber-identifier.
- **Gap DDS:** audit RGB24 menyisakan 96 gap besar; analisis lima subrentang dan fingerprint telah dilakukan.
- **Pencocokan payload:** audit terbatas terhadap payload BC1 256×256 satu mip tidak menemukan kecocokan persis. Cakupan ini belum menutup kemungkinan format, ukuran, atau pola kecocokan lain.

### Batas kemajuan saat ini

Hasil yang tersedia masih berupa analisis dan diagnostik aset. Parser format lengkap, pipeline konversi aset siap-runtime, integrasi engine, build NRO, boot game, dan pengujian gameplay belum dibuktikan. Karena itu proyek belum dapat dinyatakan sebagai port yang sudah berjalan di Nintendo Switch.

## Tahap yang telah dilalui

<table>
<thead><tr><th>No.</th><th>Tahap</th><th>Status</th><th>Hasil / bukti</th></tr></thead>
<tbody>
<tr><td rowspan="2">1</td><td rowspan="2">Identifikasi instalasi PC dan struktur GameData</td><td align="center" valign="middle"><img src="../assets/status-berlangsung-kuning.svg" alt="BERLANGSUNG"></td><td rowspan="2">Selesai sebagian: laporan inspeksi struktur dan inventaris GameData tersedia.</td></tr>
<tr><td><sub><small>Inventaris instalasi dan struktur GameData telah dibuat; pemeriksaan lanjutan masih berjalan.</small></sub></td></tr>
<tr><td rowspan="2">2</td><td rowspan="2">Pembacaan container CAT dan pemetaan TMD</td><td align="center" valign="middle"><img src="../assets/status-berlangsung-kuning.svg" alt="BERLANGSUNG"></td><td rowspan="2">Selesai sebagian: peta TMD tahap 1–3, tabel section, offset dan batas blok tersedia.</td></tr>
<tr><td><sub><small>Pemetaan CAT/TMD tahap 1–3 tersedia; cakupan format belum menyeluruh.</small></sub></td></tr>
<tr><td rowspan="2">3</td><td rowspan="2">Validasi blok dan geometri awal</td><td align="center" valign="middle"><img src="../assets/status-berlangsung-kuning.svg" alt="BERLANGSUNG"></td><td rowspan="2">Sebagian validasi berhasil: Block 3 divalidasi; geometri Block 4–5 diekspor ke OBJ.</td></tr>
<tr><td><sub><small>Block 3–5 telah diperiksa sebagian; validasi geometri lintas sampel masih berjalan.</small></sub></td></tr>
<tr><td rowspan="2">4</td><td rowspan="2">Pemeriksaan vertex dan topologi</td><td align="center" valign="middle"><img src="../assets/status-selesai-teks.svg" alt="SELESAI"></td><td rowspan="2">Diagnostik awal berhasil: kandidat stride 28 byte, pemeriksaan indeks, seam, komponen, dan topologi tersedia.</td></tr>
<tr><td><sub><small>Pemeriksaan stride, indeks, komponen, dan topologi awal sudah terdokumentasi.</small></sub></td></tr>
<tr><td rowspan="2">5</td><td rowspan="2">Inventaris GameData</td><td align="center" valign="middle"><img src="../assets/status-selesai-teks.svg" alt="SELESAI"></td><td rowspan="2">Pemindaian berhasil; inventaris ekstensi dan ukuran file tersedia.</td></tr>
<tr><td><sub><small>Inventaris ekstensi dan ukuran GameData telah selesai dipindai.</small></sub></td></tr>
<tr><td rowspan="2">6</td><td rowspan="2">Ekspor UV diagnostik Block 4–5</td><td align="center" valign="middle"><img src="../assets/status-berlangsung-kuning.svg" alt="BERLANGSUNG"></td><td rowspan="2">Ekspor berhasil: empat OBJ dibuat dan indeks di luar rentang berjumlah 0; validasi format masih berlangsung.</td></tr>
<tr><td><sub><small>Empat OBJ UV diagnostik sudah diekspor; interpretasi UV dan validasi format belum final.</small></sub></td></tr>
<tr><td rowspan="2">7</td><td rowspan="2">Konsolidasi arsip OBJ lama</td><td align="center" valign="middle"><img src="../assets/status-selesai-teks.svg" alt="SELESAI"></td><td rowspan="2">Selesai: dua ZIP ekspor OBJ tersimpan di <code>obj/archives/</code>, lolos uji ZIP, dan memiliki checksum SHA-256.</td></tr>
<tr><td><sub><small>Arsip OBJ lama telah dikonsolidasikan, diuji, dan diberi checksum.</small></sub></td></tr>
<tr><td rowspan="2">8</td><td rowspan="2">Pengarsipan empat OBJ UV diagnostik</td><td align="center" valign="middle"><img src="../assets/status-selesai-teks.svg" alt="SELESAI"></td><td rowspan="2">Selesai: empat OBJ dan laporan skrip dikemas dalam <code>obj/archives/bg00_block4_5_uv_diagnostics.zip</code>; ZIP diuji, daftar isi diverifikasi, ekstraksi dibandingkan byte demi byte, SHA-256 tercatat, lalu file lepas dihapus.</td></tr>
<tr><td><sub><small>Empat OBJ UV diagnostik telah diarsipkan dan diverifikasi; file lepas dibersihkan.</small></sub></td></tr>
<tr><td rowspan="2">9</td><td rowspan="2">Statistik atribut Block 4–5</td><td align="center" valign="middle"><img src="../assets/status-selesai-teks.svg" alt="SELESAI"></td><td rowspan="2">Diagnostik selesai: skrip read-only dijalankan; laporan <code>analysis/reports/bg00_attribute_stats.txt</code> diarsipkan; offset +0x18 menjadi kandidat UV paling konsisten, sedangkan field lain belum final.</td></tr>
<tr><td><sub><small>Statistik atribut Block 4–5 tersedia; interpretasi UV masih berupa kandidat.</small></sub></td></tr>
<tr><td rowspan="2">10</td><td rowspan="2">Probe metadata pada 15 ruang tambahan DDS</td><td align="center" valign="middle"><img src="../assets/status-selesai-teks.svg" alt="SELESAI"></td><td rowspan="2">Inspeksi selesai: laporan lengkap diarsipkan; ditemukan nama material/tekstur dan flag blend ASCII di dalam gap, tanpa overlap payload terhitung.</td></tr>
<tr><td><sub><small>Audit 15 gap DDS selesai; identifier dan flag blend telah dicatat.</small></sub></td></tr>
<tr><td rowspan="2">11</td><td rowspan="2">Audit struktur string dan byte gap DDS</td><td align="center" valign="middle"><img src="../assets/status-selesai-teks.svg" alt="SELESAI"></td><td rowspan="2">Analisis selesai: 70 identifier unik dihitung; posisi string dan rentang byte non-zero dipetakan. Semantik field biner belum diketahui.</td></tr>
<tr><td><sub><small>Identifier, posisi string, dan rentang byte gap telah dipetakan; semantik biner belum diketahui.</small></sub></td></tr>
<tr><td rowspan="2">12</td><td rowspan="2">Pemindaian metadata material lintas CAT Field</td><td align="center" valign="middle"><img src="../assets/status-selesai-teks.svg" alt="SELESAI"></td><td rowspan="2">Pemindaian selesai untuk cakupan scanner: 96 CAT tanpa error; 6.648 kandidat DDS tervalidasi, 497 gap ber-identifier, 3.078 identifier unik. Audit lanjutan merinci 106 transisi: 96 gap besar dan 10 format/resource belum didukung. Laporan dan analisis hash diarsipkan.</td></tr>
<tr><td><sub><small>Pemindaian 96 CAT Field selesai tanpa error; audit metadata dan hash telah diarsipkan.</small></sub></td></tr>
</tbody>
</table>

## Tahap berikutnya sampai gameplay

<table>
<thead><tr><th>No.</th><th>Tahap</th><th>Status</th><th>Kriteria selesai</th></tr></thead>
<tbody>
<tr><td rowspan="2">13</td><td rowspan="2">Validasi format aset lintas sampel</td><td align="center" valign="middle"><img src="../assets/status-berlangsung-kuning.svg" alt="BERLANGSUNG"></td><td rowspan="2">Struktur CAT/TMD, geometri, UV, tekstur, material, skeleton, animasi, dan referensi tekstur dipahami serta tervalidasi pada beberapa aset.</td></tr>
<tr><td><sub><small>Analisis geometri, UV, dan DDS telah berjalan; validasi material, skeleton, animasi, dan relasi ant aset masih diperlukan.</small></sub></td></tr>
<tr><td rowspan="2">14</td><td rowspan="2">Pemetaan dan ekstraksi aset lengkap</td><td align="center" valign="middle"><img src="../assets/status-belum-dikerjakan.svg" alt="BELUM DIKERJAKAN"></td><td rowspan="2">Pipeline dapat mengekstrak model, tekstur, material, audio, UI, animasi, dan data level yang diperlukan tanpa merusak sumber.</td></tr>
<tr><td><sub><small>Belum dimulai: siapkan pipeline ekstraksi setelah struktur format utama tervalidasi.</small></sub></td></tr>
<tr><td rowspan="2">15</td><td rowspan="2">Konverter aset ke format runtime Switch</td><td align="center" valign="middle"><img src="../assets/status-belum-dikerjakan.svg" alt="BELUM DIKERJAKAN"></td><td rowspan="2">Model, tekstur, material, skeleton, animasi, dan level dikonversi; hasil dapat dibuka dan diperiksa di tool target.</td></tr>
<tr><td><sub><small>Belum dimulai: tentukan format perantara dan konversi aset untuk runtime Switch.</small></sub></td></tr>
<tr><td rowspan="2">16</td><td rowspan="2">Pemilihan dan implementasi runtime/engine</td><td align="center" valign="middle"><img src="../assets/status-belum-dikerjakan.svg" alt="BELUM DIKERJAKAN"></td><td rowspan="2">Arsitektur runtime ditetapkan; renderer, filesystem, input, audio, threading, dan resource lifecycle berjalan di Switch.</td></tr>
<tr><td><sub><small>Belum dimulai: pilih engine/runtime dan implementasikan subsistem inti Switch.</small></sub></td></tr>
<tr><td rowspan="2">17</td><td rowspan="2">Integrasi aset dan sistem game</td><td align="center" valign="middle"><img src="../assets/status-belum-dikerjakan.svg" alt="BELUM DIKERJAKAN"></td><td rowspan="2">Aset hasil konversi terhubung dengan scene, karakter, kamera, UI, animasi, audio, dan sistem gameplay.</td></tr>
<tr><td><sub><small>Belum dimulai: integrasikan aset, scene, karakter, kamera, UI, animasi, dan audio.</small></sub></td></tr>
<tr><td rowspan="2">18</td><td rowspan="2">Build awal Nintendo Switch (.nro)</td><td align="center" valign="middle"><img src="../assets/status-belum-dikerjakan.svg" alt="BELUM DIKERJAKAN"></td><td rowspan="2">Build reproducible berhasil, aplikasi dapat diluncurkan, log dan crash ditangani.</td></tr>
<tr><td><sub><small>Belum dimulai: target build NRO yang dapat diluncurkan dan direproduksi.</small></sub></td></tr>
<tr><td rowspan="2">19</td><td rowspan="2">Pengujian boot dan menu</td><td align="center" valign="middle"><img src="../assets/status-belum-dikerjakan.svg" alt="BELUM DIKERJAKAN"></td><td rowspan="2">Game melewati startup, memuat data, menampilkan menu, menerima input, dan tidak crash pada alur awal.</td></tr>
<tr><td><sub><small>Belum dimulai: uji startup, pemuatan data, menu, input, dan stabilitas awal.</small></sub></td></tr>
<tr><td rowspan="2">20</td><td rowspan="2">Pengujian pemuatan level dan karakter</td><td align="center" valign="middle"><img src="../assets/status-belum-dikerjakan.svg" alt="BELUM DIKERJAKAN"></td><td rowspan="2">Level target, karakter, model, tekstur, animasi, kamera, dan audio tampil serta bekerja benar.</td></tr>
<tr><td><sub><small>Belum dimulai: uji pemuatan level, karakter, model, tekstur, animasi, dan audio.</small></sub></td></tr>
<tr><td rowspan="2">21</td><td rowspan="2">Pengujian gameplay</td><td align="center" valign="middle"><img src="../assets/status-belum-dikerjakan.svg" alt="BELUM DIKERJAKAN"></td><td rowspan="2">Pemain dapat memulai stage, bergerak, menyerang, menerima damage, menggunakan UI, menyelesaikan atau gagal stage, dan kembali ke menu tanpa crash.</td></tr>
<tr><td><sub><small>Belum dimulai: uji alur stage dan mekanika gameplay dari awal sampai akhir.</small></sub></td></tr>
<tr><td rowspan="2">22</td><td rowspan="2">Optimasi dan stabilisasi</td><td align="center" valign="middle"><img src="../assets/status-belum-dikerjakan.svg" alt="BELUM DIKERJAKAN"></td><td rowspan="2">Frame pacing, memori, loading, shader, audio, dan stabilitas memenuhi target yang ditetapkan pada perangkat Switch.</td></tr>
<tr><td><sub><small>Belum dimulai: ukur dan optimalkan performa, memori, loading, dan stabilitas.</small></sub></td></tr>
<tr><td rowspan="2">23</td><td rowspan="2">Uji regresi dan rilis kandidat</td><td align="center" valign="middle"><img src="../assets/status-belum-dikerjakan.svg" alt="BELUM DIKERJAKAN"></td><td rowspan="2">Area utama diuji ulang; bug blocker ditutup; build dan catatan kompatibilitas terdokumentasi.</td></tr>
<tr><td><sub><small>Belum dimulai: jalankan regresi menyeluruh dan siapkan kandidat rilis.</small></sub></td></tr>
</tbody>
</table>

## Prioritas pekerjaan langsung

### ![BERLANGSUNG](../assets/status-berlangsung-kuning.svg) Sedang dikerjakan

Telaah 96 gap berukuran di atas batas inspeksi dan 10 kasus format/resource yang belum didukung. Audit rinci telah menghasilkan laporan, tetapi isi rentang tersebut belum dipastikan sebagai metadata atau payload tekstur.

### ![BERLANGSUNG](../assets/status-berlangsung-kuning.svg) Prioritas lanjutan

Korelasikan identifier material dengan payload DDS dan mesh/area; validasi format/mipmap yang belum didukung; inspeksi empat OBJ UV diagnostik bersama tekstur yang cocok; lalu validasi atribut vertex dan UV pada aset tambahan.

Setelah format aset lebih dipahami, lanjutkan identifikasi model karakter/kostum, skeleton, animasi, dan data level; susun parser yang dapat diuji ulang; kemudian tentukan format perantara dan target runtime Switch. Vertical slice baru dimulai setelah prasyarat aset dan runtime cukup jelas.

## Hasil perbandingan DDS lintas pasangan CAT

Dua pasangan tambahan menunjukkan kecocokan penuh: bg51/bg67 (103/103 header, payload, dan gap) serta bg52/bg68 (90/90). bg11/bg73 memiliki 79 payload identik dalam dua blok urutan dengan tiga kandidat tambahan pada bg73. bg69/bg_int_A memiliki 55 payload identik yang tersebar, sedangkan bg70/bg_int_B memiliki 100; kedua pasangan terakhir memiliki komposisi kandidat yang berbeda dan belum boleh dianggap duplikat. Laporan: [senran_cat_pair_dds_compare_secondary.txt](../analysis/reports/senran_cat_pair_dds_compare_secondary.txt). Perbandingan keluarga bg57 telah diselesaikan; hasil dan rincian reuse parsial tersedia pada laporan khusus keluarga bg57.

## Definisi milestone

- **Asset milestone:** satu level dapat diekstrak dan seluruh aset visual penting dapat dikonversi.
- **Runtime milestone:** aplikasi NRO dapat diluncurkan dan merender scene uji di Switch.
- **Playable milestone:** satu stage dapat dimainkan dari awal sampai akhir.
- **Gameplay milestone:** alur permainan inti berjalan dengan input, animasi, collision, UI, audio, kemenangan/kekalahan.
- **Compatibility milestone:** beberapa stage dan alur utama stabil serta teruji.

## Risiko dan ketergantungan

- Format proprietary belum seluruhnya dipahami; jangan mengasumsikan layout dari satu aset berlaku universal.
- Aset PC mungkin membutuhkan konversi endian, format tekstur, kompresi, shader, skeleton, dan animasi.
- Empat OBJ UV diagnostik belum diperiksa visual dengan tekstur.
- Ketersediaan source/runtime game yang dapat dipakai ulang belum dipastikan.
- Build NRO saja tidak membuktikan game sudah terport; integrasi sistem dan gameplay tetap diperlukan.
- Pengujian akhir membutuhkan perangkat Nintendo Switch yang sesuai dan lingkungan homebrew yang sah.


## Hasil lintas CAT Field terbaru

Pemindaian lokal read-only mencakup 96/96 CAT tanpa error, menghasilkan 6.648 kandidat DDS tervalidasi, 497 gap ber-identifier, dan 3.078 identifier unik. Audit lanjutan merinci 106 transisi: 96 gap besar, 10 format/resource belum didukung, dan 0 overlap. Laporan lengkap berada di [senran_field_material_texture_audit.txt](../analysis/reports/senran_field_material_texture_audit.txt). Audit hash menghasilkan 431 hash unik untuk 497 gap; 48 kelompok hash berulang, 36 di antaranya lintas file. Ini memperkuat hipotesis metadata/material yang digunakan ulang, tetapi belum memetakan nama ke DDS atau mesh. Rincian kelompok dan offset tersedia di [audit reuse metadata lintas CAT](../analysis/reports/senran_field_material_reuse_audit.md) dan [analisis keselarasan offset](../analysis/reports/senran_cat_pair_offset_alignment.md). Script [pembanding header/payload DDS antar-CAT](../analysis/scripts/senran_cat_pair_dds_compare.py) sudah tersedia untuk validasi lokal. Tahap selanjutnya adalah menginvestigasi 96 gap besar dan 10 kasus format/resource yang belum didukung berdasarkan laporan audit rinci.

## Hasil perbandingan keluarga bg57

Tiga pasangan bg57 telah diuji tanpa error pada empat CAT. Hasilnya: bg57/bg57_00 memiliki 48 payload identik terselaraskan (56↔55 payload valid); bg57/bg57_01 memiliki 23 (56↔36); bg57/bg58 memiliki 30 (56↔40). Jumlah kandidat dan blok urutan berbeda pada setiap pasangan, sehingga ini adalah reuse parsial, bukan duplikasi file penuh. Laporan: [senran_cat_pair_dds_compare_bg57_family.txt](../analysis/reports/senran_cat_pair_dds_compare_bg57_family.txt).

## Prioritas analisis setelah keluarga bg57

1. ![SELESAI](../assets/status-selesai-teks.svg) Audit rinci sudah dijalankan dan diarsipkan; hasil aktualnya 106 transisi: 96 gap di atas batas 65.536 byte, 10 format/resource belum didukung, dan 0 overlap.
2. ![SELESAI](../assets/status-selesai-teks.svg) Validasi ulang hitungan RGB24 pada 10 kasus sebelumnya unsupported: rerun menghasilkan 0 unsupported dan 0 overlap. ![BERLANGSUNG](../assets/status-berlangsung-kuning.svg) Teliti 96 gap besar yang masih melebihi batas inspeksi; jangan menganggap gap besar sebagai metadata.
3. ![BERLANGSUNG](../assets/status-berlangsung-kuning.svg) Korelasikan identifier material dengan payload DDS dan mesh/area serta perluas validasi format/mipmap.
4. ![BERLANGSUNG](../assets/status-berlangsung-kuning.svg) Lanjutkan ke direktori model karakter/kostum setelah inventaris path dan format tersedia. Hasil Field bukan bukti reuse kostum karakter.

## Alat audit gap DDS yang dilewati

Skrip [senran_field_skipped_dds_gap_audit.py](../analysis/scripts/senran_field_skipped_dds_gap_audit.py) kini tersedia untuk menghasilkan daftar rinci kasus yang sebelumnya dilewati scanner Field. Skrip mengelompokkan format/resource yang belum didukung, overlap hasil hitung terhadap kandidat berikutnya, dan gap di atas batas ukuran. Pada format tak didukung, batas akhir payload tidak diketahui sehingga laporan hanya menyebut rentang unresolved. Pemindaian lokal telah dijalankan dan hasilnya tersedia pada laporan audit aktual; klasifikasi baru menghasilkan 106 transisi, bukan angka lama 117.


## Status audit gap DDS Field

Audit ulang setelah penambahan dukungan RGB24 telah diverifikasi: 96 CAT, 0 error, 6.648 kandidat DDS tervalidasi, 96 gap besar, 0 unsupported, dan 0 overlap. Sepuluh kasus sebelumnya tidak lagi diklasifikasikan unsupported. 96 gap besar tetap menjadi pekerjaan aktif. Laporan: [audit RGB24 terbaru](../analysis/reports/senran_field_skipped_dds_gap_audit_rgb24.txt); [fingerprint](../analysis/reports/senran_field_gap_byte_fingerprint_audit.txt).


## Temuan fingerprint dan fokus audit berikutnya

Laporan fingerprint memeriksa 106 rentang tanpa read error dan menemukan 25 kelompok hash berulang. Sepuluh kasus unsupported sebelumnya cocok persis dengan payload RGB24 packed berdasarkan dimensi/mip: empat × 768 byte, empat × 196.608 byte, dan dua × 1.044.480 byte. Rerun audit telah memverifikasi klasifikasi RGB24: 0 unsupported, 0 overlap, dan 96 gap besar yang tersisa. Fokus aktif berikutnya adalah analisis 96 gap tersebut. Detail: [laporan fingerprint](../analysis/reports/senran_field_gap_byte_fingerprint_audit.txt) dan [analisis](../analysis/reports/senran_field_gap_byte_fingerprint_findings.md).


Laporan rerun: [senran_field_skipped_dds_gap_audit_rgb24.txt](../analysis/reports/senran_field_skipped_dds_gap_audit_rgb24.txt).


## Temuan pola ukuran 96 gap besar

Analisis metadata laporan menunjukkan 92 dari 96 gap memiliki ukuran tepat 5× estimasi payload kandidat BC1 sebelumnya (82 × 163.840 byte, 9 × 655.360 byte, dan 1 × 218.520 byte). Empat lainnya mendekati rasio tersebut. Pola ini menjadi petunjuk investigasi, bukan bukti bahwa setiap gap terdiri dari lima tekstur atau salinan payload. Prioritas aktif berikutnya adalah menguji subrentang dan fingerprint, sambil mempertahankan label BERLANGSUNG kuning cerah untuk pekerjaan yang belum selesai. Detail: [analisis pola ukuran](../analysis/reports/senran_field_gap_size_pattern_analysis.md).


## Tahap aktif: fingerprint lima subrentang pada 96 gap

## Hasil: fingerprint lima subrentang pada 96 gap

![BERLANGSUNG](../assets/status-berlangsung-kuning.svg) Audit selesai dijalankan dan hasilnya diarsipkan. Temuan utama: 12 gap pada keluarga `bg70`/`bg_int_B` memiliki slot 4 dan 5 identik; reuse hash lintas file juga terlihat pada `bg17`, `bg71`/`bg_int_C`, dan pasangan CAT lain. Tahap berikutnya memvalidasi apakah batas lima irisan berkorespondensi dengan ukuran payload dari header DDS. Status riset tetap berlangsung karena arti struktur belum terkonfirmasi. [Analisis hasil](../analysis/reports/senran_field_gap_fiveway_subrange_hash_findings.md).


![BERLANGSUNG](../assets/status-berlangsung-kuning.svg) Skrip [senran_field_gap_fiveway_subrange_hash_audit.py](../analysis/scripts/senran_field_gap_fiveway_subrange_hash_audit.py) siap dijalankan untuk menguji lima jendela berukuran sama pada setiap gap. Sisa byte pada empat pengecualian diperiksa sebagai tail terpisah. Pembagian ini hanya alat analisis, bukan asumsi batas tekstur. Status tetap berlangsung sampai hasil aktual diperiksa.


## Perluasan pencocokan slot gap dengan payload DDS 32 KiB lintas format

![BERLANGSUNG](../assets/status-berlangsung-kuning.svg) Skrip lanjutan disiapkan untuk mencocokkan slot gap 32 KiB dengan payload 32 KiB dari BC1–BC5, BC7 Texture2D satu elemen, dan RGB24 tightly packed. Hanya payload dengan batas yang tervalidasi akan dibandingkan. Belum dijalankan pada CAT lokal; jangan menyimpulkan hasil sebelum laporan diterima. Batas: belum menguji payload berukuran lain atau kecocokan parsial. [Rencana audit](../analysis/reports/senran_field_gap_32k_all_format_payload_match_plan.md).

## Audit pencocokan slot gap dengan payload DDS BC1 — selesai

![SELESAI](../assets/status-selesai-teks.svg) Audit lokal selesai pada 96 Field CAT tanpa error. Sebanyak 85 gap memenuhi syarat; 139 hash irisan dibandingkan dengan 82 hash payload BC1/DXT1 256×256 satu mip. Tidak ditemukan kecocokan persis. Ini menutup pengujian subset tersebut, bukan menyelesaikan identifikasi 96 gap; interpretasi gap secara keseluruhan tetap berlangsung. [Analisis hasil](../analysis/reports/senran_field_gap_bc1_payload_match_findings.md) · [laporan mentah](../analysis/reports/senran_field_gap_bc1_payload_match_audit.txt).

## Audit pencocokan slot gap 32 KiB terhadap payload DDS — hasil diterima

![SELESAI](../assets/status-selesai-teks.svg) Pengujian pencocokan persis untuk subset payload tepat 32 KiB telah selesai: 96 CAT Field, 6.648 kandidat DDS, 96 gap, 85 gap yang memenuhi syarat, 139 hash irisan gap unik, dan 214 payload tepat 32 KiB (89 hash payload unik). Tidak ditemukan kecocokan SHA-256. Laporan hanya mencatat payload BC1/DXT1, walaupun model skrip mencakup format lain; cakupan lintas format aktual belum terbukti. Hasil ini menutup percobaan hash persis 32 KiB yang dilaporkan, bukan identifikasi gap secara keseluruhan. Gap masih menjadi fokus penelitian berlangsung. [Temuan](../analysis/reports/senran_field_gap_32k_all_format_payload_match_findings.md) · [laporan mentah](../analysis/reports/senran_field_gap_32k_all_format_payload_match_audit.txt).

## Tahap berikutnya — sliding-window payload 32 KiB

![BERLANGSUNG](../assets/status-berlangsung-kuning.svg) Setelah audit exact-size tidak menemukan kecocokan dan hanya mencatat payload BC1/DXT1, skrip lanjutan disiapkan untuk mencari slot gap di dalam payload tervalidasi berukuran minimal 32 KiB. Jendela 32 KiB diperiksa setiap 4 KiB. Pengujian belum dijalankan pada CAT lokal; cakupan format aktual dan hasilnya masih menunggu laporan. Batas: tidak menguji semua offset byte atau fragmen lebih pendek dari 32 KiB. [Rencana](../analysis/reports/senran_field_gap_32k_sliding_payload_match_plan.md).


## Pemeriksaan skrip tahap sliding-window 32 KiB

![BERLANGSUNG](../assets/status-berlangsung-kuning.svg) Logika skrip telah ditinjau dan self-test diperluas untuk menguji deteksi jendela +4 KiB serta penolakan payload yang melampaui kandidat DDS berikutnya. Self-test dan pemindaian CAT lokal belum dijalankan; hasil belum boleh dinyatakan selesai. Langkah 4 KiB tidak mencakup seluruh kemungkinan offset byte. [Skrip](../analysis/scripts/senran_field_gap_32k_sliding_payload_match_audit.py) · [rencana](../analysis/reports/senran_field_gap_32k_sliding_payload_match_plan.md).


## Hasil audit sliding-window payload 32 KiB

![SELESAI](../assets/status-selesai-teks.svg) Eksekusi exact-match sliding-window selesai untuk cakupan yang diuji: 96 CAT Field, 85 gap eligible, 139 hash irisan unik, 5.597 payload tervalidasi minimal 32 KiB, dan 884.260 jendela pada langkah 4 KiB. Tidak ada kecocokan SHA-256. Format aktual meliputi BC1, BC2, BC3, DX10 extended-header, dan RGB24. Batas metode: offset yang tidak sejajar 4 KiB dan fragmen di bawah 32 KiB belum diuji. **Identifikasi 96 gap tetap BERLANGSUNG**, bukan selesai. [Temuan](../analysis/reports/senran_field_gap_32k_sliding_payload_match_findings.md) · [laporan](../analysis/reports/senran_field_gap_32k_sliding_payload_match_audit.txt).

## Verifikasi hipotesis cubemap untuk 96 gap

![BERLANGSUNG](../assets/status-berlangsung-kuning.svg) Ukuran 96 gap cocok persis dengan 5 face tambahan cubemap DDS (`dwCaps2` belum pernah dibaca scanner). Skrip [senran_field_cubemap_gap_verify.py](../analysis/scripts/senran_field_cubemap_gap_verify.py) memverifikasi `dwCaps2`, menghitung ulang seluruh gap, hash per face, dan mendump header CAT untuk memulai spesifikasi container (no. 7). Menunggu eksekusi lokal. [Rencana](../analysis/reports/senran_field_cubemap_gap_hypothesis_plan.md).

## Hasil: 96 gap besar = cubemap DDS — SELESAI

![SELESAI](../assets/status-selesai-teks.svg) 96/96 region resolved; 300 cubemap (`dwCaps2` 0xFE00); tidak ada gap > 64 KiB tersisa. [Laporan](../analysis/reports/senran_field_cubemap_gap_verify.txt).

## Spesifikasi container CAT (no. 7)

![BERLANGSUNG](../assets/status-berlangsung-kuning.svg) Tabel offset/size bersarang teridentifikasi dari header (lihat RESEARCH_STATUS). Alat [senran_cat_container_tree.py](../analysis/scripts/senran_cat_container_tree.py) siap dijalankan pada GameData/Model.

## Kebutuhan build final: cheat terpisah

Build final wajib punya cheat yang **masing-masing bisa dinyalakan sendiri** (bukan satu cheat gabungan), diatur dari file konfigurasi di SD. Minimal:
- buka semua stage/misi;
- buka semua karakter;
- buka semua kostum;
- buka fitur lain yang terkunci (aksesori, galeri/ilustrasi, musik, dan sejenisnya), masing-masing terpisah;
- ultimate skill tanpa batas (gauge tidak berkurang).

Cheat diterapkan oleh game sendiri saat berjalan, tidak dengan mengedit file save.

Setiap cheat bisa diaktifkan/dimatikan lewat `config.ini` di SD, bagian `[cheats]`, satu kunci per cheat dengan nilai `true`/`false`, contoh:

```ini
[cheats]
unlock_all_stages = false
unlock_all_characters = false
unlock_all_costumes = false
unlock_all_accessories = false
unlock_gallery = false
unlimited_ultimate = false
playable_enemies = false
```

`playable_enemies` (opsional, dikerjakan setelah gameplay pemain stabil): musuh (`Model/Zako`, `Model/Boss`) dapat dipilih sebagai karakter pemain dengan memetakan animasi `Motion/Zako`/`Motion/Boss` ke kontrol pemain. Set gerakan musuh lebih sedikit daripada pemain, sehingga sebagian tombol mungkin tidak punya aksi.
