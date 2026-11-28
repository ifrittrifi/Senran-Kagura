# Analisis Pola Ukuran 96 Gap DDS Field

## Cakupan dan sumber

Analisis ini diturunkan dari laporan hasil rerun RGB24:

- [senran_field_skipped_dds_gap_audit_rgb24.txt](senran_field_skipped_dds_gap_audit_rgb24.txt)
- [senran_field_gap_byte_fingerprint_audit.txt](senran_field_gap_byte_fingerprint_audit.txt)

Ini adalah analisis metadata laporan, bukan pembacaan ulang byte CAT. Tidak ada DDS yang diekstrak dan tidak ada CAT yang diubah.

## Ringkasan

- 96 transisi gap diperiksa dari laporan.
- Seluruh kandidat sebelumnya berformat BC1/DXT1.
- Kandidat berikutnya: 92 BC1/DXT1 dan 4 BC3/DXT5.
- 92 dari 96 gap memiliki ukuran yang tepat sama dengan 5 × `estimated_payload_bytes` dari kandidat sebelumnya.
- Empat sisanya mendekati rasio 5×, dengan selisih kecil yang perlu diteliti.

## Distribusi ukuran gap

| Ukuran gap (byte) | Jumlah | Persentase |
|---:|---:|---:|
| 163,840 | 82 | 85.42% |
| 655,360 | 9 | 9.38% |
| 164,728 | 1 | 1.04% |
| 164,776 | 1 | 1.04% |
| 165,172 | 1 | 1.04% |
| 218,520 | 1 | 1.04% |
| 656,384 | 1 | 1.04% |
| **Total** | **96** | **100%** |

## Hubungan dengan ukuran payload kandidat sebelumnya

- 82 gap berukuran 163,840 byte = 5 × 32,768 byte.
- 9 gap berukuran 655,360 byte = 5 × 131,072 byte.
- 1 gap berukuran 218,520 byte = 5 × 43,704 byte.
- Tiga gap lain berukuran 164,728; 164,776; dan 165,172 byte, sedikit lebih besar dari 5 × 32,768 byte.
- Satu gap 656,384 byte sedikit lebih besar dari 5 × 131,072 byte.

Dengan demikian, tepat 92/96 gap (95.83%) menunjukkan rasio ukuran 5× terhadap estimasi payload kandidat sebelumnya. Empat gap lain berada dekat rasio tersebut, tetapi tidak boleh dipaksa menjadi kecocokan eksak.

## Interpretasi yang aman

Pola 5× yang dominan adalah petunjuk struktural yang kuat dan layak menjadi prioritas pemeriksaan. Namun, ukuran saja tidak membuktikan bahwa gap berisi lima tekstur, lima salinan payload, mipmap, array texture, atau metadata. Kemungkinan-kemungkinan tersebut belum dapat dibedakan tanpa fingerprint byte per subrentang dan pemeriksaan struktur internal.

Laporan audit memberi rentang yang sudah dihitung dari akhir payload kandidat sebelumnya sampai header kandidat berikutnya. Semua 96 gap melampaui batas inspeksi 65,536 byte; status ini berarti belum diperiksa rinci oleh audit gap, bukan bukti bahwa kontennya kosong atau hanya padding.

## Prioritas lanjutan

1. Kelompokkan 96 rentang berdasarkan ukuran dan SHA-256 dari fingerprint audit.
2. Untuk kelompok 163,840 byte dan 655,360 byte, uji apakah rentang dapat dipecah menjadi lima subrentang berukuran sama dan bandingkan hash masing-masing.
3. Periksa empat pengecualian dekat-5× untuk menemukan byte tambahan, alignment, atau ukuran payload yang salah hitung.
4. Bandingkan pola yang sama pada CAT pasangan/keluarga yang sudah diketahui memiliki reuse byte.
5. Jangan mengekstrak atau mengubah CAT asli sebelum batas dan format subresource terkonfirmasi.

**Kesimpulan:** 96 gap besar bukan satu kelompok acak yang seragam. Mayoritas memperlihatkan relasi ukuran 5× terhadap payload BC1 sebelumnya. Ini mempersempit langkah investigasi, tetapi belum menetapkan makna kontennya.
