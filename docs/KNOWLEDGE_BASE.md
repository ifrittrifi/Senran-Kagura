# Basis Pengetahuan — SENRAN KAGURA Burst Re:Newal (PC) → Switch

Catatan induk untuk semua temuan. Setiap baris diberi status:

- **[V]** terverifikasi dari data asli dan/atau kode exe (disebut sumbernya);
- **[A]** asumsi/penyetelan sementara di kode viewer, **harus diganti** begitu sumber aslinya ditemukan;
- **[?]** belum diketahui; tercatat di bagian "Pertanyaan terbuka" beserta tempat mencarinya di exe.

Aturan: tidak ada nilai [A] yang boleh dibawa ke gameplay tanpa diganti [V]. Saat inspeksi exe, setiap temuan dicocokkan ke daftar [A]/[?] di bawah.

## 1. Container dan file

| Status | Fakta | Sumber |
|---|---|---|
| V | CAT: node type1 `u32 1, count, offsets@+0xC, sizes`; type0 `u32 0, count, offsets@+0x14`, anak 0 = daftar nama `"name,\r\n"` | 4.038 CAT terbaca |
| V | Bundle tekstur: `hdr = 0xC + 4n, n, total, offsets` relatif akhir header; isi DDS (cubemap caps2 0xFE00) atau GNF | bg00, bg26 |
| V | GNF: `GNF `, u32 0xF8, count @+9, T# 32 byte; dw0 = offset byte; format (dw1>>20)&0x3F (35 BC1, 37 BC3, 41 BC7); tile (dw3>>20)&0x1F, 13 = 1D thin (Morton 8×8) | bg26, karakter |
| V | Nama file tak standar: wajah pl20/22–24/27–32 = `pl00_00_H.cat`; rambut hr20/22–24/27–32/67/69–71/74–79 = `hr00_H.cat` | daftar file + audit |
| V | Tanpa kostum bernomor sendiri: pl22, pl39–41, pl44–49 | audit karakter |
| V | Tanpa motion sendiri: pl42–46, pl49–69 | daftar file |
| V | Exe memuat tabel nama file `GameData/Fnames/filename.bin` dan `filename_base.bin`, paket `GameData/tpk/ChunkNN.bin` | string exe |

## 2. Model tmd0

| Status | Fakta |
|---|---|
| V | Header offset (u64): +0x28 draw group (56 B), +0x40 ref (u16), +0x48 material (20 B), +0x50 parameter (8 B), +0x58 string state, +0x60 **key kurva material (8 B)**, +0x68 submesh (16 B), +0x70 index, +0x78 tekstur (12 B), +0x88 slot (12 B), +0x90 vertex |
| V | Jumlah (u32): +0xA8 group, +0xB4 ref, +0xB8 material, +0xBC parameter, +0xC0 panjang string, **+0xC4 key kurva**, +0xC8 submesh, +0xCC segitiga, +0xD0 tekstur, +0xD8 slot, +0xDC vertex |
| V | Vertex: pos f32×3, [bit3 bobot u8×4 + indeks u8×4], [bit4 normal 4 B], [bit10 tangent+binormal 8 B], warna RGBA8, uv0 s16/1024, [bit5 uv1 = lightmap], [bit6 uv2 = lapis kedua]; bit 0x800 = index 32-bit |
| V | Ref stream: 0x6nnn set material, 0x3nnn gambar submesh, 0x1nnn akhir |
| V | Material 20 B: hash, tag 4 huruf, u16 slotStart, slotCount, paramStart, paramCount, 0xFFFFFFFF |
| V | Parameter 8 B: u32 id, 4 B nilai. id 0 = float konstan; id > 0 = **kurva**: (u16)id = jumlah key, (u16)nilai = key pertama. Evaluator exe 0x1402C0110 |
| V | Key kurva 8 B: u16 frame, u16 flag, f32 nilai. Evaluasi (exe 0x1402C0110 / 0x1402C0230): jumlah 0 → konstan; 1 → nilai key; selain itu `f = frame mod frame_key_terakhir`, cari key pertama dengan `f < frame`, interpolasi linear dengan key sebelumnya; pecahan frame diinterpolasi antara floor dan floor+1 |
| V | Pemutar animasi material/objek: waktu +1.0 per update (kecepatan default 1.0 @+0x14), kembali 0 bila melewati jumlah frame (u16 @anim+0x30; material = 0xFFFF). Nilai hasil ditulis ke buffer global `m_Param` (0x1411A37E0 + 4·indeks); parameter indeks 19 juga ke `m_AlphaParam.x` |
| V | Skeleton: setelah tabel slot (rata 16), N matriks inverse-bind (column-major), lalu N tulang {hash, f32×3 translasi bind, i32 parent, 0} |
| V | Hash nama tulang = CRC-32 tabel standar, nilai awal = panjang nama, tanpa XOR akhir (exe 0x140021E30) |
| V | Tag draw group kostum: status `NTRL`, `BRK0`–`BRK3`, `BRKS`; ukuran `BAKU`/`HIN`; `INF4` (belum diketahui); wajah `UNI`/`NNJ` (iris) |

## 3. Animasi

| Status | Fakta |
|---|---|
| V | tmo1: +0x0C pembagi translasi (1000), +0x18 info (u16 frame, u16 tulang), +0x38 hash, +0x48 tabel kanal (start,0,count,last), +0x58 key (u16 frame, i16 nilai); 9 kanal per tulang: translasi /pembagi + bind, rotasi ×2π/65535 (R = Rz·Ry·Rx), skala /100; lokal = T·R·S |
| V | Rotasi i16 berputar di ±32768 → interpolasi lewat busur terpendek (evaluator sudut exe 0x1402BFF10 punya konstanta ±π) |
| V | `_vis.cat`: entri f32 frame, u32 jumlah bagian, 8 B, lalu bagian×frame byte; `ct_face_defa` frame 0 = wajah default |
| V | Field CAT: tmo1 `00/01/00` satu per model (urutan = daftar tmd0), tmo1 `00/03/00` = kamera. Model beranimasi (bg16_01, bg19_07–11) **tidak** ber-skin; key berupa nilai per frame |
| V | `Binary/Param/Player/plbodyscl.bin`: 16 nama tulang + per karakter (70) 16 × {offset f32×3, skala f32×3} mulai 0x44 |

## 4. Shader dan material

| Status | Fakta |
|---|---|
| V | Tabel tag → (VS, PS, flag) 209 entri di exe file 0x7066D0 → `SHADER_TABLE.md` |
| V | BGS*/BGG*/SUN0 PS #315/#62: `colorMap(uv0) × (multiMap + addMap)(uv1) × warna vertex`, alpha test `a ≤ m_Param[0].w` |
| V | MT0*/MT1* PS #57/#271/#366: lapis B `colorMap2(uv2)`, bobot `max(a0 − (1 − blend.x), 0) × alpha vertex` |
| V | NRS*/NRSC/ADS*/ADT* VS #247/#329/#64: `uv0 − m_Param[1].xy`; PS #306/#215 = pencahayaan BGS |
| V | WTR0 VS #235/PS #234: normal `t2((uv − P1.xy)·9)`, `t3((uv − P1.zw)·9)`, P1 = m_Param[1] (kurva) |
| V | MTA VS #156: `uv0 = uv + (1 + m_SasParameter.x)·(P1.x, −P1.y)`, lapis 2 `(P1.z, −P1.w)` |
| V | FLS0 PS #102: flow map dua fase, waktu `m_Param[0].x × m_SasParameter.x`, siklus p2/p4, kekuatan p1/p3 |
| V | Unggah cbuffer (exe 0x1402A2200…): bit dirty 0x140D17B5C — 0x4 slot 2, 0x8 slot 3 (sumber 0x140DA5980), 0x10 slot 4 `Param` (0x1411A37A0), 0x20 slot 5 **`Color` dari 0x140DA5A20** |
| V | `m_SasParameter` = 0x140DA5AC0; nilai awal (0.4, 0.3, 0.3, 2.5); tiap frame `x += delta_frame × kecepatan_game × (1/60)` (exe 0x1402A3950, 0x140083C80, 0x1401A92B0); delta_frame = 1.0 pada 60 fps (timer 0x14074B1A0, target 0x3C), kecepatan_game 0x14070BB3C = 1.0 (0.1 saat slow motion). Jadi `Sas.x = 0.4 + detik permainan` |
| V | Blok 0x1411A36D0 (salinan Color lain, bit 0x4) tidak dipakai shader slot 5 |
| V | Flag tabel shader = indeks blend state (exe 0x140283CDD: state = tabel 0x140D17020[flag], dipakai bila model ada di pass transparan, byte +0xC4/+0xC5 instance; selain itu state 8 = blend mati). 10 blend state dari tabel 0x140747220 (20 B: enable, separate alpha, src, dst, op, mask): 0 SRC_ALPHA/INV_SRC_ALPHA ADD; 1 SRC_ALPHA/ONE ADD; 2 SRC_ALPHA/ONE REV_SUB; 3 INV_SRC_COLOR/DEST_COLOR; 4 INV_DEST_COLOR/INV_SRC_ALPHA; 5 SRC_COLOR/INV_SRC_ALPHA; 6 SRC_COLOR/ONE ADD; 7 SRC_COLOR/ONE REV_SUB; 8 mati; 9 mati tanpa tulis warna |
| ? | Penentu pass transparan per model stage (CField 0x14013B838, tipe 2 = transparan) |
| V | PS VFG0 #261, LMP #123, LMB #129, NRSC/ADSC #306: rumus BGS (colorMap × warna vertex × (multi+add)(uv1)), alpha = colorMap.a × alpha vertex; LMB/LMP × m_FieldColorScale |
| V | Flag tabel shader: SUN0 flag 0 (opaque + alpha test, **bukan aditif**); ADSC/ADTR/BAD0/BAR0 = 1; SBSC/BAR1 = 2; LMB/NEB = 6; PRN0 = 9 |

## 5. Collision

| Status | Fakta |
|---|---|
| V | Field CAT `00/02/00`: `touch_yuka` (lantai), `touch_kabe` (tembok), `touch_water`, `touch_switch`, varian `dress_*` |
| V | bg00 `touch_yuka`: indeks segitiga u16×3 (4333) di 55180, vertex f32×3 (4756) di 81180, Y ke atas, satuan = model |
| ? | Header/grid sel dan 143 KB sisa setelah vertex; format `touch_kabe` |

## 6. Asumsi di viewer yang harus diganti [A]

| Lokasi | Asumsi | Pengganti yang dicari |
|---|---|---|
| main.cpp `kLightScale` 1.0 | pengali lightmap | m_FieldColorScale / exposure post-process per stage |
| main.cpp pass transparan | material MTA/WTR/VFG/LM*/AD*/SBS* digambar di pass transparan (state = flag), lainnya opaque | penentu pass per model (CField) |
| main.cpp mode 3 | aditif `rgb × a × 0.6` | blend state per flag tabel shader |
| main.cpp SUN0 | sekarang = rumus BGS (VS #47 / PS #315), blend mengikuti BGS | arti flag tabel shader |
| main.cpp karakter | tanpa pencahayaan, tanpa fog | shader SKC0/CSB0 (#202/#369) |
| main.cpp fog | warna dan jarak tetap | m_NearFogColor/m_FarFogColor/m_FogParameter per stage |
| main.cpp status pakaian | default BRK0, fallback NTRL | status awal pertarungan dari kode game |
| main.cpp ukuran tubuh | default BAKU, fallback per model | tabel karakter (`cosinfo.bin`?) |
| main.cpp pakaian dalam | `Bura/00_00` untuk semua | data kostum/save |
| main.cpp motion | `pl00_act.cat` untuk karakter tanpa motion | tabel motion per karakter |
| main.cpp waktu | 60 frame per detik untuk kurva | laju update game |

## 7. Pertanyaan terbuka [?] dan tempat mencarinya

| Pertanyaan | Petunjuk di exe |
|---|---|
| Parameter warna/fog/cahaya per stage | `filed_param` / `CFieldCtrl` / `CField` (vtable 0x14062C9F8) |
| Arti kolom `cosinfo.bin` | `CDressingRoomChara`, `CPlayerCtrl::Create`, `TLoadStaticData` |
| Format penuh `touch_*` dan cara uji tabrak | `Engine\Touch\CChkPolyTch.cpp` (vtable 0x140623478), `CPolyTouch::SetBuffer`, `CIndivPolyTch::SetBuffer` |
| Kontrol pemain, state machine gerak | `CActPlayable` (vtable 0x1406275F8), `CPlayerCtrl`, `CActionCtrl::SetScript` |
| Format `Binary/Action` (combo, hitbox) | `CActionCtrl`, `CAtkHitCtrl`, `ComboListData.cat` |
| Fisika rambut/kain | `CParticlePhysics::CreateBinary`, `CStaticPhysicsData` |
| Animasi node model stage (tanpa skin) | `CTmd2ObjAnime`/`CTmd2ObjAnimePlayer` (0x1402C0450 / 0x1402C12E0), evaluator 0x1402C0510 |
| Tabel nama file | `Engine\File\fname.cpp`, `filename.bin` |
| Kamera bertarung | `CBackCamera`, `CLockOnCamera`, `CActCamera` |

## 8. Tahap ke depan dan data yang dibutuhkan

| Tahap | Data wajib (harus [V]) |
|---|---|
| Tampilan stage lengkap | waktu shader (Sas), fog/cahaya per stage, blend state per flag, animasi node stage, FLS0, NEO* |
| Karakter di stage | collision lantai/tembok, kecepatan jalan/lari/lompat, gravitasi, transisi motion, kamera |
| Pertarungan | `Binary/Action`, hitbox, damage, status pakaian rusak (BRK), gauge |
| Musuh | `Binary/Param/Enemy`, AI (`CBrainAI`), NaviMesh, spawn (`Placement`) |
| Misi/menu/save | `Binary/Mission`, UI layout, teks, save (`CGameSaveCtrl`) |
| Cheat | flag unlock di data save/kode (stage, karakter, kostum, aksesori, galeri, gauge ultimate) |

## Stage post-effect record → Color cbuffer [V]

Loader exe 0x14018B166 (record = 0x194 B, first at file 0x70B730, row order = Debug/PostEffect.csv):

| record | target | note |
|---|---|---|
| +0x00 | 0x140749D4C… tone map | +0x04/+0x08 → 0x14074B544/548 |
| +0x0C..0x14 i32 | 0x140749D40..48 | × 1/255 (0x1406A9078), colour correction RGB |
| +0x18..0x20 i32 | 0x140749C80..88 | × 1/255, HSV |
| +0x24..0x34 | 0x141108A88..98 | bloom thr, strength, width, exposure, chara rate |
| +0x38..0x44 | Color+0x40 m_FieldShadowColor | RGBA |
| +0x48..0x50 | 0x140D172E0 | shadow direction (not in cbuffer) |
| +0x54..0x5C | Color+0x50 m_FieldColorScale.xyz | .w kept |
| +0x60..0x6C | Color+0x70 m_NearFogColor | a = fog strength |
| +0x70 near rate, +0x74 far | Color+0x90 m_FogParameter | (max(far,1)·near, far, 0, 0) |
| +0x18C.. bytes | enable flags (FXAA, tonemap, cc, HSV, bloom, …) | |

Stage PS tail (#93/#306/#234/#261/#123/#51): `x = c·FCS.xyz; f = saturate((0.01·far − |P−eye|)/(0.01·far − 0.01·near))` (VS #156 o10);
`r = mix(fog.rgb, x, f); out = mix(r, x, 1 − fog.a)`. LMB #129: `out = c·FCS` (no fog). Shadow: `mix(shadow.rgb, 1, …)` with `min(1−v.z, shadow.a)`.
Tool: analysis/scripts/senran_postfx_extract.py → postfx.txt (viewer 0.7.3 uses FCS + fog).

## Animasi node stage (tmo1 float) [V]

- tmo1 +0x08 u16 flag → format key (exe 0x1402A8F60, loader 0x1402A75F0): bit1 = key 16 B, bit0 = key 8 B `{u16 frame, u16, f32}`, selain itu 4 B `{u16 frame, i16}`. Karakter: flag 0x20/0x70 (4 B). Stage: 0x11/0x21/0x31 (8 B).
- Evaluator float 0x1402A8670: nilai mentah (translasi delta di atas bind, rotasi radian, skala default 1), **tanpa interpolasi**: key dengan frame terbesar ≤ (int)frame, key terakhir bila frame ≥ frame terakhir (0x1402AC4B0). Evaluator i16 0x1402A8760: T / pembagi(+0x0C), R × 2π/65535 (0x1406AB6C0), S × 0.01 (default 100).
- Translasi karakter = delta di atas bind (data: bust bone key 0 vs bind −0.06).
- Mask vertex tmd0: **bit 0x400 = bobot+indeks skin (8 B di +12)**, bit 0x8 = tangent setelah normal. Dicek di 59 tmd0: bobot berjumlah 255 tepat bila 0x400. bg16_01 / bg19_07..11 ternyata ber-skin (mask 0x74B7).
- bg16_01 (lava): bone 1 T = (0, 52.55→52.60, 243.83→243.94), bone 2–19 rantai riak kecil; bg19: roda gigi (R 0..2π), naik-turun T ±0.5.
- [A] periode: frame 0..frames (61 key untuk 60 frame) → wrap frames+1, seperti player exe (0x1402C1340: time > frames → 0).

## Pass model field [V]

- CField 0x14015E3C6: nama model mengandung `_o` → pass 1, else `_a` → pass 2, else pass 0. `_s` = sky (indeks di CField +0x6E8 / +0x6EC (`_s` + `_o`) / +0x6F0 (`_s` + `_a`)); matriks sky di-reset identitas tiap update (0x14015E790), tidak mengikuti kamera.
- Pass 0/1: blend state 8 (off) dipaksa (0x14014086B). Pass 2: +0xC4 = 1 → blend state = flag tabel shader per material (0x1402BB192), depth write [?].
- Data: semua MTA3/WTR0/SUN0/ADSC ada di model `_a`; NRSC & VFG0 juga muncul di model non-`_a` (digambar tanpa blending, alpha test tetap).
- Model tag FRD0/FRD2/BDS0/BDS2 (0x14013FEB0) dicek untuk pass 2 karakter; tag ini tidak ada di tabel shader 209 entri.
- tmd0 +0x80 / +0xD4 (1 rekaman 64 B: f32 1,1,0.78…, lalu posisi) hanya di bg26 (bg06_00, bg06_00_a) [?].

## Shader → GLSL [V]

- `analysis/scripts/dxbc_to_glsl.py`: terjemahan langsung bytecode SM4 game (439 blob, vs_4_0/ps_4_0) ke GLSL 4.30. Register disimpan sebagai bit mentah (ivec4) karena register DXBC tanpa tipe; literal dari bit asli; cbuffer → UBO std140 `ivec4 cbN[]` binding N; tekstur+sampler → `tT_sS`; varying dihubungkan per semantic (SEMANTIC+index, komponen dirapatkan ke .x); posisi D3D z[0,1] → GL; ddy dinegasi. Semua 439 hasil lolos kompilasi Mesa llvmpipe (tools/glsl_compile_check.c, GL 4.3 core).
- Hasil terjemahan dibuat di sisi pengguna dari exe miliknya, tidak di-commit.
- Pemilihan shader per material (exe 0x1402BB010): tag material (+4) dinormalisasi 0x1402BB540: digit ke-4 '2'→'0', '3'→'1'; `BDS?`→`BGS?`, `FRD?`→`FRR?` (+ flag 0x140D16FE4). Kunci = (tag, mask vertex runtime) dicari di array shader 0x140DA69A0 (40 B: VS, PS?, …, +0x20 flag blend).
- Mask vertex runtime (CTmd2 vtable +0x108 = 0x1402BAAB0) dari mask file: dasar 0x249 (POSITION, NORMAL, COLOR0, TEXCOORD0); file 0x8 → 0x279 (+TANGENT+BINORMAL); 0x100 → +COLOR1; 0x200 → +COLOR2; 0x20 → +TEXCOORD1; 0x40 → +TEXCOORD2; model ber-skin (+0x44C) → |6 (BONEWEIGHT, BONEINDICES); bit 12 dibuang.
- Layout input D3D (tabel 0x140747400, bit 0–11): POSITION R32G32B32F, BONEWEIGHT R8G8B8A8_UNORM, BONEINDICES R8G8B8A8_UINT, NORMAL/TANGENT/BINORMAL R32G32B32F, COLOR0–2 R32G32B32A32F, TEXCOORD0–2 R32G32F (dikonversi CPU dari data file).
- Normal file = u8×3 bias: (b − 128)/127 (cek statistik bg16_00: dot dengan normal muka CCW 0.906, panjang 1.001).
- Tag bentuk 0/1: varian "0" menerima bayangan (shadowMap/shadowFieldMap, cbuffer Shadow), "1" tanpa bayangan (#315 vs #364, #378 vs #98).
- Rumus stage BG* (PS #315/#364/#378/#98/#140/#217): `c = colorMap(uv0)`, buang bila `m_Param[0].w ≥ c.a`; `L = multiMap(uv1)+addMap(uv1)`; `spec = speculerMap(uv0)·|dot(V, N̂)|^P0.x·P0.y` (V = normal arah mata dari VS); BGC: + cubemap(refleksi)·P0.z·spec; `out = (c·L + spec)·vcol·m_ColorScale` → bayangan (1 bila mati) → ·FCS → fog. Tanpa clamp.
- m_ColorScale per model = rekaman model +0x130 (default 1,1,1,1, 0x140139970).

## Color cbuffer CPU [V]

Init 0x1402A1B31: ColorScale 1; HighLightDirection (−0.2267, 0.3752, 0.9267, 1); FieldShadowColor (0.15, 0.25, 0.35, 1); FCS (1,1,1,1) (.w tetap 1); NearFog (FarFog sama); Fog (4000, 100000, 0.33, 0.33); HighLightColor (0.265, 0.265, 0.265, 28.09) (lalu ditimpa ColorScale oleh 0x1400B8F3F); RimParam 0x1406AC0C0.
- Rekaman post-effect lengkap 0x180 B (semua 105 kolom CSV cocok dengan exe baris 0): +0x00 BaseLuma, +0x04 Brightness, +0x08 Contrast, +0x0C..0x14 CC RGB i32, +0x18..0x20 HSV i32, +0x24..0x34 bloom (thr, strength, width, exposure, charaRate), +0x38 shadow RGBA, +0x48 shadow xyz, +0x54 FCS xyz, +0x60 fog RGBA, +0x70 NearRate, +0x74 Far, +0x78..0xB4 filter warna 0–3 RGBA, +0xB8..0xC4 DOF FN/FX/BN/BX, +0xC8..0x154 lens flare 0–8 (pos_rate, scale, alpha, tex_id i32), +0x158/+0x15C chara light X/Y (i32 derajat, ×π/180 → 0x1411037E0), +0x160..0x16C rim light RGB + power → RimParam (Color+0xC0), +0x170..0x17C filter effect RGBA, +0x180.. int/flag (LUT id → 0x1410F4AA8, +0x184 → 0x141107150, +0x188 lens flare set, +0x18C.. ON/OFF byte).
- Chara light (0x1400B8E70, per frame bila kamera ada): d = (cam vfunc+0x40) − (cam vfunc+0x30), d.y = 0; axis = normalize(cross(d, (0,1,0))); M = XMMatrixRotationNormal(axis, X + off.x) · RotY(Y + off.y) (0x1400B8CC0: baris (x c + z s, y, −x s + z c)); LightDirection = HighLightDirection = normalize(d·M) (vektor baris). Tanpa kamera: (1, −1, −1, 1). [?] mana eye/target di vfunc +0x30/+0x40.
- CharaParameter = (chara+0x1A8, bloom charaRate, 0, 0) per karakter (0x14012DE16); CharaPosition = posisi karakter (0x1400CFE20); RimParam bisa ditimpa objek karakter +0x3150 (+0x2C..0x38).

## Post-process (shader) [V sebagian]

Shader: #398 tone (lihat rumus pasti di bagian urutan pass), #403/#419 koreksi HSV (m_Correct), #435 LUT 256×16 (RGBTable16x1, blend LutTex→LutBlend oleh cb0.x), #408 komposit glare 6 buffer (bobot 64,32,16,8,4 × cb.y, × 1/127), #400/#413 downsample, #428–437 blur, #389/#392/#393/#397 DOF, #438 filter radial, #404/#425 luminance. Struktur tone di 0x14074B528 (+0x10/+0x14 nilai adaptasi, +0x18 BaseLuma, +0x1C Brightness, +0x20 Contrast). [?] urutan pass & isi cbuffer per pass (0x14028CC00.., 0x1402D1650..).

## cosinfo.bin [V struktur, ? arti sebagian]

Loader 0x1400A2783 (fname 0x382F `Binary/Param/Player/cosinfo.bin`): `u32 1, u32 0, u32 N (70), u32 M (290)`, lalu N rekaman 0x38 B (satu per karakter, indeks = ID karakter), lalu M × 8 B.
Rekaman → tabel karakter 0x140BEA690 + id·0x1F70:
- +0x00..+0x06 s16×4 → +0x34/+0x38/+0x3C/+0x40 (+0x34 dipakai memilih file fisika, 0x140177437 → 0x140180710).
- +0x08 s16×10 item aksesori (−1 kosong; 0..3999 → slot item v mod 800; 4000..4499 → 800 + (v−4000) mod 100; data dari tabel item 0x140CF2E48, rekaman 48 B), +0x1C s16×10 nilai per item → +0x60 + 0x1C·k.
- +0x30/+0x32/+0x34 s16 → slot 0/1/2 (+0x44/+0x48/+0x4C, divalidasi 0x1400A3600).
[?] arti tiap angka (ID kostum/rambut/wajah), tabel 290 × 8 B.

## Fisika (Binary/physics) [? sebagian]

- Kelas CParticlePhysics (vtable 0x14064BC18), data statis CStaticPhysicsData. Pemilihan file per kostum 0x14016D583.. (fname 0x2A89.. cate/hr, 0x2B24 Uniform, 0x2B4C Ninja, 0x2B7E Freecos, 0x2C14 NrskCos, 0x2C46 Acc).
- yure_*.bin [V struktur, dicek data hr_00]: `u32 100, u32 0x37FBA882, u32 N partikel (67), u32 L link (98), u32 C rantai (18), u32 offPartikel (0x75C), u32 offLink (0xA80)`; +0x1C u32×32 kategori per rantai (−1 = kosong); +0x9C 4 blok parameter × 0x1B0 (tiap blok: s16 +0/+2/+4, u32 +8, u32 +0x144..+0x150, byte +0x154/+0x155/+0x1AC..+0x1AF, 3 sub-blok × 0x68 mulai +0x1D; dibaca 0x140178390..0x14017871D); partikel 12 B {u32 hash tulang, u32 flag (0/1/0x100), u32 0} = (offLink−offPartikel)/12; link 16 B {s16 rantai_a, s16 sendi_a, s16 rantai_b, s16 sendi_b, u32 tipe (0/1), u32} = (ukuran−offLink)/16. Parser 0x140177070 (stack 0x1C6A0); runtime: partikel 0x300 B (objek +0x120 + idx·0x7F8 per karakter), link 0x30 B (+0x128).
- Integrator 0x14017BC30 (dipanggil dari langkah fisika 0x14017B153): per partikel, parameter lewat pointer partikel +0xD8: +0x00 tipe (0 → tambah vektor 0x…+0xABA0, 2 → +0xABB0: angin/gerak), +0x10 kekuatan tarik ke pose animasi (× (target − posisi)), +0x14 skala gravitasi (gravitasi = arg × −3.92266 (= −9.80665 × 0.4) × p+0x14), +0x18 × 0.85, +0x1C redaman (dibatasi ≤ 1, × 0.7 bila flag argumen), +0x21 byte (target dari induk); partikel +0x04 (massa/berat), +0x20 posisi sekarang, +0x30 posisi sebelumnya (Verlet), +0x1D0/+0x250 matriks tulang. [?] pemetaan blok file → +0xD8, iterasi constraint link, collision.
- collision_*.bin: `u32 jumlah, rekaman…` (dibaca 0x140176C90).
- BustInfo.bin, adjust_paramator.bin, category_list.bin: belum didekode.

## Post-process: urutan pass [V]

Shader sistem didaftarkan per tag 4 huruf (0x1402B0ED4..): TONE #398, HSCR #403, HILM #404, CLCR (koreksi warna), BRT0 (bright pass), SBB0 #408 (komposit glare), GLD0 #386, BLH0 #400 / BLV0 (blur H/V), FXAA #410, CP00 #414 (copy), DOF0/DOF1/DOFH/DOFN #389.., LNDP, VLBL.
Flag ON/OFF rekaman stage: +0x18C → 0x140D1730C (FXAA), +0x18D → 0x140D172DC (tone map), +0x18E → 0x140D17294 (koreksi warna), +0x18F → 0x140D17324 (HSV), +0x190 → 0x140D172D0 (bloom), +0x191 → 0x140D171CC (filter), +0x192 → 0x140D172C8 (DOF).
Urutan di fungsi utama (0x14028DDA7..): luminance 0x1402C3BD0 ×5 → 0x1402D1780 → TONE (bila 172DC) → bloom (bila 172D0: 0x1402D3720, 0x1402D38D0, 0x1402D3C40 ×2) → DOF (bila 172C8, objek 0x141107160) → koreksi warna CLCR 0x1402D10D0 (bila 17294) → HSV 0x1402D21C0 (bila 17324) → FXAA 0x1402D2400 (bila 1730C) → 0x1402C2510 → filter 0x1402D1310 (bila 171CC).
TONE (0x1402CD377): struct 0x14074B538 {+0 target lum, +4 lum adaptasi, +8 BaseLuma, +0xC Brightness, +0x10 Contrast}; adaptasi per frame `a += (t − a)·0.01` (0x14028E10A); m_ToneParam = (a, clamp(1 − Brightness, 0, 1), BaseLuma, Contrast). Shader: `c·= y/(x+0.001)`, `t = c(1 + c/(z+1e-7))`, `c = t/(1+t)`, `out = sat(0.5 + w(c − 0.5))` (dicek: render GPU hasil terjemahan = hitungan tangan, mis. (0.6,0.3,0.9,1) → 0.7837/0.4808/0.9173/0.8701).
- CLCR (#419, 0x1402D1151): m_Correct = (R, G, B, 1) dari struct 0x140749D38 (+8 R, +0xC G, +0x10 B = kolom CSV ×1/255, +0x14 = 1); `out = tex.rgb · cb.rgb · cb.w`.
- HSCR (#403, 0x1402D224E): m_Correct = (H, S, V, 1) dari 0x140749C78 (+8/+0xC/+0x10 = kolom ×1/255); hue += x (wrap), saturasi ·= w·y, value ·= w·z.
- Bloom (objek 0x141107A40): tiap pass memakai tabel vec4 di objek +0x1048 + 4·i (0x1402D3720 bright/downsample, 0x1402D38D0 GLD0, 0x1402D3C40 blur ×2); tabel diisi 0x1402D3140/0x1402D3290 dari parameter bloom 0x141108A88.. [?] rumus bobot.
- [?] konstanta DOF (0x141107160), filter (0x1402D1310), FXAA (0x1402D2400).

## State render material [V]

- Sampler (16 objek global 0x140D16AA0, 0x54 B; init 0x140284220): filter tabel 0x1407472E8[1] = MIN_MAG_MIP_LINEAR, address WRAP (tabel 0x140729188[0] = 1), ComparisonFunc NEVER, Border (0,0,0,1), **MinLOD = MaxLOD = 0** → hanya mip 0 yang disampling. Tekstur slot material j → register tj (0x1402B2D80, entri slot +7 = 0); sampler dipasang per register (0x140284060, PS+VS).
- Rasterizer (0x140283EE0): fill solid; CTmd2Shader slot 6 (0x14002A990) per draw: cull = tabel 0x14072D8D8[2] = BACK, FrontCounterClockwise = TRUE. Semua kelas shader (CBSD/CMNT/COLN/CSHD/CTIL/CTNN/CUI_UVOFS) memakai slot yang sama.
- Depth (0x140283D90): default enable + write (0x140D16FE0/E4 = 1), pass transparan: write off.
- Tabel shader material (0x7066D0): tag[8], u64 objek shader, u64 mask vertex runtime, u64 VS, u64 ukuran VS, u64 PS, u32 ukuran PS, **u32 flag blend** (+0x34). 212 entri; semua pasangan VS/PS hasil terjemahan ter-link di Mesa (tools/glsl_compile_check.c `-link`).
- m_Param = parameter material berurutan (float k ↔ param k); m_CameraParam & m_AlphaParam tidak dipakai shader material stage/karakter (hanya shader efek).
- Vertex file: normal (+12 / +20 bila skin), tangent (+4), binormal (+8), masing-masing u8×3 bias, saling tegak lurus (cek karakter: |N·T| 0.01).

Viewer 0.8.0 menggambar dengan shader game (`glsl/` di SD, dibuat dari exe pengguna); tanpa folder itu kembali ke shading bawaan. [?] CharaParameter.x (karakter +0x1A8) = 0 dan CharaPosition = 0 di viewer; fog dimatikan bila stage tak ada di postfx.txt.

## Komposisi karakter [V] (exe 0x1400A4080, default 0x1400A3A90)

ID file = indeks `GameData/Fnames/filename.bin`. Per karakter id (0–69), E = rekaman cosinfo:
- wajah 0x282+id (L 0x3E0+id), senjata 0x540+id, **badan kulit** `sknNN_cV` = 0x2492 + 2·(5·id + V) (V = tabel karakter +0x5C, .bss = 0 di awal),
- kostum seragam = E+0 (rec +0x00), kostum shinobi = E+4 (rec +0x02): file 0x6F7 + 580·(v/290) + v%290 (daftar gabungan Uniform/Ninja/FreeCos/NrskCos; contoh pl00 → Uniform/00_00 & Ninja/00_00, pl05 → Uniform/30_00 & Ninja/32_00, pl03 → Uniform/01_00),
- dalaman E+8/E+0xC (rec +0x04/+0x06): v ≤ 0x77 → 0x1313+v (Swim/..), lain → 0x3B5B+v (Bura/..),
- rambut 3 slot (rec +0x30/+0x32/+0x34, −1 = kosong) → 0x5CB + hairIndex(id, v) (0x1400A51E0: rambut sendiri = nomornya, rambut karakter lain = +47 set refit, 84–86 → 89/87/88), fisika rambut yure 0x2A8E+v / collision 0x2F6B+v,
- aksesori 10 (rec +0x08..) → model 0x1403+v (Acc), fisika 0x2C46/0x312E,
- motion: plcmn_act 0x2750 **dan** plNN_act 0x2751+id (keduanya), cam 0x2798+id, vis 0x27DF+id; Binary/Action plNN_anim 0x2968+id, plcmn_anim 0x2967, attack 0x29AE+id, ai 0x29F4+id; param 0x3618+id.
- Fisika kostum: (E+0 mod 290) ≥ 40 → yure 0x2B24+c / collision 0x300C+c, selain itu 0x3001+c / 0x2B24+c.
- pl35–37, pl42–46, pl49–69: rekaman cosinfo bawaan = salinan placeholder (0, 40, …) dan tidak punya plNN_act di data → bukan karakter battle (model untuk ADV); T-pose di luar 37 tulang dasar plcmn itu memang tanpa motion.
Viewer 0.8.2 memakai komposisi ini (wajah, rambut, kulit, seragam, motion sendiri + plcmn). [?] kapan dalaman/senjata/aksesori digambar dan aturan prioritas motion sendiri vs plcmn.

## tmd0 CTmd2 / animasi objek & material [V] (CTmd2::Construct 0x1402BD9C0, CTmd2Instance vtable 0x1406A6FE0)
- CTmd2+0x448 = file+0xA8 (jumlah draw group), +0x44C = file+0xE0+0x2C (ObjAnime count, ada jika flags file+6 & 0x2000).
- Animasi per draw group (0x1402BC6E0 → 0x1402C13A0 → 0x1402C0590): rekaman group 0x38 B, byte +0x1B: 1 = SRT statis (9 float, file+0x30 + idx·36), 2 = 10 kurva (file+0x38 + idx·0x50; +0x00/08/10 translasi xyz, +0x18/20/28 rotasi xyz, +0x30/38/40 skala xyz, +0x48 visibilitas), lain = tanpa transform. Indeks = group +0x30. Matriks (baris, D3D) = S·Rx·Ry·Rz·T (rotasi 0x140083D10 diuji numerik = Rx·Ry·Rz). Semua group di bg16/bg19 bertipe 3 → tidak dipakai di stage tsb.
- Kurva material (0x1402C19C0): untuk setiap param material (rek 20 B: +0xC start, +0xE count), deskriptor = file+0x50 + (start+i)·8 {u16 count, u16, u32 start/nilai}; evaluator 0x1402C0110: frame int, frame % frame kunci terakhir, linear antar kunci, count 0 → nilai statis. Frame material = float += kecepatan (inst+0x84) tiap update, reset ke 0 bila > 0xFFFF. Param ke-19 juga disalin ke cb4 +0xC0. Kunci dari file+0x60 (versi file+0xA = 0x201; versi lain format kunci 0x1402BFE10).
- Arah aliran air: VS game NRSC #247 / WTR0 #235: uv − m_Param[1] (cb4[5]); kurva bg16 NRSC p5: 0→−1 / 1000 frame, bg19 WTR0 p4..7: 0→(−1,−8,1,−6) / 5000 frame. Viewer path game-shader identik; tekstur tidak di-flip. Path cadangan (tanpa shader game) hanya pendekatan.

## Tulang & pose [V] (exe 0x14006BA00, CTmd2::Construct 0x1402BD9C0)
- Skeleton tmd0: flags +6 & 0x2000 → section file+0xE0: +0x10 (file+0xF0) matriks inverse-bind 64 B, +0x18 (file+0xF8) rekaman tulang 24 B {u32 hash, f32 t[3] bind lokal, i32 parent, u16 (runtime −1), u8, u8 flag kompensasi skala}, +0x2C (file+0x10C) jumlah tulang → CTmd2+0x44C. Viewer 0.8.4 membaca dari header (bukan scan).
- Pose per tulang i: lokal = matriks motion (rotasi dari motion, translasi = delta motion + t bind); tanpa track → rotasi identitas + t bind. Global G_i = L_i · G_parent (baris). Jika byte +0x17 > 0: G_i = S(parent)^-1 · … (kompensasi skala; semua model lokal = 0). Array pra-kali per tulang (objek +0xC8) dikalikan G_i = X_i · G_i. Skin = 0x1402BBC00 (inverse bind × global).
- Rotasi motion: Rx·Ry·Rz (baris) = Rz·Ry·Rx (kolom), diuji numerik pada 0x140083D10.
- Lapisan motion (data plNN_act): base X 141 track (badan), X_hd 74 (= jumlah tulang wajah), X_hr 42 (rambut), X_wpNN 16/5/56 (senjata); jumlah frame identik. Motion bam_* hanya punya _wp00 di plNN_act; badan dari plcmn_act. Viewer 0.8.4 memutar semua lapisan bersama. [?] kode exe yang menggabungkan lapisan (lookup nama motion via vfunc +0xF78, sprintf "pl%02d%s") belum ditelusuri sampai akhir.

## Matahari & bulan [V]
- Bukan objek khusus di kode: model langit biasa. CField (0x14015E404): nama berisi "_s" → indeks langit: "_a" → +0x6F0, "_o" → +0x6EC, lain → +0x6E8; tiap update (0x14015E790) matriks ketiganya di-set identitas (langit di titik asal dunia, tidak mengikuti kamera). Tidak ada perbandingan tag "SUN" di exe.
- bg19: model `bg19_00_s_a` (pass 2), 1 material SUN0, 4 slot tekstur {bg19_sun, non_add, non_mul, non_spc} (grup tekstur ke-4), param [500, 0.5, 0.5, 0, 0.1], bbox ±(33..821, −72..706, 14..758). Tabel shader: SUN0 649 → VS 359 / PS 124 (= BGS0), flag blend 0 → alpha blend (SRC_ALPHA, 1−SRC_ALPHA). PS 124: warna t0 × (t2+t3 uv1) + t1·spec, × warna vertex, discard bila alpha ≤ m_Param[0].w, bayangan + kabut seperti dinding biasa.
- bg57 (file bg58.cat): model `bg57_base_02_s_a` (pass 2): BGS3 + ADSC (flag 1 = aditif SRC_ALPHA, ONE), tekstur {bg57_moon, bg57_moon01, color00, color01}, ADSC p5 kurva 0→1 / 500 frame. `bg57_base_02_s_o_j` (pass 1, BGG3) memakai {bg57_hinoko00, bg57_moon, color01}.
- m_Param = 32 float (cb4[4..11]); viewer ≤0.8.4 hanya mengirim 16 → material BGG (23 param) terpotong. Diperbaiki di 0.8.5.
- [?] lens flare (record post-effect +0xC8) dan posisi matahari untuk flare belum dipetakan.

## Sampling motion tmo1 (koreksi) [V]
- Kunci i16 (4 B) TIDAK diinterpolasi: evaluator 0x1402A8760 memotong frame ke int (cvttss2si → u16), 0x1402A83E0 mencari kunci via 0x1402AC560 (kunci terakhir bila frame ≥ frame kunci terakhir; selain itu kunci dengan frame terbesar ≤ frame) lalu memakai nilainya langsung. Sama untuk kunci float 8 B (0x1402A8670). Hanya kunci 16 B (0x1402A8890/0x1402A84F0) yang punya mode linear (flag kunci +2 & 0xF = 2/3).
- Viewer ≤0.8.5 menginterpolasi linear (dengan "shortest arc" tebakan). Data pl09: 867 pasangan kunci rotasi melompat 90–270° (balik Euler) di 73 motion → interpolasi memutar tulang lewat pose antara = kedipan anggota badan. 0.8.6: step seperti exe.

## Tekstur model (exe) [V kecuali ditandai]
- Hash nama (tekstur, tulang, entri pack): tabel CRC32 0x14060FCC0, nilai awal = panjang string, h = (h>>8) ^ T[(c ^ h) & 0xFF], tanpa XOR akhir. Cocok dengan semua hash tabel tekstur tmd0 yang dicek.
- tmd0 +0x78 tabel tekstur (12 B: u32 hash nama, u16 indeks, u16, u16, 2 byte) — entri i = entri i grup tekstur pack sendiri (dicek: semua model bg19, bg57, kostum 00/09, wajah pl00/pl09/pl34). Slot material (+0x88, 12 B: u32 hash, u16 indeks tekstur, …, byte +7 ≠ 0 = slot tidak di-bind) → register tj (0x1402B2D80).
- CTmd2 draw (0x1402BB1E1): bila daftar tekstur pengganti diisi (AddTexture vfunc +0x28 = 0x1402BBDF0, array +0x4A0, maks 256) dipakai daftar itu, selain itu pack sendiri (+0x498).
- Karakter (0x140130A60): tabel override per model (set model +0x30, 0x200 per model, +0x1E0 = 24 B {file, grup, indeks, ptr}; dipakai 0x140140xxx lewat AddTexture). Lookup: 0x140061260 (hash di direktori grup tekstur, biner), 0x1400645E0 (grup pertama file yang punya nama). Urutan (yang belakang menimpa), model H:
  1. kostum seragam (model 17, file 0x6F7+E0) & shinobi (18, E4): skin00_EE, skin00_nml_EE, skin00_outline_EE, name00_00_EE, name01_00_EE ← pack wajah (vfunc +0x108(1,−1) = 0x282+id).
  2. kostum 17/18: bura00_00_EE, bura00_00_nml_EE, bura00_00_outline_EE, wetbura00_EE ← pack Bura 0x1400A9090(kostum, dalaman, H): u ≤ 0x77 → 0x124B, lain 0x3B0B (u −= 0x78); + 20·k + u%20, k = tabel kedua cosinfo (290 × 8 B, setelah N rekaman 0x38) [kostum % 290], default 1 bila > 0x121. Seragam memakai E+8, shinobi E+0xC. (File = Model/Costume/Bura/kk_uu_H.cat.)
  3. (bila flag objek +0x1CD = 0) model dalaman 20/21: swim_blend00_EE ← tights00_00_EE dari kostum.
  4. rambut slot k (model 23/24/25, file E+0x10+4k): hair00_EE / hair00_nml_EE ← pack wajah hairN_EE / hairN_nml_EE, N = E+0x1C+4k (default 0).
  5. wajah (model 22): plNN_face00_EE, plNN_face00_outline_EE ← pack skin sknNN_cV (0x2492+2(5id+V)); lalu skin00_EE, skin00_outline_EE ← pack skin untuk wajah dan kostum 17/18 (menimpa langkah 1).
  Paruh kedua fungsi = model L (SetTextureOverride 0x14013F950 model 1–8), tidak dipakai viewer. Varian kulit V = tabel karakter +0x5C: tidak diisi saat init (0x1400A25A0), hanya ditulis dari pilihan pemain (0x14021A197) → 0 tanpa data simpanan.
- Data: skin00_EE di pack kostum 00_00_H = placeholder 4×4; pack wajah pl00 dan skn00_c0 masing-masing 1024² (isi beda); pl00_face00_EE di skn00_c0 ≠ di pack wajah.
- Viewer 0.8.8: semua model memakai tekstur pack sendiri; karakter hanya diganti sesuai daftar exe di atas (langkah 1, 2, 4, 5). Substitusi "salinan terbesar" dan hack Bura/00_00 dihapus; sknNN tidak dimuat sebagai model (hanya sumber tekstur).

## Cbuffer b3 `Outline` [V]

Celah yang terlewat sampai 0.8.8: viewer tidak mengisi b3, padahal 23 shader memakainya. Contohnya kulit wajah SKF0 non-outline (VS #250, #241, #53 membaca `m_ToonLightDir` = cb3[9]), semua varian outline mask 0x4xxx (VS #202, #97, #262, #264, #157), air WTRR (PS #227 membaca cb3[7] `m_BendPower`), serta efek EFST/EMRA/EMST/EFMR/EMMR/EFRA (`m_UVOffset`/`m_UVScale`).
- Layout dari RDEF (160 B): +0x00 m_UVOffset, +0x10 m_UVOffset2, +0x20 m_UVScale, +0x30 m_UVScale2, +0x40 m_OutlineColor, +0x50 m_OutlineParam, +0x60 m_RendOffset, +0x70 m_BendPower, +0x80 m_MaskParam, +0x90 m_ToonLightDir.
- Salinan CPU ada di 0x140DA5980 dan diunggah lewat bit dirty 0x8 (0x1402A2200).
- Nilai awal ditulis oleh 0x1402A1840:
  - UVOffset dan UVOffset2 = 0;
  - UVScale dan UVScale2 = (1, 1, 1, 0) [0x1406AA090];
  - OutlineColor = (0.2, 0.2, 0.2, 0.15) [0x1406AB820];
  - OutlineParam = (0.4, 0.015, 0.005, 50000) [0x1406AC210];
  - RendOffset = 0;
  - BendPower = (0, 7, 3.5, 0) [0x1406AA190];
  - MaskParam = 0;
  - ToonLightDir = (0.264, 0.075, 0.962, 1) [0x1406ABC70].
- Penulisan ulang per objek [?]:
  - OutlineParam di 0x14013AB18. Mode [obj+0x24]: 1–2 memakai nilai dari [obj+0x160]; 8 memakai (1.2, 0, 0, 0) [0x1406A99F0]; lainnya kembali ke nilai awal. Kalau berubah, bit dirty 0x8 dinyalakan. Rinciannya belum dibaca.
  - ToonLightDir ditulis di 0x140006C1F, 0x14003FCD0, 0x14004422F, 0x140090FA0, 0x1400B939C, 0x14019B997, 0x1401C2297, 0x1401C9D22, 0x1401CAC1D, 0x1401CBEC0, 0x1401CDF89 dan 0x140291332. Belum dibaca.
- Entri tabel shader dengan mask |0x4000 (contoh `CSB0 467f 202 369`) adalah varian outline. VS #202 mendorong posisi sejauh normal × OutlineParam.x. Mask 0x4000 muncul di 0x1402B02B9, 0x1402C558C, 0x1402C659E, 0x1402C6DA5 (mask → 0xD) dan 0x1402C70DA. Jalur pass outline (kapan dipanggil, state cull) belum dibaca.
- Viewer 0.8.9: b3 dibuat 160 B, diisi nilai awal di atas, dan di-bind di slot 3.
