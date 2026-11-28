# Status Teknis — SENRAN KAGURA Burst Re:Newal

Pembaruan: 2026-11-29

## Posisi proyek

**Tahap 2: analisis dan validasi format aset — berlangsung.**

Penelitian awal container dan geometri telah menghasilkan pemetaan TMD, validasi blok, ekspor OBJ Block 4–5, pemeriksaan topologi, dan inventaris GameData. Belum ada implementasi runtime Switch, build NRO, boot game, atau gameplay yang terverifikasi.

## Hasil terukur

### Container dan geometri

- Target analisis: GameData/Model/Field/bg00.cat.
- Ukuran: 69,568,256 byte.
- Block 3: base 0x157900.
- Block 4: base 0x24F200; batas 0x335100.
- Block 5: base 0x335100; batas 0x45C400.
- Block 4: 28,392 vertex, 24,336 segitiga, 73,008 indeks.
- Block 5: 33,291 vertex, 46,032 segitiga, 138,096 indeks.
- Kandidat stride vertex: 28 byte.
- Tiga float32 pertama pada record digunakan sebagai XYZ pada ekspor OBJ.
- Pemeriksaan indeks uint16 tidak menemukan indeks di luar rentang pada data yang diuji.

### Atribut vertex

Kandidat layout record 28 byte:
- +0x00: XYZ float32 × 3.
- +0x0C: kandidat normal int8 × 3.
- +0x0F: byte belum diketahui.
- +0x10: kandidat RGBA uint8 × 4.
- +0x14: kandidat UV0 int16 × 2.
- +0x18: kandidat UV1 uint16 × 2.

Hasil probe:
- Block 4 UV1 pada +0x18: 28,392 pasangan unik, rentang 0–946.
- Block 4 nilai unsigned pada +0x14 hanya menghasilkan 7 pasangan; interpretasi UV0 unsigned lemah.
- Block 5 pada +0x14 memiliki 214 pasangan; signed int16 merupakan kandidat yang perlu diuji.
- Block 5 UV1 memiliki 33,291 pasangan unik, rentang 0–1022.

**Belum final:** semantik normal, warna, UV, skala UV, dan konsistensi layout lintas jenis aset.

### Topologi

- Block 4: 4,056 komponen; setiap komponen yang terukur berisi 7 vertex dan 6 segitiga.
- Block 5: 1,233 komponen: 959 berisi 21 vertex, 137 berisi 25 vertex, dan 137 berisi 71 vertex.
- Pemeriksaan terdahulu tidak menemukan segitiga zero-area, indeks berulang dalam segitiga, atau vertex tidak terpakai.
- Boundary edge/vertex: Block 4 sebanyak 24,336; Block 5 sebanyak 18,084.
- Uji proximity bersifat diagnostik dan tidak membuktikan seam terbuka.
- Pengamatan visual menyatakan area berupa perbukitan dan geometri tampak menyatu; ini bukan pengukuran numerik.

### Aset dan inventaris

- OBJ Block 4: 28,392 vertex dan 24,336 face.
- OBJ Block 5: 33,291 vertex dan 46,032 face.
- Keduanya tersedia dalam arsip field_bg00_block4_5_obj_exports.zip; hash lengkap tercantum pada laporan manifest aset.
- Inventaris GameData: 6,231 CAT (~16.36 GiB), 111 AWB, 140 ACB, 5 USM, 7 LDS, dan 3,211 BIN.
- Tidak ditemukannya ekstensi GXT/DDS/TMD terpisah tidak membuktikan format tersebut tidak tertanam dalam CAT.

## Pekerjaan yang masih terbuka

1. Validasi UV dan atribut vertex pada sampel aset tambahan.
2. Petakan material dan referensi tekstur dalam CAT.
3. Identifikasi struktur model, skeleton, animasi, dan level.
4. Spesifikasikan container dan implementasikan parser yang dapat diuji.
5. Bangun pipeline ekstraksi dan konversi aset untuk runtime Switch.
6. Tetapkan runtime/engine dan implementasikan renderer, input, audio, filesystem, serta resource management.
7. Integrasikan aset dan sistem gameplay.
8. Build NRO, uji boot/menu, uji pemuatan level, lalu uji gameplay.

## Data tambahan yang belum tersedia

- Empat OBJ UV diagnostik: block4_uv1.obj, block4_uv0_signed.obj, block5_uv1.obj, block5_uv0_signed.obj belum ada di repositori utama. Keberadaan salinan lokal belum terkonfirmasi.
- Output lengkap diagnostik UV belum tersedia.
- Dump hex mentah lengkap untuk rentang yang pernah diperiksa belum tersedia; cuplikan yang ada tidak boleh diperluas dengan byte perkiraan.

## Batas interpretasi

- Kandidat stride 28 byte belum menjadi spesifikasi universal.
- Penamaan field atribut masih hipotesis sampai tervalidasi lintas aset.
- Statistik topologi/proximity tidak boleh digunakan sendiri untuk menyimpulkan kerusakan mesh.
- Build NRO bukan bukti gameplay berhasil.
- Sumber game tetap read-only; jangan menyimpan aset proprietary atau executable game di repositori publik.
