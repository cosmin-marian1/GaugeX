#!/usr/bin/env python3
"""Composite the firmware UI onto the 3D enclosure front render.

  python3 compose.py png <hero.ppm>          -> 3d-model/renders/firmware_in_enclosure.png
  python3 compose.py gif <frames_dir> <out>  -> composited PNG frames for ffmpeg
"""
import glob
import os
import sys

from PIL import Image, ImageDraw

BASE = "3d-model/renders/final_front.png"
OUT_PNG = "3d-model/renders/firmware_in_enclosure.png"

# Tube centres (px) in final_front.png (1600x1200); active display radius ~130 px.
CENTERS = [(460, 575), (800, 575), (1140, 575)]
R = 130


def paste_frame(ppm, base):
    scr = Image.open(ppm).convert("RGB")   # 720x240 (3 gauges side by side)
    out = base.copy()
    mask = Image.new("L", (2 * R, 2 * R), 0)
    ImageDraw.Draw(mask).ellipse((0, 0, 2 * R - 1, 2 * R - 1), fill=255)
    for i, (cx, cy) in enumerate(CENTERS):
        tile = scr.crop((i * 240, 0, i * 240 + 240, 240)).resize((2 * R, 2 * R), Image.LANCZOS)
        out.paste(tile, (cx - R, cy - R), mask)
    return out


def main():
    base = Image.open(BASE).convert("RGB")
    mode = sys.argv[1] if len(sys.argv) > 1 else "png"

    if mode == "png":
        img = paste_frame(sys.argv[2], base)
        img.save(OUT_PNG)
        print("saved", OUT_PNG)
    elif mode == "gif":
        frames_dir, outdir = sys.argv[2], sys.argv[3]
        os.makedirs(outdir, exist_ok=True)
        for f in sorted(glob.glob(os.path.join(frames_dir, "frame_*.ppm"))):
            name = os.path.basename(f).replace(".ppm", "")
            paste_frame(f, base).resize((800, 600), Image.LANCZOS).save(
                os.path.join(outdir, name + ".png"))
        print("composited ->", outdir)


if __name__ == "__main__":
    main()
