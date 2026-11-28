# Catatan status penelitian

Tanggal migrasi: 2026-11-29

Repositori ini menjadi lokasi utama pekerjaan SENRAN KAGURA Burst Re:Newal. Skrip diagnostik dan laporan teks dari tahapan sebelumnya telah dipindahkan ke direktori `analysis/`.

## Batasan interpretasi

- Kandidat layout vertex 28 byte belum sepenuhnya dikonfirmasi.
- Penamaan field seperti normal, warna, UV0, dan UV1 masih perlu validasi lintas aset.
- Hasil proximity dan component audit tidak boleh dianggap bukti pasti adanya sambungan atau kerusakan mesh.
- Laporan inventaris GameData penuh berukuran sekitar 2.1 MB tidak berhasil diambil melalui konektor GitHub saat migrasi. Skrip pembuat laporan telah dipindahkan sehingga laporan dapat dibuat ulang pada perangkat lokal.

## Kebijakan data

Jangan commit file game asli, dump CAT lengkap, tekstur proprietary, atau arsip aset yang tidak memiliki izin redistribusi. Commit hanya skrip, laporan analisis, dokumentasi, dan output diagnostik yang dibuat selama penelitian.
