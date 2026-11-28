# Analisis fingerprint rentang unresolved DDS Field

## Input dan validasi

Laporan sumber: [senran_field_gap_byte_fingerprint_audit.txt](senran_field_gap_byte_fingerprint_audit.txt).

- 106 rentang berhasil di-fingerprint.
- 0 read error.
- 96 rentang berasal dari gap setelah payload BC yang terhitung.
- 10 rentang berasal dari kandidat DDS RGB/other 24 bpp yang sebelumnya belum didukung.
- Ditemukan 25 kelompok SHA-256 berulang.
- CAT dibaca saja; tidak ada DDS diekstrak dan tidak ada CAT diubah.

## Temuan penting: 10 rentang 24 bpp cocok persis dengan ukuran payload RGB24

Header kandidat yang sebelumnya dilabeli `RGB/other (24 bpp)` memiliki ukuran payload yang cocok persis dengan rumus tightly-packed `width × height × 3` untuk setiap mip yang tercatat:

| Kasus | Ukuran/dimensi | Mip | Ukuran terhitung | Rentang terukur |
|---|---:|---:|---:|---:|
| 4 kasus keluarga bg57 | 1×256 | 1 | 768 byte | 768 byte |
| 4 kasus bg59/bg61/bg74/bg15 | 256×256 | 1 | 196.608 byte | 196.608 byte |
| 2 kasus bg60_01 | 512×512 | 4 | 1.044.480 byte | 1.044.480 byte |

Dengan demikian, sepuluh rentang unresolved tersebut sangat kuat cocok sebagai payload permukaan RGB24 tanpa padding baris. Ini bukan bukti bahwa seluruh kemungkinan format 24 bpp di game selalu packed; asumsi ini perlu tetap dibatasi pada kasus yang panjang byte-nya cocok. Dokumentasi DDS Microsoft juga memberi contoh permukaan R8G8B8 256×256 sebesar 196.608 byte dan menjelaskan penyimpanan mipmap. Lihat [DDS Texture Example](https://learn.microsoft.com/en-us/windows/win32/direct3ddds/dds-file-layout-for-textures).

Skrip audit diperbarui untuk menghitung kandidat `RGB/other (24 bpp)` sebagai RGB24 packed, kemudian menguji apakah akhir payload tepat sebelum kandidat berikutnya. Jalankan ulang audit untuk mengonfirmasi bahwa 10 kasus tersebut keluar dari kategori unsupported. Jangan menandai tahap ini selesai sebelum laporan hasil rerun diperiksa.

## Temuan reuse byte identik

Ditemukan 25 kelompok hash berulang. Contoh paling kuat:

- 163.840 byte, 12 kemunculan, tersebar pada `bg70.cat`, `bg_int_B.cat`, dan `bg_int_B00.cat`.
- 163.840 byte, 6 kemunculan, pada `bg05.cat`, `bg71.cat`, dan `bg_int_C.cat`.
- 768 byte, 4 kemunculan, pada `bg57.cat`, `bg57_00.cat`, `bg57_01.cat`, dan `bg58.cat`.
- 196.608 byte, 3 kemunculan, pada `bg59.cat`, `bg61.cat`, dan `bg74.cat`.

Hash identik membuktikan rentang byte sama persis, bukan bahwa file CAT, tekstur, material, atau objek yang menaunginya sama. Rentang 96 gap besar tetap belum diidentifikasi; pola byte berulang adalah petunjuk untuk korelasi lanjutan, bukan bukti metadata atau texture.

## Tahap selanjutnya

1. Jalankan ulang `senran_field_skipped_dds_gap_audit.py` yang telah diperbarui.
2. Periksa apakah seluruh 10 kandidat RGB24 kini dihitung dan tidak ada overlap.
3. Fokuskan audit lanjutan pada 96 gap besar; korelasikan hash, ukuran, kandidat DDS di kiri/kanan, dan identifier material.
4. Setelah batas payload terbukti, lakukan inspeksi format/struktur tanpa memodifikasi CAT asli.
