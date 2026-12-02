#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
"""Measure the Acoustic 850's front photo (photo 1): its body's outline, for MIX HOME (app.c ac_cheeks, mix_draw).

    python3 bs2/tools/ac_face.py PHOTO [--out DIR]

The photo is taken at 1000 px wide (app.c's SPX/SPY units). Prints, to a tenth of a pixel: each cream side cheek's
outer and inner edge on every row, the three straight faces each edge makes (the top along the lid, the slope along
the faceplate, the upright front) found as the best fit of three lines with their knees, and the rows of the lid,
the aluminium strips and the feet. With --out, also writes overlay.png (the fitted edges drawn on the photo at 2x, to
check by eye) and face.json. The photo itself is a reference and stays out of the repo.
"""
import argparse
import json
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw

W = 1000
CREAM = np.array([224.0, 219.0, 200.0])
SIDES = {"left": (40, 260), "right": (760, 980)}      # the columns each cheek lies in
ROWS = (104, 403)                                     # the lid's back edge to the feet (under: the floor)


def creamness(rgb):
    """How like the cheeks' cream a pixel is: 1 the cream, 0 far from it (the white ground, the black tolex)."""
    d = np.sqrt(((rgb - CREAM) ** 2).sum(-1))
    return np.clip(1.0 - d / 60.0, 0.0, 1.0)


def edge_at(profile, level):
    """Where a profile first crosses level, to a fraction of a pixel."""
    for i in range(len(profile) - 1):
        a, b = profile[i], profile[i + 1]
        if (a - level) * (b - level) <= 0 and a != b:
            return i + (level - a) / (b - a)
    return None


def cheek_row(c, x0, x1, outward):
    """A row's cheek: (outer, inner) edges, the first cream run of 8 px or more from the outside in, or None."""
    p = c[x0:x1] if outward < 0 else c[x0:x1][::-1]
    run = np.convolve(p > 0.5, np.ones(8), "valid") >= 8
    if not run.any():
        return None
    s = int(np.argmax(run))
    o = edge_at(p[max(s - 4, 0):s + 4], 0.5)
    e = s + int(np.argmax(p[s:] < 0.5)) if (p[s:] < 0.5).any() else None
    if o is None or e is None:
        return None
    i = edge_at(p[e - 4:e + 4], 0.5)
    o, i = max(s - 4, 0) + o, e - 4 + (i if i is not None else 4)
    if outward > 0:
        o, i = (x1 - x0 - 1) - o, (x1 - x0 - 1) - i
    return x0 + o, x0 + i


def steady(ys, xs, span=15, tol=1.5):
    """The rows whose edge keeps to its neighbours' (a running median's): off them a scuff, the handle, a knob."""
    med = np.array([np.median(xs[max(i - span // 2, 0):i + span // 2 + 1]) for i in range(len(xs))])
    return np.abs(xs - med) <= tol


def fit3(ys, xs, top, bottom, front):
    """Three straight lines, end to end, through (ys, xs) from row top to row bottom: their knees' rows and the edge's
    x at each, by least squares; the lower knee at row front (the faceplate's foot: the 850 strip's top), the upper
    the best of every row between; the front upright, as the cheeks stand on the table."""
    best = None
    for a in range(int(top) + 8, int(front) - 8):
        for b in (front,):
            k = [top, a, b, bottom]
            # the edge as a sum of hat functions at the knees: its x at each knee
            A = np.zeros((len(ys), 4))
            for j in range(3):
                m = (ys >= k[j]) & (ys <= k[j + 1])
                f = (ys[m] - k[j]) / (k[j + 1] - k[j])
                A[m, j] = 1 - f
                A[m, j + 1] = f
            A[:, 2] += A[:, 3]               # (the front upright: its two knees' x the same)
            sol, *_ = np.linalg.lstsq(A[:, :3], xs, rcond=None)
            sol = np.append(sol, sol[2])
            err = float(((A[:, :3] @ sol[:3] - xs) ** 2).sum())
            if best is None or err < best[0]:
                best = (err, k, sol)
    return best


def strips(grey, x0, x1):
    """The bright horizontal strips across the middle (the aluminium): their rows, by the row's mean."""
    m = grey[:, x0:x1].mean(1)
    bright = m > 150
    out, y = [], 0
    while y < len(m):
        if bright[y]:
            s = y
            while y < len(m) and bright[y]:
                y += 1
            if y - s >= 3:
                out.append((s, y))
        y += 1
    return out


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("photo")
    ap.add_argument("--out", help="a directory for overlay.png and face.json")
    args = ap.parse_args()
    img = Image.open(args.photo).convert("RGB")
    img = img.resize((W, round(img.height * W / img.width)), Image.LANCZOS)
    rgb = np.asarray(img).astype(float)
    grey = np.asarray(img.convert("L")).astype(float)
    c = creamness(rgb)
    print(f"photo at {img.width} x {img.height}")

    st = strips(grey, 400, 600)
    front = next(a for a, b in st if a > 250)            # the 850 strip's top: the faceplate's foot
    face = {}
    for side, (x0, x1) in SIDES.items():
        ys, outer, inner = [], [], []
        for y in range(*ROWS):
            r = cheek_row(c[y], x0, x1, -1 if side == "left" else 1)
            if r:
                ys.append(y), outer.append(r[0]), inner.append(r[1])
        ys, outer, inner = np.array(ys, float), np.array(outer), np.array(inner)
        # the inner edge: the face's knobs' cream scale blocks touch it; a row's run too wide is one of them
        ok = (np.abs(inner - outer) < 40) & steady(ys, inner)
        oo = steady(ys, outer)
        fo, fi = fit3(ys[oo], outer[oo], ys[0], ys[-1], front), fit3(ys[ok], inner[ok], ys[0], ys[-1], front)
        face[side] = {"rows": [int(ys[0]), int(ys[-1])], "outer": {"knees": fo[1], "x": fo[2].round(1).tolist(),
                                                                       "rms": (fo[0] / oo.sum()) ** 0.5},
                      "inner": {"knees": fi[1], "x": fi[2].round(1).tolist(), "rms": (fi[0] / ok.sum()) ** 0.5},
                      "width": float(np.median(np.abs(inner[ok] - outer[ok])))}
        f = face[side]
        print(f"\n{side} cheek: rows {f['rows'][0]} .. {f['rows'][1]}, median width {f['width']:.1f}")
        for e in ("outer", "inner"):
            print(f"  {e}: knees at rows {[round(k, 1) for k in f[e]['knees']]}, x {f[e]['x']}"
                  f"  (rms {f[e]['rms']:.2f} px)")
        for y in range(int(ys[0]), int(ys[-1]) + 1, 12):
            j = int(np.argmin(np.abs(ys - y)))
            print(f"    row {int(ys[j])}: outer {outer[j]:6.1f} inner {inner[j]:6.1f}")

    print("\nbright strips across the middle (rows):", st)
    face["strips"] = st

    print("\nas app.c (the knees' rows the outer edges' mean; the inner fitted at them):")
    L, R = face["left"], face["right"]
    ky = [round((a + b) / 2) for a, b in zip(L["outer"]["knees"], R["outer"]["knees"])]

    def at(e, y):
        return round(float(np.interp(y, e["knees"], e["x"])))
    print(f"  AC_KY[4] = {{{', '.join(map(str, ky))}}}")
    print("  AC_SIDE[4][4] = {" + ", ".join("{" + ", ".join(str(at(s[e], y)) for y in ky) + "}" for s, e in
                                             ((L, "outer"), (L, "inner"), (R, "inner"), (R, "outer"))) + "}")
    face["app"] = {"AC_KY": ky}

    if args.out:
        out = Path(args.out)
        out.mkdir(parents=True, exist_ok=True)
        ov = img.resize((W * 2, img.height * 2), Image.LANCZOS)
        d = ImageDraw.Draw(ov)
        for s in (L, R):
            for e, col in (("outer", (255, 0, 0)), ("inner", (0, 160, 255))):
                pts = [(x * 2, y * 2) for x, y in zip(s[e]["x"], s[e]["knees"])]
                d.line(pts, fill=col, width=1)
                for p in pts:
                    d.ellipse((p[0] - 3, p[1] - 3, p[0] + 3, p[1] + 3), outline=col)
        for a, b in st:
            d.line((0, a * 2, W * 2, a * 2), fill=(0, 255, 0))
            d.line((0, b * 2, W * 2, b * 2), fill=(0, 255, 0))
        ov.save(out / "overlay.png")
        (out / "face.json").write_text(json.dumps(face, indent=1, default=float))
        print(f"\nwrote {out / 'overlay.png'}, {out / 'face.json'}")


if __name__ == "__main__":
    main()
