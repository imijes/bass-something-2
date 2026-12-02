#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
"""Measure the Bass Station II's top-down photo: its case's shape and shading, for the bass's HOME (app.c bs_case).

    python3 bs2/tools/bs_face.py PHOTO [--out DIR] [--px 240]

The panel's layout on HOME is bgoonz/bass-station's (h_*), already true to the instrument; this measures what that
layout leaves flat: the case. Prints: the case's outline (its edges, its top corners' radius), the face's colour (the
black between the print), the shading across each end cheek (the rounded ends: a dark rim, a bright streak where they
turn to the light, back to the face) as the mean over the cheek's straight run, and down the top edge (the rim's lit
line); then each resampled to the screen's pixels (the case's width over --px), as app.c's tables. With --out, also
writes overlay.png (the edges and the profiles' spans drawn on the photo, to check them by eye) and face.json. The
photo itself is a reference and stays out of the repo.
"""
import argparse
import json
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw

W = 1000


def first(mask):
    """The index of the first True, or None."""
    i = np.argmax(mask)
    return int(i) if mask[i] else None


def resample(prof, n):
    """A profile (photo pixels) averaged into n equal spans: the screen pixels it covers."""
    e = np.linspace(0, len(prof), n + 1)
    return [float(np.mean(prof[int(e[i]):max(int(e[i + 1]), int(e[i]) + 1)])) for i in range(n)]


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("photo")
    ap.add_argument("--out", help="a directory for overlay.png and face.json")
    ap.add_argument("--px", type=int, default=240, help="the case's width on the screen (default 240)")
    ap.add_argument("--margin", type=int, default=8, help="the screen's pixels left of the bars (app.c HOME_L, 8)")
    args = ap.parse_args()
    img = Image.open(args.photo).convert("RGB")
    img = img.resize((W, round(img.height * W / img.width)), Image.LANCZOS)
    rgb = np.asarray(img).astype(float)
    g = rgb.mean(2)
    case = g < 200
    face = {}

    # the outline: each row's first and last case pixel (sub-pixel: where the shade crosses half way to the ground)
    rows = [y for y in range(img.height) if case[y].sum() > W // 2]
    top, bot = rows[0], rows[-1]
    mid = (top + bot) // 2
    lx = [first(case[y]) for y in range(top, bot + 1)]
    rx = [W - 1 - first(case[y][::-1]) for y in range(top, bot + 1)]
    left, right = float(np.median(lx)), float(np.median(rx))
    width = right - left + 1
    # the top corners' radius: how far in the edge starts on the top rows (a quarter circle: x = r - sqrt(r^2 - (r-y)^2))
    ins = [(y - top, lx[y - top] - left) for y in range(top, top + 40)]
    best = min(range(2, 40), key=lambda r: sum((d - (r - np.sqrt(max(r * r - (r - y) ** 2, 0)) if y < r else 0)) ** 2
                                               for y, d in ins))
    face["case"] = {"top": top, "bottom": bot, "left": left, "right": right, "width": width, "corner_r": best}
    print(f"photo at {img.width} x {img.height}; the case x {left:.0f} .. {right:.0f} ({width:.0f} wide), rows {top} .. {bot},"
          f" top corners' radius {best} px")

    # the face's black: the darkest common shade of the panel's middle (its print and controls brighter)
    fz = rgb[top + 60:mid, int(left + 60):int(right - 60)].reshape(-1, 3)
    fz = fz[fz.mean(1) < 60]
    face["face"] = [int(v) for v in np.median(fz, 0)]
    print(f"the face's black {face['face']}")

    # the cheeks: across each end, from the outer edge in 6% of the width, the mean over its straight run (the
    # rows clear of the corners and the wheels': the top third)
    span = int(round(width * 0.06))
    r0, r1 = top + 3 * best, top + (bot - top) // 3
    L = g[r0:r1, int(left):int(left) + span].mean(0)
    R = g[r0:r1, int(right) - span + 1:int(right) + 1].mean(0)[::-1]
    face["cheek"] = {"rows": [r0, r1], "span": span, "left": L.round(1).tolist(), "right": R.round(1).tolist()}
    pk = int(np.argmax(L)), int(np.argmax(R))
    print(f"\nthe cheeks (rows {r0} .. {r1}, {span} px in from the edge): the streak's peak {pk[0]} px in on the left"
          f" ({L[pk[0]]:.0f}), {pk[1]} on the right ({R[pk[1]]:.0f})")
    print("  left :", [int(v) for v in L])
    print("  right:", [int(v) for v in R])
    # where the cheek ends: its joint with the face, the biggest step up past the streak's fall
    fg = float(np.mean(face["face"]))
    ends = [max(range(p + 8, span - 1), key=lambda i: c[i + 1] - c[i]) + 1 for c, p in ((L, pk[0]), (R, pk[1]))]
    # the blue bars' left end (the top bar's row): the cheek's end against the layout's margin
    by = top + next(i for i in range(5, 60) if (rgb[top + i, int(left + width * 0.2), 2] - rgb[top + i, int(left + width * 0.2), 0]) > 60)
    bl = first((rgb[by + 2, :, 2] - rgb[by + 2, :, 0]) > 60)
    face["cheek"]["ends"], face["bar_left"] = ends, bl
    print(f"  the cheek's joint {ends[0]} px in on the left, {ends[1]} on the right; the blue bars from x {bl}"
          f" ({bl - left:.0f} in)")

    # the top edge: down from the top, the mean over the middle (clear of the corners and the blue bar's ends)
    T = g[top:top + 30, int(left + width * 0.3):int(left + width * 0.7)]
    T = np.median(T, 1)
    face["top_edge"] = T.round(1).tolist()
    print("\nthe top edge, down from its top row:", [int(v) for v in T])

    # as the screen has it: the case's width over px
    # as the screen has it: the case's width over px; each cheek in the layout's margin (the cheek's joint at the
    # bars' start, as the photo has it); the rim from the row under the top's (that row half the white ground)
    k = args.px / width
    n = [args.margin, args.margin]
    sl, sr = resample(L[:ends[0]], n[0]), resample(R[:ends[1]], n[1])
    even = [round((a + b) / 2) for a, b in zip(sl, sr)]
    tb = 1 + next(i for i in range(1, 29) if T[i + 1] < T[i] - 4 and T[i + 1] < 36)   # (the lit rim: its rows)
    nt = max(1, int(round(tb * k)))
    face["screen"] = {"scale": k, "cheek_left": sl, "cheek_right": sr, "cheek_even": even,
                      "top": resample(T[1:tb + 1], nt), "corner_r": best * k}
    print(f"\non the screen ({args.px} px across, {k:.3f} a photo pixel): each cheek {n[0]} px (the margin),"
          f" the top rim {nt} px, the corners' radius {best * k:.1f} px")
    print("  cheek, from the edge in (the two averaged, each side alike):", even)
    print("  top rim, down:", [round(v) for v in face["screen"]["top"]])

    if args.out:
        out = Path(args.out)
        out.mkdir(parents=True, exist_ok=True)
        ov = img.copy()
        d = ImageDraw.Draw(ov)
        d.rectangle((left, top, right, bot), outline=(255, 0, 0))
        for x in (left + pk[0], right - pk[1]):
            d.line((x, r0, x, r1), fill=(0, 255, 0))
        for x in (left + ends[0], right - ends[1]):
            d.line((x, r0, x, r1), fill=(255, 0, 255))
        d.line((left, top + tb, right, top + tb), fill=(0, 160, 255))
        ov.save(out / "overlay.png")
        (out / "face.json").write_text(json.dumps(face, indent=1, default=float))
        print(f"\nwrote {out / 'overlay.png'}, {out / 'face.json'}")


if __name__ == "__main__":
    main()
