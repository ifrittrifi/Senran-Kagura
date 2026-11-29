# Peta GameData — SENRAN KAGURA Burst Re:Newal (PC)

Sumber: daftar file lengkap dari Termux (9.733 file). Ukuran dalam MB. Status mengacu ke bukti di `docs/RESEARCH_STATUS.md`.

| Folder | File | MB | Jenis | Status |
|---|---:|---:|---|---|
| `Binary/Action` | 217 | 17.9 | bin×217 | Belum — data aksi/serangan |
| `Binary/Adv` | 15 | 1.3 | cat×12, bin×3 | Belum |
| `Binary/Mission` | 5 | 0.1 | bin×5 | Belum |
| `Binary/NaviMesh` | 9 | 0.6 | cat×8, bin×1 | Belum — jalur gerak AI |
| `Binary/Param` | 330 | 0.9 | bin×326, cat×4 | Belum — parameter karakter/musuh/item |
| `Binary/Room` | 4 | 0.3 | bin×3, hdt×1 | Belum |
| `Binary/Text` | 2 | 0.8 | cat×2 | Belum |
| `Binary/Touch` | 176 | 51.5 | cat×176 | Belum — kandidat collision (sama dengan touch_* di stage) |
| `Binary/effect` | 2 | 0.7 | bin×1, cat×1 | Belum |
| `Binary/physics` | 2598 | 1.2 | bin×2598 | Belum — fisika rambut/pakaian/dada |
| `Binary/shader` | 3 | 0.0 | bin×3 | Tabel parameter (filed_param = cahaya/fog per stage); shader asli ada di exe (439 DXBC, terbaca) |
| `Binary/shop` | 2 | 0.0 | bin×2 | Belum |
| `Binary/tutorial` | 1 | 0.0 | cat×1 | Belum |
| `Camera` | 33 | 2.2 | cat×33 | Sebagian — tmo1 kamera (pos/aim/foca) teridentifikasi di CAT stage |
| `Camera/Action` | 32 | 2.3 | cat×32 | Belum |
| `Debug` | 3 | 0.1 | csv×3 | Belum |
| `Debug/Bounding` | 20 | 0.0 | csv×10, txt×10 | Belum |
| `Debug/enum` | 3 | 0.0 | csv×2, txt×1 | Belum |
| `Fnames` | 2 | 0.9 | bin×2 | Belum |
| `Localize/Common` | 1 | 3.3 | cat×1 | Belum |
| `Localize/EN` | 88 | 483.4 | cat×79, bin×4, lds×4, usm×1 | Belum — teks/UI/movie bahasa Inggris |
| `Model/Acc` | 450 | 122.8 | cat×450 | Format sama (CAT/tmd0), belum diuji |
| `Model/Adv` | 4 | 0.7 | cat×4 | Format sama (CAT/tmd0), belum diuji |
| `Model/Boss` | 4 | 193.3 | cat×4 | Format sama (CAT/tmd0), belum diuji |
| `Model/Costume` | 2196 | 7009.4 | cat×2196 | Sebagian — Bura/FreeCos/Ninja/NrskCos/Swim/Uniform, tmd0 skinned terbaca, aturan pasangan karakter belum |
| `Model/Field` | 96 | 4853.2 | cat×96 | Terbaca — CAT, tmd0 (mesh/material/UV), tekstur DDS+GNF, collision bernama; tampil di viewer Switch |
| `Model/Item` | 3 | 1.5 | cat×3 | Format sama (CAT/tmd0), belum diuji |
| `Model/Obj` | 95 | 137.8 | cat×95 | Format sama (CAT/tmd0), belum diuji |
| `Model/Playable` | 1136 | 1095.5 | cat×1136 | Sebagian — wajah plNN_00, rambut hrNN, tubuh sknNN_cK, senjata wpnNN; tmd0 skinned terbaca, tulang belum |
| `Model/Zako` | 54 | 36.4 | cat×54 | Format sama (CAT/tmd0), belum diuji |
| `Motion/Adv` | 50 | 47.4 | cat×50 | Belum — animasi adegan cerita |
| `Motion/Beach` | 10 | 10.7 | cat×10 | Belum |
| `Motion/Boss` | 6 | 9.9 | cat×6 | Belum — animasi boss |
| `Motion/Player` | 135 | 427.5 | cat×135 | Belum — animasi pemain (plNN_act, _cam, _vis, plcmn_act); tahap berikutnya |
| `Motion/Room` | 2 | 81.0 | cat×2 | Belum |
| `Motion/Zako` | 30 | 23.5 | cat×30 | Belum — animasi musuh |
| `Movie` | 4 | 0.4 | usm×4 | USM (CRI), belum diuji |
| `Placement` | 139 | 0.8 | cat×137, bin×2 | Belum |
| `Placement/VirtualField` | 1 | 0.0 | bin×1 | Belum |
| `Placement/bg` | 159 | 0.4 | cat×159 | Belum — penempatan objek per stage |
| `Placement/net` | 160 | 0.9 | cat×160 | Belum |
| `Placement/pair` | 11 | 0.0 | cat×11 | Belum |
| `Placement/plNN` | 135 | 0.6 | cat×135 | Belum |
| `Placement/plbg` | 115 | 147.0 | cat×115 | Belum |
| `Placement/special` | 14 | 0.1 | cat×14 | Belum |
| `Ui` | 397 | 1265.0 | cat×359, bin×38 | Belum |
| `Ui/Adv_Illust` | 382 | 914.4 | cat×382 | Belum — ilustrasi cerita |
| `effect` | 138 | 110.9 | cat×138 | Belum — efek partikel (api, dll.) |
| `sound` | 255 | 1572.2 | acb×140, awb×111, bin×2, acf×1 | Format standar CRI (ACB/AWB/ACF), belum diuji |
| `system/font` | 6 | 29.7 | bin×3, lds×3 | Belum |

### Catatan nama file tidak standar (Model/Playable)

- Wajah: `pl20_00`, `pl22_00`–`pl24_00`, `pl27_00`–`pl32_00` berisi `pl00_00_H.cat` (bukan `plNN_00_H.cat`).
- Rambut: `hr20`, `hr22`–`hr24`, `hr27`–`hr32`, `hr67`, `hr69`–`hr71`, `hr74`–`hr79` berisi `hr00_H.cat`.
- Tanpa kostum di folder mana pun: pl39–41, pl44–49 (motion tersedia untuk 39–41, 47, 48).
- Tanpa motion sendiri: pl42–46, pl49–69 (memakai `Motion/Player/plcmn_act.cat`).
