# Hipotesis Cubemap untuk 96 Gap Besar Field

## Dasar hipotesis

Scanner DDS sebelumnya tidak pernah membaca `dwCaps2` (header DDS +0x70). Jika kandidat adalah cubemap (`DDSCAPS2_CUBEMAP` = 0x200, bit face 0x400–0x8000), payload sebenarnya = 6 face, sedangkan scanner hanya menghitung 1 face. Sisa 5 face akan terlihat sebagai "gap".

Aritmetika dari laporan yang sudah ada cocok persis:

| Gap | Estimasi payload lama | Gap + payload | Interpretasi |
|---:|---:|---:|---|
| 163.840 (82×) | 32.768 | 196.608 = 6 × 32.768 | cubemap BC1 256×256, 1 mip |
| 655.360 (9×) | 131.072 | 786.432 = 6 × 131.072 | cubemap BC1 512×512, 1 mip |
| 218.520 (1×) | 43.704 | 262.224 = 6 × 43.704 | cubemap BC1 256×256, mip chain penuh |
| 164.728 / 164.776 / 165.172 / 656.384 (4×) | — | 5 face + 888–1.332 byte | 5 face + record metadata (ukuran serupa 15 gap metadata bg00) |

Ini juga menjelaskan temuan lama:
- rasio 5× pada 92/96 gap;
- lima subrentang berukuran sama = face 2–6;
- slot 4 dan 5 identik pada 12 gap `bg70`/`bg_int_B` = dua face cubemap identik;
- tidak ada kecocokan dengan payload 2D lain (face cubemap bukan salinan tekstur 2D).

**Status: hipotesis kuat, belum terbukti pada byte.** Bukti yang diperlukan: `dwCaps2` kandidat terkait bernilai cubemap dan residu gap menjadi 0 (atau metadata kecil).

## Alat

[`senran_field_cubemap_gap_verify.py`](../scripts/senran_field_cubemap_gap_verify.py) — read-only, satu kali jalan:

1. Membaca `dwCaps`/`dwCaps2` dan DX10 `miscFlag`/`arraySize` seluruh kandidat.
2. Menghitung ulang payload dengan face cube / layer array / depth volume.
3. Menghitung ulang semua gap, termasuk DDS terakhir → EOF.
4. Memeriksa ulang 96 region lama satu per satu (RESOLVED/OPEN).
5. Hash per face untuk menunjukkan face identik.
6. Dump header CAT 0x200 byte pertama untuk 96 file + daftar nilai u32 header yang sama dengan offset `tmd0`/DDS yang diketahui (awal spesifikasi container CAT, roadmap no. 7).

Self-test sintetis (cube 6 face, 2 face identik, header CAT dengan tabel offset) lulus di lingkungan pengembangan. Pemindaian CAT lokal belum dijalankan.

## Perintah Termux

```sh
cd ~/Senran-Kagura/analysis/scripts
python senran_field_cubemap_gap_verify.py "/storage/emulated/0/GAMES/PC/SENRAN KAGURA Burst Re Newal/GameData/Model/Field"
```

Laporan: `senran_field_cubemap_gap_verify.txt` di folder Field (perkiraan < 1 MB).
