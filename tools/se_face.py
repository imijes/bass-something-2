#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
"""Measure the RE-201's front photo (Tone Tweakers' photo 1): its case and front panel, for ECHO HOME (app.c se_front,
se_case, shome_draw).

    python3 bs2/tools/se_face.py PHOTO [--out DIR]

The photo is taken at 800 px wide, app.c's SPX/SPY units. Prints: the case's outline (each row's left and right, the
cable cut off, cut to the fewest straight runs within half a pixel), its top (the lid seen from above: its back edge,
its front edge) and its front's foot, the feet, the knobs on its sides; the panel's parts (the aluminium name strip,
the jack strip, the knobs' white caps: centre and radius, the jacks, the lamps) and the colours of each. With --out,
also writes overlay.png (the measures drawn on the photo at 2x, to check them by eye) and face.json. The photo itself
is a reference and stays out of the repo.
"""
import argparse
import json
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw

W = 800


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


def blobs2d(mask):
    """4-connected blobs of a boolean array: [(ys, xs)]."""
    h, w = mask.shape
    seen = np.zeros(mask.shape, bool)
    out = []
    for sy, sx in zip(*np.nonzero(mask)):
        if seen[sy, sx]:
            continue
        seen[sy, sx] = True
        st, ys, xs = [(sy, sx)], [], []
        while st:
            y, x = st.pop()
            ys.append(y), xs.append(x)
            for ny, nx in ((y - 1, x), (y + 1, x), (y, x - 1), (y, x + 1)):
                if 0 <= ny < h and 0 <= nx < w and mask[ny, nx] and not seen[ny, nx]:
                    seen[ny, nx] = True
                    st.append((ny, nx))
        out.append((np.array(ys), np.array(xs)))
    return out


def colour(rgb, y0, y1, x0, x1):
    return [int(v) for v in np.median(rgb[y0:y1, x0:x1].reshape(-1, 3), 0)]


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("photo")
    ap.add_argument("--out", help="a directory for overlay.png and face.json")
    args = ap.parse_args()
    img = Image.open(args.photo).convert("RGB")
    img = img.resize((W, round(img.height * W / img.width)), Image.LANCZOS)
    rgb = np.asarray(img).astype(float)
    g = rgb.mean(2)
    face = {}
    print(f"photo at {img.width} x {img.height}")

    # the case: each row's ink, the run through the middle (the cable, off the left, a run of its own or cut at the
    # first gap: the outline is the case's run, wider than the cable's join)
    ink = g < 205
    rows = [y for y in range(60, img.height) if ink[y, 380:420].all()]
    top, bot = rows[0], rows[-1]
    L, R = [], []
    for y in range(top, bot + 1):
        r = runs(ink[y], 6)
        if r:
            L.append((r[0][0], y)), R.append((r[-1][1], y))
    # (the cable joins the left edge at a few rows: there the left steps out past its neighbours; take their median)
    lx = np.array([p[0] for p in L], float)
    med = np.array([np.median(lx[max(i - 15, 0):i + 16]) for i in range(len(lx))])
    L = [(int(med[i]) if lx[i] < med[i] - 4 else int(lx[i]), y) for i, (_, y) in enumerate(L)]
    face["case"] = {"top": top, "bottom": bot, "left": simplify(L, 0.6), "right": simplify(R, 0.6)}
    print(f"\ncase rows {top} .. {bot}")
    print("  left :", [(int(x), int(y)) for x, y in face["case"]["left"]])
    print("  right:", [(int(x), int(y)) for x, y in face["case"]["right"]])

    # the lid seen from above (lighter: lit from above) and the front's top edge: the middle's shade down from the top
    m = np.median(g[:, 300:500], 1)
    lid1 = top
    while m[lid1] > 140:
        lid1 += 1
    face["lid"] = {"rows": [top, lid1], "colour": colour(rgb, top + 3, lid1 - 3, 300, 500)}
    # the front's tolex: from the lid's edge to the panel's strip (the first bright row), and its foot
    strip = [y for y in range(lid1, bot) if m[y] > 185]
    s0 = strip[0]
    face["front"] = {"rows": [lid1, bot], "colour": colour(rgb, lid1 + 4, s0 - 2, 300, 500)}
    print(f"\nlid (the top, from above) rows {top} .. {lid1}, colour {face['lid']['colour']}")
    print(f"front tolex from row {lid1}, colour {face['front']['colour']}")

    # the panel: the name strip (the first bright rows), the jack strip (the last), their columns
    br = runs(m[lid1:bot] > 185, 3)
    ns, js = (lid1 + br[0][0], lid1 + br[0][1]), (lid1 + br[-1][0], lid1 + br[-1][1])
    def inside(y):                                     # (the case's columns at row y: off it, the white ground)
        r = runs(g[y] < 205, 6)
        return r[0][0] + 8, r[-1][1] - 8
    a, b = inside((ns[0] + ns[1]) // 2)
    cols = runs(g[(ns[0] + ns[1]) // 2, a:b] > 160, 4)
    nc = (a + cols[0][0], a + cols[-1][1])
    a, b = inside((js[0] + js[1]) // 2)
    cols = runs(g[(js[0] + js[1]) // 2, a:b] > 150, 4)
    jc = (a + cols[0][0], a + cols[-1][1])
    face["name_strip"] = {"rows": list(ns), "cols": list(nc), "colour": colour(rgb, ns[0], ns[1], nc[0], nc[1])}
    face["jack_strip"] = {"rows": list(js), "cols": list(jc), "colour": colour(rgb, js[0] + 2, js[1] - 2, 600, 640)}
    print(f"\nname strip rows {ns}, cols {nc}, colour {face['name_strip']['colour']}")
    print(f"jack strip rows {js}, cols {jc}, colour {face['jack_strip']['colour']}")

    # the tolex's shade on each face: the bezel's top (lit, rounded) over the strip, its sides by the panel, its foot
    # under the jacks; the panel's black and green
    face["tolex"] = {"bezel_top": colour(rgb, lid1 + 2, ns[0] - 2, 300, 500),
                     "side": colour(rgb, ns[1], js[0], nc[0] - 14, nc[0] - 4),
                     "foot": colour(rgb, js[1] + 4, bot - 18, 300, 500),
                     "under": colour(rgb, bot - 12, bot - 3, 300, 500)}
    print("tolex:", face["tolex"])
    # the outline made even: the axis (each row's middle, their median), the left and the right's mirror averaged
    rr = dict((y, x) for x, y in R)
    ll = dict((y, x) for x, y in L)
    axis = float(np.median([(ll[y] + rr[y]) / 2 for y in range(lid1, js[1]) if y in ll and y in rr]))
    E = [((ll[y] + 2 * axis - rr[y]) / 2, y) for y in range(lid1, bot + 1) if y in ll and y in rr]
    face["axis"], face["even"] = axis, simplify(E, 0.6)
    print(f"\nthe case's axis x {axis:.1f}; its left edge made even (the right its mirror), from the lid's front edge:")
    print("  ", [(round(x, 1), y) for x, y in face["even"]])
    print("  the lid's back edge row", top, "x", ll.get(top + 4), "..", rr.get(top + 4),
          "; its sides", [(x, y) for x, y in face["case"]["left"] if y < lid1], [(x, y) for x, y in face["case"]["right"] if y < lid1])

    # the knobs: their white caps (bright, round) on the panel between the strips; the lamps (red PEAK, pink power)
    pan = np.zeros(g.shape, bool)
    pan[ns[1] + 3:js[0] - 2, nc[0]:nc[1]] = True
    caps = []
    for ys, xs in blobs2d((g > 200) & pan):
        h, w = ys.max() - ys.min() + 1, xs.max() - xs.min() + 1
        if len(ys) >= 150 and 0.7 < h / w < 1.4:          # (under: the scales' ticks, the print)
            caps.append({"x": float(xs.mean()), "y": float(ys.mean()), "r": float(np.sqrt(len(ys) / np.pi))})
    caps.sort(key=lambda c: (round(c["y"] / 30), c["x"]))
    # each knob's chrome skirt round its cap (seen from above, the cap low in it): the rows up and down from the cap
    # while the metal (bright) still fills half the cap's width about its middle, the columns likewise at the
    # skirt's middle row
    met = (g > 100) & (rgb.max(2) - rgb.min(2) < 28)          # (the chrome: bright, not the green)
    for c in caps:
        cx, cy, r = c["x"], int(round(c["y"])), c["r"]
        x0, x1 = int(cx - 1.8 * r), int(cx + 1.8 * r) + 1
        full = lambda y: met[y, x0:x1].sum() >= 0.8 * r      # (a row of the knob: its metal across, not a tick)
        def reach(step):
            y, gap = cy, 0
            while gap <= 3 and abs(y - cy) < 2.0 * r and y + step < js[0] - 1:   # (not past the jack strip)
                y += step
                gap = 0 if full(y) else gap + 1
            return y - step * gap                    # (the last row of metal, the gap's rows back)
        t, b = reach(-1), reach(1)
        my = (t + b) // 2
        xs = np.nonzero(met[my, x0 - int(r):x1 + int(r)])[0]
        mid = int(cx) - (x0 - int(r))
        lo = hi = mid
        while lo > 0 and met[my, x0 - int(r) + lo - 3:x0 - int(r) + lo].any():
            lo -= 1
        while hi < x1 - x0 + 2 * int(r) and met[my, x0 - int(r) + hi + 1:x0 - int(r) + hi + 4].any():
            hi += 1
        c["skirt"] = {"y": (t + b) / 2, "x": x0 - int(r) + (lo + hi) / 2, "r": (b - t) / 2}
    face["caps"] = caps
    # one knob, one model: the ratio and the drop from the knobs whose skirts read clean (on the black: there the
    # skirt's metal alone is bright; on the green the print and the ticks join it), every knob's skirt from its cap
    ok = [c for c in caps if 0.6 < c["r"] / c["skirt"]["r"] < 0.7]
    ratio = float(np.mean([c["r"] / c["skirt"]["r"] for c in ok]))
    drop = float(np.mean([(c["y"] - c["skirt"]["y"]) / c["skirt"]["r"] for c in ok]))
    face["knob_model"] = {"cap_over_skirt": ratio, "drop": drop, "from": len(ok)}
    for c in caps:
        R = c["r"] / ratio
        c["knob"] = {"x": c["x"], "y": c["y"] - drop * R, "r": R}
    print("\nknobs: the cap's centre and radius; the skirt's (the knob's) centre and radius, the cap's drop in it:")
    for c in caps:
        k = c["skirt"]
        print(f"  cap ({c['x']:.1f}, {c['y']:.1f}) r {c['r']:.1f}; skirt ({k['x']:.1f}, {k['y']:.1f}) r {k['r']:.1f};"
              f" cap/skirt {c['r'] / k['r']:.2f}, drop {(c['y'] - k['y']) / k['r']:.2f} r")
    print(f"the knob (from the {len(ok)} clean): cap {ratio:.2f} of the skirt, {drop:.2f} r under its centre; so each"
          " knob's centre and radius (app.c's se_knob):")
    for c in caps:
        k = c["knob"]
        print(f"  ({k['x']:.0f}, {k['y']:.0f}) r {k['r']:.1f}")
    red = (rgb[..., 0] > 150) & (rgb[..., 1] < 110) & pan
    face["lamps"] = [{"x": float(xs.mean()), "y": float(ys.mean()), "n": len(ys),
                      "colour": [int(v) for v in rgb[ys, xs].mean(0)]} for ys, xs in blobs2d(red) if len(ys) >= 6]
    print("lamps (red, pink):", [(round(l["x"], 1), round(l["y"], 1), l["colour"]) for l in face["lamps"]])

    # the jacks: dark round holes on the jack strip
    jm = np.zeros(g.shape, bool)
    jm[js[0]:js[1], jc[0]:jc[1]] = True
    face["jacks"] = sorted([{"x": float(xs.mean()), "y": float(ys.mean()), "r": float(np.sqrt(len(ys) / np.pi))}
                            for ys, xs in blobs2d((g < 60) & jm) if len(ys) >= 8
                            and 0.6 < (np.ptp(ys) + 1) / (np.ptp(xs) + 1) < 1.6], key=lambda j: j["x"])
    print("jacks:", [(round(j["x"], 1), round(j["y"], 1), round(j["r"], 1)) for j in face["jacks"]])

    # the feet: the dark under the front's foot, each side; the side knobs: the outline's bumps past its line
    # the feet: under the front's foot (the middle's last row of ink), the ink each side down to the floor
    fy = max(y for y in range(js[1], bot + 1) if ink[y, 380:420].all())
    feet = []
    for x0, x1 in ((60, 400), (400, 740)):
        fr = [y for y in range(fy + 1, bot + 1) if ink[y, x0:x1].sum() >= 4]
        if fr:
            c = np.nonzero(ink[fr[0] + 2:fr[-1] + 1, x0:x1].any(0))[0]
            feet.append({"rows": [fr[0], fr[-1] + 1], "cols": [x0 + int(c[0]), x0 + int(c[-1]) + 1]})
    face["feet"], face["front_foot"] = feet, fy
    print(f"the front's foot row {fy}; feet:", feet)

    if args.out:
        out = Path(args.out)
        out.mkdir(parents=True, exist_ok=True)
        ov = img.resize((W * 2, img.height * 2), Image.LANCZOS)
        d = ImageDraw.Draw(ov)
        for e in ("left", "right"):
            d.line([(x * 2, y * 2) for x, y in face["case"][e]], fill=(255, 0, 0))
        d.line((0, lid1 * 2, W * 2, lid1 * 2), fill=(0, 200, 0))
        for a in (ns, js):
            d.line((0, a[0] * 2, W * 2, a[0] * 2), fill=(0, 160, 255)), d.line((0, a[1] * 2, W * 2, a[1] * 2), fill=(0, 160, 255))
        for c in caps + face["jacks"]:
            d.ellipse(((c["x"] - c["r"]) * 2, (c["y"] - c["r"]) * 2, (c["x"] + c["r"]) * 2, (c["y"] + c["r"]) * 2),
                      outline=(255, 0, 255))
        for f in feet:
            d.rectangle((f["cols"][0] * 2, f["rows"][0] * 2, f["cols"][1] * 2, f["rows"][1] * 2), outline=(255, 128, 0))
        ov.save(out / "overlay.png")
        (out / "face.json").write_text(json.dumps(face, indent=1, default=float))
        print(f"\nwrote {out / 'overlay.png'}, {out / 'face.json'}")


if __name__ == "__main__":
    main()
