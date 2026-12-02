#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
"""Measure a Drumtraks faceplate photo's case: its walnut end cheeks and the panel's rims, for the drum HOME
(app.c dt_cheek, dt_head). tools/dt_face.py measures the faceplate's parts; this, what frames it.

    python3 bs2/tools/dt_case.py PHOTO [--out DIR] [--px 6]

Prints: each cheek's columns (the wood: red well over blue), its shade across (each column's median down the cheek,
the left's and the right's mirror), its grain (how far a column's shade strays from its median, and how long a streak
runs down it), the gap between cheek and panel; the panel's face, its top rim and its foot (each row's median across
the middle, down from the top and up from the foot); then the cheek across in --px screen columns, as app.c's table.
With --out, also writes overlay.png and face.json. The photo itself is a reference and stays out of the repo.
"""
import argparse
import json
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw


def runs(mask):
    out, x, n = [], 0, len(mask)
    while x < n:
        if mask[x]:
            s = x
            while x < n and mask[x]:
                x += 1
            out.append((s, x))
        x += 1
    return out


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("photo")
    ap.add_argument("--out", help="a directory for overlay.png and face.json")
    ap.add_argument("--px", type=int, default=6, help="the cheek's columns on the screen (app.c dt_cheek: 6)")
    args = ap.parse_args()
    img = Image.open(args.photo).convert("RGB")
    rgb = np.asarray(img).astype(float)
    H, W = rgb.shape[:2]
    print(f"photo at {W} x {H}")
    wood = (rgb[..., 0] > 60) & (rgb[..., 0] > rgb[..., 2] + 30)
    cols = wood[H // 6:H - H // 6].mean(0) > 0.8
    rr = runs(cols)
    left = next(r for r in rr if r[0] < W // 10)
    right = next(r for r in rr[::-1] if r[1] > W - W // 10)
    # each cheek's own columns out to the photo's edge (its outer column lit, not red enough to count as wood)
    left = (0 if left[0] <= 3 else left[0], left[1])
    right = (right[0], W if W - right[1] <= 3 else right[1])
    y0, y1 = H // 10, H - H // 10
    L = np.median(rgb[y0:y1, left[0]:left[1]], 0)
    R = np.median(rgb[y0:y1, right[0]:right[1]], 0)[::-1]
    n = min(len(L), len(R))
    across = (L[:n] + R[:n]) / 2
    face = {"left": list(left), "right": list(right), "across": across.round(1).tolist()}
    print(f"\nthe cheeks: left columns {left}, right {right}")
    print("  across, from the outside in (the left and the right's mirror averaged):",
          [tuple(int(v) for v in c) for c in across])
    # the grain: each column's shade off its median (its spread), the streaks' length (where a column's shade's
    # autocorrelation down it falls under a half)
    lum = rgb[y0:y1, left[0]:left[1]].mean(2)
    dev = lum - np.median(lum, 0)
    spread = float(np.median(np.abs(dev)))
    ac = []
    for c in range(dev.shape[1]):
        d = dev[:, c] - dev[:, c].mean()
        a = np.correlate(d, d, "full")[len(d) - 1:]
        a = a / a[0] if a[0] else a
        ac.append(int(np.argmax(a < 0.5)))
    streak = float(np.median(ac))
    face["grain"] = {"spread": spread, "streak": streak}
    print(f"  the grain: a column strays {spread:.1f} from its median shade (median), its streaks {streak:.0f} px long")
    # the gap between cheek and panel: the darkest columns just inside the left cheek
    g = rgb[y0:y1, left[1]:left[1] + 12].mean(0)
    gi = int(np.argmin(g.mean(1)))
    face["gap"] = {"at": left[1] + gi, "colour": [int(v) for v in g[gi]]}
    print(f"  the gap: column {left[1] + gi}, {face['gap']['colour']}")
    # the panel: its face, its top rim and its foot, down the middle
    mid = np.median(rgb[:, W // 2 - 40:W // 2 + 40], 1).mean(1)
    face["panel"] = [int(v) for v in np.median(rgb[H // 3:H // 2, W // 2 - 300:W // 2 - 200].reshape(-1, 3), 0)]
    face["top"] = mid[:24].round(1).tolist()
    face["foot"] = mid[-24:].round(1).tolist()
    print(f"\nthe panel's face {face['panel']}")
    print("  its top, down:", [int(v) for v in mid[:24]])
    print("  its foot, down to the last row:", [int(v) for v in mid[-24:]])
    k = args.px / n
    sc = [[int(v) for v in across[int(i / k):max(int((i + 1) / k), int(i / k) + 1)].mean(0)] for i in range(args.px)]
    face["screen"] = {"cheek": sc, "scale": k}
    print(f"\non the screen ({args.px} columns for the cheek's {n}: {k:.3f} a pixel): the cheek, from the outside in {sc};"
          f" the grain's spread {spread:.0f}, its streaks {streak * k:.1f} px; the top rim's"
          f" {sum(1 for v in mid[:24] if v < face['panel'][0] - 8)} rows, {sum(1 for v in mid[:24] if v < face['panel'][0] - 8) * k:.1f} px")
    if args.out:
        o = Path(args.out)
        o.mkdir(parents=True, exist_ok=True)
        ov = img.copy()
        d = ImageDraw.Draw(ov)
        for a, b in (left, right):
            d.rectangle((a, y0, b - 1, y1), outline=(0, 255, 0))
        d.line((face["gap"]["at"], 0, face["gap"]["at"], H), fill=(255, 0, 255))
        ov.save(o / "overlay.png")
        (o / "face.json").write_text(json.dumps(face, indent=1))
        print(f"\nwrote {o / 'overlay.png'}, {o / 'face.json'}")


if __name__ == "__main__":
    main()
