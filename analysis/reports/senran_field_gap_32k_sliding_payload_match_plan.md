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

## Pemeriksaan skrip dan status
Kode telah ditinjau. Self-test diperluas agar menguji hashing rentang, deteksi jendela yang dimulai pada offset +4 KiB, dan penolakan payload yang melewati kandidat header berikutnya, selain kalkulasi ukuran BC1/BC3/RGB24. Perubahan self-test belum dijalankan; tidak ada klaim PASS.

Skrip disiapkan; belum dijalankan di Termux. Pemindaian CAT lokal masih menunggu hasil.

Skrip: [senran_field_gap_32k_sliding_payload_match_audit.py](../scripts/senran_field_gap_32k_sliding_payload_match_audit.py).


## Status eksekusi

Audit lokal telah dijalankan pada 96 CAT Field. Hasil aktual: 5.597 payload tervalidasi berukuran minimal 32 KiB, 884.260 jendela diperiksa, dan tidak ada kecocokan SHA-256 dengan 139 hash irisan gap unik. Rincian format serta batas interpretasi dicatat dalam [temuan audit](senran_field_gap_32k_sliding_payload_match_findings.md) dan [laporan mentah](senran_field_gap_32k_sliding_payload_match_audit.txt).