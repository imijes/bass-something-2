#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
"""Measure the RMI 368X's front photo (FRONT2: the piano on its legs): its parts, for RMI HOME (app.c rhome_draw).

    python3 bs2/tools/rmi_face.py PHOTO [--out DIR]

The photo is taken at 1000 px wide and levelled (its tilt found from the sage panel's top edge), the units app.c's
RFX/RFY take. Prints: the case's outline (each row's left and right, cut to the fewest straight runs that keep within
half a pixel), the rows of its bands (the lid's back ridge, the black lid, the sage panel and its grooves, the grey
strip, the keys, the rail) with each one's colour, the toggle block and its tabs, the two sliders, the keys (the white
keys' gaps, the black keys), the label plate, the buttons, the rail's buckles and the legs (the mounts and each rod's
line). With --out, also writes overlay.png (the measures drawn on the photo at 2x, to check them by eye) and face.json.
The photo itself is a reference and stays out of the repo.
"""
import argparse
import json
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw

W = 1000


def runs(mask, minlen=1):
    """The runs of True in a 1-d mask: [(start, end exclusive)]."""
    out, x, n = [], 0, len(mask)
    while x < n:
        if mask[x]:
            s = x
            while x < n and mask[x]:
                x += 1
            if x - s >= minlen:
                out.append((s, x))
        x += 1
    return out


def edge_at(profile, level):
    """Where a profile first crosses level, to a fraction of a pixel."""
    for i in range(len(profile) - 1):
        a, b = profile[i], profile[i + 1]
        if (a - level) * (b - level) <= 0 and a != b:
            return i + (level - a) / (b - a)
    return None


def simplify(pts, tol):
    """Douglas-Peucker: the fewest of pts, end to end, a straight line through them all within tol."""
    if len(pts) < 3:
        return pts
    (x0, y0), (x1, y1) = pts[0], pts[-1]
    d = [abs((x1 - x0) * (y0 - y) - (x0 - x) * (y1 - y0)) / max(np.hypot(x1 - x0, y1 - y0), 1e-9) for x, y in pts]
    i = int(np.argmax(d))
    if d[i] <= tol:
        return [pts[0], pts[-1]]
    return simplify(pts[:i + 1], tol)[:-1] + simplify(pts[i:], tol)


def sage(rgb):
    """The panel's grey-green: greener than red, not dark."""
    return (rgb[..., 1] - rgb[..., 0] > 6) & (rgb[..., 1] > 110)


def level(img):
    """The photo turned level: the sage panel's top edge across it, its slope taken out."""
    rgb = np.asarray(img).astype(float)
    xs, ys = [], []
    for x in range(280, 700, 10):
        col = sage(rgb[150:215, x]).astype(float)
        e = edge_at(np.convolve(col, np.ones(3) / 3, "same"), 0.5)
        if e is not None:
            xs.append(x), ys.append(150 + e)
    b = np.polyfit(xs, ys, 1)
    keep = np.abs(np.polyval(b, xs) - ys) < 1.0
    b = np.polyfit(np.array(xs)[keep], np.array(ys)[keep], 1)
    deg = float(np.degrees(np.arctan(b[0])))
    return img.rotate(deg, resample=Image.BICUBIC, fillcolor=(255, 255, 255)), deg


def colour(rgb, y0, y1, x0, x1):
    return [int(v) for v in np.median(rgb[y0:y1, x0:x1].reshape(-1, 3), 0)]


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("photo")
    ap.add_argument("--out", help="a directory for overlay.png and face.json")
    args = ap.parse_args()
    img = Image.open(args.photo).convert("RGB")
    img = img.resize((W, round(img.height * W / img.width)), Image.LANCZOS)
    img, deg = level(img)
    rgb = np.asarray(img).astype(float)
    g = rgb.mean(2)
    face = {"tilt_deg": deg}
    print(f"photo at {img.width} x {img.height}, levelled by {deg:.2f} deg")

    # the case: each row's ink (off the white ground) between the legs' mounts and the floor
    ink = g < 236
    rows = [y for y in range(120, 300) if ink[y, 220:760].sum() > 300]
    top, bot = rows[0], rows[-1]
    L, R = [], []
    for y in range(top, bot + 1):
        r = runs(ink[y, 200:800], 4)
        L.append((200 + r[0][0], y)), R.append((200 + r[-1][1], y))
    face["case"] = {"top": top, "bottom": bot, "left": simplify(L, 0.5), "right": simplify(R, 0.5)}
    print(f"\ncase rows {top} .. {bot}")
    print("  left :", [(int(x), int(y)) for x, y in face["case"]["left"]])
    print("  right:", [(int(x), int(y)) for x, y in face["case"]["right"]])

    # the bands down the middle (left of the toggles, x 300..400): where the colour changes
    sg = sage(rgb)
    pr = [y for y in range(top, bot) if sg[y, 300:400].mean() > 0.8]
    p0, p1 = pr[0], pr[-1] + 1
    pc = [x for x in range(200, 800) if sg[p0 + 4:p1 - 4, x].mean() > 0.8]
    face["panel"] = {"rows": [p0, p1], "cols": [pc[0], pc[-1] + 1], "colour": colour(rgb, p0, p1, 300, 400)}
    prof = g[p0:p1, 300:400].mean(1)
    ac = np.correlate(prof - prof.mean(), prof - prof.mean(), "full")[len(prof) - 1:]
    per = int(np.argmax(ac[3:12])) + 3
    per = float(per + 0.5 * (ac[per - 1] - ac[per + 1]) / (ac[per - 1] - 2 * ac[per] + ac[per + 1]))
    darks = [p0 + i for i in range(1, len(prof) - 1) if prof[i] <= prof[i - 1] and prof[i] < prof[i + 1]
             and prof[i] < prof.mean()]
    face["grooves"] = {"period": per, "dark_rows": darks,
                       "light": [int(v) for v in np.percentile(rgb[p0:p1, 300:400].reshape(-1, 3), 85, 0)],
                       "dark": [int(v) for v in np.percentile(rgb[p0:p1, 300:400].reshape(-1, 3), 15, 0)]}
    print(f"\npanel rows {p0} .. {p1}, cols {pc[0]} .. {pc[-1] + 1}, colour {face['panel']['colour']}")
    print(f"  grooves: period {per:.2f}, darkest rows {darks}, light {face['grooves']['light']},"
          f" dark {face['grooves']['dark']}")
    m = g[:, 300:400].mean(1)
    # down from the panel, row by row: the grey strip, the black under it, the keys (the black keys' tops, the white
    # keys, their fronts), the rail
    def until(y, cond):
        while y < bot and not cond(m[y]):
            y += 1
        return y
    ridge = [y for y in range(top, p0) if m[y] > 120]
    s1 = until(p1, lambda v: v < 60)                   # the strip's foot: the first black row
    k0 = until(s1, lambda v: v > 60)                   # the keys' top: the black keys' and the white keys' backs
    w0 = until(k0, lambda v: v > 190)                  # the white keys' brightest
    w1 = until(w0, lambda v: v < 190)
    f1 = until(w1, lambda v: v < 40)                   # the keys' fronts down to the rail's black
    bands = {"ridge": [ridge[0], ridge[-1] + 1] if ridge else [top, top], "lid": [ridge[-1] + 1 if ridge else top, p0],
             "panel": [p0, p1], "strip": [p1, s1], "black": [s1, k0], "keys": [k0, w0], "white": [w0, w1],
             "fronts": [w1, f1], "rail": [f1, bot + 1]}
    face["bands"] = {k: [int(a), int(b), colour(rgb, a, max(b, a + 1), 300, 400)] for k, (a, b) in bands.items()}
    print("\nbands (rows, colour at x 300..400):")
    for k, v in face["bands"].items():
        print(f"  {k:7s} {v[0]} .. {v[1]}  {v[2]}")

    # the keys: the white keys' gaps along their brightest row, the black keys along the row above
    wy = int(np.mean(bands["white"]))
    wrow = g[wy - 1:wy + 2].mean(0)
    lx = int(np.interp(wy, [p[1] for p in L], [p[0] for p in L])) + 2
    rx = int(np.interp(wy, [p[1] for p in R], [p[0] for p in R])) - 2
    kx = [x for x in range(lx + 6, rx - 6) if wrow[x] > 180]
    kx0, kx1 = kx[0], kx[-1] + 1
    gaps = [x for x in range(kx0 + 2, kx1 - 2) if wrow[x] < wrow[x - 1] and wrow[x] <= wrow[x + 1]
            and wrow[x] < np.median(wrow[kx0:kx1]) - 12]
    by = bands["keys"][0] + 1
    brow = g[by:bands["white"][0], kx0:kx1].mean(0)
    blacks = [(kx0 + a, kx0 + b) for a, b in runs(brow < 90, 2)]
    face["keys"] = {"cols": [kx0, kx1], "white_row": wy, "gaps": gaps, "n_white": len(gaps) + 1, "blacks": blacks}
    print(f"\nkeys cols {kx0} .. {kx1}: {len(gaps) + 1} white keys (pitch {(kx1 - kx0) / (len(gaps) + 1):.2f}),"
          f" {len(blacks)} black")
    print("  gaps:", gaps)
    print("  blacks:", blacks)

    # the toggle block (the panel's dark box) and its tabs; the sliders (dark slots in the panel, outside the block)
    dk = (g < 60) & sg.__invert__()
    pan = dk[p0 + 2:p1 - 2, pc[0]:pc[-1]]
    cols = pan.mean(0)
    ends = runs(cols > 0.5, 5)                         # (the block's two dark ends, the tabs between them)
    blk = (ends[0][0], ends[-1][1])
    bx0, bx1 = pc[0] + blk[0], pc[0] + blk[1]
    brows = [y for y in range(p0, p1) if dk[y, bx0:bx0 + 6].mean() > 0.5 and dk[y, bx1 - 6:bx1].mean() > 0.5]
    by0, by1 = brows[0], brows[-1] + 1
    tm = (g[by0:by1, bx0:bx1] > 170).mean(0)
    tabs = [(bx0 + a, bx0 + b) for a, b in runs(tm > 0.4, 2)]
    trow = [y for y in range(by0, by1) if (g[y, tabs[0][0]:tabs[-1][1]] > 170).mean() > 0.4]
    face["toggles"] = {"block": [bx0, by0, bx1, by1], "tabs": tabs, "tab_rows": [trow[0], trow[-1] + 1],
                       "colour": colour(rgb, trow[0], trow[-1] + 1, tabs[0][0], tabs[0][1])}
    sliders = []                                       # (a slot: the panel's tallest dark column each side of it)
    for x0, x1 in ((pc[0] + 20, bx0 - 6), (bx1 + 6, pc[-1] - 20)):
        h = dk[p0:p1, x0:x1].sum(0)
        x = x0 + int(np.argmax(h))
        ys = np.nonzero(dk[p0:p1, x])[0]
        wide = [p0 + i for i in range(p1 - p0) if dk[p0 + i, x - 5:x + 6].sum() >= 5]
        cx = np.nonzero(dk[wide[0]:wide[-1] + 1, x - 6:x + 7].any(0))[0] if wide else [6, 6]
        sliders.append({"x": x, "rows": [p0 + int(ys[0]), p0 + int(ys[-1]) + 1],
                        "cap": [wide[0], wide[-1] + 1] if wide else None, "cap_cols": [x - 6 + int(cx[0]), x - 5 + int(cx[-1])]})
    face["sliders"] = sliders
    print(f"\ntoggle block {face['toggles']['block']}, tab rows {face['toggles']['tab_rows']},"
          f" colour {face['toggles']['colour']}, tabs {tabs}")
    for s in sliders:
        print(f"  slider at x {s['x']}: slot rows {s['rows']}, cap rows {s['cap']}, cols {s['cap_cols']}")

    # bright bits in the dark: the label plate on the strip, the buttons by the keys, the rail's buckles
    def blobs(y0, y1, x0, x1, thr=170, minw=2):
        b = g[y0:y1, x0:x1] > thr
        out = []
        for a, c in runs(b.any(0), minw):
            ys = np.nonzero(b[:, a:c].any(1))[0]
            out.append([x0 + a, y0 + int(ys[0]), x0 + c, y0 + int(ys[-1]) + 1])
        return out
    s0, s1 = bands["strip"]
    face["label"] = max(blobs(s0, s1 + 2, 560, 760), key=lambda b: b[2] - b[0])
    face["buttons"] = blobs(bands["keys"][0], bands["white"][1], kx1 + 3, 760)
    r0, r1 = bands["rail"]
    face["buckles"] = [b for b in blobs(r0 + 4, r1 - 4, kx0, kx1, 120, 3) if b[3] - b[1] >= 8]   # (chrome frames)
    print(f"\nlabel plate {face['label']}, colour {colour(rgb, face['label'][1], face['label'][3], face['label'][0], face['label'][2])}")
    print("buttons", face["buttons"])
    print("buckles", face["buckles"])

    # the legs: the mounts (the ink under the rail, by each end), each rod's line (x = a + b y) down to the floor
    mounts, rods = [], []
    for side, (x0, x1) in (("left", (230, 330)), ("right", (640, 740))):
        my = [y for y in range(bot + 1, bot + 30) if (g[y, x0:x1] < 120).sum() > 15]
        mx = np.nonzero((g[bot + 1:my[-1] + 1, x0:x1] < 120).any(0))[0] if my else []
        mounts.append({"side": side, "rows": [bot + 1, my[-1] + 1] if my else None,
                       "cols": [x0 + int(mx[0]), x0 + int(mx[-1]) + 1] if len(mx) else None})
        y0 = (my[-1] if my else bot) + 6
        seen = {}
        for y in range(y0, y0 + 120):
            for a, b in runs(g[y, x0 - 40:x1 + 20] < 215, 2):
                if b - a <= 9:
                    seen.setdefault(y, []).append(x0 - 40 + (a + b - 1) / 2)
        # track rods from the first row down: each the nearest centre to its line
        trk = [[(y0, x)] for x in seen.get(y0, [])]
        for y in range(y0 + 1, y0 + 120):
            for t in trk:
                c = [x for x in seen.get(y, []) if abs(x - t[-1][1]) < 2.5]
                if c:
                    t.append((y, min(c, key=lambda x: abs(x - t[-1][1]))))
        fits = []                                      # (a rod: tracked 100 rows or more, not one already found;
        for t in trk:                                  # under 100, the cables)
            if len(t) >= 100:
                ys, xs = np.array(t).T
                f = np.polyfit(ys, xs, 1)
                if all(abs(np.polyval(f, y0) - np.polyval(u, y0)) > 3 or abs(np.polyval(f, y0 + 100)
                                                                             - np.polyval(u, y0 + 100)) > 3 for u in fits):
                    fits.append(f)
                    t.append(None)
        for t in trk:
            if t[-1] is None:
                t.pop()
                ys, xs = np.array(t).T
                b, a = np.polyfit(ys, xs, 1)
                rods.append({"side": side, "a": float(a), "b": float(b), "x_at_mount": float(a + b * y0),
                             "rows": [int(ys[0]), int(ys[-1])], "shade": int(np.median([g[int(y), int(round(x))]
                                                                                         for y, x in t]))})
    face["mounts"], face["rods"] = mounts, rods
    face["axis"] = (face["case"]["left"][0][0] + face["case"]["right"][0][0]) / 2
    mid = [(a["cols"][0] + b["cols"][1]) / 2 for a, b in [mounts]]
    print(f"\nthe case's axis (its lid's ridge's middle) x {face['axis']:.1f}; the mounts' x {mid[0]:.1f}"
          f"; the case's widest {min(p[0] for p in L)} .. {max(p[0] for p in R)}")
    print("\nmounts", mounts)
    for r in rods:
        print(f"  {r['side']} rod: x = {r['a']:.1f} + {r['b']:.4f} y (rows {r['rows']}), shade {r['shade']}")

    if args.out:
        out = Path(args.out)
        out.mkdir(parents=True, exist_ok=True)
        ov = img.resize((W * 2, img.height * 2), Image.LANCZOS)
        d = ImageDraw.Draw(ov)
        for e in ("left", "right"):
            d.line([(x * 2, y * 2) for x, y in face["case"][e]], fill=(255, 0, 0))
        for k, (a, b, _) in face["bands"].items():
            d.line((300, a * 2, 800, a * 2), fill=(0, 200, 0))
        d.rectangle([v * 2 for v in face["toggles"]["block"]], outline=(255, 0, 255))
        for a, b in tabs:
            d.rectangle((a * 2, trow[0] * 2, b * 2, (trow[-1] + 1) * 2), outline=(0, 160, 255))
        for s in sliders:
            d.line((s["x"] * 2, s["rows"][0] * 2, s["x"] * 2, s["rows"][1] * 2), fill=(255, 0, 255))
        for x in gaps:
            d.line((x * 2, wy * 2 - 6, x * 2, wy * 2 + 6), fill=(255, 0, 0))
        for a, b in blacks:
            d.rectangle((a * 2, by * 2, b * 2, by * 2 + 6), outline=(0, 160, 255))
        for b in [face["label"]] + face["buttons"] + face["buckles"]:
            d.rectangle([v * 2 for v in b], outline=(255, 128, 0))
        for r in rods:
            d.line(((r["a"] + r["b"] * bot) * 2, bot * 2, (r["a"] + r["b"] * 600) * 2, 1200), fill=(255, 0, 0))
        ov.save(out / "overlay.png")
        (out / "face.json").write_text(json.dumps(face, indent=1, default=float))
        print(f"\nwrote {out / 'overlay.png'}, {out / 'face.json'}")


if __name__ == "__main__":
    main()
