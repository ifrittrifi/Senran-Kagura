# Inspeksi exe — SKBurstReNewal.exe (PC, x86-64)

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
