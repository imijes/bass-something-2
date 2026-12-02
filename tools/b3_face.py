#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
"""Measure the B-3's front close-up (b3-front-closeup-keyboard-center-tonebars): its parts' colours and shading, for
ORGAN HOME (bs2_organ.c oh_face: a console made of the B-3's parts, not the B-3 whole).

    python3 bs2/tools/b3_face.py PHOTO [--out DIR]

The photo is taken at 1000 px wide. Down its middle column it finds the bands: the music rack's walnut face, its lip
(lit), the preset keys' row, the upper manual (its ivory lit tops, their fronts), the black key slip between the
manuals (HAMMOND's gold on it), the lower manual, the front rail's walnut; across, the end cheek's walnut (lit). Prints
each band's rows and its shade down it (the median of each fifth), the brass hinge's, the gold print's; then the
parts as bs2_organ.c's colours. With --out, also writes overlay.png (the bands marked on the photo) and face.json. The
photo itself is a reference and stays out of the repo.
"""
import argparse
import json
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw

W = 1000


def kind(c):
    """A colour's kind: wood (red over green by far), ivory (bright, grey), black, or other."""
    r, g, b = c
    if r > 55 and r > 1.6 * g and g > b:
        return "wood"
    if min(r, g, b) > 140 and max(r, g, b) - min(r, g, b) < 40:
        return "ivory"
    if max(r, g, b) < 60:
        return "black"
    return "other"


def runs(labels):
    """[(label, start, end exclusive)] of a list's equal neighbours."""
    out, s = [], 0
    for i in range(1, len(labels) + 1):
        if i == len(labels) or labels[i] != labels[s]:
            out.append((labels[s], s, i))
            s = i
    return out


def shades(rgb, y0, y1, x0, x1, n=5):
    """A band's colour down it: the median of each of n equal spans of its rows."""
    e = np.linspace(y0, y1, n + 1).astype(int)
    return [[int(v) for v in np.median(rgb[e[i]:max(e[i + 1], e[i] + 1), x0:x1].reshape(-1, 3), 0)] for i in range(n)]


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("photo")
    ap.add_argument("--out", help="a directory for overlay.png and face.json")
    ap.add_argument("--cheek", help="a wider photo with the end cheeks (b3-front-closeup)")
    args = ap.parse_args()
    img = Image.open(args.photo).convert("RGB")
    img = img.resize((W, round(img.height * W / img.width)), Image.LANCZOS)
    rgb = np.asarray(img).astype(float)
    print(f"photo at {img.width} x {img.height}")

    # down the middle (x 480..520: clear of the rack's hinges and the keys' black between whites, the median of the
    # columns), each row's kind; runs under 3 rows joined to their neighbours
    col = np.median(rgb[:, 480:520], 1)
    lab = [kind(c) for c in col]
    rr = runs(lab)
    rr = [r for r in rr if r[2] - r[1] >= 3 and r[0] != "other"]
    print("\ndown the middle (kind, rows):", [(k, a, b) for k, a, b in rr])
    # the bands, in order: the rack (the first long wood), its lip (the next wood after the rack's dark seam), the
    # preset keys' row (black, with ivory), the upper manual (ivory), the slip (black), the lower (ivory), the rail (wood)
    woods = [r for r in rr if r[0] == "wood"]
    rack = max(woods, key=lambda r: r[2] - r[1])
    ivs = [r for r in rr if r[0] == "ivory" and r[2] - r[1] >= 8 and r[1] > rack[2]]   # (over the rack: the ground)
    b0 = next(r[1] for r in rr if r[0] == "black" and r[1] > rack[2])   # (the lip: the wood from the rack to the black)
    lw = [r for r in woods if rack[2] < r[1] < b0]
    lip = ("wood", lw[0][1], lw[-1][2])
    up, low = ivs[0], ivs[1]
    slip = (up[2], low[1])
    rail = next(r for r in woods if r[1] > low[2])
    face = {"rack": rack[1:], "lip": lip[1:], "presets": (lip[2], up[1]), "upper": up[1:], "slip": slip,
            "lower": low[1:], "rail": rail[1:]}
    out = {}
    for k, (a, b) in face.items():
        out[k] = {"rows": [int(a), int(b)], "shade": shades(rgb, a, b, 400, 600)}
        print(f"  {k:8s} rows {a} .. {b}: {out[k]['shade']}")
    # the upper manual's white keys: their lit tops and their fronts, the black keys between (x where a column is black)
    ka, kb = up[1:]
    keys = rgb[ka:kb, 300:700]
    out["ivory_top"] = [int(v) for v in np.percentile(keys.reshape(-1, 3), 90, 0)]
    out["ivory_front"] = [int(v) for v in np.median(rgb[kb - (kb - ka) // 4:kb, 300:700].reshape(-1, 3)[
        rgb[kb - (kb - ka) // 4:kb, 300:700].reshape(-1, 3).mean(1) > 120], 0)]
    # the slip's gold print: its brightest yellow pixels
    s = rgb[slip[0]:slip[1], 300:700].reshape(-1, 3)
    gold = s[(s[:, 0] > s[:, 2] + 15) & (s.mean(1) > s.mean(1).mean() + 15)]
    out["gold"] = [int(v) for v in np.median(gold, 0)] if len(gold) else None
    out["slip_black"] = [int(v) for v in np.median(s, 0)]
    # the end cheek (from --cheek, a wider photo with the cheeks in it: its upper manual's rows found as here): from
    # its outer edge in, the shade across it (each row's first pixel off the white ground, the mean over the rows)
    out["cheek"] = None
    if args.cheek:
        ci = Image.open(args.cheek).convert("RGB")
        ci = ci.resize((W, round(ci.height * W / ci.width)), Image.LANCZOS)
        c2 = np.asarray(ci).astype(float)
        r2 = [r for r in runs([kind(c) for c in np.median(c2[:, 480:520], 1)]) if r[2] - r[1] >= 3]
        rk = max([r for r in r2 if r[0] == "wood"], key=lambda r: r[2] - r[1])
        u = [r for r in r2 if r[0] == "ivory" and r[1] > rk[2] and r[2] - r[1] >= 6][0]
        prof = []
        for y in range(u[1], u[2]):
            x0 = int(np.argmax(c2[y].mean(1) < 200))
            if x0 < W // 3:
                prof.append(c2[y, x0:x0 + 40])
        pr = np.median(np.array(prof), 0)
        lum = pr.mean(1)
        lit = int(np.argmax(lum[:10]))
        body = next(i for i in range(lit, 40) if lum[i] < lum[lit] * 0.5)
        out["cheek"] = {"rows": [u[1], u[2]], "across": pr.astype(int).tolist(), "lit_px": lit, "body_from": body,
                        "lit": [int(v) for v in pr[lit]], "body": [int(v) for v in np.median(pr[body:body + 20], 0)]}
    # the brass hinge: the yellowest band at the left, over the rack's foot
    br = rgb[:rack[2], 0:150].reshape(-1, 3)
    brass = br[(br[:, 0] > 150) & (br[:, 1] > 0.75 * br[:, 0]) & (br[:, 2] < 0.7 * br[:, 0])]
    out["brass"] = [int(v) for v in np.median(brass, 0)] if len(brass) else None
    print(f"\nivory: lit top {out['ivory_top']}, front {out['ivory_front']}; the slip's black {out['slip_black']},"
          f" its gold {out['gold']}")
    print(f"the end cheek {out['cheek']}; the brass {out['brass']}")

    print("\nas bs2_organ.c:")
    lp = out["lip"]["shade"]
    print(f"  the rack's walnut face {out['rack']['shade'][0]} .. {out['rack']['shade'][-1]}; its lip {lp}")
    print(f"  the slip {out['slip_black']}, HAMMOND's gold {out['gold']}")
    if out["cheek"]:
        pr = np.array(out["cheek"]["across"], float)
        sc = [[int(v) for v in pr[i * 5:i * 5 + 5].mean(0)] for i in range(8)]
        out["cheek"]["screen"] = sc
        print(f"  the cheek, its first 40 px across in the margin's 8 (from the outside in): {sc}")

    if args.out:
        o = Path(args.out)
        o.mkdir(parents=True, exist_ok=True)
        ov = img.copy()
        d = ImageDraw.Draw(ov)
        for k, v in out.items():
            if isinstance(v, dict) and "rows" in v and v["rows"][1] > v["rows"][0]:
                a, b = v["rows"]
                d.rectangle((400, a, 600, b - 1), outline=(0, 255, 0))
                d.text((605, a), k, fill=(0, 160, 255))
        ov.save(o / "overlay.png")
        (o / "face.json").write_text(json.dumps(out, indent=1, default=int))
        print(f"\nwrote {o / 'overlay.png'}, {o / 'face.json'}")


if __name__ == "__main__":
    main()
