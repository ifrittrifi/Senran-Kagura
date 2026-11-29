# SENRAN KAGURA Burst Re:Newal — Nintendo Switch Port

Proyek port **SENRAN KAGURA Burst Re:Newal versi PC** ke Nintendo Switch (homebrew). Aset dibaca langsung dari folder `GameData` milik pemain; repo ini hanya berisi alat, kode, dan dokumentasi.

## Status

<badge color="warning">ASET UTAMA TERBACA · VIEWER BERJALAN DI SWITCH · GAMEPLAY BELUM ADA</badge>

| Bagian | Status |
|---|---|
| Container CAT, model tmd0, material, tekstur DDS + GNF (PS4), cubemap | Terbaca dan teruji pada data asli |
| Skeleton, skinning, animasi tmo1 | Terbaca; diuji di prototipe, menunggu uji Switch |
| Shader PC (439 DXBC di exe) | Diekstrak dan dibaca dengan disassembler sendiri |
| Viewer Switch: stage bertekstur, air & air terjun bergerak | Berjalan di Switch |
| Viewer Switch: karakter (wajah + rambut + kostum) beranimasi | Build 0.4.0, menunggu uji |
| Collision, efek, UI, audio, data aksi/misi | Belum |
| Gameplay (kontrol, pertarungan, AI, misi, menu, save) | Belum — logika ada di exe dan harus ditulis ulang |

Rincian: [roadmap](docs/PORTING_ROADMAP.md) · [status teknis](docs/RESEARCH_STATUS.md) · [peta GameData](docs/GAMEDATA_MAP.md).

## Viewer Switch

Unduh `senran-viewer.nro` dari rilis [viewer-latest](https://github.com/ifrittrifi/Senran-Kagura/releases/tag/viewer-latest) (dibangun otomatis oleh GitHub Actions).

**Susunan SD** — sama dengan struktur game PC:

```
/switch/senran-viewer/senran-viewer.nro
/switch/senran-viewer/GameData/Model/Field/*.cat              stage
/switch/senran-viewer/GameData/Model/Playable/plNN_00/...      wajah
/switch/senran-viewer/GameData/Model/Playable/hrNN/...         rambut
/switch/senran-viewer/GameData/Model/Costume/Ninja/NN_00_H.cat kostum
/switch/senran-viewer/GameData/Motion/Player/plNN_act.cat      animasi
```

**Kontrol**: stik kiri jalan · stik kanan lihat · ZL/ZR turun/naik · tahan B cepat · L/R ganti adegan · D-pad kiri/kanan ganti gerakan · D-pad atas jeda gerakan · A tekstur on/off · Y wireframe · X reset kamera · + keluar.

Log: `/switch/senran-viewer/log.txt`.

## Alat analisis (Termux / Python)

| Skrip | Fungsi |
|---|---|
| `senran_cat_container_tree.py` | Peta isi CAT (node, ukuran, magic) |
| `senran_cat_extract.py` | Ekstrak DDS, GNF→DDS (+PNG), tmd0, tmo1, bin dengan nama asli |
| `senran_tmd0_to_obj.py` | Model tmd0 → OBJ dengan UV |
| `senran_exe_shader_extract.py` | Keluarkan shader DXBC dari exe |
| `dxbc_disasm.py` | Disassembler shader SM4/SM5 |
| `senran_field_cubemap_gap_verify.py` | Verifikasi cubemap + dump header CAT |

Semua alat hanya membaca file game; tidak ada file sumber yang diubah.

## Struktur repositori

- `switch/viewer/` — kode viewer NRO (C++, EGL + OpenGL 4.3, libnx).
- `analysis/scripts/` — alat analisis dan ekstraksi.
- `analysis/reports/` — laporan dan hasil pengukuran.
- `docs/` — roadmap, status teknis, peta GameData, linimasa.
- `obj/archives/` — arsip OBJ diagnostik awal.
- `assets/` — label status roadmap.

## Prinsip

1. File game diperlakukan read-only.
2. Status hanya berubah dengan bukti (data asli, log, atau uji Switch); dugaan ditandai sebagai dugaan.
3. Tidak mengunggah executable, container game, tekstur, audio, shader hasil ekstraksi, atau aset proprietary lain.
4. Build final memiliki cheat yang bisa diaktifkan/dimatikan satu per satu lewat `config.ini` (lihat roadmap).
