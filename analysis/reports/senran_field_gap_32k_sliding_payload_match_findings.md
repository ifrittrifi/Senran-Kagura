# Temuan audit sliding-window payload 32 KiB pada gap Field

## Hasil aktual

Audit read-only memproses 96 CAT Field dan 96 catatan gap. Sebanyak 85 gap memenuhi syarat untuk dibandingkan, dengan 139 hash irisan gap unik. Pemindaian memvalidasi 5.597 payload DDS/resource berukuran minimal 32 KiB dan menghitung 884.260 jendela 32 KiB pada interval 4 KiB. Dari jendela tersebut, 502.991 hash unik ditemukan.

Rincian payload yang divalidasi:
- BC1/DXT1: 5.180
- BC2/DXT3: 11
- BC3/DXT5: 328
- DX10 extended header: 69
- RGB/other (24 bpp): 9

Tidak ditemukan kecocokan SHA-256: 0 hash irisan gap cocok dengan jendela payload dan 0 kemunculan irisan cocok. Bagian ERRORS menyatakan None. Tidak ada DDS yang diekstrak dan CAT asli tidak diubah.

## Interpretasi

Hasil ini merupakan perluasan nyata dibanding audit exact-size sebelumnya: kali ini payload yang lebih besar dari 32 KiB juga diperiksa, dan hasil aktual mencakup BC1, BC2, BC3, DX10 extended-header, serta RGB24. Dengan demikian, tidak ada bukti bahwa salah satu dari 139 irisan gap 32 KiB merupakan salinan byte persis dari jendela 32 KiB yang diuji pada 5.597 payload tervalidasi.

Namun, hasil nol bukan bukti bahwa 96 gap bukan data tekstur atau resource. Metode hanya menguji jendela 32 KiB pada kelipatan 4 KiB; offset yang tidak sejajar dengan langkah tersebut dapat terlewat. Fragmen yang lebih pendek dari 32 KiB, format yang tidak didukung/terdeteksi, resource non-DDS, dan model payload dengan keterbatasan tetap belum tersingkirkan. Model RGB24 mengasumsikan data tightly packed; dukungan DX10 BC7 tetap mengikuti batasan skrip.

## Kesimpulan dan tindak lanjut

Percobaan exact-match sliding-window 32 KiB selesai untuk cakupan yang tercatat, tetapi identifikasi isi 96 gap masih terbuka. Langkah lanjutan yang lebih bernilai adalah memperluas pencarian ke ukuran fragmen lebih kecil dan offset byte yang lebih rapat pada rentang kandidat prioritas, atau melakukan klasifikasi struktur internal gap berdasarkan pola header/entropi/relasi identifier. Jangan menandai identifikasi gap selesai hanya karena tidak ada kecocokan.

Laporan mentah: [senran_field_gap_32k_sliding_payload_match_audit.txt](senran_field_gap_32k_sliding_payload_match_audit.txt).
Skrip: [senran_field_gap_32k_sliding_payload_match_audit.py](../scripts/senran_field_gap_32k_sliding_payload_match_audit.py).
Rencana: [senran_field_gap_32k_sliding_payload_match_plan.md](senran_field_gap_32k_sliding_payload_match_plan.md).
