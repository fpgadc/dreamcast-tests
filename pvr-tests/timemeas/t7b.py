#!/usr/bin/env python3
"""T7b (TM_T7B) tables: python3 pvr-tests/timemeas/t7b.py <log> (REPORT.md "T7b: where the opaque per-class cost lives").

planes2 v list d code (code = cfg * 1000 + layout * 100 + twin * 2 + pass): T7's planes with cfg 0 SPAN_SORT_CFG 0x101, 1
0x10101 (TSP cache bypassed), 2 0x101 and the polygons' CacheBypass bit; clocks a seen triangle = (difference + B) / 1024 / 2,
B = 2069 counts (the background's time for a tile, as span2.py).
trk v mode (d + 10 K) code (code = sprite * 10000 + (n == 1024) * 1000 + twin * 2 + pass): n one-pixel objects, each
followed by K quads that never pass; mode 0 opaque, 1 translucent pre-sorted, 2 translucent sorted per pixel. Clocks a
seen object = (difference + B n / 1024) / n / 2 (the background's part of the n pixels the objects cover); the twin's
ISP and TSP times show what the K quads cost."""
import sys

B = 2069.0
V, T, I = {}, {}, {}
for line in open(sys.argv[1], errors="replace"):
    f = line.split()
    if len(f) >= 3 and f[0] == "V":
        V[int(f[1])] = " ".join(f[2:])
    if len(f) >= 13 and f[0] == "T" and f[1] in ("planes2", "trk") and f[6] == "W":
        k = (f[1],) + tuple(int(x) for x in f[2:6])
        T[k] = int(f[9])                      # the least TSP time, counts
        I[k] = int(f[7])                      # the least ISP time, counts
LISTS = ((0, "opaque"), (2, "translucent"), (4, "punch through"))
CFGS = ((0, "0x101"), (1, "0x10101"), (2, "poly bit"))


def pair(kind, a, b, c, base, n, bb):
    out = []
    for ps in (0, 1):
        s, t = T.get((kind, a, b, c, base + ps)), T.get((kind, a, b, c, base + 2 + ps))
        if s is None or t is None:
            return None, None
        out.append((s - t + bb) / n / 2)
    return sum(out) / 2, abs(out[0] - out[1])


for lay, ln in ((5, "1024 quads of 1x1"), (8, "1024 sprites of 1x1")):
    print(f"planes2: clocks a seen triangle, {ln}; SPAN_SORT_CFG 0x101 / 0x10101 / 0x101 with the CacheBypass bit;"
          " DCalcCtrl 0 then 1; passes within (worst)")
    for li, lname in LISTS:
        print(f"  {lname}")
        for v in sorted(V):
            row, sp = [], 0
            for d in (0, 1):
                for cf, _ in CFGS:
                    a, e = pair("planes2", v, li, d, cf * 1000 + lay * 100, 1024, B)
                    if a is None:
                        break
                    sp = max(sp, e)
                    row.append(a)
            if len(row) == 6:
                print(f"   {v} {V[v]:32s} d0 {row[0]:7.2f} {row[1]:7.2f} {row[2]:7.2f}   d1 {row[3]:7.2f} {row[4]:7.2f}"
                      f" {row[5]:7.2f}   ({sp:.2f})")
    print()

MODES = ((0, "opaque"), (1, "translucent pre-sorted"), (2, "translucent sorted per pixel"))
for sp, sn in ((0, "quads"), (1, "sprites")):
    print(f"trk, one-pixel {sn}: clocks a seen object, by K quads that never pass after each (n 1024), and n 256 (K 0);"
          " DCalcCtrl 0 / 1")
    for mode, mn in MODES:
        print(f"  {mn}")
        for v in sorted(V):
            if v > 2:
                continue
            cells = []
            for d in (0, 1):
                parts = []
                for K in ((0, 1, 2, 4) if mode < 2 else (0,)):
                    a, _ = pair("trk", v, mode, d + 10 * K, sp * 10000 + 1000, 1024, B)
                    parts.append("    -" if a is None else f"{a:6.2f}")
                a, _ = pair("trk", v, mode, d, sp * 10000, 256, B / 4)
                parts.append("    -" if a is None else f"{a:6.2f}")
                cells.append(" ".join(parts))
            print(f"   {v} {V[v]:24s} K " + ("0 1 2 4" if mode < 2 else "0") + ", n256:  d0 " + cells[0] + "   d1 " + cells[1])
    print()

print("trk twins: the K quads' cost, clocks a quad over 1024 (ISP bit, TSP bit of the twin, (K) - (0)), DCalcCtrl 0")
for sp, sn in ((0, "quads"), (1, "sprites")):
    for mode, mn in MODES[:2]:
        for v in (0, 2):
            r = []
            for K in (1, 2, 4):
                k0 = ("trk", v, mode, 0, sp * 10000 + 1000 + 2)
                kk = ("trk", v, mode, 10 * K, sp * 10000 + 1000 + 2)
                if k0 in I and kk in I:
                    r.append(f"K{K}: isp {(I[kk] - I[k0]) / 1024 / K / 2:5.2f} tsp {(T[kk] - T[k0]) / 1024 / K / 2:5.2f}")
            print(f"   {sn:7s} {mn:24s} {V[v]:20s} " + "  ".join(r))
print()
print("trk: the ISP bit and the TSP bit in clocks (n 1024, K 0, DCalcCtrl 0, pass 0): scene / twin")
for sp, sn in ((0, "quads"), (1, "sprites")):
    for mode, mn in MODES:
        for v in (0, 1, 2):
            s, t = ("trk", v, mode, 0, sp * 10000 + 1000), ("trk", v, mode, 0, sp * 10000 + 1002)
            if s in T and t in T:
                print(f"   {sn:7s} {mn:28s} {V[v]:20s} isp {I[s] / 2:8.0f} / {I[t] / 2:8.0f}   tsp {T[s] / 2:8.0f} / {T[t] / 2:8.0f}")
