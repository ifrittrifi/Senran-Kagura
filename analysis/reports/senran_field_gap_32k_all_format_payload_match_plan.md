# Rencana audit pencocokan payload 32 KiB lintas format DDS

## Tujuan

Memperluas audit sebelumnya yang hanya membandingkan slot gap 32.768 byte dengan payload BC1/DXT1 256×256 satu mip. Audit baru mencari payload DDS tervalidasi dari semua format yang saat ini memiliki model ukuran yang didukung, selama ukuran payload totalnya tepat 32.768 byte.

## Cakupan format

- BC1/DXT1 dan BC4: 8 byte per blok 4×4.
- BC2/DXT3, BC3/DXT5, dan BC5: 16 byte per blok 4×4.
- DX10 BC7: hanya DXGI format 98, Texture2D, array_size=1.
- RGB24: ukuran tightly packed width × height × 3 untuk setiap mip, sesuai pola yang diamati pada Field CAT. Pitch/row padding tidak dimodelkan.

Setiap kandidat hanya di-hash jika payload yang dihitung berakhir sebelum header DDS kandidat berikutnya atau batas file CAT. Gap yang dibandingkan tetap lima slot 32.768 byte pada 85 catatan yang memenuhi syarat.

## Metode

1. Baca 96 rentang dari laporan audit RGB24.
2. Hash lima slot 32 KiB pada tiap gap yang memenuhi syarat.
3. Pindai seluruh CAT Field dan validasi ukuran payload dengan model format di atas.
4. Ambil hanya payload dengan ukuran total tepat 32 KiB dan batas akhir valid.
5. Bandingkan SHA-256, lalu laporkan lokasi header dan payload untuk kecocokan.

## Batas interpretasi

- Kecocokan hash membuktikan identitas byte untuk dua rentang 32 KiB, bukan identitas material atau fungsi tekstur.
- Tidak ada kecocokan tidak menyingkirkan kecocokan parsial, payload berukuran lain, format/resource yang belum didukung, atau encoding non-DDS.
- Model RGB24 mengasumsikan row tightly packed; pitch khusus per file belum diperhitungkan.
- BC7 dibatasi pada satu elemen Texture2D; array, cubemap, volume, dan format DXGI lain tidak dicakup.
- Audit read-only: tidak mengekstrak DDS dan tidak mengubah CAT asli.

## Status

Skrip sudah ditambahkan ke repo dan menyediakan opsi --self-test. Eksekusi self-test dan pemindaian CAT lokal menunggu hasil dari lingkungan Termux.

Skrip: [senran_field_gap_32k_all_format_payload_match_audit.py](../scripts/senran_field_gap_32k_all_format_payload_match_audit.py).
