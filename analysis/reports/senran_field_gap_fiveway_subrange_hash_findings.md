# Analisis fingerprint lima subrentang pada 96 gap Field CAT

## Ringkasan hasil

Laporan lokal `senran_field_gap_fiveway_subrange_hash_audit.txt` berhasil diproses untuk seluruh 96 rentang:
- 96/96 gap berhasil diproses; 0 kesalahan baca/parse.
- 92 gap terbagi tepat menjadi lima unit; 4 gap memiliki tail.
- 480 subrentang di-hash; 169 hash unik.
- 119 hash tercatat berulang pada perbandingan lintas posisi slot.
- Setiap posisi slot (1–5) memiliki 24 kelompok hash berulang.
- 12 gap memiliki dua slot di dalam gap yang sama dengan hash identik.
- Empat tail non-kosong memiliki hash berbeda.

Laporan mentah diarsipkan pada [senran_field_gap_fiveway_subrange_hash_audit.txt](senran_field_gap_fiveway_subrange_hash_audit.txt).

## Temuan utama

### 1. Pola lima bagian berulang di bg70 dan keluarga bg_int_B

Dua belas gap berikut memiliki slot 4 dan slot 5 yang SHA-256-nya identik:
- `bg70.cat`: pasangan kandidat 2→3, 83→84, 100→101, 116→117, 138→139, 149→150.
- `bg_int_B.cat`: pasangan 6→7, 58→59, 98→99, 115→116, 131→132.
- `bg_int_B00.cat`: pasangan 3→4.

Hash yang sama untuk seluruh 12 kejadian:
`630e1633b57aaa77d8e45c8e266207035ecc8f22d95c0257b9760bd24499373b`.

Pada 12 gap tersebut, slot 1, 2, dan 3 juga berulang konsisten menurut posisi slot, sementara slot 4 dan 5 merupakan salinan byte identik satu sama lain. Ini merupakan pola internal yang kuat dan berulang lintas beberapa file CAT, bukan hanya kemiripan ukuran.

### 2. Reuse subrentang lintas gap dan lintas file

Setiap slot memiliki 24 kelompok hash berulang. Contoh pola yang jelas:
- `bg70.cat`, `bg_int_B.cat`, dan `bg_int_B00.cat` berbagi urutan hash slot 1–5 pada 12 gap di atas.
- `bg17.cat` memiliki beberapa urutan slot yang berulang pada enam gap berbeda.
- `bg71.cat` dan `bg_int_C.cat` memiliki urutan lima slot identik pada pasangan gap 88→89 dan 120→121; pola tersebut juga muncul pada `bg05.cat` untuk beberapa slot.
- Hash tertentu juga muncul pada pasangan file terkait seperti `bg51.cat`/`bg67.cat`, `bg52.cat`/`bg68.cat`, dan `bg69.cat`/`bg_int_A.cat`.

Ini mendukung adanya reuse blok byte atau payload yang berulang pada rentang yang diperiksa. Namun, belum mengidentifikasi apakah tiap blok adalah tekstur terpisah, mip level, resource duplikat, atau bagian dari satu payload terstruktur.

### 3. Empat tail setelah lima unit

Empat tail non-kosong:
| File / pasangan | Ukuran tail | SHA-256 |
|---|---:|---|
| `bg17.cat` 61→62 | 1.332 | `88177a06fe68b654b43efed0cb525fb3634f1cc76dd08694854ffabd0101ee63` |
| `bg17.cat` 75→76 | 1.024 | `99ce68e66961b59bf83e8c90d45672a184da9d37bc4db356abb1b50eeade5216` |
| `bg60_02.cat` 24→25 | 888 | `789cb64bed4b3bca6d387e8604f2294be0930ef01b09e35a35093b3869693600` |
| `bg64.cat` 63→64 | 936 | `799ac88064069cb60f41d0559d30186ebc239544402ee515f61d92f90a69da11` |

Keempat tail memiliki hash unik; belum ada dasar untuk menganggapnya padding atau metadata.

## Interpretasi dan batas bukti

- Hash SHA-256 identik membuktikan byte yang dibandingkan identik, bukan fungsi atau makna datanya.
- Lima jendela dibuat berdasarkan estimasi ukuran payload BC1 sebelumnya. Jendela ini adalah irisan analitis, bukan batas resource/tekstur yang telah dibuktikan.
- Slot 4 dan 5 identik pada 12 gap adalah petunjuk paling kuat untuk diperiksa berikutnya. Itu belum membuktikan game menyimpan lima tekstur, lima mipmap, atau lima resource.
- Hasil ini hanya mencakup rentang Field CAT yang tercantum dalam audit, bukan seluruh isi CAT dan bukan file karakter/kostum.
- Semua pemindaian bersifat read-only; tidak ada DDS diekstrak dan file CAT sumber tidak diubah.

## Langkah lanjutan

Prioritas berikutnya adalah memeriksa header kandidat DDS sebelum dan sesudah rentang tersebut, lalu menguji apakah lima slot cocok dengan ukuran/format/payload yang dapat diprediksi dari header resource. Untuk gap bg70/bg_int_B, periksa khusus batas slot 4/5 yang identik: cari apakah blok tersebut benar-benar payload yang berulang atau sekadar pola data yang kebetulan sama. Jangan mengekstrak atau mengubah CAT sebelum struktur payload tervalidasi.
