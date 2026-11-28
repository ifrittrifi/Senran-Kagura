# Analisis Keselarasan Offset pada Gap DDS Identik Lintas CAT

## Sumber dan metode

Analisis ini menggunakan metadata dari [laporan pemindaian 96 CAT](senran_field_material_texture_audit.txt) dan hash gap yang telah dihitung scanner. Tidak ada CAT yang dibaca ulang atau diubah dalam tahap analisis laporan ini.

Untuk setiap gap yang SHA-256-nya identik lintas CAT, offset kandidat DDS sebelum gap dibandingkan dengan offset di CAT pasangannya. Offset kandidat DDS sesudah gap juga diperiksa. Delta didefinisikan sebagai:

`offset_file_kedua - offset_file_pertama`

## Ringkasan pasangan

| Pasangan CAT | Gap identik lintas file | Pola delta offset |
|---|---:|---|
| bg71.cat ↔ bg_int_C.cat | 7 | 0 untuk seluruh 7 gap; offset DDS sebelum dan sesudah sama persis |
| bg72.cat ↔ bg_int_D.cat | 4 | 0 untuk seluruh 4 gap; offset DDS sebelum dan sesudah sama persis |
| bg11.cat ↔ bg73.cat | 10 | +0x47500 untuk 2 gap; +0x49100 untuk 8 gap |
| bg51.cat ↔ bg67.cat | 4 | -0x200 untuk seluruh 4 gap |
| bg52.cat ↔ bg68.cat | 4 | -0x600 untuk seluruh 4 gap |
| bg57.cat ↔ bg57_00.cat | 4 | +0x76700 untuk seluruh 4 gap yang dibagi pasangan ini |
| bg57 family: bg57, bg57_00, bg57_01, bg58 | 3 gap hadir pada keempat file | Setiap file memiliki delta posisi konsisten terhadap pasangan lainnya; lihat tabel detail |
| bg69.cat ↔ bg_int_A.cat | 1 | -0x3ADC00 |
| bg70.cat ↔ bg_int_B.cat | 2 | +0x64C000 untuk satu gap; +0x5EC000 untuk satu gap |

Catatan: keluarga bg57 menghasilkan beberapa pasangan perbandingan dari tiga hash gap yang muncul pada empat CAT. Baris bg57 ↔ bg57_00 juga mencakup satu hash tambahan yang hanya terdeteksi pada pasangan tersebut.

## Makna temuan utama

### bg71.cat dan bg_int_C.cat

Tujuh kelompok gap identik memiliki:
- SHA-256 gap yang sama.
- Ukuran gap yang sama.
- Offset kandidat DDS sebelum dan sesudah gap yang sama persis.
- Format dan dimensi kandidat DDS yang tercatat sama.

Ini merupakan indikasi sangat kuat bahwa setidaknya bagian struktur yang mengelilingi tujuh gap tersebut sejajar byte-offset. Namun, ini **belum membuktikan** bahwa seluruh kedua CAT identik atau payload DDS-nya identik.

### bg72.cat dan bg_int_D.cat

Empat kelompok gap menunjukkan pola yang sama: hash gap identik serta offset kandidat DDS di kedua sisi identik. Pasangan ini menjadi prioritas kedua setelah bg71/bg_int_C.

### Pasangan dengan delta tetap

bg51/bg67 dan bg52/bg68 memiliki pergeseran offset yang konstan untuk seluruh gap yang cocok. bg11/bg73 menunjukkan dua kelompok delta tetap. Ini konsisten dengan kemungkinan adanya perbedaan panjang bagian sebelum area metadata atau susunan segmen, tetapi penyebabnya belum diketahui.

## Pemeriksaan berikutnya: header dan payload DDS

Script [senran_cat_pair_dds_compare.py](../scripts/senran_cat_pair_dds_compare.py) ditambahkan untuk pemeriksaan lokal read-only. Script akan:
- Memindai kandidat DDS tervalidasi pada pasangan CAT yang dipilih.
- Menghitung hash header DDS.
- Menghitung hash payload untuk BC1–BC5 serta DX10 BC7 yang didukung.
- Memeriksa batas payload terhadap kandidat berikutnya.
- Membandingkan urutan fingerprint payload dan hash gap antar-kandidat.
- Tidak mengekstrak payload dan tidak mengubah file sumber.

Prioritas eksekusi pertama:
`bg71.cat:bg_int_C.cat,bg72.cat:bg_int_D.cat`

Kemudian:
`bg11.cat:bg73.cat,bg51.cat:bg67.cat,bg52.cat:bg68.cat,bg69.cat:bg_int_A.cat,bg70.cat:bg_int_B.cat,bg57.cat:bg57_00.cat,bg57.cat:bg57_01.cat,bg57.cat:bg58.cat`

Hasil perbandingan header/payload harus tersedia sebelum menyatakan pasangan CAT sebagai duplikat atau varian identik.

## Batasan

- Kandidat DDS adalah hasil validasi struktur header, bukan jaminan semua signature merupakan tekstur runtime yang dipakai game.
- Payload size hanya dihitung untuk format kompresi yang didukung script; format lain ditandai tidak dapat diverifikasi.
- Kesamaan hash gap tidak berarti isi tekstur di sebelahnya sama.
- Offset identik bukan bukti bahwa seluruh file identik.

## Hasil validasi payload untuk pasangan yang sebelumnya dipetakan lewat gap

Perbandingan lokal read-only lanjutan kini tersedia di [laporan perbandingan lima pasangan](senran_cat_pair_dds_compare_secondary.txt): bg51/bg67 cocok 103/103 untuk header, fingerprint payload, dan gap; bg52/bg68 cocok 90/90. bg11/bg73 memiliki 79 payload cocok dalam dua blok urutan (33 dan 46) dengan tiga kandidat tambahan pada bg73. bg69/bg_int_A memiliki 55 payload cocok dan bg70/bg_int_B memiliki 100 payload cocok dalam beberapa blok; kedua pasangan terakhir memiliki perbedaan komposisi/kandidat. Hasil ini menguatkan reuse byte payload pada bagian yang cocok, tetapi tidak membuktikan seluruh CAT identik.
