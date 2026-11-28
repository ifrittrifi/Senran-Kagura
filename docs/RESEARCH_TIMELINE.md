# Linimasa Teknis — SENRAN KAGURA Burst Re:Newal

Urutan berikut mencerminkan tahapan kerja yang memiliki bukti teknis. Tanggal tidak dicantumkan jika tidak tersedia.

| Urutan | Tahap | Hasil |
|---:|---|---|
| 1 | Identifikasi struktur instalasi dan GameData | Laporan struktur direktori, executable, dan ukuran aset. |
| 2 | Pembacaan container CAT | Pemeriksaan header, rentang byte, dan struktur container. |
| 3 | Pemetaan TMD dan section | Peta TMD tahap 1–3 serta tabel section. |
| 4 | Pemetaan blok | Identifikasi batas Block 3, 4, dan 5 pada bg00.cat. |
| 5 | Validasi Block 3 | Pemeriksaan geometri dan ekspor OBJ diagnostik. |
| 6 | Ekspor geometri Block 4–5 | block4.obj dan block5.obj berhasil dibuat; vertex dan face dihitung. |
| 7 | Probe atribut vertex | Kandidat stride 28 byte dan kandidat field XYZ, normal, warna, UV. |
| 8 | Diagnostik UV | Skrip ekspor UV dijalankan; output empat OBJ belum tersedia di repositori. |
| 9 | Pemeriksaan seam dan topologi | Boundary, komponen, indeks, dan proximity diperiksa. |
| 10 | Inventaris GameData | Jumlah file dan ukuran per ekstensi dicatat. |
| 11 | Konsolidasi hasil teknis | Temuan terukur, hipotesis, dan pekerjaan terbuka dipisahkan dalam dokumentasi. |

## Interpretasi saat ini

Analisis geometri lingkungan telah mencapai ekspor OBJ untuk Block 4–5 dan pemeriksaan awal atribut/topologi. Tahap ini belum cukup untuk membuat konverter aset final karena material, tekstur, UV, skeleton, animasi, dan variasi format antar-container belum dipetakan menyeluruh.

## Tahap lanjutan

1. Validasi atribut vertex dan UV lintas aset.
2. Pemetaan material, tekstur, model, skeleton, animasi, dan data level.
3. Spesifikasi format dan parser container.
4. Ekstraksi serta konversi aset ke format runtime.
5. Penentuan runtime/engine dan implementasi sistem dasar Switch.
6. Integrasi satu vertical slice: satu level, karakter, kamera, input, dan interaksi.
7. Build NRO dan pengujian peluncuran.
8. Pengujian menu, loading, level, karakter, UI, audio, dan animasi.
9. Pengujian gameplay dari awal stage sampai selesai/gagal.
10. Optimasi, uji regresi, dan stabilisasi.

Lihat [roadmap lengkap sampai gameplay](PORTING_ROADMAP.md).
