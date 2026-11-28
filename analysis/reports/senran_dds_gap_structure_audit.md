# Audit Struktur Gap DDS — bg00.cat

## Ruang lingkup

Audit ini mengolah laporan byte `senran_dds_gap_probe.txt` yang dibuat dari `GameData/Model/Field/bg00.cat`. Tidak membaca ulang atau mengubah CAT, dan tidak mengekstrak payload tekstur. Tujuannya memisahkan fakta yang terlihat dari interpretasi struktur.

## Ringkasan

- Gap dianalisis: **15**.
- Total byte gap: **14,956**.
- Rentang ukuran: **796–1328 byte**.
- Semua gap memiliki nama identifier ASCII yang terbaca; tidak semua gap memuat jumlah nama yang sama.
- Identifier unik: **0**.

### Pola struktur yang terlihat

- String tersimpan sebagai teks ASCII yang dipisahkan koma dan CRLF; beberapa daftar diakhiri flag seperti `non_add` atau `non_mul`.
- Banyak gap memiliki rentang byte non-nol terpisah dari tabel string. Pada gap pertama, daftar string mulai pada offset lokal `0x240`; terdapat pula data biner di bagian awal dan setelah string.
- Gap 2 dan 3 berisi daftar nama yang sama (`bg00_treeleaf01`, `bg00_treeleaf01_mul`, `non_add`) dan memiliki pola ukuran/struktur yang mirip. Gap 12 dan 13 juga mengulang daftar tersebut.
- Pengulangan ini menunjukkan adanya template atau record metadata berulang, tetapi belum membuktikan field mana yang menjadi indeks material, texture slot, atau offset.
- Gap berada di antara payload DDS terhitung dan header DDS berikutnya. Karena itu, daftar nama pada satu gap **belum boleh dipasangkan otomatis** ke DDS sebelum atau sesudahnya.

## Daftar tiap gap

| Gap | Pasangan kandidat | Ukuran | String pertama pada offset lokal | Jumlah identifier | Rentang non-zero (lokal) |
|---:|---|---:|---:|---:|---|
| 1 | 7 -> 8 | 1208 | — | 0 |  |
| 2 | 34 -> 35 | 1008 | — | 0 |  |
| 3 | 37 -> 38 | 984 | — | 0 |  |
| 4 | 40 -> 41 | 984 | — | 0 |  |
| 5 | 43 -> 44 | 996 | — | 0 |  |
| 6 | 47 -> 48 | 1072 | — | 0 |  |
| 7 | 59 -> 60 | 844 | — | 0 |  |
| 8 | 62 -> 63 | 1016 | — | 0 |  |
| 9 | 65 -> 66 | 1328 | — | 0 |  |
| 10 | 82 -> 83 | 848 | — | 0 |  |
| 11 | 85 -> 86 | 860 | — | 0 |  |
| 12 | 89 -> 90 | 796 | — | 0 |  |
| 13 | 92 -> 93 | 984 | — | 0 |  |
| 14 | 95 -> 96 | 984 | — | 0 |  |
| 15 | 98 -> 99 | 1044 | — | 0 |  |

## Identifier yang berulang

| Identifier | Gap yang memuatnya |
|---|---|

## Batas interpretasi

1. Daftar nama adalah bukti identifier tekstual dalam gap, bukan bukti bahwa nama itu telah dihubungkan ke DDS tertentu.
2. Rentang non-zero hanya mendeskripsikan letak byte aktif; tidak menetapkan tipe field, endian, atau semantik.
3. Data biner dapat berisi indeks, offset, ukuran, flag, atau nilai lain. Penetapannya memerlukan perbandingan lintas record dan validasi terhadap struktur CAT lain.
4. Tidak ada tekstur yang diekstrak atau didekode.

## Langkah berikutnya

1. Bandingkan gap yang memiliki daftar string sama untuk mengisolasi field biner yang berubah dan tetap.
2. Uji apakah nilai 32-bit little-endian menunjuk ke offset/ukuran yang valid dalam CAT; tolak hipotesis yang tidak lolos pemeriksaan rentang.
3. Bandingkan nama material dengan struktur model/material dari CAT lain di `GameData/Model/Field`.
4. Setelah relasi material terbukti, barulah hubungkan slot tekstur dengan kandidat DDS dan mesh Block 4–5.

## Sumber

- [Laporan byte lengkap](senran_dds_gap_probe.txt)
- [Laporan kandidat DDS](senran_cat_dds_signature_scan.txt)
- [Validasi batas payload](senran_dds_payload_boundary_validation.md)
- [Skrip probe gap](../scripts/senran_dds_gap_probe.py)
