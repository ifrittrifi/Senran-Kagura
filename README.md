# SENRAN KAGURA Burst Re:Newal — Nintendo Switch Port

Proyek reverse-engineering aset dan pengembangan port **SENRAN KAGURA Burst Re:Newal versi PC** untuk Nintendo Switch.

## Status saat ini

**TAHAP ANALISIS ASET.** Struktur awal container GameData/Model/Field/bg00.cat, geometri Block 3–5, kandidat atribut vertex, topologi, dan inventaris GameData telah diperiksa. Hasilnya menjadi dasar untuk membangun parser dan pipeline konversi aset. **Belum ada build Nintendo Switch atau pengujian gameplay yang terverifikasi.**

## Temuan teknis utama

- bg00.cat: 69,568,256 byte.
- Block 3 mulai pada 0x157900; Block 4 pada 0x24F200; Block 5 pada 0x335100.
- Block 4: 28,392 vertex, 24,336 face, 73,008 indeks.
- Block 5: 33,291 vertex, 46,032 face, 138,096 indeks.
- Kandidat stride vertex: 28 byte; tiga nilai float32 pertama digunakan sebagai posisi XYZ.
- Indeks Block 4–5 telah diperiksa sebagai uint16 dan tidak ditemukan indeks di luar rentang pada pemeriksaan yang tercatat.
- Layout normal, warna, UV, material, dan tekstur belum seluruhnya tervalidasi.
- OBJ Block 4 dan Block 5 tersedia di arsip field_bg00_block4_5_obj_exports.zip; SHA-256 tercatat dalam laporan teknis.

## Dokumentasi inti

- [Status teknis](docs/RESEARCH_STATUS.md)
- [Urutan progress dan roadmap sampai gameplay](docs/PORTING_ROADMAP.md)
- [Linimasa analisis aset](docs/RESEARCH_TIMELINE.md)
- [Temuan teknis dan batasan format](docs/TECHNICAL_FINDINGS.md)

## Struktur repositori

- analysis/scripts/ — parser, pemeriksaan struktur, inventaris, dan ekspor diagnostik.
- analysis/reports/ — hasil pengukuran, pemetaan container, geometri, atribut vertex, topologi, dan inventaris.
- docs/ — status, temuan teknis, linimasa, dan roadmap porting.

## Prinsip teknis

1. File game sumber diperlakukan read-only.
2. Jangan mengunggah executable, container game penuh, tekstur, audio, atau aset proprietary tanpa hak redistribusi.
3. Pisahkan hasil terukur dari hipotesis format.
4. Setiap konverter harus memiliki validasi input-output dan pengujian terhadap aset nyata.
5. Status tahap hanya dinaikkan setelah hasilnya dapat diuji dan direproduksi.

## Batas status

Repositori saat ini berisi hasil analisis dan alat pemeriksaan aset. Belum tersedia implementasi runtime port, build NRO, atau hasil uji game berjalan di Nintendo Switch.
