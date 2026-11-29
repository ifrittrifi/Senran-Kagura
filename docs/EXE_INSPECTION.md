# Inspeksi penuh SKBurstReNewal.exe

Dokumen ini adalah arsip dan rekam jejak inspeksi exe. Isinya hanya fakta yang dibaca dari hasil bongkaran exe. Setiap catatan menyebut alamatnya, jadi bisa dicek ulang.

Aturan kerja:
1. **Urutan:** exe dibaca menurut urutan alamat hasil bongkaran (fungsi demi fungsi, dari 0x140001000 ke atas), bukan menurut topik yang dipilih.
2. **Label:** setiap fungsi yang sudah dibaca dicatat di bagian 6 dengan salah satu label berikut.
   - **[baca]**: fungsinya sudah dibaca utuh.
   - **[sebagian]**: hanya sebagian yang dibaca.
   - **[luar-urutan]**: dibaca sebelum dokumen ini, berdasarkan topik, dan harus dibaca ulang saat urutan sampai ke alamatnya.
3. **Isi catatan:** hanya apa yang dilakukan instruksinya. Arti tingkat tinggi hanya ditulis kalau terbukti dari exe, misalnya dari RTTI, nama import, string, atau pemanggil yang sudah dibaca.
4. **Bila terhenti:** lanjutkan dari "Posisi terakhir" di bagian 7.

---

## 1. Sumber

| Item | Nilai |
|---|---|
| File | `SKBurstReNewal.exe` (PC, x86-64, PE32+) |
| Ukuran | 8.247.808 byte |
| SHA-256 | `d1c0f45c620a9b0b69024e7550554a0e8c742480b5f52b41878ff213d962dcfb` |
| Image base | 0x140000000 |

Section (dari `objdump -h`):

| Section | VMA | Ukuran | Offset file | Isi |
|---|---|---|---|---|
| .text | 0x140001000 | 0x406b89 | 0x400 | kode |
| .rdata | 0x140408000 | 0x2f6db0 | 0x407000 | konstanta, string, vtable, RTTI, IAT |
| .data | 0x1406ff000 | 0xcb3ac2 (0x57a00 di file) | 0x6fde00 | data global, sisanya .bss |
| .pdata | 0x1413b3000 | 0x30aec | 0x755800 | tabel RUNTIME_FUNCTION (batas fungsi) |
| .rsrc | 0x1413e4000 | 0x31828 | 0x786400 | resource |
| .reloc | 0x141416000 | 0x25ace | 0x7b7e00 | relokasi |

Alat: GNU objdump 2.42 (Ubuntu) dan Python 3.13. File exe dan hasil disassembly penuh **tidak** disimpan di repo, karena itu aset game. Keduanya dibuat ulang dengan perintah di bagian 2.

---

## 2. Tahap 0: bongkar exe

```sh
objdump -d -M intel SKBurstReNewal.exe > sk.asm
```

Hasilnya sekitar 1 juta baris (39,7 MB) assembly x86-64 sintaks Intel, untuk seluruh .text.

---

## 3. Tahap 1: pemetaan otomatis (selesai)

Perintah:

```sh
python3 analysis/scripts/exe_map.py SKBurstReNewal.exe analysis/exe_map/map
```

Hasilnya ada di `analysis/exe_map/map/`.

Cara batas fungsi ditentukan, semuanya dari isi exe:
1. **Dari .pdata:** setiap entri RUNTIME_FUNCTION memberi alamat awal dan akhir fungsi. Ada **16.617** fungsi.
2. **Fungsi leaf** (tanpa data unwind) diambil dari empat sumber:
   - target `call` langsung,
   - entri vtable dari RTTI,
   - alamat kode tepat setelah padding `int3` (atau di awal .text),
   - alamat kode yang dirujuk lewat `lea`/`mov` rip-relative atau disimpan sebagai pointer di .rdata/.data.

   Ada **9.067** fungsi leaf. Fungsi leaf berakhir di `int3` pertama atau di awal fungsi berikutnya.
3. **Total:** **25.684** fungsi.
4. **Batasan yang tercatat:** ada **1.366** tempat di mana kode masih berlanjut setelah `ret` tanpa padding dan alamat itu tidak dirujuk dari mana pun. Contohnya 0x140001030 (`movss xmm0,[rcx]; ret`). Tempat-tempat ini ditulis di baris "code after ret" pada fungsi yang memuatnya, dan dibaca sebagai bagian dari fungsi tersebut.

Isi `analysis/exe_map/map/`:

| File | Isi |
|---|---|
| `functions.tsv` | indeks semua fungsi menurut alamat: awal, akhir, ukuran, jumlah instruksi, sumber batas (pdata/leaf), jumlah pemanggil, kelas/slot vtable |
| `text_XXXXX.md` | 65 file, satu per 64 KiB .text, berurutan alamat. Per fungsi: slot vtable (kelas RTTI + offset), pemanggil, fungsi yang dipanggil, panggilan tidak langsung (offset vtable), import, string yang dirujuk, konstanta float, global .data yang dibaca/ditulis, kode setelah ret |
| `classes.tsv` | **528** vtable dari RTTI: alamat vtable, nama kelas (dekorasi MSVC), offset, daftar slot |
| `rdata_strings.tsv` | **29.510** string ASCII (≥4 karakter) di .rdata beserta fungsi yang merujuknya |

Import: **385** entri IAT, dengan nama DLL!fungsi dari import directory, tercantum di baris "imports" tiap fungsi.

Melihat isi satu fungsi:

```sh
ASM=sk.asm sh analysis/scripts/exe_fn.sh 140001460
```

---

## 4. Tahap 2: pembacaan berurutan (berjalan)

Urutannya mengikuti `functions.tsv` dari atas ke bawah. Untuk setiap fungsi:
1. Disassembly dibaca utuh dengan `exe_fn.sh`.
2. Fakta dari `text_XXXXX.md` dicek: kelas, pemanggil, string, import.
3. Hasilnya dicatat di bagian 6: alamat, label, dan apa yang dilakukan instruksinya. Offset struct yang diakses ditulis apa adanya.
4. Kalau fungsi memakai fungsi lain yang belum dibaca, itu ditulis sebagai rujukan alamat dan arti fungsi itu tidak ditebak.

Fungsi yang lebih dulu dibaca di luar urutan (bagian 5) tetap dibaca ulang saat urutannya tiba. Catatannya digabung di bagian 6.

---

## 5. Sudah dibaca sebelum dokumen ini [luar-urutan]

Fungsi-fungsi ini dibaca per topik, bukan berurutan. Hasilnya ada di `docs/KNOWLEDGE_BASE.md`. Semuanya dibaca ulang saat urutan sampai ke alamatnya.

| Alamat | Yang dibaca | Catatan |
|---|---|---|
| 0x14002A990 | slot 6 CTmd2Shader: state raster | sebagian |
| 0x140061260, 0x1400645E0 | cari tekstur menurut hash nama di direktori grup / file | utuh |
| 0x14006B950, 0x14006BA00, 0x14006CD10 | susun pose tulang (lokal, global, kompensasi skala) | sebagian |
| 0x14006C690, 0x14006C820 | alokasi array pose instance | sebagian |
| 0x140083D10 | matriks rotasi Euler (diuji numerik: Rx·Ry·Rz) | utuh |
| 0x1400A3A90 | equip default dari cosinfo | utuh |
| 0x1400A4070 | penyusun ID file karakter | sebagian |
| 0x1400A51E0, 0x1400A9090 | indeks rambut, file pack Bura | utuh |
| 0x1400B8E70 | arah cahaya karakter | utuh |
| 0x140130A60 | penggantian tekstur karakter (paruh model H) | sebagian |
| 0x140136BD0 | vfunc +0x108 CRolePlayable: ID file wajah | utuh |
| 0x14013F950, 0x14013FA10 | set/reset override tekstur | utuh |
| 0x14015E3C6–0x14015E467, 0x14015E790 | pass model field, matriks langit | sebagian |
| 0x14017BC30 | integrator fisika (Verlet) | sebagian |
| 0x1402A8670, 0x1402A8760, 0x1402A83E0, 0x1402A84F0, 0x1402AC560 | evaluasi kunci tmo1 (step) | utuh |
| 0x1402B2D80 | set tekstur material ke register | utuh |
| 0x1402BAAB0 | mask vertex runtime | utuh |
| 0x1402BB310, 0x1402BB192–0x1402BB2E0 | bind tekstur CTmd2 saat draw | sebagian |
| 0x1402BB540 | normalisasi tag shader | utuh |
| 0x1402BBDF0 | CTmd2::AddTexture | utuh |
| 0x1402BC2C0–0x1402BC6E0 | CTmd2Instance: init, update frame, matriks group | sebagian |
| 0x1402BD430, 0x1402BD9C0 | CTmd2::Construct (pemetaan header tmd0) | sebagian |
| 0x1402C0110, 0x1402C0590, 0x1402C13A0, 0x1402C19C0 | evaluasi kurva material dan animasi objek | sebagian |
| 0x1402A7700 | matriks lokal motion dari Euler (diuji numerik: Rx·Ry·Rz baris, sama dengan 0x140083D10); hasil diteruskan ke 0x14006E3F0 (belum dibaca) | utuh |
| 0x1402A7FB0 | jalur lokal tulang yang punya pasangan (+0x34 ≥ 0): translasi dinegasi lalu disusun ulang, memanggil 0x140083D10 dan 0x14000AA10 | sebagian |
| 0x1402AB040–0x1402AB0D9, 0x1402AB5D0, 0x1402AB640 | CTmoInstance: rekaman per tulang 0x38 B (+0x30 indeks, +0x32 indeks remap, +0x34 pasangan, default −1); 0x1402AB5D0 mengisi pasangan dari daftar (a,b): rec[b]+0x34 = rec[a]+0x30 | utuh |
| 0x1402A75F0 | loader tmo1: hanya bit 0/1 flag +8 yang dipakai (format kunci) | utuh |
| 0x140021E30, 0x1402BFE10, 0x1402BFE90, 0x1402BFF10, 0x1402C0230, 0x1402C0510, 0x1402C1340, 0x1402A3860 | hash tulang; evaluator kurva lain; pemutar animasi objek; setter m_SasParameter | dari inventaris lama (Lampiran A), sebagian |

---

## 6. Catatan pembacaan berurutan

Format: `alamat (ukuran) [label]`, lalu isi.

### .text 0x140001000 – 0x140010000 (`map/text_00000.md`)

- **140001000** (10 B) [baca]: salin 16 byte `[rcx]` → `[rdx]`, kembalikan `rdx`.
- **140001010** (4 B) [baca]: `xmm0 = 0`, kembalikan vektor nol. Dipakai di 293 slot vtable, antara lain CAdvTarget/CField +0x1b8/+0x1c0.
- **140001020** (21 B) [baca]: `xmm0 = (xmm0.x, xmm1.x, xmm2.x, xmm3.x)`, yaitu menyusun vektor dari 4 skalar. Setelah `ret` ada kode tanpa rujukan di 0x140001030: `return float [rcx+0]`.
- **140001040 / 140001050 / 140001060** (6 B) [baca]: kembalikan float `[rcx+4]` / `[rcx+8]` / `[rcx+0xc]`. 140001050 dan 140001060 adalah slot +0x10/+0x18 (atau +0x8/+0x10) di CVelocityPad, COrientationPad, CAccelerationPad, CPressPad dan CAnalogPad.
- **140001070** (20 B) [baca]: kembalikan salinan `[rcx]` dengan komponen y diganti `xmm1` (shufps 0xe1 menukar x dan y, movss, lalu tukar balik).
- **140001090** (20 B) [baca]: kembalikan salinan `[rcx]` dengan komponen w diganti `xmm1` (shufps 0x27 menukar x dan w).
- **1400010b0** (7 B) [baca]: `[rcx] + [rdx]` (addps).
- **1400010c0** (7 B) [baca]: `[rcx] − [rdx]` (subps).
- **1400010d0** (30 B) [baca]: dot 3 komponen `a.x·b.x + a.y·b.y + a.z·b.z`, disebar ke 4 lane.
- **1400010f0** (30 B) [baca]: panjang kuadrat 3D `[rcx]`, disebar ke 4 lane.
- **140001110** (76 B) [baca]: normalisasi 3D `v / sqrt(dot3(v,v))` per lane (sqrtps, divps). Lane dengan panjang 0 diisi 0. Lane dengan dot = konstanta 0x140437570 (lewat cmpneqps) diisi konstanta 0x14061ead0.
- **140001160** (14 B) [baca]: tulis vtable 0x1404093e8 (CRenderDevice@Tamlib) ke `[rcx]`, kembalikan `rcx`.
- **140001170** (3 B) [baca]: `ret 0`, fungsi kosong. Ada 103 pemanggil, dan dipakai sebagai slot di banyak kelas.
- **140001180** (14 B) [baca]: tulis vtable 0x140409400 (CImmediateRenderDevice@Tamlib), kembalikan `rcx`.
- **140001190** (8 B) [baca]: kembalikan vektor konstanta di 0x1406ab9f0.
- **1400011a0** (23 B) [baca]: ganti komponen y dari `[rcx]` dengan `xmm1` langsung di memori.
- **1400011c0** (22 B) [baca]: tulis `(xmm1, xmm2, xmm3, [rsp+0x28])` ke `[rcx]`.
- **1400011e0** (4 B) [baca]: kembalikan `[rcx]`.
- **1400011f0** (24 B) [baca]: `[rcx].xyz + [rdx].xyz`, dengan w tetap dari `[rcx]`.
- **140001210** (121 B) [baca]: normalisasi 3D seperti 140001110, tetapi kalau panjang kuadrat ≤ 0 vektor dikembalikan tanpa diubah.
- **140001290** (29 B) [baca]: jarak kuadrat 3D `|[rcx] − [rdx]|²` sebagai skalar.
- **1400012b0** (4 B) [baca]: kembalikan `rdx`.
- **1400012c0** (27 B) [baca]: panjang string C di `rcx` (0 kalau byte pertama 0).
- **1400012e0** (28 B) [baca]: kalau `r8 ≠ 0`, panggil 0x1403f7f6e(rcx, rdx, r8). Kembalikan `rcx`. Isi 0x1403f7f6e belum dibaca.
- **140001300** (22 B) [baca]: kalau `r8 = 0` kembalikan `rcx`, selain itu tail-jump ke import `MSVCR110.dll!memmove`. Setelah itu ada kode tanpa rujukan di 0x140001309/0x140001310: salin 1 byte `[rdx]` → `[rcx]`.
- **140001320** (14 B) [baca]: tulis vtable 0x14061ed08 (error_category@std) ke `[rcx]`, kembalikan `rcx`.
- **140001330** (11 B) [baca]: tulis vtable 0x14061ed08 ke `[rcx]`.
- **140001340** (7 B) [baca]: `rcx == rdx`.
- **140001350** (39 B, pdata) [baca]: slot 0 vtable `_Generic_error_category@std`, `error_category@std`, `_Iostream_error_category@std` dan `_System_error_category@std` (destruktor). Tulis vtable 0x14061ed08, lalu kalau `dl & 1` panggil import `MSVCR110.dll!??3@YAXPEAX@Z` (operator delete). Kembalikan `rcx`.
- **140001380** (3 B) [baca]: kembalikan dword `[rcx]`.
- **140001390** (5 B) [baca]: kembalikan qword `[rcx+8]`.
- **1400013a0** (10 B) [baca]: `[rcx] = edx`, `[rcx+8] = r8`, kembalikan `rcx`.
- **1400013b0** (22 B) [baca]: benar kalau `[rcx+8] == [rdx+8]` dan `[rcx] == [rdx]`.
- **1400013d0** (11 B) [baca]: `[rdx] = r8d`, `[rdx+8] = rcx`, kembalikan `rdx`.
- **1400013e0** (55 B, pdata) [baca]: panggil vfunc +0x18 objek `rcx` (argumen `edx`, hasil ke stack), lalu bandingkan hasilnya `{dword, qword+8}` dengan `[r8]`.
- **140001420** (17 B) [baca]: benar kalau `rcx == [rdx+8]` dan `r8d == [rdx]`.
- **140001440** (14 B) [baca]: tulis vtable 0x140437458 (`_Generic_error_category@std`), kembalikan `rcx`.
- **140001450** (8 B) [baca]: slot +0x8 `_Generic_error_category`, kembalikan pointer string "generic" (0x1404370e0).
- **140001460** (98 B, pdata) [baca]: slot +0x10 `_Generic_error_category`. Panggil import `MSVCP110.dll!?_Syserror_map@std@@YAPEBDH@Z` dengan `r8d`. Hasilnya (atau string "unknown error" kalau NULL) ditulis ke objek string di `rdx` (+0x18 = 15, +0x10 = 0, +0 = 0) lewat 0x1400050d0 (belum dibaca). Kembalikan `rdx`. Pemanggil: 140001500.

---

## 7. Posisi terakhir dan cara melanjutkan

- **Sudah dibaca berurutan:** 0x140001000 sampai 0x1400014c2, yaitu 39 entri `functions.tsv` (40 fungsi termasuk entri tanpa rujukan di 0x140001030).
- **Fungsi berikutnya:** **0x1400014d0** (22 B), lalu 0x1400014f0, dan seterusnya sesuai `functions.tsv`.
- **Sisa:** sekitar 25.645 fungsi.

Langkah melanjutkan:
1. Buat ulang `sk.asm` (bagian 2). Kalau `map/` perlu diperbarui, jalankan `exe_map.py` (bagian 3).
2. Ambil alamat berikutnya dari `functions.tsv` setelah posisi terakhir.
3. Baca dengan `exe_fn.sh ALAMAT`, catat di bagian 6 dengan format yang sama, lalu perbarui bagian 7 dan 8.

---

## 8. Rekam jejak langkah

| # | Tanggal (WIB) | Langkah | Hasil |
|---|---|---|---|
| 1 | 2026-11-29 | `objdump -d -M intel` seluruh exe → `sk.asm` | 39,7 MB, ±1 juta baris |
| 2 | 2026-11-29 s/d 30 | Pembacaan per topik [luar-urutan] | Bagian 5 dan `docs/KNOWLEDGE_BASE.md` |
| 3 | 2026-11-30 01:50 | Peta awal kelas dari RTTI (percobaan) | 508 kelas, 528 vtable |
| 4 | 2026-11-30 02:00 | `exe_map.py` versi 1: batas dari .pdata, target call, vtable, padding `int3` | 25.638 fungsi |
| 5 | 2026-11-30 02:10 | Tambah sumber batas: rujukan `lea`/`mov` ke kode dan pointer di .rdata/.data. Tandai kode setelah `ret` tanpa rujukan | 25.684 fungsi, 1.366 tanda |
| 6 | 2026-11-30 02:15 | Tambah indeks string .rdata dan perujuknya | 29.510 string |
| 7 | 2026-11-30 02:20 | Gabungkan isi lama dokumen ini ke Lampiran A. Arsipkan peta ke `analysis/exe_map/map/`, skrip ke `analysis/scripts/` | Commit repo |
| 8 | 2026-11-30 02:20 | Pembacaan berurutan 0x140001000 – 0x1400014c2 | 40 fungsi [baca], bagian 6 |
| 9 | 2026-11-30 02:40 | [luar-urutan] Telusuri kedipan tulang: 0x1402A7700, 0x1402A7FB0, CTmoInstance 0x1402AB0xx/0x1402AB5D0, loader 0x1402A75F0. Simulasi pose pl09 (step sampling) atas semua motion dasar | Lompatan besar antar-frame ada di data kunci sendiri (contoh guard_air f199–201). Jalur tulang berpasangan (+0x34) belum ada di viewer; pengisi daftar pasangan belum ditemukan |
| 10 | 2026-11-30 03:10 | [luar-urutan] Kedipan pl34: `analysis/scripts/senran_pose_sim.py` (matematika viewer 0.8.8) atas 123 motion dasar pl34 + plcmn, model 28_00_H, pl34_00_H, hr86_H. log.txt pengguna: viewer yang berjalan 0.8.4 (sebelum step sampling 0.8.6) | Tubuh dan wajah: tidak ada lonjakan A→B→A dari data. Rambut atk_arts_01/02: osilasi 8 frame yang tertulis di kunci pl34_atk_arts_0x_hr (rotasi x f258–322: -3365, -1938, 1201, 4340, 5767, …), exe memutarnya sama. Release viewer-latest berisi 0.8.8, unduhan 0 |
| 11 | 2026-11-30 03:20 | [luar-urutan] Celah data: cbuffer b3 `Outline` tidak diisi viewer. RDEF blob DXBC (16 blob berisi string `Outline`, 23 GLSL memakai binding 3), penulis 0x140DA5980: init 0x1402A1840 (dibaca utuh), penulis per objek 0x14013AB18 (sebagian) | Layout + nilai awal tercatat di KNOWLEDGE_BASE. Diterapkan di viewer 0.8.9. Belum: penulis ulang ToonLightDir (12 lokasi), jalur pass outline (mask 0x4000 di 0x1402B02B9, 0x1402C558C, 0x1402C659E, 0x1402C6DA5, 0x1402C70DA) |

---

## Lampiran A: isi dokumen ini sebelumnya (inventaris per topik)

Isi di bawah ini disalin apa adanya dari versi sebelumnya dokumen ini. Inventaris mentahnya ada di `analysis/exe_inventory/`. Hasil ini juga [luar-urutan] dan dicek ulang saat pembacaan berurutan sampai ke alamatnya. Catatan: angka kelas/vtable di sini (490/501) berasal dari pemindaian lama. Peta baru di bagian 3 menemukan 528 vtable.


Peta exe yang dipakai sebagai rujukan semua tahap. Inventaris mentah: `analysis/exe_inventory/` (daftar file sumber `.cpp`, nama fungsi dari string debug, kelas RTTI, vtable). Rincian format: [KNOWLEDGE_BASE.md](KNOWLEDGE_BASE.md).

## Bagian (section)

| Section | VA | File offset | Ukuran |
|---|---|---|---|
| .text | 0x140001000 | 0x400 | 0x406B89 |
| .rdata | 0x140408000 | 0x407000 | 0x2F6DB0 |
| .data | 0x1406FF000 | 0x6FDE00 | 0x57A00 |
| .pdata | 0x1413B3000 | 0x755800 | 0x30AEC |

## Impor (ringkas)

D3D11 (`D3D11CreateDeviceAndSwapChain`, `D3DX11GetImageInfoFromMemory`), DirectInput8, WinMM `timeBeginPeriod`, Steam API, MSVCR110/MSVCP110, CRI middleware (ADX2/Atom audio, Mana video, File System) terhubung statis.

## Isi yang terpetakan

| Data | Lokasi | Keterangan |
|---|---|---|
| File sumber | 83 string `.cpp` | modul: Adv, Engine (Effect, File, Motion, Touch), Game (Camera, Global, Obj, Physics, Placement, Scene, Sound), Menu, Ui, Source_Dx11 (Tmd2, Tmo, Tcm) |
| Nama fungsi | 228 string `Kelas::Fungsi` | dari pesan error/log |
| Kelas | 490 RTTI, 501 vtable | `analysis/exe_inventory/vtables.txt` (alamat semua metode virtual) |
| Tabel material → shader | file 0x7066D0, 209 × 56 B | `SHADER_TABLE.md` |
| Blob DXBC | 439 | `senran_exe_shader_extract.py` |
| Nama tulang dasar | file 0x605EE0 | root, ido, hips, thorax, lback, elbow_R, hand_R, weapon_R, … |
| Tabel CRC-32 hash tulang | VA 0x14060FCC0 | dipakai 0x140021E30 |
| Evaluator kurva material | 0x1402C0110 (key), 0x1402BFE10 (tabel per frame), 0x1402C0230 / 0x1402BFE90 (pecahan frame), 0x1402BFF10 (sudut) | `CTmd2MatAnimePlayer` (vtable 0x1406A72F0) |
| Penerapan kurva ke cbuffer | 0x1402C19C0 | tulis `m_Param` 0x1411A37E0+4i; i = 19 → `m_AlphaParam.x` |
| Pemutar animasi objek | 0x1402C1340 (waktu += kecepatan, wrap), 0x1402C0510 (evaluasi) | `CTmd2ObjAnimePlayer` (vtable 0x1406A7320) |
| cbuffer Param | 0x1411A37A0 | m_ModelMatrix, m_Param (+0x40), m_AlphaParam (+0xC0) |
| cbuffer Color | 0x1411A36D0 | … m_SasParameter (+0xA0 = 0x1411A3770), awal (0.4, 0.3, 0.3, 2.5) |
| Evaluator Euler animasi | 0x1402A8760, 0x140083D10 | konstanta 2π/65535, urutan Rz·Ry·Rx |

## Kelas kunci untuk tahap berikutnya

| Kelas | vtable | Dipakai untuk |
|---|---|---|
| CActPlayable | 0x1406275F8 (34 metode) | karakter pemain (state, gerak, serangan) |
| CPlayerCtrl | 0x14064EB28 | pembuatan pemain, kostum |
| CChkPolyTch | 0x140623478 | collision poligon (`touch_*`) |
| CField | 0x14062C9F8 (95 metode) | stage, parameter stage |
| CTmd2MatAnime / Player | 0x1406A7310 / 0x1406A72F0 | kurva material (selesai) |
| CTmd2ObjAnime / Player | 0x1406A7300 / 0x1406A7320 | animasi node model stage |
| CTmoMovable | 0x1406A6288 | gerak root dari motion |
| CParticlePhysics | — | fisika rambut/kain/payudara |
| CActionCtrl, CAtkHitCtrl | — | skrip aksi, hitbox |
| CBrainAI, CEnemyCtrl | — | AI musuh |
| CGameSaveCtrl, CPcSaveSystem | — | save, flag unlock (cheat) |

## Status inspeksi

- Selesai: section, impor, string, RTTI/vtable, tabel shader, hash tulang, kurva material dan pemutarnya, cbuffer global.
- Berlangsung: sumber nilai `m_SasParameter` per frame (setter 0x1402A3860 tidak punya pemanggil langsung di disassembly linear).
- Berikutnya: CChkPolyTch (collision), CActPlayable/CPlayerCtrl (gerak), cosinfo/plbodyscl loader, parameter stage (fog/cahaya).
