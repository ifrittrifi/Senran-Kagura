# Roadmap Porting — SENRAN KAGURA Burst Re:Newal (PC) ke Nintendo Switch

Urutan kerja dari pembacaan aset sampai gameplay. Status hanya berubah setelah ada bukti (data asli, log, atau uji di Switch). Rincian teknis: [RESEARCH_STATUS.md](RESEARCH_STATUS.md). Status per folder data: [GAMEDATA_MAP.md](GAMEDATA_MAP.md).

## Posisi saat ini

<badge color="warning">TAHAP 3 — RUNTIME DASAR DI SWITCH (VIEWER) · BERLANGSUNG</badge>

- **Aset utama terbaca** dan sudah diuji pada data asli: container CAT, model tmd0, material, tekstur DDS/GNF, skeleton, animasi tmo1.
- **Viewer NRO berjalan di Switch**: stage bertekstur dengan air/air terjun bergerak; karakter (wajah + rambut + kostum) dengan animasi.
- **Belum ada gameplay.** Logika game (kontrol, pertarungan, AI, misi, menu, save) berada di exe x86-64 dan harus ditulis ulang.

## Legenda status

| Label | Arti |
|---|---|
| ![SELESAI](../assets/status-selesai-teks.svg) | Berhasil sesuai cakupan dan bukti yang tercatat. |
| ![GAGAL](../assets/status-gagal.svg) | Pengujian gagal dan hasilnya telah diverifikasi. |
| ![BERLANGSUNG](../assets/status-berlangsung-kuning.svg) | Sedang dikerjakan atau baru selesai sebagian. |
| ![DITUNDA](../assets/status-ditunda-putih.svg) | Dihentikan sementara berdasarkan keputusan/prioritas. |
| ![BELUM DIKERJAKAN](../assets/status-belum-dikerjakan.svg) | Belum dikerjakan. |

## Tahap 1–2: format aset

| No. | Pekerjaan | Status | Bukti |
|---|---|---|---|
| 1 | Inventaris instalasi dan `GameData` (9.733 file) | ![SELESAI](../assets/status-selesai-teks.svg) | [GAMEDATA_MAP.md](GAMEDATA_MAP.md) |
| 2 | Container CAT (tabel bertingkat type 0/1, daftar nama) | ![SELESAI](../assets/status-selesai-teks.svg) | 4.038 CAT `Model/` terbaca tanpa error |
| 3 | Tekstur: bundle DDS, cubemap (96 "gap" besar = 5 face cubemap), GNF PS4 1D-thin | ![SELESAI](../assets/status-selesai-teks.svg) | bg00 102/102 DDS, bg26 72/72 GNF, hasil visual benar |
| 4 | Model tmd0: vertex (mask atribut), index, submesh, UV0/UV1 | ![SELESAI](../assets/status-selesai-teks.svg) | 13 stage termuat di Switch, overlay UV tepat |
| 5 | Material: draw group, aliran ref, slot tekstur, parameter, tag shader | ![SELESAI](../assets/status-selesai-teks.svg) | bg00 16/16 model, kostum (status rusak disembunyikan) |
| 6 | Shader PC (439 DXBC di exe) + disassembler sendiri | ![SELESAI](../assets/status-selesai-teks.svg) | rumus air terjun & air dari shader asli |
| 7 | Skeleton (inverse-bind + tulang) dan skinning | ![SELESAI](../assets/status-selesai-teks.svg) | kostum 134, wajah 74, rambut 65 tulang |
| 8 | Animasi tmo1 (9 kanal/tulang, konstanta & urutan Euler dari exe) | ![SELESAI](../assets/status-selesai-teks.svg) | pose pl00_ntrl00 benar; C++ = prototipe Python |
| 9 | Alat ekstraksi (DDS/GNF→DDS/PNG, tmd0→OBJ) | ![SELESAI](../assets/status-selesai-teks.svg) | `analysis/scripts/` |
| 10 | Collision (`touch_*`, `Binary/Touch`), NaviMesh | ![BELUM DIKERJAKAN](../assets/status-belum-dikerjakan.svg) | — |
| 11 | Efek partikel (`effect`), UI, font, teks, ilustrasi | ![BELUM DIKERJAKAN](../assets/status-belum-dikerjakan.svg) | — |
| 12 | Audio CRI (ACB/AWB), video USM | ![BELUM DIKERJAKAN](../assets/status-belum-dikerjakan.svg) | format standar, belum diuji |
| 13 | Data game `Binary/*` (aksi, parameter, misi, physics), `Placement` | ![BELUM DIKERJAKAN](../assets/status-belum-dikerjakan.svg) | — |
| 14 | Aturan pasangan karakter–rambut–kostum–kulit | ![BERLANGSUNG](../assets/status-berlangsung-kuning.svg) | sementara: `plNN` + `hrNN` + `Costume/Ninja/NN_00` |

## Tahap 3: runtime Switch (viewer → engine)

| No. | Pekerjaan | Status | Bukti |
|---|---|---|---|
| 15 | Build NRO otomatis (GitHub Actions, rilis `viewer-latest`) | ![SELESAI](../assets/status-selesai-teks.svg) | build hijau tiap push |
| 16 | Viewer stage: muat CAT dari SD dengan struktur `GameData` asli | ![SELESAI](../assets/status-selesai-teks.svg) | log Switch: 13 CAT, 0 gagal |
| 17 | Tekstur DDS/GNF di GPU Switch, air terjun & air bergerak | ![SELESAI](../assets/status-selesai-teks.svg) | diuji di Switch (kecepatan disetel dari uji) |
| 18 | Karakter berkulit + animasi di viewer | ![BERLANGSUNG](../assets/status-berlangsung-kuning.svg) | build 0.4.0, menunggu uji Switch |
| 19 | Kecepatan air dari exe (parameter 9001, satuan waktu shader) | ![DITUNDA](../assets/status-ditunda-putih.svg) | ditunda atas keputusan; nilai hasil uji dipakai |
| 20 | Pencahayaan/fog per stage (`filed_param.bin`), shader material lengkap | ![BELUM DIKERJAKAN](../assets/status-belum-dikerjakan.svg) | — |

## Tahap 4–6: menuju gameplay

| No. | Pekerjaan | Status |
|---|---|---|
| 21 | Karakter dikendalikan di stage (input, kamera, state jalan/lari/lompat) | ![BELUM DIKERJAKAN](../assets/status-belum-dikerjakan.svg) |
| 22 | Collision karakter–stage | ![BELUM DIKERJAKAN](../assets/status-belum-dikerjakan.svg) |
| 23 | Serangan dasar dari `Binary/Action` + hitbox | ![BELUM DIKERJAKAN](../assets/status-belum-dikerjakan.svg) |
| 24 | Musuh (Zako) + AI + NaviMesh | ![BELUM DIKERJAKAN](../assets/status-belum-dikerjakan.svg) |
| 25 | Satu misi utuh dari awal sampai selesai | ![BELUM DIKERJAKAN](../assets/status-belum-dikerjakan.svg) |
| 26 | UI, menu, audio, save | ![BELUM DIKERJAKAN](../assets/status-belum-dikerjakan.svg) |
| 27 | Semua misi, boss, mode lain; optimasi | ![BELUM DIKERJAKAN](../assets/status-belum-dikerjakan.svg) |
| 28 | Cheat terpisah (lihat bawah) | ![BELUM DIKERJAKAN](../assets/status-belum-dikerjakan.svg) |
| 29 | Opsional: karakter dari Estival Versus (perlu cek kecocokan format) | ![BELUM DIKERJAKAN](../assets/status-belum-dikerjakan.svg) |

## Prioritas langsung

1. Uji viewer 0.4.0 di Switch (karakter + animasi).
2. Kontrol karakter di dalam stage (no. 21) dan collision (no. 22).
3. Membaca `Binary/Action` dan aturan pasangan model (no. 13–14).

## Risiko

- Logika game harus ditulis ulang dari exe tanpa simbol; ini pekerjaan terbesar.
- Beberapa nilai runtime (waktu shader, kecepatan air) dihitung exe dan belum dipetakan.
- Aset proprietary tidak boleh masuk repo publik; repo hanya berisi alat, kode, dan laporan.

## Kebutuhan build final: cheat terpisah

Build final wajib punya cheat yang **masing-masing bisa dinyalakan sendiri** (bukan satu cheat gabungan), diatur dari file konfigurasi di SD. Minimal:
- buka semua stage/misi;
- buka semua karakter;
- buka semua kostum;
- buka fitur lain yang terkunci (aksesori, galeri/ilustrasi, musik, dan sejenisnya), masing-masing terpisah;
- ultimate skill tanpa batas (gauge tidak berkurang).

Cheat diterapkan oleh game sendiri saat berjalan, tidak dengan mengedit file save.

Setiap cheat bisa diaktifkan/dimatikan lewat `config.ini` di SD, bagian `[cheats]`, satu kunci per cheat dengan nilai `true`/`false`, contoh:

```ini
[cheats]
unlock_all_stages = false
unlock_all_characters = false
unlock_all_costumes = false
unlock_all_accessories = false
unlock_gallery = false
unlimited_ultimate = false
playable_enemies = false
```

`playable_enemies` (opsional, dikerjakan setelah gameplay pemain stabil): musuh (`Model/Zako`, `Model/Boss`) dapat dipilih sebagai karakter pemain dengan memetakan animasi `Motion/Zako`/`Motion/Boss` ke kontrol pemain. Set gerakan musuh lebih sedikit daripada pemain, sehingga sebagian tombol mungkin tidak punya aksi.
