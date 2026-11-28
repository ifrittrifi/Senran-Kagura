# Riset Format Tekstur CAT — SENRAN KAGURA Burst Re:Newal

## Tujuan

Mencari sumber tekstur yang dapat dipasangkan dengan ekspor geometri Block 4–5 dari `GameData/Model/Field/bg00.cat`. Hasil riset eksternal diperlakukan sebagai petunjuk untuk diuji, bukan bukti bahwa setiap CAT memakai format yang sama.

## Temuan yang relevan dengan Burst Re:Newal

1. Panduan ACG Avalon yang secara eksplisit membahas Burst Re:Newal menyebut bahwa tekstur dapat diekspor dari CAT menggunakan Cat Texture Editor. Panduan itu memberi contoh `adv_ilst_ev001.cat` dan `kbr_chr_ist_1080_pl00.cat`; pada contoh kedua penulis menemukan tiga signature `DDS ` di dalam file. Panduan juga menyebut masalah dukungan DDS DX10 pada Cat Texture Editor.
2. Diskusi komunitas Steam tentang Burst Re:Newal menyebut adanya utilitas CAT extractor dan skrip buatan pengguna untuk ekstraksi serta reinjeksi DDS. Ini hanya laporan komunitas; versi, sumber resmi, dan kompatibilitasnya dengan semua CAT belum diverifikasi.
3. Referensi alat untuk judul Senran Kagura lain (misalnya Shinovi Versus atau Estival Versus) tidak otomatis dianggap kompatibel dengan Burst Re:Newal.

## Implikasi untuk penelitian saat ini

- Inventaris GameData tidak menemukan file DDS berdiri sendiri. Ini tidak membuktikan tekstur tidak ada; tekstur dapat tertanam di dalam CAT.
- Sebelum menetapkan offset +0x18 sebagai UV final, kita perlu menemukan tekstur yang cocok dan membandingkan tampilan mesh dengan empat varian OBJ.
- Signature `DDS ` yang valid dapat membantu menemukan awal header DDS, tetapi belum menentukan batas payload, jumlah mipmap aktual, relasi material, atau apakah tekstur itu milik Block 4/5.
- Header DX10 memerlukan 20 byte tambahan setelah header DDS standar. Pemindai baru hanya melaporkan metadata header dan tidak mengekstrak payload.

## Alat diagnostik yang ditambahkan

`analysis/scripts/senran_cat_dds_signature_scan.py` adalah pemindai read-only untuk satu file CAT. Pemindai mencari signature `DDS `, memvalidasi ukuran header DDS dan dimensi, lalu melaporkan offset, FourCC, dimensi, mip count, dan metadata DX10 bila tersedia. Sumber CAT tidak diubah dan tidak ada tekstur yang diekstrak. Skrip lolos pemeriksaan sintaks Python, uji signature yang melintasi batas chunk 4 MiB, pemeriksaan metadata header DX10, dan penolakan header tidak valid. Pengujian sintetis ini memvalidasi mekanisme pemindaian, bukan isi CAT game.

Jalankan pada `bg00.cat` terlebih dahulu. Jika tidak ditemukan header DDS valid, langkah berikutnya adalah menjalankan inventaris khusus folder `GameData/Model/Field` untuk memilih CAT tekstur yang relevan, lalu mengulangi pemindaian pada sampel yang tepat.

## Batasan

- Pemindai belum dijalankan pada CAT lokal pengguna.
- Signature DDS yang tidak ditemukan tidak membuktikan tidak ada tekstur; data dapat dikompresi, dienkripsi, atau memakai format lain.
- Kandidat header belum boleh dipakai untuk mengekstrak data sebelum ukuran payload dan batas antar-resource diverifikasi.
- Jangan mengunggah tekstur proprietary hasil ekstraksi ke repositori publik tanpa hak redistribusi.

## Referensi

- [ACG Avalon — Senran Kagura Burst Re:Newal texture extraction guide](https://acg.avalon.sh/senran-kagura-burst-re-newal-extract-texture/)
- [Steam Community — Burst Re:Newal CAT texture extraction discussion](https://steamcommunity.com/app/889510/discussions/0/694246406007840426/)
- [SenranKaguraToolkit](https://github.com/berndt-simon/SenranKaguraToolkit) hanya mendokumentasikan Shinovi Versus/Estival Versus; jangan menganggapnya kompatibel dengan Burst Re:Newal tanpa pengujian.
