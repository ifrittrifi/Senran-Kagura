# Validasi Batas Payload DDS — bg00.cat

## Sumber dan ruang lingkup

- Sumber: `GameData/Model/Field/bg00.cat`
- Ukuran sumber: 69,568,256 byte.
- Input audit: [senran_cat_dds_signature_scan.txt](senran_cat_dds_signature_scan.txt).
- Pemindai: [senran_cat_dds_signature_scan.py](../scripts/senran_cat_dds_signature_scan.py).
- Sumber CAT tetap read-only; tidak ada payload tekstur yang diekstrak.

## Ringkasan hasil

Pemindai menemukan **102 kandidat header DDS tervalidasi**. Pemeriksaan lanjutan menghitung panjang payload berdasarkan format block-compressed dan jumlah mipmap, lalu membandingkan akhir payload dengan offset kandidat berikutnya.

| Format | Jumlah |
|---|---:|
| BC1 / DXT1 | 85 |
| BC3 / DXT5 | 15 |
| Header DX10 | 2 |
| **Total** | **102** |

Kandidat DX10 berada pada offset `0x41D831C` dan `0x42183B0`, keduanya berukuran 512×512, dengan `dxgi_format=98`.

## Metode penghitungan

- BC1/DXT1: 8 byte per blok 4×4 piksel.
- BC3/DXT5: 16 byte per blok 4×4 piksel.
- Header DDS standar: 128 byte.
- Header DDS DX10: 148 byte.
- Ukuran setiap mip dihitung dari jumlah blok 4×4; dimensi dibagi dua pada setiap level berikutnya, dengan ukuran minimum 1×1.
- Header dengan `mip_count=1` dihitung sebagai satu level mip.

Ini adalah pemeriksaan aritmetika terhadap metadata header, bukan ekstraksi atau decoding tekstur.

## Konsistensi batas

Dari 101 pasangan kandidat berurutan:

- **86 pasangan (85.1%)**: akhir header + payload kandidat sebelumnya tepat sama dengan offset kandidat berikutnya.
- **15 pasangan**: kandidat berikutnya dimulai 796–1,328 byte setelah akhir payload terhitung.
- Tidak ada pasangan yang menunjukkan kandidat berikutnya dimulai sebelum akhir payload terhitung.

Lima belas ruang tambahan tersebut perlu diperiksa untuk menentukan apakah berisi padding, metadata, atau record CAT lain. Jangan menganggapnya sebagai korupsi atau langsung memasukkannya ke payload tekstur.

Payload kandidat terakhir berakhir pada offset 69,568,068; tersisa 188 byte sampai akhir file.

## Interpretasi dan batasan

Kecocokan batas yang persis pada 86 pasangan merupakan bukti kuat bahwa sebagian besar signature menunjuk ke payload tekstur block-compressed yang nyata, bukan sekadar false positive header. Namun, ini belum membuktikan:
- identitas visual setiap tekstur;
- relasi tekstur dengan material atau mesh tertentu;
- struktur metadata di antara 15 pasangan yang memiliki ruang tambahan;
- bahwa semua variasi format dan mipmap pada CAT lain mengikuti pola yang sama.

Belum ada tekstur proprietary yang diekstrak atau dimasukkan ke repository. Langkah berikutnya adalah memeriksa ruang tambahan, memetakan metadata/material, lalu mencocokkan tekstur secara lokal dengan empat varian OBJ UV diagnostik.

## Artefak

- [Laporan pemindaian DDS mentah](senran_cat_dds_signature_scan.txt)
- [Skrip pemindai read-only](../scripts/senran_cat_dds_signature_scan.py)
- [Riset format tekstur CAT](texture_format_research.md)
