# Audit Struktur Gap DDS — bg00.cat

## Ruang lingkup

Audit ini mengolah laporan byte `senran_dds_gap_probe.txt` yang dibuat dari `GameData/Model/Field/bg00.cat`. Tidak membaca ulang atau mengubah CAT, dan tidak mengekstrak payload tekstur.

## Ringkasan

- Gap dianalisis: **15**.
- Total byte gap: **14,956**.
- Rentang ukuran: **796–1328 byte**.
- Identifier unik: **70**.

### Pola struktur yang terlihat

- String ASCII dipisahkan koma dan CRLF; beberapa daftar diakhiri flag `non_add` atau `non_mul`.
- Gap pertama memiliki daftar string mulai pada offset lokal `0x240`, dengan data biner non-zero pada bagian awal dan akhir gap. Jadi teks bukan satu-satunya isi gap.
- Gap 3 (kandidat 37 → 38) dan Gap 13 (kandidat 92 → 93) bukan hanya memiliki daftar nama yang sama: keduanya identik byte demi byte, berukuran 984 byte, dan memiliki SHA-256 `cf4762b0e235b26c7aad13bbafe59352ce69e303e1edccc2f76ce6b7981ae9f7`. Ini mendukung penggunaan ulang satu record/blok metadata yang identik. Gap 2 dan 12 juga memuat daftar `bg00_treeleaf01`, `bg00_treeleaf01_mul`, `non_add`, tetapi ukuran dan hash-nya berbeda.
- Pola berulang mendukung hipotesis record metadata berulang, tetapi arti field biner dan hubungan langsung ke DDS tertentu belum diketahui.
- Daftar pada gap belum boleh dipasangkan otomatis ke DDS sebelum atau sesudahnya.

## Daftar tiap gap

| Gap | Pasangan kandidat | Ukuran | Offset string pertama | Jumlah identifier | Rentang non-zero lokal |
|---:|---|---:|---:|---:|---|
| 1 | 7 -> 8 | 1208 | 0x240 | 27 | 0x240–0x3e5 |
| 2 | 34 -> 35 | 1008 | 0x2D8 | 3 | 0x2d8–0x30a |
| 3 | 37 -> 38 | 984 | 0x2C0 | 3 | 0x2c0–0x2f2 |
| 4 | 40 -> 41 | 984 | 0x2C0 | 3 | 0x2c0–0x2ea |
| 5 | 43 -> 44 | 996 | 0x2C8 | 4 | 0x2c8–0x304 |
| 6 | 47 -> 48 | 1072 | 0x2F4 | 12 | 0x2f4–0x3b3 |
| 7 | 59 -> 60 | 844 | 0x234 | 3 | 0x234–0x267 |
| 8 | 62 -> 63 | 1016 | 0x2E0 | 3 | 0x2e0–0x313 |
| 9 | 65 -> 66 | 1328 | 0x2E0 | 17 | 0x2e0–0x406 |
| 10 | 82 -> 83 | 848 | 0x238 | 3 | 0x238–0x26d |
| 11 | 85 -> 86 | 860 | 0x240 | 4 | 0x240–0x28a |
| 12 | 89 -> 90 | 796 | 0x204 | 3 | 0x204–0x236 |
| 13 | 92 -> 93 | 984 | 0x2C0 | 3 | 0x2c0–0x2f2 |
| 14 | 95 -> 96 | 984 | 0x2C0 | 3 | 0x2c0–0x2ea |
| 15 | 98 -> 99 | 1044 | 0x2F8 | 4 | 0x2f8–0x332 |

## Identifier dan lokasi gap

| Identifier | Gap |
|---|---|
| `bg00_enk_01` | 6 |
| `bg00_enk_01_mul` | 6 |
| `bg00_enkei01` | 9 |
| `bg00_enkei01_mul` | 9 |
| `bg00_ground_mask` | 1 |
| `bg00_ground_mul` | 1 |
| `bg00_hashi01` | 6 |
| `bg00_hashi01_mul` | 6 |
| `bg00_hashi01_spc` | 6 |
| `bg00_iwa01` | 1, 6 |
| `bg00_iwa01_mul` | 6 |
| `bg00_iwa01_spc` | 1 |
| `bg00_iwa01g` | 1 |
| `bg00_iwa01g_spc` | 1 |
| `bg00_iwa02` | 1 |
| `bg00_iwa02_spc` | 1 |
| `bg00_iwa02g` | 1 |
| `bg00_iwa02g_spc` | 1 |
| `bg00_kabe01` | 1 |
| `bg00_kaidan02` | 1 |
| `bg00_kaidan02_spc` | 1 |
| `bg00_komono01` | 6 |
| `bg00_komono01_mul` | 6 |
| `bg00_komono01_spc` | 6 |
| `bg00_kusa02` | 7, 9 |
| `bg00_kusa02_mul` | 7 |
| `bg00_kusa02_mul2` | 9 |
| `bg00_kusa03` | 8 |
| `bg00_kusa03_mul` | 8 |
| `bg00_kusa03_spc` | 10 |
| `bg00_kusa3` | 9 |
| `bg00_kusa3_mul` | 9 |
| `bg00_mizu03` | 1 |
| `bg00_mizu03_spc` | 1 |
| `bg00_plant01` | 9, 10, 11 |
| `bg00_plant01_mul` | 9 |
| `bg00_plant01_mul2` | 9 |
| `bg00_plant01_mul3` | 11 |
| `bg00_plant01_mul4` | 9 |
| `bg00_plant01_mul5` | 9 |
| `bg00_plant01_mul6` | 11 |
| `bg00_plant01_mul7` | 10 |
| `bg00_plant01_spc` | 7, 8, 9, 11 |
| `bg00_sky_1` | 5 |
| `bg00_sky_2` | 5 |
| `bg00_sky01_flw` | 5 |
| `bg00_sky02_flw` | 5 |
| `bg00_treeleaf01` | 2, 3, 12, 13 |
| `bg00_treeleaf01_mul` | 2, 3, 12, 13 |
| `bg00_treevista01` | 9 |
| `bg00_treevista01_mul` | 9 |
| `bg00_tuta02` | 9 |
| `bg00_tuta02_mul` | 9 |
| `bg00_water00_nml` | 15 |
| `bg00_water01_nml` | 15 |
| `bg00_water01_taki01` | 14 |
| `bg00_wood01` | 4 |
| `bg00_wood01_mul` | 4 |
| `bg00_yuka01` | 1 |
| `bg00_yuka01_sp00` | 1 |
| `bg00_yuka01_spc` | 1 |
| `bg00_yuka03` | 1 |
| `bg00_yuka03_spc` | 1 |
| `bg00_yuka03a` | 1 |
| `bg00_yuka04` | 1 |
| `bg00_yuka05` | 1 |
| `bg00_yuka05_spc` | 1 |
| `bg00_yuka06` | 1 |
| `non_add` | 1, 2, 3, 4, 6, 9, 12, 13, 14, 15 |
| `non_mul` | 1, 6, 14, 15 |

## Batas interpretasi

1. Nama merupakan identifier tekstual, bukan bukti bahwa nama tersebut telah dipasangkan dengan DDS tertentu.
2. Rentang non-zero tidak menetapkan tipe field, endian, atau semantik.
3. Dua gap yang identik bisa merupakan record metadata yang dipakai ulang, tetapi belum membuktikan relasi ke texture slot tertentu.\n4. Data biner mungkin berisi indeks, offset, ukuran, flag, atau nilai lain; perlu validasi terhadap struktur CAT lain.
4. Tidak ada tekstur yang diekstrak atau didekode.

## Langkah berikutnya

1. Bandingkan gap dengan daftar string sama untuk mengisolasi field biner yang berubah dan tetap.
2. Uji nilai 32-bit little-endian terhadap rentang offset/ukuran yang valid dalam CAT.
3. Bandingkan nama material dengan struktur model/material CAT lain di `GameData/Model/Field`.
4. Setelah relasi material terbukti, hubungkan slot tekstur dengan kandidat DDS dan mesh Block 4–5.

## Sumber

- [Laporan byte lengkap](senran_dds_gap_probe.txt)
- [Laporan kandidat DDS](senran_cat_dds_signature_scan.txt)
- [Validasi batas payload](senran_dds_payload_boundary_validation.md)
- [Skrip probe gap](../scripts/senran_dds_gap_probe.py)
