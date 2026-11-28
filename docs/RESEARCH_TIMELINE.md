# Linimasa Teknis — SENRAN KAGURA Burst Re:Newal

Urutan berikut mencerminkan tahapan kerja yang memiliki bukti teknis. Tanggal dicantumkan jika tersedia.

| Urutan | Tahap | Hasil |
|---:|---|---|
| 1 | Identifikasi struktur instalasi dan GameData | Laporan struktur direktori, executable, dan ukuran aset. |
| 2 | Pembacaan container CAT | Pemeriksaan header, rentang byte, dan struktur container. |
| 3 | Pemetaan TMD dan section | Peta TMD tahap 1–3 serta tabel section. |
| 4 | Pemetaan blok | Identifikasi batas Block 3, 4, dan 5 pada bg00.cat. |
| 5 | Validasi Block 3 | Pemeriksaan geometri dan ekspor OBJ diagnostik. |
| 6 | Ekspor geometri Block 4–5 | block4.obj dan block5.obj berhasil dibuat; vertex dan face dihitung. |
| 7 | Probe atribut vertex | Kandidat stride 28 byte dan kandidat field XYZ, normal, warna, UV. |
| 8 | Diagnostik UV awal | Probe nilai UV pada offset +0x14 dan +0x18 dilakukan. |
| 9 | Ekspor empat varian UV OBJ (2026-11-29) | Skrip berhasil membuat empat OBJ; indeks di luar rentang: 0 pada kedua blok. |
| 10 | Pengarsipan arsip OBJ lama | Dua ZIP ekspor OBJ dipindahkan dari CHDMAN ke folder `obj/`; ZIP lolos uji integritas dan SHA-256 tercatat. |
| 11 | Pengarsipan diagnostik UV (2026-11-29) | Empat OBJ dan laporan skrip diekstrak dari `obj.zip` ke `obj/uv_diagnostics/`; checksum dibuat; ZIP mentah dihapus setelah verifikasi. |
| 12 | Pemeriksaan seam dan topologi | Boundary, komponen, indeks, dan proximity diperiksa. |
| 13 | Inventaris GameData | Jumlah file dan ukuran per ekstensi dicatat. |
| 14 | Konsolidasi hasil teknis | Temuan terukur, hipotesis, dan pekerjaan terbuka dipisahkan dalam dokumentasi. |
| 15 | Persiapan statistik atribut (2026-11-29) | Skrip read-only ditambahkan untuk mengukur distribusi kandidat UV, normal, warna, dan posisi Block 4–5; belum dijalankan pada CAT pengguna. |
| 16 | Perapian arsip OBJ (2026-11-29) | Empat OBJ UV dan laporan dikemas menjadi satu ZIP khusus; ZIP diuji, isi dan checksum diverifikasi, lalu file OBJ lepas dihapus. Repository kini hanya menyimpan ZIP per kelompok arsip. |

## Interpretasi saat ini

Analisis geometri lingkungan telah mencapai ekspor OBJ untuk Block 4–5, pemeriksaan awal atribut/topologi, pembuatan empat varian UV diagnostik, dan pengarsipan seluruh keluaran OBJ sebagai ZIP terpisah per kelompok. File ZIP mentah tidak dipertahankan setelah isi penting diekstrak dan diverifikasi. Interpretasi UV dan normal masih hipotesis; inspeksi visual dengan tekstur dan validasi lintas aset belum dilakukan.

## Tahap lanjutan

1. Inspeksi visual empat OBJ UV dan bandingkan dengan tekstur yang cocok.
2. Validasi atribut vertex dan UV lintas aset.
3. Pemetaan material, tekstur, model, skeleton, animasi, dan level.
4. Spesifikasi format dan parser container.
5. Ekstraksi serta konversi aset ke format runtime.
6. Penentuan runtime/engine dan implementasi sistem dasar Switch.
7. Integrasi satu vertical slice: satu level, karakter, kamera, input, dan interaksi.
8. Build NRO dan pengujian peluncuran.
9. Pengujian menu, loading, level, karakter, UI, audio, dan animasi.
10. Pengujian gameplay dari awal stage sampai selesai/gagal.
11. Optimasi, uji regresi, dan stabilisasi.

Lihat [roadmap lengkap sampai gameplay](PORTING_ROADMAP.md).
