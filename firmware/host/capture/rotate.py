#!/usr/bin/env python3
"""Pseudo-yaw the composited enclosure (trapezoid + parallax) into a GIF.

  python3 rotate.py <composited.png> <out.gif>
"""
import math
import sys

import numpy as np
from PIL import Image


def coeffs(src, dst):
    """Perspective coefficients mapping dst -> src (what PIL.transform needs)."""
    a, b = [], []
    for (x, y), (u, v) in zip(dst, src):
        a.append([x, y, 1, 0, 0, 0, -u * x, -u * y])
        b.append(u)
        a.append([0, 0, 0, x, y, 1, -v * x, -v * y])
        b.append(v)
    return np.linalg.solve(np.array(a, float), np.array(b, float))


def main():
    src_path, out = sys.argv[1], sys.argv[2]
    base = Image.open(src_path).convert("RGB")
    w, h = base.size

    n = 48
    amp_deg = 12.0
    frames = []
    for t in range(n):
        yaw = math.radians(amp_deg * math.sin(2.0 * math.pi * t / n))
        s = math.sin(yaw)
        shift = 18.0 * s      # horizontal parallax
        k = 42.0 * s          # near/far edge height difference
        dst = [(shift, k), (w + shift, -k), (w + shift, h + k), (shift, h - k)]
        src = [(0, 0), (w, 0), (w, h), (0, h)]
        c = coeffs(src, dst)
        frames.append(base.transform((w, h), Image.PERSPECTIVE, c,
                                     Image.BICUBIC, fillcolor=(248, 248, 248)))

    frames[0].save(out, save_all=True, append_images=frames[1:],
                   duration=70, loop=0)
    print("saved", out)


if __name__ == "__main__":
    main()
