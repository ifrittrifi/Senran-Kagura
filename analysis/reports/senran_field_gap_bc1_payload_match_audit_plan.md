# Rencana audit pencocokan subrentang gap dengan payload DDS BC1

## Tujuan

Menguji apakah irisan 32.768 byte dari lima subrentang pada gap Field CAT cocok byte demi byte dengan payload DDS BC1/DXT1 256×256 satu mip yang memiliki header DDS tervalidasi.

## Dasar ukuran

Untuk BC1/DXT1 256×256:
- blok kompresi: 4×4 texel;
- jumlah blok: 64×64 = 4.096;
- ukuran blok: 8 byte;
- ukuran payload: 4.096×8 = 32.768 byte.

Karena 92 dari 96 gap tepat lima kali 32.768 byte dan 4 sisanya memiliki tail, langkah ini membandingkan setiap slot 32.768 byte dengan payload DDS yang ukurannya sama. Kandidat yang dicari dibatasi pada header tervalidasi dengan format BC1/DXT1, dimensi 256×256, dan mip_count 1. Payload harus berakhir sebelum kandidat DDS berikutnya dan sebelum akhir file.

## Skrip

[senran_field_gap_bc1_payload_match_audit.py](../scripts/senran_field_gap_bc1_payload_match_audit.py)

Skrip:
1. Membaca laporan audit lima subrentang.
2. Menghitung ulang SHA-256 setiap slot 32.768 byte dari CAT asli.
3. Memindai semua CAT dalam direktori Field dengan scanner DDS proyek.
4. Menghitung SHA-256 payload kandidat BC1 256×256 satu mip yang valid terhadap batas kandidat berikutnya.
5. Mencocokkan hash slot gap dengan hash payload DDS dan melaporkan offset kedua sisi.
6. Tidak mengekstrak tekstur dan tidak mengubah file CAT.

Tersedia pemeriksaan awal `--self-test` untuk fungsi hash rentang dan konstanta ukuran payload. Hasil self-test maupun pemindaian CAT belum dijalankan pada saat dokumen ini dibuat.

## Interpretasi dan batasan

- Kecocokan SHA-256 membuktikan bahwa 32.768 byte pada slot sama persis dengan rentang payload DDS yang diperiksa.
- Kecocokan tidak otomatis membuktikan bahwa slot gap adalah resource mandiri; data yang sama dapat digunakan ulang sebagai bagian dari struktur lebih besar.
- Tidak ditemukannya kecocokan bukan bukti bahwa slot bukan tekstur. Pass ini hanya mencakup BC1/DXT1 256×256 satu mip.
- Kecocokan ukuran 32.768 byte sendiri bukan bukti format BC1; bukti yang lebih kuat adalah hash identik dengan payload DDS yang batasnya tervalidasi.
- Cakupan tetap terbatas pada `GameData/Model/Field`.

## Status

Skrip telah ditambahkan ke repository. Menunggu self-test dan eksekusi lokal terhadap data CAT asli sebelum hasil teknis dapat disimpulkan.
