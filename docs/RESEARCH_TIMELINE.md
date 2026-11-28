# Linimasa Penelitian — SENRAN KAGURA Burst Re:Newal

Linimasa ini menyatukan urutan percakapan, artefak, dan riwayat Termux yang dapat diverifikasi. Tanggal tahapan lama tidak dicantumkan bila tidak tersedia.

| Urutan | Tahap | Fokus | Artefak / hasil |
|---|---|---|---|
| 1 | Pembacaan CAT awal | Dump hex, header, offset | Cuplikan chat `bg00.cat`; tabel header dan section pada `senran_tmd_sections.txt` |
| 2 | Pemetaan TMD | Pemetaan bertahap | `senran_tmd_map.txt`, stage2, stage3, `senran_tmd_sections.txt` |
| 3 | Validasi blok dan Block 3 | Batas blok, indeks, vertex | `senran_blocks_validation.txt`, `senran_block3_check*.txt`, ekspor OBJ Block 3 |
| 4 | Geometri Block 4–5 | Index, vertex, ekspor OBJ | `block4.obj`, `block5.obj`, laporan ekspor dalam ZIP Library |
| 5 | Atribut vertex dan UV | Probe layout 28 byte dan interpretasi UV | `senran_vertex_attributes.txt`, `senran_block4_5_vertex_probe.txt`, skrip UV |
| 6 | Seam dan topologi | Boundary, komponen, proximity | Seam check, topology v2, component audit |
| 7 | Inventaris GameData | Hitung ekstensi dan ukuran | Skrip, ringkasan, dan laporan penuh `senran_gamedata_asset_inventory.txt` |
| 8 | Pemulihan riwayat Termux | Rekonstruksi perintah dan skrip yang pernah dijalankan | `termux_history_recovery.md`; riwayat shell mencatat perintah hingga nomor 536 |
| 9 | Konsolidasi arsip | Hilangkan duplikasi dan koreksi status | Indeks artefak dan status penelitian diperbarui |

## Detail pemulihan Termux

Riwayat Termux yang diperiksa mengonfirmasi alur scan/TMD, validasi Block 3, ekspor Block 4–5, probe atribut, diagnostik UV, seam check, topology v2, component audit, dan inventaris. Riwayat menyimpan perintah serta sebagian isi skrip heredoc, tetapi bukan stdout/stderr penuh.

Perintah untuk menjalankan `senran_uv_diagnostic_export.py` dan memeriksa empat nama OBJ UV terekam. Pengguna menyatakan file OBJ UV tersebut belum dikirim melalui chat. Karena output perintah `ls` tidak tersimpan, keberadaan file lokal tidak dapat dipastikan dari riwayat.

## Interpretasi yang masih terbuka

- Layout vertex 28 byte dan pemetaan atribut perlu validasi lintas aset.
- Hasil proximity bukan bukti pasti mesh terpisah atau perlu disatukan.
- Struktur material dan referensi tekstur di dalam CAT belum dipetakan menyeluruh.
- Dump hex mentah chat lengkap dan output terminal UV lengkap masih belum dipulihkan.
- Inventaris penuh GameData sudah tersedia; jangan lagi mencatatnya sebagai belum dimigrasikan.

## Prinsip pencatatan

Pisahkan data sumber, skrip, output terminal, hasil analisis, dan hipotesis. Jangan menyamakan riwayat perintah dengan output. Pertahankan laporan bertahap sebagai jejak perubahan, tetapi hindari menyalin isi yang sama berulang kali ke indeks. Jangan mengisi tanggal, byte, ukuran file, atau hasil yang tidak didukung bukti.
