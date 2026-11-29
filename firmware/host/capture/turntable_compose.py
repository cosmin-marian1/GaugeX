#!/usr/bin/env python3
"""Composite the animated firmware UI onto the turntable frames.

Renders are made from turntable.scad (bright-green display glass). This script
detects the 3 green screens per frame and pastes the matching UI tile into each,
masked to the visible glass (respecting occlusion/foreshortening).

  python3 turntable_compose.py <ui_frames_dir> <tt_frames_dir> <out_dir>
"""
import glob
import os
import sys

import numpy as np
from PIL import Image


def bands(mask):
    cols = mask.any(axis=0)
    runs, x, n = [], 0, len(cols)
    while x < n:
        if cols[x]:
            x0 = x
            while x < n and cols[x]:
                x += 1
            runs.append((x0, x - 1))
        else:
            x += 1
    return runs


def main():
    ui_dir, tt_dir, out_dir = sys.argv[1], sys.argv[2], sys.argv[3]
    ui_files = sorted(glob.glob(os.path.join(ui_dir, "frame_*.ppm")))
    tt_files = sorted(glob.glob(os.path.join(tt_dir, "frame_*.png")))
    os.makedirs(out_dir, exist_ok=True)

    for i, ttf in enumerate(tt_files):
        img = Image.open(ttf).convert("RGB")
        a = np.asarray(img).astype(int)
        green = (a[:, :, 1] > 80) & (a[:, :, 0] < 80) & (a[:, :, 2] < 80)

        ui_idx = min(i * 2, len(ui_files) - 1)
        ui = Image.open(ui_files[ui_idx]).convert("RGB")   # 720x240, 3 tiles

        out = img.copy()
        runs = bands(green)
        if len(runs) == 3:
            for k, (x0, x1) in enumerate(runs):
                ys = np.where(green[:, x0:x1 + 1])[0]
                if len(ys) == 0:
                    continue
                y0, y1 = int(ys.min()), int(ys.max())
                bw, bh = x1 - x0 + 1, y1 - y0 + 1
                tile = ui.crop((k * 240, 0, k * 240 + 240, 240)).resize((bw, bh), Image.LANCZOS)
                m = green[y0:y1 + 1, x0:x1 + 1]
                mask = Image.fromarray((m * 255).astype(np.uint8))
                out.paste(tile, (x0, y0), mask)
        out.save(os.path.join(out_dir, os.path.basename(ttf)))

    print("composited", len(tt_files), "frames ->", out_dir)


if __name__ == "__main__":
    main()
