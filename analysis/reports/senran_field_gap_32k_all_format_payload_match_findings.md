# Temuan audit pencocokan gap 32 KiB dengan payload DDS

## Ringkasan hasil

- CAT Field dipindai: 96.
- Kandidat DDS diperiksa: 6.648.
- Catatan gap diparsing: 96.
- Gap yang memenuhi syarat untuk lima slot 32 KiB: 85.
- Hash irisan gap unik: 139.
- Payload tervalidasi dengan ukuran tepat 32 KiB: 214.
- Hash payload unik: 89.
- Kecocokan SHA-256 persis: 0.
- Kemunculan irisan gap yang cocok: 0.

## Distribusi format yang benar-benar masuk hasil

Laporan hanya mencatat:

- BC1/DXT1: 214 payload.

Tidak ada entri BC2/DXT3, BC3/DXT5, BC4, BC5, DX10 BC7, atau RGB24 pada distribusi payload berukuran 32 KiB. Dengan demikian, meskipun skrip menyediakan model perhitungan untuk format-format tersebut, hasil aktual ini **tidak membuktikan bahwa payload format lain ikut diuji** pada dataset ini. Seluruh 214 payload yang dibandingkan adalah BC1/DXT1.

## Interpretasi

Tidak ada irisan gap 32 KiB yang identik byte demi byte dengan payload BC1/DXT1 32 KiB yang tervalidasi dan terdeteksi dalam CAT Field. Hasil ini memperluas pengujian sebelumnya dari satu kombinasi BC1 256×256 satu mip ke semua payload BC1 terdeteksi yang total ukurannya tepat 32 KiB.

Hasil negatif ini tidak membuktikan bahwa gap bukan tekstur atau aset. Pengujian belum mencakup:
- kecocokan parsial atau rentang yang bergeser;
- payload dengan ukuran selain 32 KiB;
- format yang tidak terdeteksi atau tidak didukung oleh pemindai;
- resource non-DDS atau data terkompresi/terenkode lain;
- kemungkinan kesalahan asumsi ukuran payload atau batas resource.

Laporan tidak memiliki bagian `ERRORS`; 96 CAT dan 96 catatan gap berhasil diproses sesuai ringkasan yang dicetak.

## Batas metode

- Membandingkan SHA-256 penuh untuk lima slot 32 KiB pada 85 gap yang memenuhi syarat.
- Payload DDS dihitung 32 KiB dan hanya di-hash jika ujung payload tidak melewati header DDS berikutnya atau batas CAT.
- Model RGB24 mengasumsikan baris tightly packed dan tidak memodelkan pitch/row padding.
- BC7 dibatasi ke DXGI format 98, Texture2D, array_size=1.
- Hasil hash hanya membuktikan identitas byte pada rentang yang dibandingkan.
- Audit bersifat read-only; tidak ada DDS diekstrak dan CAT asli tidak dimodifikasi.

## Kesimpulan dan langkah berikut

Percobaan exact-match 32 KiB ini selesai dengan nol kecocokan, tetapi identitas 96 gap tetap belum diketahui. Langkah berikut yang paling informatif adalah memperluas pencocokan ke ukuran payload lain serta pencarian parsial/bergeser, setelah memastikan cakupan format yang benar-benar dihasilkan pemindai. Jangan menaikkan status investigasi gap menjadi selesai hanya berdasarkan hasil negatif ini.

## Artefak

- Laporan mentah: [senran_field_gap_32k_all_format_payload_match_audit.txt](senran_field_gap_32k_all_format_payload_match_audit.txt)
- Skrip: [senran_field_gap_32k_all_format_payload_match_audit.py](../scripts/senran_field_gap_32k_all_format_payload_match_audit.py)
- Rencana: [senran_field_gap_32k_all_format_payload_match_plan.md](senran_field_gap_32k_all_format_payload_match_plan.md)
