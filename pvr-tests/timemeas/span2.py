#!/usr/bin/env python3
"""T7 (TM_SPAN2) tables: python3 pvr-tests/timemeas/span2.py <log> (REPORT.md "The setup unit (T7, 2026-12-10)").

planes v list d code (code = layout * 100 + twin * 2 + pass): the TSP's time for 1024 one-pixel triangles (layout 5,
quads of 1x1) or sprites (layout 8) against the twin; clocks a seen triangle = (difference + B) / 1024 / 2, B = 2069
counts (tables.txt 1, the background's time for a tile). share2 p i v code (code = L * 10 + pass): the slope over L
(8 .. 32) of the TSP end, clocks a tile line."""
import sys

B = 2069.0
V, T = {}, {}
for line in open(sys.argv[1], errors="replace"):
    f = line.split()
    if len(f) >= 3 and f[0] == "V":
        V[int(f[1])] = " ".join(f[2:])
    if len(f) >= 16 and f[0] == "T" and f[1] in ("planes", "share2") and f[6] == "W":
        T[(f[1],) + tuple(int(x) for x in f[2:6])] = int(f[9])        # the least TSP time, counts
LISTS = ((0, "opaque"), (2, "translucent"), (4, "punch through"))


def per_tri(v, li, d, lay):
    out = []
    for ps in (0, 1):
        s, t = T.get(("planes", v, li, d, lay * 100 + ps)), T.get(("planes", v, li, d, lay * 100 + 2 + ps))
        if s is None or t is None:
            return None, None
        out.append((s - t + B) / 1024 / 2)
    return sum(out) / 2, abs(out[0] - out[1])


for lay, ln in ((5, "1024 quads of 1x1 (one seen triangle each)"), (8, "1024 sprites of 1x1")):
    print(f"planes: clocks a seen triangle, {ln}; DCalcCtrl 0 / 1 and what 1 adds; passes within (worst)")
    print(f"   {'variant':36s}" + "".join(f"{n:>26s}" for _, n in LISTS))
    for v in sorted(V):
        cells, sp = [], 0
        for li, _ in LISTS:
            a, e0 = per_tri(v, li, 0, lay)
            b, e1 = per_tri(v, li, 1, lay)
            if a is None or b is None:
                cells.append(f"{'-':>26s}")
                continue
            sp = max(sp, e0, e1)
            cells.append(f"{a:8.2f} {b:8.2f} {b - a:+6.2f}  ")
        if any(c.strip() != "-" for c in cells):
            print(f" {v:2d} {V[v]:34s}" + "".join(cells) + f"  ({sp:.2f})")
    print()


def slope(p, i, v):
    ys = []
    for L in (8, 16, 24, 32):
        for ps in (0, 1):
            t = T.get(("share2", p, i, v, L * 10 + ps))
            if t is None:
                return None
            ys.append((L, t / 2.0 / 64))
    mx = sum(x for x, _ in ys) / len(ys)
    my = sum(y for _, y in ys) / len(ys)
    return sum((x - mx) * (y - my) for x, y in ys) / sum((x - mx) ** 2 for x, _ in ys)


print("share2: clocks a tile line (slope over L), pacing triangle p, injected sprite variant i (+100: DCalcCtrl 1)")
print("   v 2 - v 1: a setup a line taken out of a line paced by run starts; v 5 - v 1: the triangle changes alone;")
print("   v 2 - v 5: the setup a line on top of the changes")
for p, pn in ((0, "untextured"), (2, "565"), (4, "565 offset")):
    s1 = slope(p, 0, 1)
    if s1 is None:
        continue
    print(f" pacing {pn}: v 1 (32 runs of the triangle) {s1:6.2f} a line")
    for i in sorted({k[2] for k in T if k[0] == "share2" and k[1] == p and k[3] == 2}):
        s2, s5 = slope(p, i, 2), slope(p, i, 5)
        if s2 is None or s5 is None:
            continue
        nm = V.get(i % 100, str(i)) + (", DCalcCtrl 1" if i >= 100 else "")
        print(f"   {nm:44s} v2 {s2:6.2f}  v5 {s5:6.2f}   v2-v1 {s2 - s1:6.2f}  v5-v1 {s5 - s1:6.2f}  v2-v5 {s2 - s5:6.2f}")
