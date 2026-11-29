#!/usr/bin/env python3
"""SENRAN KAGURA Burst Re:Newal (PC) - per-stage post effect / fog / light table.

The exe holds the compiled stage table (157 records x 0x194 bytes, first record at
file offset 0x70B730, same row order as GameData/Debug/PostEffect.csv). The loader
(exe 0x14018B166) copies these fields into the shader "Color" cbuffer:

  +0x00 f32      (first tone-map value)        +0x04/+0x08 f32 tone map
  +0x0C..+0x14   i32 colour correction R,G,B (x 1/255)
  +0x18..+0x20   i32 HSV (x 1/255)
  +0x24..+0x34   bloom: threshold, strength, width, exposure, chara rate
  +0x38..+0x44   shadow colour RGBA          -> m_FieldShadowColor
  +0x48..+0x50   shadow direction xyz
  +0x54..+0x5C   background colour scale xyz -> m_FieldColorScale.xyz
  +0x60..+0x6C   fog colour RGBA             -> m_NearFogColor (A = fog strength)
  +0x70 near rate, +0x74 far                 -> m_FogParameter = (max(far,1)*near, far, 0, 0)
  +0x18C...      ON/OFF bytes (FXAA, tone map, colour correction, HSV, bloom, ...)

Writes postfx.txt for the Switch viewer (copy to sdmc:/switch/Senran-Switch/GameData/Shaders/):
  name fcs_x fcs_y fcs_z fog_r fog_g fog_b fog_a fog_near fog_far bloom_thr bloom_str
       bloom_width bloom_exp shadow_r shadow_g shadow_b shadow_a shadowdir_x y z
       rim_r rim_g rim_b rim_power charalight_x_deg charalight_y_deg

Usage (Termux):
  python senran_postfx_extract.py <SKBurstReNewal.exe> <GameData/Debug/PostEffect.csv> postfx.txt
"""
import csv
import io
import struct
import sys

FIRST = 0x70B730
SIZE = 0x194


def main():
    if len(sys.argv) < 4:
        print(__doc__); return
    exe = open(sys.argv[1], "rb").read()
    rows = list(csv.reader(io.StringIO(open(sys.argv[2], "rb").read().decode("cp932"))))[2:]
    # sanity: bloom values of the first rows must match the CSV
    out = []
    for i, r in enumerate(rows):
        if not r or not r[0]: continue
        o = FIRST + SIZE * i
        if o + SIZE > len(exe): break
        f = lambda off, n=1: struct.unpack_from("<%df" % n, exe, o + off)
        try:
            csv_thr = float(r[15])
            if abs(f(0x24)[0] - csv_thr) > 1e-4:
                print("row %d %s: bloom mismatch exe %.4f csv %.4f" % (i, r[0], f(0x24)[0], csv_thr), file=sys.stderr)
        except ValueError:
            pass
        name = r[0].split("[")[0].strip()
        fcs = f(0x54, 3); fog = f(0x60, 4); near_rate, far = f(0x70, 2)
        bloom = f(0x24, 4); shadow = f(0x38, 4)
        near = max(far, 1.0) * near_rate
        sdir = f(0x48, 3); rim = f(0x160, 4)
        cl = struct.unpack_from("<2i", exe, o + 0x158)
        vals = list(fcs) + list(fog) + [near, far] + list(bloom) + list(shadow) + list(sdir) + list(rim) + list(cl)
        out.append(name + " " + " ".join("%.6g" % v for v in vals))
    open(sys.argv[3], "w").write("\n".join(out) + "\n")
    print("%d records -> %s" % (len(out), sys.argv[3]))


if __name__ == "__main__":
    main()
