#!/usr/bin/env python3
# Date: 2026-12-04
# Created: 2026-12-04
# Revised: 2026-12-04
"""
prep_notmnist.py -- Convert notMNIST PNG folders into TL tensor files.

Reads 28x28 grayscale PNGs from D:/DataSets/notMNIST/notMNIST_small/{A..J}/,
samples a fixed number per class, normalizes pixels to [0,1], shuffles with
a fixed seed, splits train/test, and writes four plain-text tensor files in
the format `tl_tensor_read_file` (include/tl_lang.h) expects:

    line 1:            rank
    line 2..rank+1:    dims (one per line)
    remaining:         space-separated element values, row-major

Outputs (written next to this script's repo, resources/data/):
    notmnist_X_train.tl  [N,784]   pixel values in [0,1]
    notmnist_Y_train.tl  [N,10]    one-hot labels (A=0 .. J=9)
    notmnist_X_test.tl   [M,784]
    notmnist_Y_test.tl   [M,10]

Usage:
    python tools/prep_notmnist.py [--per-class-train 400] [--per-class-test 100]
                                  [--src D:/DataSets/notMNIST/notMNIST_small]
"""

import argparse
import os
import random
import sys

import numpy as np
from PIL import Image

CLASSES = "ABCDEFGHIJ"
IMG = 28


def load_class(folder, want, rng):
    """Load up to `want` valid grayscale images from a class folder."""
    names = sorted(os.listdir(folder))
    rng.shuffle(names)
    imgs = []
    for name in names:
        if len(imgs) >= want:
            break
        if not name.lower().endswith(".png"):
            continue
        path = os.path.join(folder, name)
        try:
            im = Image.open(path).convert("L")
            if im.size != (IMG, IMG):
                continue
            arr = np.asarray(im, dtype=np.float32) / 255.0
            if not np.isfinite(arr).all():
                continue
            imgs.append(arr.reshape(-1))  # flatten to 784
        except Exception:
            continue  # notMNIST contains deliberately corrupt images
    return imgs


def write_tl(path, arr):
    """Write a 2D array in the tl_tensor_read_file text format."""
    n_rows, n_cols = arr.shape
    with open(path, "w") as f:
        f.write("2\n")
        f.write(f"{n_rows}\n{n_cols}\n")
        # one image row per line keeps files diff-able and streams nicely
        for row in arr:
            f.write(" ".join(f"{v:.6f}" for v in row))
            f.write("\n")
    print(f"wrote {path}  shape=({n_rows},{n_cols})")


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--per-class-train", type=int, default=400)
    ap.add_argument("--per-class-test", type=int, default=100)
    ap.add_argument("--seed", type=int, default=42)
    ap.add_argument("--src", default="D:/DataSets/notMNIST/notMNIST_small")
    ap.add_argument("--out", default=os.path.join(os.path.dirname(__file__),
                                                  "..", "resources", "data"))
    args = ap.parse_args()

    rng = random.Random(args.seed)
    out_dir = os.path.abspath(args.out)
    os.makedirs(out_dir, exist_ok=True)

    xs_tr, ys_tr, xs_te, ys_te = [], [], [], []
    for ci, letter in enumerate(CLASSES):
        folder = os.path.join(args.src, letter)
        if not os.path.isdir(folder):
            sys.exit(f"missing class folder: {folder}")
        tr = load_class(folder, args.per_class_train, rng)
        te = load_class(folder, args.per_class_test, rng)
        print(f"class {letter}: {len(tr)} train, {len(te)} test")
        if len(tr) < args.per_class_train or len(te) < args.per_class_test:
            sys.exit(f"not enough valid images in {folder}")
        xs_tr.extend(tr); ys_tr.extend([ci] * len(tr))
        xs_te.extend(te); ys_te.extend([ci] * len(te))

    def finalize(xs, ys):
        order = list(range(len(xs)))
        rng.shuffle(order)
        x = np.stack([xs[i] for i in order])
        y = np.zeros((len(ys), len(CLASSES)), dtype=np.float32)
        for pos, i in enumerate(order):
            y[pos, ys[i]] = 1.0
        return x, y

    xtr, ytr = finalize(xs_tr, ys_tr)
    xte, yte = finalize(xs_te, ys_te)

    write_tl(os.path.join(out_dir, "notmnist_X_train.tl"), xtr)
    write_tl(os.path.join(out_dir, "notmnist_Y_train.tl"), ytr)
    write_tl(os.path.join(out_dir, "notmnist_X_test.tl"), xte)
    write_tl(os.path.join(out_dir, "notmnist_Y_test.tl"), yte)

    print(f"\ntotal: {xtr.shape[0]} train, {xte.shape[0]} test")
    print(f"pixel range: [{xtr.min():.3f}, {xtr.max():.3f}]")


if __name__ == "__main__":
    main()