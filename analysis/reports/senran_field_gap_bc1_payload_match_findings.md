# Temuan audit pencocokan irisan gap dengan payload DDS BC1

## Ringkasan hasil

Audit lokal mencakup 96 Field CAT tanpa kesalahan pemindaian. Dari 96 catatan gap, 85 memenuhi syarat untuk diproses sebagai slot 32.768 byte. Hasil perbandingan:

- Kandidat DDS diperiksa: 6.648
- Hash irisan gap unik: 139
- Hash payload BC1/DXT1 256×256 satu mip unik: 82
- Hash irisan yang cocok persis dengan payload DDS: **0**
- Total kejadian irisan yang cocok: **0**

Tidak ditemukan kecocokan SHA-256 persis antara slot gap 32.768 byte dan payload DDS BC1/DXT1 256×256 satu mip yang tervalidasi.

## Interpretasi

Hasil ini tidak mendukung hipotesis terbatas bahwa slot gap yang diuji merupakan salinan byte persis dari payload DDS BC1/DXT1 256×256 satu mip yang terdeteksi pada Field CAT.

Hasil nol kecocokan **tidak** membuktikan bahwa gap bukan tekstur atau bukan data grafis. Pencarian hanya mencakup BC1/DXT1 dengan dimensi 256×256 dan satu mip. Irisan gap mungkin merupakan fragmen, data terkompresi dengan format/ukuran lain, resource yang tidak terdeteksi, atau struktur lain yang belum dipahami.

Hash yang berulang di antara irisan gap tetap hanya membuktikan identitas byte pada rentang yang dibandingkan; bukan batas tekstur atau makna resource.

## Batas audit

- Read-only; tidak mengekstrak DDS dan tidak mengubah CAT asli.
- Hanya membandingkan hash SHA-256 atas irisan 32.768 byte yang memenuhi syarat.
- Kandidat pembanding dibatasi pada payload BC1/DXT1 256×256, satu mip, dengan batas payload yang lolos validasi terhadap kandidat berikutnya atau batas file.
- Tidak ada kesimpulan tentang format lain, dimensi lain, mipmap lain, atau kecocokan parsial.

## Berkas

- Laporan mentah: [senran_field_gap_bc1_payload_match_audit.txt](senran_field_gap_bc1_payload_match_audit.txt)
- Skrip: [senran_field_gap_bc1_payload_match_audit.py](../scripts/senran_field_gap_bc1_payload_match_audit.py)
- Rencana awal: [senran_field_gap_bc1_payload_match_audit_plan.md](senran_field_gap_bc1_payload_match_audit_plan.md)
