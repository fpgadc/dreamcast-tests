#!/usr/bin/env python3
"""T6 (TM_SETUPK2): the store of set-up primitives, read with the palette clock (REPORT.md "The store of set-up
primitives (T6, 2026-12-10)").

    python3 pvr-tests/timemeas/t6.py <log> [scene ...]        per scene: clocks a run by kind, the lines' hit patterns
    python3 pvr-tests/timemeas/t6.py --fit <log> [<log> ...]   replacement policies and sizes against every run
    python3 pvr-tests/timemeas/t6.py --check <log>             an own-colour build's readback against tags() (geometry)

With SPAN_SORT_CFG 0 a line's runs are shaded in raster order (README "spansortcfg"), so the clock between the first
pixels of two runs on a line is the second run's cost: a hit in the store, a miss (set up again) or a first miss (the
parameters fetched too). The clock is in palette writes; clocks a write = counts / 2 / writes of the scene."""
import os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import order

PER = [4, 6, 8, 10, 11, 12, 13, 14, 15, 16, 17, 18, 20, 24]
HC = [1, 2, 4, 6, 8, 10, 11, 12, 13, 14, 15, 16, 20, 24]
PIN = [8, 12, 14, 16]
TWO = [4, 8, 12]
BG = -1


def load(path):
    S, cur = {}, None
    for line in open(path, errors="replace"):
        p = line.split()
        if not p:
            continue
        if p[0] == "O" and len(p) >= 4:
            cur = int(p[2])
            S[cur] = {"writes": int(p[5]) if len(p) > 7 else 0, "counts": int(p[7]) if len(p) > 7 else 0, "tiles": {}}
        elif p[0] == "R" and cur is not None and len(p) >= 35:
            S[cur]["tiles"].setdefault(int(p[1]), [None] * 32)[int(p[2])] = [int(x, 16) for x in p[3:35]]
    return S


def tags(k, tile=0):
    """The primitive (main.c's n of rect(), or a unique number) each pixel of scene k shows."""
    g = lambda f: [[f(x, y) for x in range(32)] for y in range(32)]
    if k < 50:
        return order.tags(k, tile)
    if 50 <= k < 64 or 90 <= k < 94:
        q = PER[k - 50] if k < 64 else PIN[k - 90]
        return g(lambda x, y: x if x < q else q)
    if 110 <= k < 113:
        q = TWO[k - 110]
        return g(lambda x, y: x if x < q else q)
    if k in (122, 124):     # quads: strips of two triangles, (n, 0) the first (v0 v1 v2), (n, 1) the second
        def tri(n, x0, y0, w, h, x, y):
            return (n, 0 if (x + 0.5 - x0) / w + (y + 0.5 - y0) / h < 1 else 1)
        return g(lambda x, y: tri(0, 0, 0, 1, 32, x, y) if x == 0 else
                 tri(2 + y * 8 + (x - 1), x, y, 1, 1, x, y) if x <= 8 else tri(1, 9, 0, 23, 32, x, y))
    if 70 <= k < 84 or 120 <= k < 125:
        kk = HC[k - 70] if k < 84 else 8
        return g(lambda x, y: 0 if x == 0 else 2 + y * kk + (x - 1) if x <= kk else 1)
    if k == 128:
        return g(lambda x, y: (32 * y + x, 1))
    if k in (100, 101, 125, 126, 127):
        if k == 100:
            return g(lambda x, y: x)
        return g(lambda x, y: 32 * y + x)
    if k == 102:
        return g(lambda x, y: min(x, 16))
    return None


def runs(k, tile=0):
    """(primitive, line, first x, pixels) in raster order"""
    t, out = tags(k, tile), []
    for y in range(32):
        x = 0
        while x < 32:
            e = x
            while e < 32 and t[y][e] == t[y][x]:
                e += 1
            out.append((t[y][x], y, x, e - x))
            x = e
    return out


def check(path):
    S = load(path)
    bad = 0
    for k in sorted(S):
        for tile, rows in sorted(S[k]["tiles"].items()):
            t = tags(k, tile)
            if t is None:
                print(f"scene {k}: no tags"); bad += 1; continue
            m, mi, ok = {}, {}, True
            for y in range(32):
                for x in range(32):
                    v = rows[y][x]
                    n = ((v >> 16) & 255) | (((v >> 8) & 255) << 8) if (v & 0xff) == 0x80 else BG
                    a = t[y][x]
                    if m.setdefault(a, n) != n or mi.setdefault(n, a) != a:
                        ok = False
            print(f"scene {k:3d} tile {tile}: {'ok' if ok else 'DIFFERENT'} ({len(m)} primitives)")
            bad += not ok
    return bad


def run_times(S, k, tile=0):
    """[(prim, y, x0, n, clock of the first pixel)] and clocks a write"""
    sc = S[k]
    cpw = sc["counts"] / 2.0 / sc["writes"] if sc["writes"] else 1.0
    rows = sc["tiles"][tile]
    return [(p, y, x0, n, rows[y][x0]) for (p, y, x0, n) in runs(k, tile)], cpw


def simulate(rs, K, policy, pinned=0):
    """kinds of the runs (in raster order): 'h' hit, 'm' miss, 'f' first miss. policy: lru, fifo, mru-keep
    (fill replaces the most recently filled), lfu ... pinned: the last runs' primitives that cannot be replaced"""
    store, seen, out, fill_t, use_t, t = [], set(), [], {}, {}, 0
    hist = []
    for (p, y, x0, n, *_) in rs:
        t += 1
        if p in store:
            out.append("h"); use_t[p] = t
        else:
            out.append("f" if p not in seen else "m")
            seen.add(p)
            if len(store) >= K:
                keep = set(hist[-pinned:]) if pinned else set()
                cand = [e for e in store if e not in keep] or store
                if policy == "lru":
                    v = min(cand, key=lambda e: use_t[e])
                elif policy == "fifo":
                    v = min(cand, key=lambda e: fill_t[e])
                elif policy == "mrf":
                    v = max(cand, key=lambda e: fill_t[e])
                elif policy == "mru":
                    v = max(cand, key=lambda e: use_t[e])
                store.remove(v)
            store.append(p); fill_t[p] = t; use_t[p] = t
        hist.append(p)
    return out


def deltas(rs, cpw):
    """the clocks of each run after the first on its line (first pixel to first pixel); None for a line's first run"""
    d = []
    for i, r in enumerate(rs):
        if i == 0 or rs[i - 1][1] != r[1]:
            d.append(None)
        else:
            d.append((r[4] - rs[i - 1][4]) * cpw)
    return d


def report(S, ks):
    for k in ks:
        if k not in S or tags(k) is None:
            continue
        for tile in sorted(S[k]["tiles"]):
            rs, cpw = run_times(S, k, tile)
            d = deltas(rs, cpw)
            tot = S[k]["counts"] / 2.0
            # clocks a run by the line's position and what the run is (first time its primitive shows, or again)
            seen, by = set(), {"first": [], "again": []}
            for r, dd in zip(rs, d):
                kind = "again" if r[0] in seen else "first"
                seen.add(r[0])
                if dd is not None:
                    by[kind].append(dd)
            f = lambda v: f"{sum(v) / len(v):6.1f} ({len(v)})" if v else "    -"
            print(f"scene {k:3d} tile {tile}: {tot:8.0f} clk, {cpw:5.2f} clk a write; a run's clocks: new primitive {f(by['first'])}"
                  f"  primitive seen before {f(by['again'])}")
            # the pattern of each line: clocks of each run (rounded), lines 0-3 and 28-31
            for y in list(range(4)) + list(range(28, 32)):
                ln = [(r, dd) for r, dd in zip(rs, d) if r[1] == y]
                print(f"   y{y:2d} " + " ".join("  ." if dd is None else f"{dd:3.0f}" for r, dd in ln))


def fit(paths):
    import itertools
    pts = []
    for path in paths:
        S = load(path)
        for k in sorted(S):
            if tags(k) is None or k in (101, 125, 126, 127, 128, 18, 21, 11):
                continue
            for tile in sorted(S[k]["tiles"]):
                rs, cpw = run_times(S, k, tile)
                pts.append((path, k, tile, rs, deltas(rs, cpw)))
    for policy in ("lru", "fifo", "mrf", "mru"):
        for pinned in (0, 2, 4):
            for K in range(8, 25):
                hs, ms, fs = [], [], []
                for (path, k, tile, rs, d) in pts:
                    kinds = simulate(rs, K, policy, pinned)
                    for kd, dd in zip(kinds, d):
                        if dd is None:
                            continue
                        {"h": hs, "m": ms, "f": fs}[kd].append(dd)
                mean = lambda v: sum(v) / len(v) if v else 0
                err = sum((x - mean(v)) ** 2 for v in (hs, ms, fs) for x in v)
                n = len(hs) + len(ms) + len(fs)
                print(f"{policy:5s} pinned {pinned} K {K:2d}: rms {(err / n) ** 0.5:6.2f}  hit {mean(hs):5.1f} ({len(hs)})"
                      f"  miss {mean(ms):5.1f} ({len(ms)})  first {mean(fs):5.1f} ({len(fs)})")


def table(off, on):
    """the tables of tables.txt 28: the SPAN_SORT_CFG 0 log and the default (0x101) one"""
    A, B = load(off), load(on)
    clk = lambda S, k: S[k]["counts"] / 2.0
    cpw = lambda S, k: S[k]["counts"] / 2.0 / S[k]["writes"]

    def line(S, k):     # clocks a line in raster order: first pixel of line y + 1 less line y's, lines 2 .. 30
        r = S[k]["tiles"][0]
        v = [(r[y + 1][0] - r[y][0]) * cpw(S, k) for y in range(2, 30)]
        return sum(v) / len(v)
    print("28a. Period scenes 50-63 (q columns 1x32 and one sprite over the rest: q + 1 primitives a line, the same each line).")
    print("     Sort off: clocks a line (raster order), and a column more costs (line - previous) / columns added + 1 (the")
    print("     sprite's pixel it replaces). Sorted: the render's clocks, per column added and line.")
    prev = None
    for i, q in enumerate(PER):
        k = 50 + i
        l = line(A, k)
        d = f"{(l - prev[1]) / (q - prev[0]) + 1:6.1f}" if prev else "     -"
        ds = f"{(clk(B, k) - clk(B, k - 1)) / (q - prev[0]) / 32:5.1f}" if prev else "    -"
        print(f"     q {q:2d} ({q + 1:2d} a line): off {clk(A, k):7.0f} clk, {l:7.1f} a line, a column {d}    sorted {clk(B, k):6.0f}, a column a line {ds}")
        prev = (q, l)
    print("28b. Hot and cold 70-83 (H 1x32 at x 0, k new sprites 1x1 a line, W over the rest), sort off: clocks a line, a new")
    print("     primitive (line - previous) / k added, and how many of line y's new primitives are shaded after H(y + 1) and W(y)")
    prev = None
    for i, kk in enumerate(HC):
        k = 70 + i
        r = A[k]["tiles"][0]
        l = line(A, k)
        ovh = sum(sum(1 for x in range(1, kk + 1) if r[y][x] > r[y + 1][0]) for y in range(4, 31)) / 27
        ovw = sum(sum(1 for x in range(1, kk + 1) if r[y][x] > r[y][kk + 1]) for y in range(4, 31)) / 27
        d = f"{(l - prev[1]) / (kk - prev[0]) + 1:6.1f}" if prev else "     -"
        print(f"     k {kk:2d}: off {clk(A, k):7.0f} clk, {l:7.1f} a line, a new one {d}; after H(y+1) {ovh:5.1f}, after W(y) {ovw:5.1f}"
              f"    sorted {clk(B, k):6.0f}")
        prev = (kk, l)
    print("28c. One new primitive a pixel (scene 7 and 125-128), sort off / sorted: clocks a line, and the clocks before the")
    print("     tile's first pixel is shaded (first pixel's clock)")
    for k, nm in ((7, "sprites, decal"), (125, "sprites, modulate"), (126, "sprites, offset colour (alpha only)"),
                  (127, "sprites, DCalcCtrl 1"), (128, "quads (strips of two triangles)")):
        r = A[k]["tiles"][0]
        print(f"     {nm:38s} {line(A, k):7.1f} a line ({line(A, k) / 32:5.2f} a primitive), start {min(min(x) for x in r) * cpw(A, k):6.0f};"
              f" render {clk(A, k):6.0f} / {clk(B, k):6.0f}")
    print("28d. Other scenes, render clocks sort off / sorted:")
    for k, nm in ((3, "32 columns 1x32"), (13, "16 columns and a sprite"), (100, "punch through: 32 columns 1x32"),
                  (101, "punch through: 1024 sprites 1x1"), (102, "punch through: 16 columns and a sprite"),
                  (110, "two tiles, 4 columns 1x64 and a sprite"), (111, "two tiles, 8 columns"), (112, "two tiles, 12 columns"),
                  (90, "52 with W 8 texels a pixel"), (91, "55 with W 8 texels a pixel"), (92, "57 with W 8 texels a pixel"),
                  (93, "59 with W 8 texels a pixel"), (120, "74 modulate"), (121, "74 offset colour"), (122, "74 as quads"),
                  (123, "74 DCalcCtrl 1"), (124, "74 quads with offset colour")):
        print(f"     {k:3d} {nm:42s} {clk(A, k):7.0f} / {clk(B, k):7.0f}")


if __name__ == "__main__":
    a = sys.argv[1:]
    if a and a[0] == "--table":
        table(a[1], a[2])
        sys.exit(0)
    if a and a[0] == "--check":
        sys.exit(1 if check(a[1]) else 0)
    if a and a[0] == "--fit":
        fit(a[1:])
        sys.exit(0)
    S = load(a[0])
    report(S, [int(x) for x in a[1:]] or sorted(S))
