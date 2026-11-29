# .text 0x1400b0000 - 0x1400c0000 (address order)

## 1400b0000  (14 B, 4 instr, leaf)
- globals: read 140cb9378; write 

## 1400b0010  (24 B, 7 instr, leaf)
- globals: read 140cb9378; write 

## 1400b0030  (57 B, 11 instr, pdata)
- calls: 1400b0100 1400b07b0
- globals: read 140cb9378 140cb937c 140cb9380; write 1407473e8 1407473ec 1407473f0

## 1400b0070  (131 B, 23 instr, pdata)
- calls: 1400b0100 1400b0690 1400b07b0 1400b0bc0 1402f16e0
- globals: read 1406ff918 140cb9378 140cb937c; write 1407473e8 1407473ec 1407473f0 140cb9378 140cb9380

## 1400b0100  (1414 B, 393 instr, pdata)
- callers (5): 1400a1f50 1400a9b70 1400b0030 1400b0070 140226250
- calls: 1402f16e0 1403f7f6e
- globals: read 1406ff918 140bea690 140da9960; write 

## 1400b0690  (287 B, 55 instr, pdata)
- callers (2): 1400a1f50 1400b0070
- calls: 1402f16e0
- globals: read 1406ff918 140cb91f8; write 

## 1400b07b0  (1039 B, 307 instr, leaf)
- callers (5): 1400a1f50 1400a9b70 1400b0030 1400b0070 140226250
- globals: read 140bea690 1412252f0 1412252f8; write 

## 1400b0bc0  (288 B, 54 instr, pdata)
- callers (2): 1400a1f50 1400b0070
- calls: 1402f16e0
- globals: read 1406ff918 140cb92b8; write 

## 1400b0d10  (73 B, 14 instr, pdata)
- calls: 1402f16e0
- globals: read 1406ff918; write 140cb9378 140cb9380

## 1400b0d60  (101 B, 38 instr, leaf)
- code after ret (unreferenced entry, no padding): 1400b0dc2
- callers (1): 1400b0dd0
- globals: read 140cb91f8; write 

## 1400b0dd0  (86 B, 30 instr, pdata)
- callers (1): 1402284f0
- calls: 1400b0d60
- globals: read 140cb91f8; write 

## 1400b0e30  (101 B, 38 instr, leaf)
- code after ret (unreferenced entry, no padding): 1400b0e92
- callers (1): 1400b0ea0
- globals: read 140cb92b8; write 

## 1400b0ea0  (86 B, 30 instr, pdata)
- callers (1): 1402284f0
- calls: 1400b0e30
- globals: read 140cb92b8; write 

## 1400b0f00  (64 B, 21 instr, leaf)
- code after ret (unreferenced entry, no padding): 1400b0f3d
- globals: read 140cb9378 140cb9390; write 

## 1400b0f40  (105 B, 32 instr, leaf)
- code after ret (unreferenced entry, no padding): 1400b0f84 1400b0fa5
- callers (1): 140228760
- globals: read 140cb9378 140cb9384 140cb9390; write 

## 1400b0fb0  (152 B, 39 instr, pdata)
- callers (1): 1401a92b0
- calls: 140225d00 140225d40
- globals: read 1407459c8 140746088 140da583c 140da68ac 140da699f 140da9ae0 140da9be0 140da9be4; write 140da583c

## 1400b1050  (30 B, 8 instr, leaf)
- globals: read 140cb2d62; write 140da5947 140da5c0d

## 1400b1070  (8 B, 2 instr, leaf)
- globals: read 140722b30; write 

## 1400b1080  (6 B, 2 instr, leaf)

## 1400b1090  (8 B, 2 instr, leaf)
- globals: read 140722c20; write 

## 1400b10a0  (6 B, 2 instr, leaf)

## 1400b10b0  (11 B, 3 instr, leaf)

## 1400b10c0  (12 B, 4 instr, leaf)

## 1400b10d0  (31 B, 9 instr, leaf)

## 1400b10f0  (8 B, 2 instr, leaf)
- globals: read 140cf2e68; write 

## 1400b1100  (15 B, 4 instr, leaf)
- globals: read 140cfc2ec; write 

## 1400b1110  (8 B, 2 instr, leaf)
- globals: read 140cfb1d9; write 

## 1400b1120  (9 B, 2 instr, leaf)
- globals: read 140cfcef0; write 

## 1400b1130  (9 B, 2 instr, leaf)
- globals: read 140cfceec; write 

## 1400b1140  (17 B, 3 instr, leaf)
- globals: read 140cfceec 140cfcef0; write 

## 1400b1160  (7 B, 2 instr, leaf)
- globals: read 140cfce54; write 

## 1400b1170  (8 B, 2 instr, leaf)
- globals: read 140cfce11; write 

## 1400b1180  (7 B, 2 instr, leaf)
- globals: read 140cfce4c; write 

## 1400b1190  (8 B, 2 instr, leaf)
- globals: read 140cfcf50; write 

## 1400b11a0  (8 B, 2 instr, leaf)
- globals: read 140cfd6b0; write 

## 1400b11b0  (48 B, 13 instr, pdata)
- calls: 1402f22e2
- globals: read 140cfce10; write 

## 1400b11e0  (73 B, 20 instr, pdata)
- vtable: CMissionCtrl@@+0x0(vt 140637328)
- calls: 1402f22e2
- indirect: +0x35747d×1
- imports: MSVCR110.dll!??3@YAXPEAX@Z
- globals: read 140cfce10; write 

## 1400b1230  (30 B, 6 instr, leaf)
- globals: read 140cfce10; write 

## 1400b1250  (475 B, 104 instr, pdata)
- callers (1): 14002c160
- calls: 1402b3c90 1402f22e2
- indirect: +0x356f5d×1 +0x356f90×1 +0x356fb0×1 +0x356fe1×1 +0x357001×1 +0x357034×1 +0x357129×1 +0x357164×1 +0x35717c×1 +0x3571b5×1 +0x3571cd×1 +0x357208×1
- imports: MSVCP110.dll!?_Throw_C_error@std@@YAXH@Z, MSVCP110.dll!_Mtx_lock, MSVCP110.dll!_Mtx_unlock
- globals: read 1407497f8 140cfce10 140cfcf08 140cfcf10 140cfcf18 140cfcf94 140e34880; write 140cfcedc 140cfcf08 140cfcf10 140cfcf18 140cfd398 140cfd39c

## 1400b1430  (283 B, 65 instr, pdata)
- callers (1): 14002c300
- calls: 1402b40b0
- indirect: +0x356dbb×1 +0x356de3×1 +0x356e08×1 +0x356e30×1 +0x356e55×1 +0x356e7d×1 +0x356f87×1 +0x356fb7×1 +0x356fd4×1 +0x357004×1 +0x357021×1 +0x357051×1
- imports: MSVCP110.dll!?_Throw_C_error@std@@YAXH@Z, MSVCP110.dll!_Mtx_lock, MSVCP110.dll!_Mtx_unlock
- globals: read 1407497f8 140cfce10 140cfcf08 140cfcf10 140cfcf18 140e34880; write 140cfd398 140cfd39c

## 1400b1550  (60 B, 11 instr, leaf)
- globals: read ; write 140cfce10 140cfce28 140cfce48 140cfce54 140cfcee0 140cfcee4 140cfcef0 140cfcf48

## 1400b1590  (240 B, 56 instr, pdata)
- callers (1): 14019bf5e
- calls: 1400b48f0 1400b4c60 1402d5320 1402d59a0
- floats: 1 60 1800
- globals: read 140cfceec 140cfcef0 140cfcefc 140cfcf00 140cfcf68; write 140cfce24 140cfcef0 140cfcf00

## 1400b1680  (184 B, 37 instr, leaf)
- callers (1): 140236dac
- globals: read 140a78408; write 140cfce34 140cfce38 140cfce3c 140cfce40 140cfce44 140cfcf20 140cfcf28 140cfcf30 140cfcf38 140cfcf40

## 1400b1740  (429 B, 96 instr, pdata)
- callers (8): 1400bc0e0 1401a4300 1401cb350 1401ccfa0 1401e6c10 1401ef5f0 1401f19d0 140236dac
- floats: -1 60
- globals: read 140cfcee0 140cfcee4 140cfcf20; write 140cea694 140cfce10 140cfce14 140cfce18 140cfce1c 140cfce20 140cfce24 140cfce28 140cfce2c 140cfce30 140cfce48 140cfce4c 140cfce50 140cfce54 140cfcee0 140cfcee4 140cfceec 140cfcef0 140cfcef8 140cfcefc 140cfcf00 140cfcf48 140cfcf50 140cfcf58 140cfcf90 140cfd398

## 1400b18f0  (31 B, 6 instr, pdata)
- callers (1): 1401990a0
- globals: read 1406ff918; write 

## 1400b190f  (4 B, 1 instr, pdata)

## 1400b1913  (132 B, 30 instr, pdata)
- globals: read 140cfce9c 140cfcedc; write 140cfcf60 140cfcf68 140cfcf70 140cfcf78 140cfcf80

## 1400b1997  (363 B, 87 instr, pdata)
- calls: 140184960
- globals: read 140cfce10; write 

## 1400b1b02  (24 B, 4 instr, pdata)
- globals: read 140cfce11; write 

## 1400b1b1a  (153 B, 31 instr, pdata)
- globals: read 140cfcf08 140cfcf18 140cfd398; write 

## 1400b1bb3  (42 B, 8 instr, pdata)
- calls: 1402f16e0
- floats: 60
- globals: read ; write 140cfceec

## 1400b1be0  (5 B, 1 instr, leaf)

## 1400b1bf0  (26 B, 7 instr, pdata)
- callers (1): 140273b7e
- globals: read 140cfcf20; write 

## 1400b1c0a  (338 B, 86 instr, pdata)
- globals: read 140bea690; write 

## 1400b1d5c  (4 B, 3 instr, pdata)

## 1400b1d60  (25 B, 7 instr, pdata)
- callers (1): 140273b41
- globals: read 140cfcf48; write 

## 1400b1d79  (1004 B, 244 instr, pdata)
- calls: 1400b2200
- globals: read 14074fc50 14074fe18 140cfce48 140cfcf20 140cfcf94 140cfd394; write 140cfd394

## 1400b2165  (115 B, 26 instr, pdata)
- globals: read 140cfd394; write 140cfd394

## 1400b21d8  (8 B, 5 instr, pdata)

## 1400b21e0  (24 B, 12 instr, pdata)

## 1400b2200  (2116 B, 331 instr, pdata)
- callers (1): 1400b1d79
- calls: 1402f16e0
- globals: read 1406ff918 140cfd394; write 140cfd394

## 1400b2a50  (27 B, 5 instr, leaf)

## 1400b2a70  (35 B, 7 instr, leaf)

## 1400b2aa0  (140 B, 30 instr, leaf)
- globals: read 140cfd394; write 140cfd394

## 1400b2b30  (45 B, 15 instr, leaf)
- code after ret (unreferenced entry, no padding): 1400b2b59
- globals: read 140cfcf94 140cfd394; write 

## 1400b2b60  (7 B, 2 instr, leaf)
- globals: read 140cfd394; write 

## 1400b2b70  (161 B, 46 instr, pdata)
- callers (2): 14009af60 14015b378
- globals: read 140cb95f8 140cfb26a 140cfce48 140cfcf48; write 

## 1400b2c20  (66 B, 20 instr, leaf)
- code after ret (unreferenced entry, no padding): 1400b2c55
- callers (1): 14015b378
- globals: read 140cfce48 140cfcf48; write 

## 1400b2c70  (55 B, 18 instr, leaf)
- code after ret (unreferenced entry, no padding): 1400b2c9a
- callers (2): 140196647 1401968af
- globals: read 140cfce48 140cfcf48; write 

## 1400b2cb0  (112 B, 24 instr, pdata)
- globals: read 140cfce50 140cfcf58 140cfcf60; write 140cfce24 140cfce54 140cfce58 140cfcef0

## 1400b2d20  (31 B, 7 instr, pdata)

## 1400b2d3f  (141 B, 47 instr, pdata)

## 1400b2dcc  (10 B, 2 instr, pdata)

## 1400b2dd6  (5 B, 2 instr, pdata)

## 1400b2de0  (11 B, 2 instr, leaf)
- globals: read 140cfce54; write 

## 1400b2df0  (154 B, 41 instr, pdata)
- callers (3): 14018dc30 140195ad1 14019bc10
- globals: read 140cf2e68 140cf2e70 140cf2e78 140cf2e80 140cf2e88 140cfce10 140cfce48 140cfcf48; write 

## 1400b2e90  (54 B, 17 instr, leaf)
- code after ret (unreferenced entry, no padding): 1400b2eb2
- globals: read 140cfce48 140cfce54 140cfcf48; write 

## 1400b2ed0  (73 B, 22 instr, leaf)
- code after ret (unreferenced entry, no padding): 1400b2f0c
- callers (3): 1400b3f89 1400b403a 140195ad1
- globals: read 140cfce48 140cfce54 140cfcf48; write 

## 1400b2f20  (73 B, 22 instr, leaf)
- code after ret (unreferenced entry, no padding): 1400b2f5c
- globals: read 140cfce48 140cfce54 140cfcf48; write 

## 1400b2f70  (73 B, 22 instr, leaf)
- code after ret (unreferenced entry, no padding): 1400b2fac
- globals: read 140cfce48 140cfce54 140cfcf48; write 

## 1400b2fc0  (39 B, 10 instr, leaf)
- code after ret (unreferenced entry, no padding): 1400b2fe3
- globals: read 140cfce48 140cfce54 140cfcf48; write 

## 1400b2ff0  (39 B, 10 instr, leaf)
- code after ret (unreferenced entry, no padding): 1400b3013
- globals: read 140cfce48 140cfce54 140cfcf48; write 

## 1400b3020  (41 B, 11 instr, leaf)
- code after ret (unreferenced entry, no padding): 1400b3046
- callers (2): 1400933fb 140094828
- globals: read 140cfce48 140cfce54 140cfcf48; write 

## 1400b3050  (132 B, 37 instr, pdata)
- callers (1): 140193850
- calls: 1400b3dc0
- globals: read 140cfce2c 140cfce48 140cfce54 140cfcf48; write 

## 1400b30e0  (51 B, 16 instr, leaf)
- code after ret (unreferenced entry, no padding): 1400b3104
- callers (7): 1400933fb 140094828 14009a6d0 140190a90 14019534d 140195ad1 14019692c
- globals: read 140cfce50 140cfce58 140cfcf58; write 

## 1400b3120  (51 B, 17 instr, leaf)
- code after ret (unreferenced entry, no padding): 1400b3144
- globals: read 140cfce50 140cfce58 140cfcf58; write 

## 1400b3160  (49 B, 17 instr, leaf)
- code after ret (unreferenced entry, no padding): 1400b3182
- callers (1): 140006844
- globals: read 140cfce50 140cfce58 140cfcf58; write 

## 1400b31a0  (49 B, 16 instr, leaf)
- code after ret (unreferenced entry, no padding): 1400b31c1
- globals: read 140cfce50 140cfce58 140cfcf58; write 

## 1400b31e0  (215 B, 65 instr, pdata)
- globals: read 140cfce2c 140cfce50 140cfce58 140cfcf58; write 

## 1400b32c0  (210 B, 63 instr, pdata)
- globals: read 140cfce2c 140cfce50 140cfcf58; write 

## 1400b33a0  (50 B, 16 instr, leaf)
- code after ret (unreferenced entry, no padding): 1400b33c2
- callers (2): 1401916cf 140193ae7
- globals: read 140cfce50 140cfce58 140cfcf58; write 

## 1400b33e0  (66 B, 19 instr, leaf)
- code after ret (unreferenced entry, no padding): 1400b3414
- globals: read 140cfce48 140cfcf48; write 

## 1400b3430  (58 B, 18 instr, leaf)
- globals: read 140cfce48 140cfcf48; write 

## 1400b3470  (43 B, 12 instr, leaf)
- code after ret (unreferenced entry, no padding): 1400b3482
- callers (2): 140190360 140193ae7
- globals: read 140cfce48 140cfce54 140cfcf48; write 

## 1400b34a0  (52 B, 14 instr, leaf)
- callers (5): 140006844 140007370 14009a586 1401a7c39 1401a7d90
- globals: read 140cfce48 140cfcf48; write 

## 1400b34e0  (51 B, 14 instr, leaf)
- globals: read 140cfce48 140cfcf48; write 

## 1400b3520  (18 B, 5 instr, leaf)
- globals: read 140cfce50 140cfce58; write 

## 1400b3540  (76 B, 24 instr, leaf)
- callers (2): 1400b41d0 1401928f0
- globals: read 140cfce48 140cfcf48; write 

## 1400b3590  (64 B, 19 instr, leaf)
- code after ret (unreferenced entry, no padding): 1400b35c7
- globals: read 140cfce50 140cfce58 140cfcf58; write 140cfce58

## 1400b35d0  (61 B, 16 instr, leaf)
- code after ret (unreferenced entry, no padding): 1400b3605
- callers (1): 1401916cf
- globals: read 140cfce50 140cfce58 140cfcf58; write 140cfce58

## 1400b3610  (66 B, 18 instr, leaf)
- code after ret (unreferenced entry, no padding): 1400b364a
- callers (1): 1401a4300
- globals: read 140cfce50 140cfce58 140cfcf58; write 140cfce58

## 1400b3660  (15 B, 4 instr, leaf)
- globals: read 140cfce50; write 140cfce58

## 1400b3670  (24 B, 5 instr, leaf)
- globals: read 140cfce54 140cfcf48; write 

## 1400b3690  (135 B, 28 instr, pdata)
- calls: 1402f22e2
- globals: read 140cfcf08 140cfcf10 140cfcf18 140cfcf60; write 

## 1400b3717  (239 B, 65 instr, pdata)
- globals: read 140cfcf18; write 

## 1400b3806  (6 B, 3 instr, pdata)

## 1400b3810  (39 B, 14 instr, leaf)
- code after ret (unreferenced entry, no padding): 1400b3834
- globals: read 140cfcedc 140cfcf08; write 

## 1400b3840  (40 B, 14 instr, leaf)
- code after ret (unreferenced entry, no padding): 1400b3865
- globals: read 140cfcedc 140cfcf10; write 

## 1400b3870  (156 B, 43 instr, leaf)
- globals: read 140cfce11 140cfcf18 140cfcf60; write 

## 1400b3910  (131 B, 34 instr, leaf)
- globals: read 140bea690; write 

## 1400b39a0  (275 B, 81 instr, leaf)
- callers (3): 14009a4c0 1400b3ac0 1401a7b20
- globals: read 140bea690; write 

## 1400b3ac0  (180 B, 56 instr, pdata)
- callers (2): 1400b3f40 1401e6c10
- calls: 1400b39a0
- globals: read 140bea6a4 140cfce48 140cfce54 140cfcf48; write 

## 1400b3b80  (17 B, 3 instr, leaf)
- globals: read 140cfce14 140cfce2c; write 

## 1400b3ba0  (67 B, 21 instr, pdata)
- globals: read 140cfcf20; write 

## 1400b3bf0  (25 B, 6 instr, leaf)
- globals: read 140cfcf20; write 

## 1400b3c10  (55 B, 14 instr, leaf)
- globals: read 140cfce48 140cfce54 140cfcf48; write 

## 1400b3c50  (15 B, 5 instr, pdata)

## 1400b3c5f  (114 B, 33 instr, pdata)
- globals: read 140cd91b8 140cfcf20; write 

## 1400b3cd1  (10 B, 4 instr, pdata)

## 1400b3cdb  (5 B, 3 instr, pdata)

## 1400b3d30  (30 B, 10 instr, leaf)
- code after ret (unreferenced entry, no padding): 1400b3d37
- globals: read 140cfcf20; write 

## 1400b3d50  (100 B, 34 instr, leaf)
- code after ret (unreferenced entry, no padding): 1400b3d5a 1400b3d7e 1400b3d90 1400b3da2
- globals: read 140cfcf20 140cfcf28 140cfcf38 140cfcf40; write 

## 1400b3dc0  (283 B, 82 instr, leaf)
- callers (17): 140023560 1400933fb 140094828 14009a586 1400b3050 1400b3f40 1400b4260 1400b437c 14019534d 140195ad1 140196647 14019a4a0 1401a4300 1401a7c39 1401a7d90 1401e6c10 1401ef5f0
- globals: read 140bea690 140cfce14; write 

## 1400b3ee0  (11 B, 2 instr, leaf)
- globals: read 140cfce2c; write 

## 1400b3ef0  (66 B, 20 instr, leaf)
- code after ret (unreferenced entry, no padding): 1400b3f2f
- globals: read 140cfce4c 140cfce54 140cfcf50; write 

## 1400b3f40  (73 B, 18 instr, pdata)
- callers (2): 1401a4300 1401e6c10
- calls: 1400b3ac0 1400b3dc0
- globals: read 140cfce14 140cfce2c 140cfce48; write 

## 1400b3f89  (177 B, 53 instr, pdata)
- calls: 1400b2ed0
- globals: read 140bea6a4 140cfce54 140cfcf48; write 140bea6a8

## 1400b403a  (328 B, 94 instr, pdata)
- calls: 1400b2ed0
- globals: read 140bea6a4 140bea6a8 140bea6ac 140cc1698 140cfce48 140cfce54 140cfcf48; write 140bea6a4 140bea6a8 140bea6ac

## 1400b4190  (53 B, 14 instr, leaf)
- globals: read 140cfce48 140cfcf48; write 

## 1400b41d0  (40 B, 11 instr, pdata)
- callers (1): 1400f56f3
- calls: 1400b3540
- globals: read 140cfcf60 140cfcf70; write 

## 1400b41f8  (82 B, 24 instr, pdata)
- calls: 1401853b0
- globals: read 140cfce9c; write 

## 1400b424a  (8 B, 4 instr, pdata)

## 1400b4260  (199 B, 50 instr, pdata)
- calls: 1400a3a90 1400b3dc0 1402f16e0 1402f22e2
- globals: read 1406ff918 140bea6c4 140cfce1c 140cfce20 140cfce2c 140cfcf48; write 

## 1400b4330  (76 B, 18 instr, pdata)
- globals: read 1406ff918 140cfce2c 140cfcf48; write 

## 1400b437c  (400 B, 101 instr, pdata)
- calls: 1400a3a90 1400b3dc0 1402f22e2

## 1400b450c  (40 B, 9 instr, pdata)
- calls: 1402f16e0

## 1400b4534  (24 B, 10 instr, pdata)

## 1400b4550  (675 B, 149 instr, pdata)
- calls: 1402f16e0 1402f22e2
- strings: "~\t"
- globals: read 1406ff918 140cf417c 140cfce34 140cfcf20 140cfcf28 140cfcf30 140cfcf38 140cfcf40; write 

## 1400b4800  (41 B, 12 instr, leaf)
- code after ret (unreferenced entry, no padding): 1400b4825
- globals: read 140cfce14 140cfce2c; write 

## 1400b4830  (132 B, 49 instr, leaf)
- code after ret (unreferenced entry, no padding): 1400b483e 1400b4849 1400b4854 1400b4860 1400b48a5 1400b48a8 1400b48ae
- globals: read 140cfce2c; write 

## 1400b48c0  (40 B, 15 instr, leaf)
- code after ret (unreferenced entry, no padding): 1400b48d0 1400b48e2
- globals: read 140cfce2c; write 

## 1400b48f0  (872 B, 233 instr, pdata)
- callers (1): 1400b1590
- calls: 140152dd0 140158df0 1401853b0
- indirect: +0x10×2 +0x58×2
- floats: 60
- globals: read 14070c5fc 140cea690 140cfb1d9 140cfce48 140cfce9c 140cfcef0 140cfcef4 140cfcefc 140cfcf48 140cfcf60 140cfcf68 140cfcf70 140cfcf78 140cfcf80 140cfcf91 140cfd6b0; write 140cfcefc

## 1400b4c60  (497 B, 132 instr, pdata)
- callers (1): 1400b1590
- calls: 14013d8a0
- indirect: +0x170×2 +0x58×1 +0x738×1 +0xe0×1
- globals: read 140cea690 140cfce48 140cfceec 140cfcef0 140cfcf48 140cfcf68 140cfcf78 140cfcf91; write 

## 1400b4e60  (235 B, 65 instr, pdata)
- globals: read 140bea690 140cfce14 140cfcf20; write 

## 1400b4f50  (67 B, 21 instr, leaf)
- code after ret (unreferenced entry, no padding): 1400b4f8a
- callers (2): 1401a7cee 140231b81
- globals: read 140cfce50 140cfcf58; write 

## 1400b4fa0  (69 B, 21 instr, leaf)
- code after ret (unreferenced entry, no padding): 1400b4fb0
- globals: read 140cea690 140cfcf20 140cfcf91; write 

## 1400b4ff0  (78 B, 21 instr, leaf)
- code after ret (unreferenced entry, no padding): 1400b4ffd
- callers (16): 140006844 140007370 140008200 14009a586 14009a6d0 1400dd250 1400f8a3a 1400fe152 1400fe350 140190360 1401928f0 140193265 140193ae7 14019534d 1401a7c39 1401a7d90
- globals: read 140cea690 140cfce14 140cfce2c 140cfcf20 140cfcf91; write 

## 1400b5040  (56 B, 16 instr, leaf)
- code after ret (unreferenced entry, no padding): 1400b5050
- globals: read 140cea690 140cfcf20 140cfcf91; write 

## 1400b5080  (65 B, 16 instr, leaf)
- code after ret (unreferenced entry, no padding): 1400b508d
- callers (2): 1401928f0 140193ae7
- globals: read 140cea690 140cfce14 140cfce2c 140cfcf20 140cfcf91; write 

## 1400b50d0  (7 B, 2 instr, leaf)
- globals: read ; write 140cfcf91

## 1400b50e0  (8 B, 2 instr, leaf)
- globals: read 140cfcf91; write 

## 1400b50f0  (20 B, 5 instr, leaf)
- floats: 60

## 1400b5110  (8 B, 2 instr, leaf)
- globals: read 140cfb290; write 

## 1400b5120  (7 B, 2 instr, leaf)
- globals: read 140a78dc4; write 

## 1400b5130  (7 B, 1 instr, leaf)
- imports: MSVCR110.dll!_localtime64_s

## 1400b5140  (9 B, 2 instr, leaf)
- imports: MSVCR110.dll!_time64

## 1400b5150  (11 B, 3 instr, leaf)

## 1400b5160  (8 B, 2 instr, leaf)

## 1400b5170  (58 B, 14 instr, pdata)
- calls: 1402f22e2
- globals: read 140cfd3a0; write 14071c17c

## 1400b51b0  (73 B, 20 instr, pdata)
- vtable: CGameSaveCtrl@@+0x0(vt 140637338)
- calls: 1402f22e2
- indirect: +0x3534ad×1
- imports: MSVCR110.dll!??3@YAXPEAX@Z
- globals: read 140cfd3a0; write 

## 1400b5200  (30 B, 6 instr, leaf)
- globals: read 140cfd3a0; write 

## 1400b5220  (49 B, 9 instr, pdata)
- calls: 1402f22e2
- globals: read 140cfd3a0; write 14071c17c 140cfd66c

## 1400b5260  (114 B, 26 instr, pdata)
- callers (1): 140236dac
- indirect: +0x18×1 +0x353013×1 +0x35304b×1 +0x3531df×1 +0x35321f×1
- imports: MSVCP110.dll!?_Throw_C_error@std@@YAXH@Z, MSVCP110.dll!_Mtx_lock, MSVCP110.dll!_Mtx_unlock
- globals: read 1407497f8 140cfd7d0 140e34880; write 140cfd680 140cfd688

## 1400b52e0  (110 B, 25 instr, pdata)
- callers (1): 14002c300
- calls: 1402b40b0
- indirect: +0x352f9b×1 +0x352fc3×1 +0x353167×1 +0x353197×1
- imports: MSVCP110.dll!?_Throw_C_error@std@@YAXH@Z, MSVCP110.dll!_Mtx_lock, MSVCP110.dll!_Mtx_unlock
- globals: read 1407497f8 140cfd680 140e34880; write 140cfd668 140cfd680

## 1400b5350  (68 B, 17 instr, pdata)
- callers (9): 1401a49a0 1401c6e40 1401c7fe0 1401cd8f0 1401e4fd0 1401eadb0 1401eb840 1401eec60 1401f1c20
- globals: read 140cfd660; write 140cfd66c 140cfd690 140cfd698 140cfd6a0

## 1400b53a0  (7 B, 2 instr, leaf)
- globals: read 140cfd6a0; write 

## 1400b53b0  (105 B, 21 instr, pdata)
- callers (2): 1401e4fd0 1401f1c20
- calls: 1400a98e0 1400b55e0
- globals: read 140a78418; write 140cfd660 140cfd66c 140cfd670 140cfd67d 140cfd690 140cfd698

## 1400b5420  (82 B, 17 instr, pdata)
- callers (8): 1401a49a0 1401c6e40 1401c7fe0 1401cd8f0 1401eadb0 1401eb840 1401ecfd0 1401f1c20
- calls: 1400a98e0 1400b55e0
- globals: read 140a78418; write 140cfd660 140cfd66c 140cfd690 140cfd698

## 1400b5480  (90 B, 12 instr, leaf)
- code after ret (unreferenced entry, no padding): 1400b54c0
- globals: read ; write 140cfd660 140cfd66c 140cfd670 140cfd67d 140cfd690 140cfd698

## 1400b54e0  (76 B, 13 instr, leaf)
- globals: read 140a78418 140cfb290; write 140cfb290 140cfd660 140cfd66c 140cfd690 140cfd698

## 1400b5530  (51 B, 7 instr, leaf)
- globals: read 140cfb290; write 140cfd660 140cfd66c 140cfd690 140cfd698

## 1400b5570  (76 B, 13 instr, leaf)
- globals: read 140a78418 140cfb290; write 140cfb290 140cfd660 140cfd66c 140cfd690 140cfd698

## 1400b55c0  (26 B, 4 instr, leaf)
- globals: read ; write 140cfd660 140cfd66c

## 1400b55e0  (162 B, 34 instr, leaf)
- callers (2): 1400b53b0 1400b5420
- floats: 0.0166667
- globals: read 140cfd690; write 140cfd460 140cfd462 140cfd464 140cfd468 140cfd678 140cfd67c

## 1400b5690  (420 B, 120 instr, pdata)
- calls: 1402560f0 140294880 140294980
- indirect: +0x100×1
- globals: read 14071c17c 14074ae90 140a78dc4 140cfd670 140cfd67d; write 14071c17c 140cfd668 140cfd670

## 1400b5840  (244 B, 65 instr, pdata)
- calls: 1400b8680 140294880 140294980
- globals: read 14071c17c 140cfd670; write 14071c17c 140cfd670

## 1400b5940  (760 B, 201 instr, pdata)
- calls: 1400a9b70 1400a9c70 1400b6980 1402560f0 140294880 140294980 1402f16e0 1402f22e2
- indirect: +0x100×1 +0x352d85×1 +0x352eb2×1
- imports: MSVCR110.dll!_stat64i32
- strings: "savedata.dat" | "sysdata.dat"
- globals: read 1406ff918 14071c17c 14074ae90 140a78dc4 140cfd670 140cfd680 140cfd688; write 14071c17c 140cfd668 140cfd670

## 1400b5c40  (185 B, 46 instr, pdata)
- calls: 1400b6980 1402f16e0 1402f22e2
- indirect: +0x352bc1×1
- imports: MSVCR110.dll!_stat64i32
- strings: "savedata.dat"
- globals: read 1406ff918 140cfd670 140cfd688; write 140cfd670

## 1400b5d00  (527 B, 112 instr, pdata)
- calls: 1400b6980 1400b6d50 1402f16e0 1402f22e2 1403f7f6e 1403f7ff0
- indirect: +0x3528d9×1 +0x352941×1 +0x352966×1 +0x352987×1
- imports: MSVCR110.dll!_localtime64_s, MSVCR110.dll!_time64, MSVCR110.dll!sprintf_s
- strings: "%s %d %d" | "%s - %02d -" | "savedata.dat"
- globals: read 1406ff918 1407234e0 140cfd3a0 140cfd460 140cfd668 140cfd678 140cfd67c 140cfd688 140cfd690 140cfd698 140d14868; write 

## 1400b5f10  (217 B, 42 instr, pdata)
- calls: 1400b6980 1400b70b0 1402f16e0 1402f22e2 1403f7ff0
- strings: "savedata.dat"
- globals: read 1406ff918 140cfd668 140cfd680 140cfd688 140cfd698; write 

## 1400b5ff0  (141 B, 29 instr, pdata)
- callers (1): 140255d70
- calls: 1400b6980 1400b7280 1402f16e0 1402f22e2
- strings: "savedata.dat"
- globals: read 1406ff918 140cfd668 140cfd688; write 

## 1400b6080  (334 B, 67 instr, pdata)
- calls: 1400b6980 1400b6d50 1402f16e0 1402f22e2 1403f7ff0
- indirect: +0x352597×1 +0x3525ff×1 +0x352624×1
- imports: MSVCR110.dll!_localtime64_s, MSVCR110.dll!_time64, MSVCR110.dll!sprintf_s
- strings: "%s %d %d" | "sysdata.dat"
- globals: read 1406ff918 1407234e0 140cfd688 140cfd690 140cfd698; write 

## 1400b61d0  (210 B, 41 instr, pdata)
- calls: 1400b6980 1400b70b0 1402f16e0 1402f22e2 1403f7ff0
- strings: "sysdata.dat"
- globals: read 1406ff918 140cfd680 140cfd688 140cfd698; write 

## 1400b62b0  (19 B, 6 instr, leaf)
- code after ret (unreferenced entry, no padding): 1400b62b8
- globals: read ; write 140cfd668

## 1400b62d0  (1712 B, 323 instr, pdata)
- callers (1): 1402560fe
- calls: 1400b6980 1400b70b0 1402f16e0 1402f22e2
- strings: "savedata.dat"
- globals: read 1406ff918 140cfd688 1411f53b0 14120bd50 14120bd58 14120bd60; write 14120bd50 14120bd58 14120bd60 14120bd68

## 1400b6980  (471 B, 123 instr, pdata)
- callers (9): 1400b5940 1400b5c40 1400b5d00 1400b5f10 1400b5ff0 1400b6080 1400b61d0 1400b62d0 1400b6b60
- calls: 1402f16e0
- indirect: +0x351bc2×1 +0x351c09×1 +0x351cb8×1 +0x351cc9×1 +0x351cea×1 +0x351d56×1
- imports: MSVCR110.dll!sprintf, MSVCR110.dll!strncat, MSVCR110.dll!strncpy, MSVCR110.dll!strrchr
- strings: "%03d" | "%s%03d"
- globals: read 1406ff918; write 

## 1400b6b60  (221 B, 60 instr, pdata)
- calls: 1400b6980 1400b7350 1402f16e0 1402f22e2
- strings: "savedata.dat"
- globals: read 1406ff918 1411f53b0; write 

## 1400b6c40  (21 B, 5 instr, leaf)
- globals: read ; write 140cfd6a8

## 1400b6c60  (37 B, 9 instr, leaf)
- globals: read 140cfd6a8; write 140cfd6a8

## 1400b6c90  (109 B, 27 instr, leaf)
- code after ret (unreferenced entry, no padding): 1400b6cae 1400b6cec
- callers (1): 14019b5e0
- floats: 0.5 1
- globals: read 14070c5fc; write 

## 1400b6d00  (43 B, 12 instr, leaf)
- floats: 0.0001

## 1400b6d30  (18 B, 4 instr, leaf)

## 1400b6d50  (850 B, 202 instr, pdata)
- callers (2): 1400b5d00 1400b6080
- calls: 1400b7460 140287310 1402b40b0 1402c8dd0 1402c93d0 1402c94f0 1402f22e2 1403f7f6e
- indirect: +0x18×1 +0x351283×1 +0x3512ab×1 +0x351393×1 +0x3513bb×1 +0x35144f×1 +0x35147f×1 +0x35150c×1 +0x351541×1 +0x35155f×1 +0x35158f×1 +0x35169e×1 +0x3516d8×1 +0x351715×1 +0x351838×1
- imports: MSVCP110.dll!?_Throw_C_error@std@@YAXH@Z, MSVCP110.dll!_Mtx_lock, MSVCP110.dll!_Mtx_unlock, MSVCR110.dll!strrchr
- strings: "File:[ %s ] SaveComplete!! [%s][Line:%d]\n" | "Game\\Global\\CPcSaveSystem.cpp"
- globals: read 1407497f8 140e34880 14120bd40 14120bd48; write 14120bd40 14120bd48

## 1400b70b0  (83 B, 22 instr, pdata)
- callers (4): 1400b5f10 1400b61d0 1400b62d0 1400b7350
- calls: 1402f22e2 1403f7ff0
- globals: read 1406ff918; write 

## 1400b7103  (34 B, 9 instr, pdata)
- calls: 1402c89d0 1402c8dd0

## 1400b7125  (293 B, 67 instr, pdata)
- calls: 140287310 1402c8830 1402c8be0 1402c8cc0 1402c8dd0 1403f7f6e
- indirect: +0x3514e9×1
- imports: MSVCR110.dll!strrchr
- strings: "File:[ %s ] LoadComplete!! [%s][Line:%d]\n" | "Game\\Global\\CPcSaveSystem.cpp"

## 1400b724a  (8 B, 1 instr, pdata)

## 1400b7252  (33 B, 7 instr, pdata)
- calls: 1402f16e0

## 1400b7280  (205 B, 49 instr, pdata)
- callers (1): 1400b5ff0
- calls: 140287310 1402f16e0
- indirect: +0x3513f1×1 +0x351406×1 +0x35142c×1 +0x351454×1 +0x3515da×1
- imports: MSVCR110.dll!_stat64i32, MSVCR110.dll!remove, MSVCR110.dll!strrchr
- strings: "File:[ %s ] DeleteComplete!! [%s][Line:%d]\n" | "File:[ %s ] DeleteFailed!? [%s][Line:%d]\n" | "Game\\Global\\CPcSaveSystem.cpp"
- globals: read 1406ff918; write 

## 1400b7350  (190 B, 53 instr, pdata)
- callers (1): 1400b6b60
- calls: 1400b70b0

## 1400b7410  (74 B, 21 instr, pdata)
- calls: 1402f16e0
- indirect: +0x35144b×1
- imports: MSVCR110.dll!_stat64i32
- globals: read 1406ff918; write 

## 1400b7460  (158 B, 43 instr, pdata)
- callers (1): 1400b6d50
- calls: 1402f16e0
- indirect: +0x351262×1 +0x351287×1
- imports: MSVCR110.dll!_localtime64_s, MSVCR110.dll!_time64
- globals: read 1406ff918; write 

## 1400b7500  (7 B, 2 instr, leaf)
- globals: read 140cb9084; write 

## 1400b7510  (8 B, 2 instr, leaf)
- globals: read ; write 140a72a02

## 1400b7520  (8 B, 3 instr, pdata)
- callers (1): 14002bd60

## 1400b7528  (198 B, 50 instr, pdata)
- calls: 1400b78d0 1402daef4
- globals: read 1407211e8 140a729c7 140cd91b8; write 

## 1400b75ee  (129 B, 37 instr, pdata)
- indirect: +0x35160f×1 +0x35162d×1 +0x38×1
- imports: steam_api64.dll!SteamInternal_ContextInit
- globals: read 140756820 140dac640; write 

## 1400b7670  (154 B, 45 instr, pdata)
- callers (1): 1401a49a0
- calls: 1400b78d0 1402daef4
- globals: read 140723540 140a729c7 140cd91b8; write 

## 1400b7710  (154 B, 45 instr, pdata)
- callers (1): 1401a49a0
- calls: 1400b78d0 1402daef4
- globals: read 140721258 140a729c7 140cd91b8; write 

## 1400b77b0  (154 B, 45 instr, pdata)
- callers (1): 1401a7d90
- calls: 1400b78d0 1402daef4
- globals: read 140723560 140a729c7 140cd91b8; write 

## 1400b7850  (11 B, 3 instr, leaf)

## 1400b7860  (17 B, 6 instr, pdata)
- callers (2): 1401a4300 1401e6c10
- calls: 1400b78d0

## 1400b7871  (84 B, 22 instr, pdata)
- calls: 1402daef4
- globals: read 140a729c7 140cd91b8; write 

## 1400b78c5  (6 B, 3 instr, pdata)

## 1400b78d0  (1688 B, 534 instr, pdata)
- callers (5): 1400b7528 1400b7670 1400b7710 1400b77b0 1400b7860
- calls: 1400a4e70 1400a4ec0 1400a6cb0 1400aecd0
- globals: read 140a72a02 140bea6b4 140cb9084 140cb90b8 140cd9848 140cf3548 140cf354b 140cf354c; write 

## 1400b7f70  (24 B, 5 instr, leaf)

## 1400b7f90  (8 B, 2 instr, leaf)
- globals: read 140d16818; write 

## 1400b7fa0  (35 B, 9 instr, leaf)
- globals: read ; write 140cfd6b0

## 1400b7fd0  (35 B, 9 instr, leaf)
- globals: read ; write 140cfd6b0

## 1400b8000  (80 B, 22 instr, leaf)
- floats: 1800
- globals: read 140a78e38; write 

## 1400b8050  (42 B, 16 instr, pdata)
- callers (1): 14015d5e4

## 1400b807a  (65 B, 17 instr, pdata)
- indirect: +0x100×1
- globals: read 140d16818; write 

## 1400b80bb  (82 B, 20 instr, pdata)
- calls: 14024d3d0
- indirect: +0x2c8×1
- globals: read 14074ae60; write 

## 1400b8110  (11 B, 5 instr, leaf)

## 1400b8120  (19 B, 6 instr, leaf)

## 1400b8140  (4 B, 2 instr, leaf)

## 1400b8150  (53 B, 18 instr, pdata)
- callers (3): 1400edbf8 1401916cf 140246570
- indirect: +0x100×1
- globals: read 14074ae60; write 

## 1400b8190  (149 B, 43 instr, pdata)
- callers (1): 140198730
- calls: 140241310
- indirect: +0x30×1 +0xa48×1
- globals: read 140d0f9b8 140d0f9c0 140d16818; write 

## 1400b8230  (5 B, 2 instr, leaf)

## 1400b8240  (5 B, 2 instr, leaf)

## 1400b8250  (5 B, 2 instr, leaf)

## 1400b8260  (14 B, 5 instr, pdata)
- callers (1): 1401915b3

## 1400b826e  (69 B, 14 instr, pdata)
- calls: 14023f7f0
- indirect: +0x2d0×1
- globals: read 140d16818; write 

## 1400b82b3  (6 B, 3 instr, pdata)

## 1400b82c0  (195 B, 36 instr, pdata)
- callers (1): 1401a9e30
- calls: 1400b8c60 1402f16e0 1402f22e2
- indirect: +0x350433×1 +0x3504f8×1
- imports: MSVCR110.dll!_mkdir, MSVCR110.dll!getenv
- strings: "%s/%s" | "%s/%s/%s" | "AppData/Local/Senran Kagura Burst ReNewal" | "USERPROFILE" | "config.ini"
- globals: read 1406ff918 140cfd6c0 140cfd7d0; write 

## 1400b8390  (23 B, 5 instr, leaf)
- globals: read 140ab75bc; write 

## 1400b83b0  (14 B, 2 instr, leaf)
- imports: KERNEL32.dll!GetPrivateProfileIntA
- globals: read 140cfd6c0; write 

## 1400b83c0  (27 B, 7 instr, pdata)
- indirect: +0x34fe27×1
- imports: KERNEL32.dll!WritePrivateProfileSectionA
- globals: read 140cfd6c0; write 

## 1400b83e0  (27 B, 7 instr, pdata)
- indirect: +0x34fe1f×1
- imports: KERNEL32.dll!WritePrivateProfileStringA
- globals: read 140cfd6c0; write 

## 1400b8400  (145 B, 37 instr, pdata)
- calls: 1400b8c90 1402f16e0
- indirect: +0x34fd9f×1
- imports: KERNEL32.dll!WritePrivateProfileStringA
- strings: "%d"
- globals: read 1406ff918 140cfd6c0; write 

## 1400b84a0  (47 B, 12 instr, leaf)
- code after ret (unreferenced entry, no padding): 1400b84b1
- globals: read 140cfd7c0 140cfd7c4 140cfd7c8 140cfd8d0 140cfd8d4 140cfd8d8; write 

## 1400b84d0  (428 B, 92 instr, pdata)
- callers (1): 1400b8873
- calls: 1400b8c90 1402f16e0
- indirect: +0x34fbc0×1 +0x34fc1b×1 +0x34fc76×1 +0x34fcd1×1
- imports: KERNEL32.dll!WritePrivateProfileStringA
- strings: "%d" | "language_param" | "language_type" | "screen_param" | "screen_size" | "screen_type" | "version_number" | "version_param"
- globals: read 1406ff918 140cfd6c0 140cfd8d0 140cfd8d4 140cfd8d8; write 140cfd7c0 140cfd7c8

## 1400b8680  (49 B, 11 instr, leaf)
- callers (1): 1400b5840
- globals: read 140cfd7c0 140cfd7c4 140cfd7c8 140cfd8d0 140cfd8d4 140cfd8d8; write 

## 1400b86c0  (321 B, 66 instr, pdata)
- callers (1): 1401a9e30
- calls: 1400b8960
- indirect: +0x34fa75×1 +0x34fab3×1 +0x34faf2×1 +0x34fb10×1
- imports: KERNEL32.dll!GetPrivateProfileIntA
- strings: "language_param" | "language_type" | "screen_param" | "screen_size" | "screen_type" | "version_number" | "version_param"
- globals: read 1406ff918 140723600 140ab75bc 140cfd6c0 140cfd7c0 140cfd7c4; write 140a78ddc 140cfd7c0 140cfd7c4 140cfd7c8 140cfd8d0 140cfd8d8 1411037cc 1411037d0 1411037d4

## 1400b8801  (114 B, 21 instr, pdata)
- calls: 140287310
- indirect: +0x34fecc×1 +0x350254×1 +0x350261×1
- imports: MSVCR110.dll!strrchr, USER32.dll!GetSystemMetrics
- strings: "@BorderlessSize(%3d,%3d) [%s][Line:%d] \n" | "Game\\Global\\IniFile.cpp"
- globals: read ; write 1411037d0 1411037d4

## 1400b8873  (222 B, 45 instr, pdata)
- calls: 1400b84d0 1402f16e0
- globals: read 14074b174 14074b178 140cfd8d0 140cfd8d4; write 14074b180 14074b184 1411037d0 1411037d4

## 1400b8960  (198 B, 46 instr, pdata)
- callers (1): 1400b86c0
- calls: 1402f22e2
- indirect: +0x34f7d4×1 +0x34f7fe×1 +0x34fcfc×1 +0x3502d7×1 +0xb8×1
- imports: KERNEL32.dll!GetLocaleInfoA, KERNEL32.dll!GetUserDefaultLCID, MSVCR110.dll!strstr, steam_api64.dll!SteamInternal_ContextInit
- globals: read 1406ff918 140723650 1407236b0 140756820; write 140ab75bc

## 1400b8a26  (86 B, 19 instr, pdata)
- indirect: +0x34fc78×1
- imports: MSVCR110.dll!strstr
- globals: read 1407235b0 140723600 140ab75bc; write 140ab75bc

## 1400b8a7c  (113 B, 27 instr, pdata)
- calls: 1402f16e0
- indirect: +0x34f760×1
- imports: KERNEL32.dll!GetLocaleInfoA
- strings: "936"
- globals: read 140ab75bc; write 140ab75bc

## 1400b8af0  (42 B, 17 instr, pdata)
- callers (1): 140226250
- globals: read ; write 140cfd8d0

## 1400b8b1a  (46 B, 10 instr, pdata)
- indirect: +0x34ff46×1 +0x34ff53×1
- imports: USER32.dll!GetSystemMetrics
- globals: read ; write 1411037d0 1411037d4

## 1400b8b48  (69 B, 15 instr, pdata)
- globals: read 140723600 14074b174 14074b178 140cfd8d4; write 1411037d0 1411037d4

## 1400b8b90  (7 B, 2 instr, leaf)
- globals: read 140cfd8d0; write 

## 1400b8ba0  (71 B, 19 instr, leaf)
- code after ret (unreferenced entry, no padding): 1400b8be0
- globals: read 140723600 140cfd8d0 140cfd8d4; write 140cfd8d4 1411037d0 1411037d4

## 1400b8bf0  (26 B, 6 instr, leaf)
- globals: read 140ab75bc; write 140cfd8d8

## 1400b8c10  (7 B, 2 instr, leaf)
- globals: read 140cfd8d8; write 

## 1400b8c20  (8 B, 2 instr, leaf)
- globals: read 140cfd7d0; write 

## 1400b8c30  (7 B, 2 instr, leaf)
- globals: read 140ab75bc; write 

## 1400b8c40  (7 B, 2 instr, leaf)
- globals: read 1411037d4; write 

## 1400b8c50  (7 B, 2 instr, leaf)
- globals: read 1411037d0; write 

## 1400b8c60  (46 B, 11 instr, pdata)
- callers (1): 1400b82c0
- indirect: +0x34fa9f×1
- imports: MSVCR110.dll!_vsnprintf_s

## 1400b8c90  (46 B, 11 instr, pdata)
- callers (2): 1400b8400 1400b84d0
- indirect: +0x34fa6f×1
- imports: MSVCR110.dll!_vsnprintf_s

## 1400b8cc0  (359 B, 98 instr, pdata)
- callers (1): 1400b8f58
- calls: 1402f21ac 1402f21b8

## 1400b8e30  (64 B, 10 instr, leaf)
- globals: read ; write 140cfd6b8 1411037e0 1411037f0 141103800 141103810

## 1400b8e70  (232 B, 55 instr, pdata)
- floats: 1.17549e-38
- globals: read 140cfd6b8 140d17b5c 140da5a20 140da5a2c 1411037f0; write 140d17b5c 140da5a20 140da5a50

## 1400b8f58  (953 B, 203 instr, pdata)
- calls: 1400b8cc0 1402f21ac 1402f21b8
- indirect: +0x30×1 +0x40×1
- floats: 1
- globals: read 140cfd6b8 1411037e0 1411037e4 141103800; write 140d17b5c 140da5a30 140da5a40

## 1400b9311  (38 B, 7 instr, pdata)
- globals: read 141103810; write 140d17b5c 140da5a30 140da5a40

## 1400b9340  (158 B, 34 instr, leaf)
- code after ret (unreferenced entry, no padding): 1400b93c6
- floats: -0.1 0.15 1
- globals: read 140da5a10 141103800; write 140cfd6b8 140d17b5c 140da5a10 141103800

## 1400b93e0  (52 B, 14 instr, leaf)
- globals: read ; write 140cfd8e0

## 1400b9420  (50 B, 13 instr, leaf)
- globals: read ; write 140cfd8e0

## 1400b9460  (194 B, 51 instr, leaf)
- callers (2): 140195ad1 1401989b0

## 1400b9530  (59 B, 18 instr, leaf)
- code after ret (unreferenced entry, no padding): 1400b9546
- callers (2): 1401174f4 14011ede0

## 1400b9570  (152 B, 30 instr, pdata)
- callers (1): 14018f0c2
- calls: 1403f7ff0
- globals: read 1406ff918; write 

## 1400b9608  (103 B, 17 instr, pdata)

## 1400b966f  (423 B, 77 instr, pdata)
- calls: 1402f22e2
- indirect: +0x168×1 +0x30×1 +0x40×1
- floats: 2
- globals: read ; write 140723e9c 140d16fe0 140d16fe4 140d16ff0 140d17008 140d1700c 140d17070 1411b3430 1411b3440 1411b3450 1411b3460 1411b3470 1411b3480 1411b3490 1411b34a0 1411b38a0 1411b38b0 1411b38c0 1411b38d0 1411b38e0 1411b38f0 1411b3900 1411b3910

## 1400b9816  (21 B, 3 instr, pdata)
- floats: 1 400

## 1400b982b  (1191 B, 274 instr, pdata)

## 1400b9cd2  (265 B, 44 instr, pdata)
- calls: 1402b5880 1402b8bb0
- globals: read ; write 140d16fe0 140d16fe4 140d16ff0 140d17008 140d1700c 140d17078

## 1400b9ddb  (26 B, 8 instr, pdata)
- calls: 1402f16e0

## 1400b9e00  (4 B, 2 instr, leaf)

## 1400b9e10  (4 B, 2 instr, leaf)

## 1400b9e20  (4 B, 2 instr, leaf)

## 1400b9e30  (4 B, 2 instr, leaf)

## 1400b9e40  (6 B, 2 instr, leaf)

## 1400b9e50  (6 B, 2 instr, leaf)
- vtable: CBlendTmoInstance@@+0xb8(vt 1406496f8); CTmoInstance@Tamlib@@+0xb8(vt 1406a62e8); CTcm@Tamlib@@+0x70(vt 1406a65c8); CTcmInstance@Tamlib@@+0xb8(vt 1406a6478)

## 1400b9e60  (145 B, 36 instr, pdata)
- callers (3): 1401174f4 14011f014 140125d33
- calls: 1402cb4e0

## 1400b9f00  (154 B, 36 instr, pdata)
- callers (1): 140125d33
- calls: 1402cb770

## 1400b9fa0  (138 B, 28 instr, pdata)
- callers (5): 14002e0fc 1400bb93b 1400bb976 1400bbd4d 140125d33
- floats: 1

## 1400ba02a  (115 B, 29 instr, pdata)

## 1400ba09d  (7 B, 3 instr, pdata)

## 1400ba0b0  (365 B, 96 instr, pdata)
- calls: 1402cb4e0

## 1400ba220  (97 B, 26 instr, leaf)
- code after ret (unreferenced entry, no padding): 1400ba27c

## 1400ba290  (79 B, 22 instr, leaf)
- code after ret (unreferenced entry, no padding): 1400ba2db

## 1400ba2e0  (168 B, 42 instr, pdata)
- callers (1): 140125d33
- calls: 1402cbac0
- floats: -1

## 1400ba390  (312 B, 76 instr, pdata)
- callers (1): 140125d33
- calls: 1402cbe40

## 1400ba4d0  (190 B, 49 instr, pdata)
- calls: 1402cb4e0

## 1400ba590  (190 B, 49 instr, pdata)
- callers (1): 140125d33
- calls: 1402cb4e0

## 1400ba650  (339 B, 87 instr, pdata)
- calls: 1402cb4e0

## 1400ba7b0  (323 B, 73 instr, pdata)
- callers (2): 1400bb46b 1400bb6df
- calls: 1402cbef0
- floats: -1

## 1400ba900  (190 B, 49 instr, pdata)
- calls: 1402cb4e0

## 1400ba9c0  (190 B, 49 instr, pdata)
- calls: 1402cb4e0

## 1400baa80  (339 B, 87 instr, pdata)
- calls: 1402cb4e0

## 1400babe0  (312 B, 76 instr, pdata)
- calls: 1402cc020

## 1400bad20  (190 B, 49 instr, pdata)
- calls: 1402cb4e0

## 1400bade0  (190 B, 49 instr, pdata)
- calls: 1402cb4e0

## 1400baea0  (339 B, 87 instr, pdata)
- calls: 1402cb4e0

## 1400bb000  (112 B, 34 instr, leaf)
- code after ret (unreferenced entry, no padding): 1400bb06d

## 1400bb070  (294 B, 80 instr, pdata)
- calls: 1402cb4e0

## 1400bb1a0  (124 B, 36 instr, leaf)
- code after ret (unreferenced entry, no padding): 1400bb219

## 1400bb220  (307 B, 82 instr, pdata)
- calls: 1402cb4e0

## 1400bb360  (128 B, 29 instr, pdata)

## 1400bb3e0  (26 B, 6 instr, pdata)

## 1400bb3fa  (113 B, 30 instr, pdata)
- floats: 3.40282e+38

## 1400bb46b  (108 B, 33 instr, pdata)
- calls: 1400ba7b0

## 1400bb4d7  (5 B, 1 instr, pdata)

## 1400bb4dc  (5 B, 1 instr, pdata)

## 1400bb4e1  (22 B, 8 instr, pdata)

## 1400bb500  (197 B, 48 instr, pdata)
- calls: 1402cb4e0

## 1400bb5d0  (120 B, 27 instr, pdata)

## 1400bb648  (135 B, 34 instr, pdata)
- floats: 3.40282e+38

## 1400bb6cf  (16 B, 4 instr, pdata)

## 1400bb6df  (149 B, 42 instr, pdata)
- calls: 1400ba7b0

## 1400bb774  (5 B, 1 instr, pdata)

## 1400bb779  (10 B, 2 instr, pdata)

## 1400bb783  (13 B, 7 instr, pdata)

## 1400bb790  (192 B, 49 instr, pdata)
- calls: 1402cb4e0

## 1400bb850  (98 B, 28 instr, pdata)

## 1400bb8b2  (137 B, 35 instr, pdata)

## 1400bb93b  (59 B, 12 instr, pdata)
- calls: 1400b9fa0
- floats: 3.40282e+38

## 1400bb976  (422 B, 86 instr, pdata)
- calls: 1400b9fa0 1402f21b2 1403f7faa
- floats: 0.5

## 1400bbb1c  (20 B, 3 instr, pdata)

## 1400bbb30  (10 B, 2 instr, pdata)

## 1400bbb3a  (20 B, 6 instr, pdata)

## 1400bbb50  (213 B, 63 instr, pdata)

## 1400bbc25  (192 B, 36 instr, pdata)
- calls: 1402cb4e0

## 1400bbce5  (26 B, 6 instr, pdata)

## 1400bbcff  (37 B, 8 instr, pdata)

## 1400bbd24  (41 B, 7 instr, pdata)
- floats: 3.40282e+38

## 1400bbd4d  (412 B, 83 instr, pdata)
- calls: 1400b9fa0 1402f21b2 1403f7faa
- floats: 0.5

## 1400bbee9  (25 B, 4 instr, pdata)

## 1400bbf02  (7 B, 2 instr, pdata)

## 1400bbf10  (59 B, 18 instr, leaf)
- code after ret (unreferenced entry, no padding): 1400bbf26

## 1400bbf50  (78 B, 22 instr, pdata)
- callers (1): 14002c410
- calls: 1400bc010

## 1400bbfa0  (112 B, 28 instr, pdata)
- vtable: TNetGameScene@@+0x0(vt 140637a18)
- calls: 14018d160 14028bf50
- indirect: +0x34c696×1
- imports: MSVCR110.dll!??3@YAXPEAX@Z

## 1400bc010  (104 B, 23 instr, pdata)
- callers (1): 1400bbf50
- calls: 14018cea0
- globals: read 140d0a920; write 

## 1400bc080  (82 B, 19 instr, pdata)
- calls: 14018d160

## 1400bc0e0  (64 B, 13 instr, pdata)
- vtable: TNetGameScene@@+0x38(vt 140637a18)
- calls: 1400b1740
- globals: read ; write 140bea6a8 140cea694

## 1400bc120  (30 B, 7 instr, pdata)
- vtable: TNetGameScene@@+0x40(vt 140637a18)
- indirect: +0x10×1
- globals: read ; write 140a729c8

## 1400bc140  (276 B, 77 instr, pdata)
- vtable: TNetGameScene@@+0x10(vt 140637a18)
- calls: 140257950 140257a40
- indirect: +0x2d0×2 +0x30×1 +0x38×2 +0x40×1 +0x470×1 +0x48×1
- globals: read 14074ad60 14074ad80 14074af80; write 

## 1400bc260  (54 B, 14 instr, pdata)
- calls: 1402f22e2

## 1400bc2a0  (221 B, 65 instr, pdata)

## 1400bc380  (42 B, 10 instr, leaf)

## 1400bc3b0  (52 B, 16 instr, leaf)
- code after ret (unreferenced entry, no padding): 1400bc3bb

## 1400bc3f0  (25 B, 8 instr, leaf)
- code after ret (unreferenced entry, no padding): 1400bc406

## 1400bc410  (439 B, 104 instr, pdata)
- calls: 1402f16e0 1403f7f6e
- globals: read 1406ff918; write 

## 1400bc5d0  (161 B, 45 instr, pdata)
- calls: 1403f7f6e

## 1400bc680  (20 B, 4 instr, leaf)

## 1400bc6a0  (49 B, 17 instr, leaf)
- code after ret (unreferenced entry, no padding): 1400bc6b3

## 1400bc6e0  (118 B, 41 instr, leaf)
- code after ret (unreferenced entry, no padding): 1400bc6f3 1400bc720 1400bc733

## 1400bc760  (9 B, 4 instr, leaf)

## 1400bc770  (8 B, 4 instr, leaf)

## 1400bc780  (49 B, 12 instr, pdata)
- calls: 1400c0f70

## 1400bc7c0  (58 B, 21 instr, leaf)
- code after ret (unreferenced entry, no padding): 1400bc7d1
- callers (4): 1400bcf80 1400e088e 1400e3390 1400e593a
- floats: 1

## 1400bc800  (47 B, 10 instr, leaf)

## 1400bc830  (25 B, 4 instr, leaf)

## 1400bc850  (12 B, 3 instr, leaf)

## 1400bc860  (7 B, 2 instr, leaf)

## 1400bc870  (7 B, 2 instr, leaf)

## 1400bc880  (7 B, 2 instr, leaf)

## 1400bc890  (11 B, 4 instr, leaf)

## 1400bc8a0  (8 B, 2 instr, leaf)

## 1400bc8b0  (11 B, 3 instr, leaf)

## 1400bc8c0  (11 B, 3 instr, leaf)

## 1400bc8d0  (99 B, 24 instr, pdata)
- vtable: CActBossBase@@+0x10(vt 14063fea8)
- indirect: +0x8×1

## 1400bc940  (153 B, 33 instr, pdata)
- vtable: CActBossBase@@+0x18(vt 14063fea8)
- callers (1): 1400c1330
- calls: 14009fa80 140139240
- indirect: +0x10×3

## 1400bc9e0  (5 B, 1 instr, leaf)
- vtable: CActBossBase@@+0x720(vt 14063fea8); CActBossOrochi@@+0x720(vt 1406441c8)

## 1400bc9f0  (198 B, 50 instr, pdata)
- vtable: CActBossBase@@+0x728(vt 14063fea8); CActBossOrochi@@+0x728(vt 1406441c8)
- calls: 14012d710
- indirect: +0x1008×1
- globals: read 140a78408; write 

## 1400bcac0  (75 B, 20 instr, pdata)
- vtable: CActBossBase@@+0x30(vt 14063fea8)
- calls: 1400d2650
- indirect: +0x1010×1 +0x938×1

## 1400bcb10  (89 B, 22 instr, pdata)
- vtable: CActBossBase@@+0x38(vt 14063fea8); CActBossOrochi@@+0x38(vt 1406441c8)
- calls: 14013a4d0
- indirect: +0x18×1 +0x470×1

## 1400bcb70  (99 B, 26 instr, pdata)
- vtable: CActCharacter@@+0x58(vt 140625ec8); CActRide@@+0x58(vt 14063b408); CActGrpZako@@+0x58(vt 140640f38); CActFlyZako@@+0x58(vt 140645938); CActBossBase@@+0x58(vt 14063fea8); CActTentacleZako@@+0x58(vt 140639c38); CNetCharacter@@+0x58(vt 14063dcb8); CActGimicZako@@+0x58(vt 140638bb8); CActFestivalZako@@+0x58(vt 140642fc8); CActBossOrochi@@+0x58(vt 1406441c8); CNetZako@@+0x58(vt 140641fb8); CActZako@@+0x58(vt 14063ecc8) (+1 more)
- indirect: +0x290×1 +0xed0×1 +0xed8×1

## 1400bcbe0  (34 B, 9 instr, pdata)
- vtable: CAdvTarget@@+0x68(vt 14061f158); CAdvTalkWindow@@+0x68(vt 140620d18); CNovelAutoIcon@@+0x68(vt 140620888); CAdvWipe@@+0x68(vt 1406203d8); CAutoIcon@@+0x68(vt 14061fab8); CDemoIllust@@+0x68(vt 140621228); CAdvEffect@@+0x68(vt 140622058); CNovelIcon@@+0x68(vt 140621728); CModelIllust@@+0x68(vt 140621bc8); CNovelScrollBar@@+0x68(vt 14061ff48); CAdvChara@@+0x68(vt 140622bf8); CAdvField@@+0x68(vt 140623188) (+151 more)
- indirect: +0x290×1

## 1400bcc10  (15 B, 3 instr, leaf)
- vtable: CActCharacter@@+0x70(vt 140625ec8); CActRide@@+0x70(vt 14063b408); CActGrpZako@@+0x70(vt 140640f38); CActFlyZako@@+0x70(vt 140645938); CActBossBase@@+0x70(vt 14063fea8); CActTentacleZako@@+0x70(vt 140639c38); CNetCharacter@@+0x70(vt 14063dcb8); CActGimicZako@@+0x70(vt 140638bb8); CActFestivalZako@@+0x70(vt 140642fc8); CActBossOrochi@@+0x70(vt 1406441c8); CNetZako@@+0x70(vt 140641fb8); CActZako@@+0x70(vt 14063ecc8) (+1 more)

## 1400bcc20  (5 B, 1 instr, leaf)
- vtable: CActBossBase@@+0x348(vt 14063fea8); CActBossOrochi@@+0x348(vt 1406441c8)

## 1400bcc30  (5 B, 1 instr, leaf)
- vtable: CActBossBase@@+0x2c0(vt 14063fea8)

## 1400bcc40  (5 B, 1 instr, leaf)
- vtable: CActBossBase@@+0xd30(vt 14063fea8); CActBossOrochi@@+0xd30(vt 1406441c8)

## 1400bcc50  (234 B, 62 instr, pdata)
- vtable: CActBossBase@@+0x2e0(vt 14063fea8)
- callers (1): 1400c13d0
- calls: 1400d3500
- indirect: +0x688×1 +0x730×1

## 1400bcd40  (75 B, 21 instr, pdata)
- vtable: CActBossBase@@+0x7a0(vt 14063fea8); CActBossOrochi@@+0x7a0(vt 1406441c8)
- indirect: +0x40×1

## 1400bcd90  (47 B, 12 instr, pdata)
- vtable: CActBossBase@@+0x6a8(vt 14063fea8); CActBossOrochi@@+0x6a8(vt 1406441c8)

## 1400bcdbf  (240 B, 56 instr, pdata)
- calls: 1402f22e2
- indirect: +0x1b8×1 +0x468×1 +0x4d0×1
- floats: -1 1

## 1400bceaf  (71 B, 14 instr, pdata)
- indirect: +0x1b0×1
- strings: "333?333?333?333?"
- floats: 1

## 1400bcef6  (87 B, 20 instr, pdata)
- indirect: +0x4d0×1
- globals: read 140a72a08; write 

## 1400bcf4d  (35 B, 10 instr, pdata)
- calls: 140056120

## 1400bcf70  (7 B, 2 instr, leaf)
- vtable: CActBossBase@@+0x1000(vt 14063fea8); CActBossOrochi@@+0x1000(vt 1406441c8)

## 1400bcf80  (6112 B, 1267 instr, pdata)
- vtable: CActBossBase@@+0xd48(vt 14063fea8); CActBossOrochi@@+0xd48(vt 1406441c8)
- calls: 1400050d0 140016010 14001ffe0 140021bb0 1400563e0 1400bc7c0 1400c02c0 1400c03d0 1400c0400 1400c1030 1400c1200 14013dc80 140288920 1402f16e0 1402f22e2 1402f22ee
- indirect: +0x170×2 +0x178×1 +0x188×1 +0x2d0×1 +0x2e0×1 +0x30×1 +0x349fd8×1 +0x34a018×1 +0x34a06f×1 +0x34a0a3×1 +0x34a104×1 +0x34a134×1 +0x34a1a4×1 +0x34a1a5×1 +0x34a1d5×1 +0x34a1ec×1 +0x34a217×1 +0x34a258×1 +0x34a3e3×1 +0x34a42c×1 +0x34a709×1 +0x34a747×1 +0x34a792×1 +0x34a7a6×1 +0x34a7c2×1 +0x34a7e4×1 +0x34a87d×1 +0x34a934×1 +0x34aa21×1 +0x34aa54×1 +0x34ab0c×1 +0x34ab6f×1 +0x34abae×1 +0x34ac9d×1 +0x34b4b4×1 +0x4b8×1 +0x50×3 +0x9e0×1 +0xa98×2 +0xaa0×2 +0xdb0×5 +0xde0×1 +0xe50×1
- imports: MSVCP110.dll!??1?$basic_ios@DU?$char_traits@D@std@@@std@@UEAA@XZ, MSVCP110.dll!??1?$basic_iostream@DU?$char_traits@D@std@@@std@@UEAA@XZ, MSVCP110.dll!??6?$basic_ostream@DU?$char_traits@D@std@@@std@@QEAAAEAV01@H@Z, MSVCP110.dll!?_Throw_C_error@std@@YAXH@Z, MSVCP110.dll!?setw@std@@YA?AU?$_Smanip@_J@1@_J@Z, MSVCP110.dll!_Mtx_lock, MSVCP110.dll!_Mtx_unlock, MSVCR110.dll!??3@YAXPEAX@Z, MSVCR110.dll!memchr, MSVCR110.dll!strncpy
- strings: "phase"
- floats: -3 -2 -0 1e-06 0.01 0.5 1 2 3.14159 180 255 360
- globals: read 1406ff918 1407217cc 1407221dc 140a72a08 140a78de8 140d0f9a8; write 

## 1400be760  (95 B, 19 instr, pdata)
- calls: 1400c0400
- indirect: +0x349c18×1
- imports: MSVCP110.dll!??1?$basic_ios@DU?$char_traits@D@std@@@std@@UEAA@XZ, MSVCP110.dll!??1?$basic_iostream@DU?$char_traits@D@std@@@std@@UEAA@XZ

## 1400be7c0  (54 B, 12 instr, pdata)
- vtable: CActBossBase@@+0x480(vt 14063fea8); CActBossOrochi@@+0x480(vt 1406441c8)
- indirect: +0xa48×1
- globals: read 140a78408; write 

## 1400be7f6  (18 B, 4 instr, pdata)

## 1400be808  (341 B, 79 instr, pdata)
- indirect: +0x188×3
- floats: 0.01

## 1400be95d  (66 B, 12 instr, pdata)
- indirect: +0x490×1

## 1400be99f  (6 B, 3 instr, pdata)

## 1400be9b0  (108 B, 24 instr, pdata)
- vtable: CActBossBase@@+0x338(vt 14063fea8)
- callers (1): 1400c14a0
- calls: 1400d5060

## 1400bea1c  (64 B, 15 instr, pdata)
- indirect: +0x330×1 +0x4f0×1

## 1400bea5c  (141 B, 32 instr, pdata)
- indirect: +0x330×1 +0x4f8×1 +0x500×1
- floats: 0.01

## 1400beaf0  (128 B, 48 instr, leaf)
- vtable: CActBossBase@@+0xa80(vt 14063fea8); CActBossOrochi@@+0xa80(vt 1406441c8)
- code after ret (unreferenced entry, no padding): 1400beb0e 1400beb14 1400beb1a 1400beb20 1400beb26 1400beb2c 1400beb32 1400beb38 1400beb3e 1400beb42

## 1400beb70  (26 B, 8 instr, leaf)
- vtable: CActCharacter@@+0x588(vt 140625ec8); CActRide@@+0x588(vt 14063b408); CActGrpZako@@+0x588(vt 140640f38); CActFlyZako@@+0x588(vt 140645938); CActBossBase@@+0x588(vt 14063fea8); CActTentacleZako@@+0x588(vt 140639c38); CNetCharacter@@+0x588(vt 14063dcb8); CActGimicZako@@+0x588(vt 140638bb8); CActFestivalZako@@+0x588(vt 140642fc8); CNetZako@@+0x588(vt 140641fb8); CActZako@@+0x588(vt 14063ecc8); CActZKSaru@@+0x588(vt 14063c408)
- code after ret (unreferenced entry, no padding): 1400beb7f

## 1400beb90  (75 B, 20 instr, pdata)
- vtable: CActBossBase@@+0xfe8(vt 14063fea8); CActBossOrochi@@+0xfe8(vt 1406441c8)
- indirect: +0xa48×1
- globals: read 140a78408; write 

## 1400bebe0  (4 B, 2 instr, leaf)
- vtable: CActBossBase@@+0x178(vt 14063fea8); CActBossOrochi@@+0x178(vt 1406441c8)

## 1400bebf0  (235 B, 62 instr, pdata)
- vtable: CActBossBase@@+0x6c0(vt 14063fea8); CActBossOrochi@@+0x6c0(vt 1406441c8)
- indirect: +0x378×3 +0x380×3 +0x648×1 +0x6d0×1 +0x710×1 +0xb38×1

## 1400becdb  (55 B, 15 instr, pdata)
- calls: 14002cfb0
- indirect: +0xa00×1 +0xa08×1

## 1400bed12  (82 B, 21 instr, pdata)
- indirect: +0x20×1 +0x3c0×1 +0x730×1 +0xe80×1

## 1400bed70  (56 B, 17 instr, pdata)
- vtable: CActBossBase@@+0x710(vt 14063fea8); CActBossOrochi@@+0x710(vt 1406441c8)
- indirect: +0x738×1
- globals: read 140a78de8; write 

## 1400bedb0  (11 B, 3 instr, pdata)
- vtable: CActBossBase@@+0x6c8(vt 14063fea8); CActBossOrochi@@+0x6c8(vt 1406441c8)

## 1400bedbb  (880 B, 196 instr, pdata)
- calls: 14002cfb0 140061260 140064380 140089bf0 140089eb0 140089f70 1400c0f70
- indirect: +0x170×1 +0x20×3 +0x30×1 +0x9e0×2
- floats: 5
- globals: read 140a72a08 140a78408 140a78de8 140cf3548; write 

## 1400bf12b  (55 B, 14 instr, pdata)
- globals: read 140cf2e90; write 14071e3ec

## 1400bf170  (41 B, 12 instr, pdata)
- vtable: CActBossBase@@+0x6d0(vt 14063fea8); CActBossOrochi@@+0x6d0(vt 1406441c8)
- indirect: +0x718×1

## 1400bf1a0  (16 B, 4 instr, pdata)
- vtable: CActBossBase@@+0x718(vt 14063fea8); CActBossOrochi@@+0x718(vt 1406441c8)

## 1400bf1b0  (15 B, 4 instr, pdata)

## 1400bf1bf  (115 B, 27 instr, pdata)
- calls: 14002cfb0 140089bf0 140089eb0
- indirect: +0x20×1
- globals: read 140a72a08 140a78de8; write 14071e3ec

## 1400bf232  (531 B, 110 instr, pdata)
- calls: 14002cfb0 140185290
- indirect: +0x218×1 +0x220×1 +0x268×1 +0x378×1 +0x380×1 +0x730×1
- floats: 1 3.14159 180
- globals: read 140cfce54; write 

## 1400bf445  (111 B, 21 instr, pdata)

## 1400bf4b4  (264 B, 60 instr, pdata)
- indirect: +0x1b0×3 +0x30×1
- globals: read 140d0f9b8 140d0f9c0; write 

## 1400bf5bc  (16 B, 4 instr, pdata)

## 1400bf5d0  (169 B, 44 instr, pdata)
- vtable: CActBossBase@@+0x700(vt 14063fea8)
- calls: 140091080 140092590 14019fd00
- indirect: +0x730×1
- globals: read 140a78e38; write 

## 1400bf680  (163 B, 44 instr, pdata)
- vtable: CActBossBase@@+0x708(vt 14063fea8); CActBossOrochi@@+0x708(vt 1406441c8)
- calls: 140091080 140092590 14019fd00
- indirect: +0x730×1
- globals: read 140a78e38; write 

## 1400bf730  (73 B, 22 instr, pdata)
- vtable: CActBossBase@@+0xcd8(vt 14063fea8); CActBossOrochi@@+0xcd8(vt 1406441c8)
- calls: 1400df0c0
- indirect: +0x718×1

## 1400bf780  (38 B, 8 instr, leaf)
- vtable: CActBossBase@@+0x1008(vt 14063fea8); CActBossOrochi@@+0x1008(vt 1406441c8)

## 1400bf7b0  (44 B, 10 instr, pdata)
- vtable: CActBossBase@@+0x1010(vt 14063fea8)
- indirect: +0x478×1

## 1400bf7dc  (159 B, 41 instr, pdata)
- indirect: +0x468×1 +0x490×1

## 1400bf87b  (116 B, 25 instr, pdata)
- calls: 1400bf8f0
- indirect: +0x1018×1 +0x490×1

## 1400bf8f0  (794 B, 191 instr, pdata)
- callers (1): 1400bf87b
- calls: 1400050d0 1400563e0 1400c02c0 1400c03d0 1400c1030 1402f16e0 1402f22ee
- indirect: +0x3487f2×1 +0x3487f5×1 +0x348830×1 +0x348895×1 +0x3489a2×1 +0x348a4b×1 +0x348b18×1 +0x348b74×1 +0x348ba0×1 +0x348c3d×1
- imports: MSVCP110.dll!??1?$basic_ios@DU?$char_traits@D@std@@@std@@UEAA@XZ, MSVCP110.dll!??1?$basic_iostream@DU?$char_traits@D@std@@@std@@UEAA@XZ, MSVCP110.dll!??1?$basic_streambuf@DU?$char_traits@D@std@@@std@@UEAA@XZ, MSVCP110.dll!??6?$basic_ostream@DU?$char_traits@D@std@@@std@@QEAAAEAV01@H@Z, MSVCP110.dll!?setg@?$basic_streambuf@DU?$char_traits@D@std@@@std@@IEAAXPEAD00@Z, MSVCP110.dll!?setw@std@@YA?AU?$_Smanip@_J@1@_J@Z, MSVCR110.dll!??3@YAXPEAX@Z, MSVCR110.dll!memchr
- strings: "phase"
- globals: read 1406ff918 140a72a08; write 

## 1400bfc10  (27 B, 10 instr, leaf)
- code after ret (unreferenced entry, no padding): 1400bfc27

## 1400bfc30  (77 B, 24 instr, pdata)
- indirect: +0x710×1

## 1400bfc80  (100 B, 27 instr, leaf)
- vtable: CActBossBase@@+0x1018(vt 14063fea8)

## 1400bfcf0  (284 B, 82 instr, pdata)
- vtable: CActBossBase@@+0xf88(vt 14063fea8); CActBossOrochi@@+0xf88(vt 1406441c8)

## 1400bfe10  (874 B, 213 instr, pdata)
- vtable: CActBossBase@@+0xf78(vt 14063fea8); CActBossOrochi@@+0xf78(vt 1406441c8)
- calls: 1400050d0 1400160a0 140061260 1400c02c0 1400c03d0 1400c0400 1400c1030 1402f16e0 1402f22ee
- indirect: +0x348299×1 +0x3482d7×1 +0x34843a×1 +0x3484e2×1 +0x34854a×1 +0x3485bf×1 +0x3485e8×1 +0x3486ea×1
- imports: MSVCP110.dll!??1?$basic_ios@DU?$char_traits@D@std@@@std@@UEAA@XZ, MSVCP110.dll!??1?$basic_iostream@DU?$char_traits@D@std@@@std@@UEAA@XZ, MSVCP110.dll!??6?$basic_ostream@DU?$char_traits@D@std@@@std@@QEAAAEAV01@H@Z, MSVCP110.dll!?setw@std@@YA?AU?$_Smanip@_J@1@_J@Z, MSVCR110.dll!??3@YAXPEAX@Z, MSVCR110.dll!memchr
- strings: "phase" | "phase00"
- globals: read 1406ff918 140a78408; write 

