# Linimasa Penelitian — SENRAN KAGURA Burst Re:Newal

Linimasa ini disusun menurut urutan tahapan yang tampak dari percakapan dan artefak. Tanggal kalender tidak dicantumkan karena tidak semua tahapan memiliki tanggal yang dapat diverifikasi.

| Urutan | Tahap | Fokus | Artefak / hasil utama |
|---|---|---|---|
| 1 | Pembacaan CAT awal | Dump hex, header, tabel offset | Cuplikan dump `bg00.cat`, interpretasi header |
| 2 | Pemetaan TMD | Peta TMD dan section secara bertahap | `senran_tmd_map.txt`, stage2, stage3, `senran_tmd_sections.txt` |
| 3 | Validasi blok | Validasi batas blok dan blok 3 | `senran_blocks_validation.txt`, `senran_block3_check*.txt` |
| 4 | Geometri blok 4–5 | Index, vertex, ukuran, atribut | `block4_5.zip`, `senran_vertex_attributes.txt`, vertex probe |
| 5 | UV dan ekspor OBJ | Uji beberapa interpretasi UV | `senran_uv_diagnostic_export.py`, empat OBJ diagnostik |
| 6 | Topologi dan seam | Komponen, boundary, kedekatan antarblok | topology v2, component audit, seam report |
| 7 | Inventaris GameData | Hitung tipe dan ukuran aset | inventory script, summary, full report (belum termigrasi) |
| 8 | Konsolidasi | Satukan hasil chat dan repo | `CHAT_RESEARCH_ARCHIVE.md`, status penelitian |

## Interpretasi yang masih terbuka

- Layout vertex 28 byte masih kandidat.
- Field normal, warna, UV0, dan UV1 perlu validasi lintas model.
- Hasil proximity antarblok belum membuktikan celah atau sambungan yang wajib.
- Data model/material/tekstur di dalam container CAT belum dipetakan secara menyeluruh.

## Prinsip pencatatan

Setiap pembaruan harus mempertahankan sumber aslinya, menandai apakah berupa data pengguna, laporan, skrip, hasil analisis, atau hipotesis, serta mencatat status verifikasi. Jangan mengisi tanggal atau angka yang tidak didukung sumber.
