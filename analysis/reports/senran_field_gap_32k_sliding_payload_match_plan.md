# Rencana audit sliding-window payload 32 KiB

## Alasan
Audit sebelumnya hanya menerima payload DDS dengan ukuran total tepat 32 KiB. Hasil aktualnya memuat 214 payload dan semuanya BC1/DXT1. Audit berikutnya perlu mencari irisan 32 KiB di dalam payload yang lebih besar, bukan hanya membandingkan payload dengan ukuran total persis 32 KiB.

## Metode
- Gunakan 85 gap yang memenuhi syarat dan lima slot 32 KiB yang sama.
- Pindai semua CAT Field dan gunakan model ukuran payload dari audit all-format sebelumnya.
- Terima payload yang tervalidasi batasnya dan berukuran minimal 32 KiB.
- Hash setiap jendela 32 KiB pada interval 4 KiB di dalam payload.
- Bandingkan hash jendela tersebut dengan hash slot gap.
- Catat format, file, offset header, offset jendela, dimensi, mip, dan ukuran payload.
- Sertakan hitungan payload per format, jumlah jendela, serta error.

## Batas interpretasi
- Kecocokan persis hanya membuktikan identitas byte untuk jendela 32 KiB.
- Interval 4 KiB tidak menguji semua kemungkinan offset; kecocokan dengan pergeseran selain kelipatan 4 KiB dapat terlewat.
- Tidak menguji kecocokan yang lebih pendek dari 32 KiB.
- Mewarisi batas model ukuran RGB24 tightly packed dan DX10 BC7 Texture2D satu elemen.
- Hanya format yang dideteksi dan divalidasi oleh pemindai yang dapat diuji.
- Audit read-only; tidak mengekstrak DDS dan tidak mengubah CAT asli.

## Status
Skrip disiapkan; belum dijalankan di Termux. Self-test dan pemindaian lokal masih menunggu hasil.

Skrip: [senran_field_gap_32k_sliding_payload_match_audit.py](../scripts/senran_field_gap_32k_sliding_payload_match_audit.py).
