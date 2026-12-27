#!/usr/bin/env python3
"""Pixel-compare two directories of rendered frames (TIFF / PNG, same file names).

Copyright (C) 2026 xup61069 - SPDX-License-Identifier: GPL-3.0-or-later

Usage:
    python tools/compare_frames.py <reference_dir> <test_dir> [--threshold 2]

Requires Pillow and NumPy. Exits with a non-zero status if any pixel channel
differs from the reference by more than the threshold.
"""
import os
import sys

try:
    import numpy as np
    from PIL import Image
except ImportError as exc:  # pragma: no cover
    sys.exit(f"Pillow and NumPy are required: {exc}")


def list_frames(directory):
    names = []
    for name in sorted(os.listdir(directory)):
        if name.lower().endswith((".tif", ".tiff", ".png")):
            names.append(name)
    return names


def main():
    args = sys.argv[1:]
    threshold = 2
    if "--threshold" in args:
        i = args.index("--threshold")
        threshold = int(args[i + 1])
        del args[i:i + 2]
    if len(args) != 2:
        sys.exit(__doc__)
    ref_dir, test_dir = args

    ref_files = list_frames(ref_dir)
    test_files = list_frames(test_dir)
    if not ref_files:
        sys.exit(f"no frames found in {ref_dir}")
    missing = [n for n in ref_files if n not in test_files]
    if missing:
        sys.exit(f"missing frames in {test_dir}: {missing[:5]}")

    worst = (0, "")
    total_over = 0
    for idx, name in enumerate(ref_files):
        a = np.asarray(Image.open(os.path.join(ref_dir, name)).convert("RGBA"), dtype=np.int16)
        b = np.asarray(Image.open(os.path.join(test_dir, name)).convert("RGBA"), dtype=np.int16)
        if a.shape != b.shape:
            sys.exit(f"{name}: size mismatch {a.shape} vs {b.shape}")
        d = np.abs(a - b)
        over = int((d > threshold).sum())
        total_over += over
        if idx % 40 == 0 or over > 0:
            print(f"{name}: max={int(d.max())} mean={float(d.mean()):.4f} over{threshold}={over}")
        if int(d.max()) > worst[0]:
            worst = (int(d.max()), name)

    print(f"frames={len(ref_files)} worst_max_diff={worst[0]} ({worst[1]}) "
          f"channels_over{threshold}={total_over}")
    sys.exit(0 if total_over == 0 else 1)


if __name__ == "__main__":
    main()
