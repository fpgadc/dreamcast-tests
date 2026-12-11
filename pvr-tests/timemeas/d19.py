#!/usr/bin/env python3
"""D19 (TM_D19, 2026-12-11): the console probe of polly2-rtl docs/PLAN.md D19 (c) (main.c "D19").

    python3 pvr-tests/timemeas/d19.py <log> [<log> ...]          the tables, one column a log (console, refsw3-offline,
                                                                p2-offline through tm_log.py: the same format); a log
                                                                given as a+b+...: one run's slices read as one log
    python3 pvr-tests/timemeas/d19.py --check <own-colour log>   the geometry: an emission of tm-d19c (TM_D19_OWN) through
                                                                refsw3-offline, every scene's pixels against scene()
    python3 pvr-tests/timemeas/d19.py --t6 <T6 sort-off log>     the counters of table H applied to T6's sort-off scenes
                                                                (period 50-63, hot / cold 70-83): the validation of the
                                                                re-use miss counter (0 wherever T6 has no misses)

Tables:
  A  the look-ahead (d19a): per configuration, block and burst, (1) the DCalcCtrl estimator: sprites set up ahead =
     N - (DCalcCtrl 1 - 0) / 5 a tile, and its mean over N >= 16; (2) the plain-time estimator: the burst's clocks a
     sprite (DCalcCtrl 0) between successive N, the slopes over N 8 .. 12 (sprites set up ahead: a few clocks) and
     N >= 20 (paying: about 40), and the knee where the two lines cross (table 23's "the first 12 or 13 cost a few
     clocks each"). The two disagree where the +5 hides behind run work (u 1, b 3).
  S  the sprite table / dcalcs cells (d19s): clocks a sprite (scene - twin + 1035) / sprites and DCalcCtrl 1's addition
     by SPAN_SORT_CFG; with the cuts (m 3) the twin's background is cut too, so the cells are read as the change against
     m 0 less the change of 1x1 (whose runs the cuts do not change), next to the runs a sprite and what SP-pitch and
     SP-burst predict.
  H  palette clock scenes, families 1, 2, 3 and 5: per scene the LINE TIME (lines 2 .. 30, from each line's earliest
     first-use run) and the RE-USE MISSES A LINE it implies: 0 when the line is no longer than its runs make it (32 +
     12 a run, + 24), else (line - 48 x first-use runs a line) / 48 (a miss of the palette format is 48.0 clocks, T6);
     a primitive's first run in the tile is a first-use run (a miss in every hypothesis), every other run a re-use;
     'passed' = raster-earlier first-use runs a re-used run is shaded before (sort off; with 0x101 / 0x10101 against
     order.py's window-96 model, which was not checked on these scenes: model-relative). Family 3: M's line f + g,
     its span less 7 x 48 over 48 (0 hit, 1 miss) and the same on the lines after it (the control).
  F  family 6 (the store's replacement, review 3): six structures (s, c, stagger), each a k-calibration series and
     matched layouts (W H first) and probes (new ones first), differing only in k or only in the order; per hypothesis,
     one of its prediction vectors (d19_fam6.json, from polly2-rtl agents/mt4/d19/fam6_search.py --vectors: every scene
     under one setting) + a bias per structure + (k / 2) d / 48, d (a 1x2 first-use's clocks above 48) and the biases
     fitted; consistent when every scene's median reading is within 0.08 + its repeat spread; no thresholds.
     --f6-synth <hypothesis> <d> [noise]: the fit on synthetic readings.
  P  family 4 (pixels): what each line's reader W(y) read through the kept offset colour, decoded per line as a
     signed line offset and the setter's place: fine code 32 (y & 7) + i + 2 (offsets -4 .. +3, i), coarse 8 y + 2
     (any offset, no i); the pair fine / coarse of the same k combined; 'own', 'H', 'none' (the fog reader: blue 0)
     and '?' (not a legal value); the raw alpha of lines 2 .. 9; the calibration; the stuck alpha.
The palette clock: clocks a write = counts / 2 / writes (t6.py); a log from a simulator with no writes counted (0) has
its pixels in clocks already."""
import json as _json
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import order  # noqa: E402  (the span sorter's window model)

CFG_NAMES = {0: "0", 1: "0x101", 2: "0x10101"}
FAM_NAMES = {1: "hot / cold elsewhere", 2: "several hot ones", 3: "survival", 4: "pixels", 5: "line extent",
             6: "replacement", 7: "extent"}
MISS = 48.0            # a miss of the palette format (T6)
RUN = 12.0             # a run's clocks on a line bound by its runs (T6: 193 for 16 hits a line), and 32 pixels


def load(path):
    T, D, O = {}, {}, {}
    cur, cur_rec = None, None
    # a log given as a + b + ... (part 2 run in slices, 2026-12-11): the slices read as one log
    lines = (ln for q in path.split("+") for ln in open(q, errors="replace"))
    for line in lines:
        p = line.split()
        if not p:
            continue
        if p[0] == "T" and len(p) >= 13 and p[6] == "W" and p[1] in ("d19a", "d19s"):
            k = (p[1],) + tuple(int(x) for x in p[2:6])
            v = tuple(int(x) for x in p[7:13])
            T[k] = v if k not in T else tuple(min(a, b) for a, b in zip(T[k], v))
        elif p[0] == "D" and len(p) >= 6:
            D[int(p[1])] = tuple(int(x) for x in p[2:6])
            cur = None              # (a simulator's split log repeats the D lines; R lines belong to the O line before)
        elif p[0] == "O" and len(p) >= 4 and p[1] == "d19":
            cur = int(p[2])
            rec = {"writes": int(p[5]) if len(p) > 7 else 0, "counts": int(p[7]) if len(p) > 7 else 0, "rows": [None] * 32}
            # review 3, P2: family 6 renders the same id several times (D19_F6_REPS); the first stays O[id], every one
            # (the first included) is kept in O[id]["reps"] for the repeat spread
            # (the rows list is shared: O[id]["rows"] is the first render's)
            if cur in O:
                O[cur]["reps"].append(rec)
            else:
                O[cur] = dict(rec, reps=[rec])
            cur_rec = rec
        elif p[0] == "R" and cur is not None and len(p) >= 35 and int(p[1]) == 0:
            cur_rec["rows"][int(p[2])] = [int(x, 16) for x in p[3:35]]
    # a log cut off mid-scene (run49: the console stopped printing in scene 24's rows): renders with rows missing are
    # dropped, and a scene with no complete render with them
    for i in list(O):
        reps = [r for r in O[i]["reps"] if None not in r["rows"]]
        if reps:
            O[i] = dict(reps[0], reps=reps)
        else:
            del O[i]
    return T, D, O


# ---- the geometry: main.c's palette clock scenes, primitive by primitive in the order they are sent ----
def fine(y, i):
    return 32 * (y & 7) + i + 2


def coarse(y):
    return 8 * y + 2


def scene(fam, a, kk, c):
    """[(kind, x, y, w, h, alpha, bbox lines below)] in the order sent (the last sent is seen: one depth, compare ALWAYS);
    kind C clock, S setter (offset alpha), R reader (a bump map without the offset bit: its alpha is the kept alpha), F
    reader (untextured, offset bit, vertex fog), A alpha 0x80, X stuck"""
    P = []
    add = lambda kind, x, y, w, h, al=0, ext=0: P.append((kind, x, y, w, h, al, ext))
    if fam == 1:
        hx = 0 if a in (0, 3) else kk // 2 if a == 1 else 31
        wx = 0 if a == 2 else 1 if a == 3 else kk + 1
        nx = 31 - kk if a == 2 else 32 - kk if a == 3 else 0 if a == 1 else 1
        add("C", hx, 0, 1, 32)
        add("C", wx, 0, 31 - kk, 32)
        for y in range(32):
            for k in range(kk):
                add("C", nx + k + (1 if a == 1 and k >= kk // 2 else 0), y, 1, 1)
            if y % c:
                add("C", hx, y, 1, 1)
    elif fam == 2:
        for k in range(a):
            add("C", k, 0, 1, 32)
        add("C", a + kk, 0, 32 - a - kk, 32)
        for y in range(32):
            for k in range(kk):
                add("C", a + k, y, 1, 1)
    elif fam == 7:
        # part 3: k columns 1 x h from line y0 (a = 100 y0 + h) at x 0 .. k - 1, W over the rest
        for k in range(kk):
            add("C", k, a // 100, 1, a % 100)
        add("C", kk, 0, 32 - kk, 32)
    elif fam == 3:
        add("C", 31, 0, 1, 32)
        add("C", 7, 0, 24, 32)
        for y in range(32):
            for k in range(7):
                add("C", k, y, 1, 1)
            if a <= y < a + kk:
                add("C", 31, y, 1, 1)
    elif fam == 5 and a <= 1:
        add("C", 0, 0, 1, 32)
        add("C", kk + 1, 0, 31 - kk, 32)
        for y in range(0, 32, 2 if a == 0 else 1):
            for k in range(kk):
                add("C", 1 + k, y, 1, 2 if a == 0 else 1, 0, a)
    elif fam == 5 and a == 3:
        add("C", 31, 0, 1, 32)
        add("C", kk, 0, 31 - kk, 32)
        for y in range(0, 32, 4):
            for k in range(kk):
                add("C", k, y, 1, 4)
    elif fam == 5:
        for k in range(kk):
            add("C", k, 0, 1, 16)
        for k in range(kk):
            add("C", k, 16, 1, 16)
        add("C", kk, 0, 32 - kk, 32)
    elif fam == 6:
        # replacement (review P2): a = 1000 o + 100 hh + s, kk = k new multi-line ones (1 x hh, a new set every hh
        # lines: in the store under NA), s one-line fillers a line (1x1: in the side buffer under NA; 17 or more at
        # the end of a line hold the next line's look-ups back until the line's H and W are issued), H a hot column
        # on every c-th line (a 1x1 over it on the others), W the rest; o the order along the line: 0 H f n W,
        # 1 W f n H, 2 f n W H, 3 n W H f, 4 n W H f with the new ones in two staggered sets (k / 2 of 1 x hh
        # starting on lines 0, hh, .. at the left, k / 2 starting on lines hh / 2, .. to their right); 5 / 6 the CONTROLS
        # of 3 / 4 (review 2, P2): the same primitives, runs and lines, W and H first on the line (W H n f), so the next
        # line's H and W are looked up (pinned) before its new ones need entries: no policy evicts them
        o, hh, s = a // 1000, (a // 100) % 10, a % 100
        ww = 32 - 1 - s - kk
        seg = {0: "HfnW", 1: "WfnH", 2: "fnWH", 3: "nWHf", 4: "nWHf", 5: "WHnf", 6: "WHnf"}[o]
        x, at = 0, {}
        for ch in seg:
            at[ch] = x
            x += {"H": 1, "f": s, "n": kk, "W": ww}[ch]
        add("C", at["H"], 0, 1, 32)
        add("C", at["W"], 0, ww, 32)
        for y in range(32):
            if o in (4, 6):
                for k in range(kk):
                    y0 = 0 if k < kk // 2 else hh // 2
                    if y >= y0 and (y - y0) % hh == 0:
                        add("C", at["n"] + k, y, 1, min(hh, 32 - y))
                    elif y == 0 and y0:
                        add("C", at["n"] + k, 0, 1, y0)
            elif y % hh == 0:
                for k in range(kk):
                    add("C", at["n"] + k, y, 1, min(hh, 32 - y))
            for k in range(s):
                add("C", at["f"] + k, y, 1, 1)
            if y % c:
                add("C", at["H"], y, 1, 1)
    elif fam == 4 and a in (0, 1, 5, 7, 8):
        cs = a in (7, 8)
        add("S" if a == 1 else "C", 0, 0, 1, 32, 63)
        add("F" if a in (5, 8) else "R", kk + 1, 0, 31 - kk, 32, 255)
        for y in range(32):
            for k in range(kk):
                add("S", 1 + k, y, 1, 1, coarse(y) if cs else fine(y, k))
    elif fam == 4 and a in (2, 6):
        for y in range(32):
            add("S", 0, y, 1, 1, coarse(y))
            add("F" if a == 6 else "R", 1, y, 31, 1, 255)
    elif fam == 4:
        add("A", 0, 0, 1, 32)
        add("A", kk + 1, 0, 31 - kk, 32)
        for y in range(32):
            for k in range(kk):
                add("X" if a in (3, 9) and y == 16 and k == kk - 1 else "C", 1 + k, y, 1, 1)
    return P


def tags(P):
    g = [[-1] * 32 for _ in range(32)]
    for n, pr in enumerate(P):
        kind, x, y, w, h = pr[:5]
        for yy in range(y, y + h):
            for xx in range(x, x + w):
                g[yy][xx] = n
    return g


def runs(g):
    """(prim, line, first x, pixels) in raster order"""
    out = []
    for y in range(32):
        x = 0
        while x < 32:
            e = x
            while e < 32 and g[y][e] == g[y][x]:
                e += 1
            out.append((g[y][x], y, x, e - x))
            x = e
    return out


def hot_prims(P, g):
    """primitives with runs on more than one line"""
    lines = {}
    for y in range(32):
        for x in range(32):
            lines.setdefault(g[y][x], set()).add(y)
    return {n for n, ls in lines.items() if len(ls) > 1}


def first_use(rs):
    """per run: True if it is its primitive's first run in the tile"""
    seen, out = set(), []
    for r in rs:
        out.append(r[0] not in seen)
        seen.add(r[0])
    return out


def clocks(sc):
    """clocks a palette write (1 when the log counts no writes: a simulator's pixels hold clocks)"""
    return sc["counts"] / 2.0 / sc["writes"] if sc["writes"] else 1.0


def model_order(rs, cfg):
    """the runs in the order the sorter emits them: raster order with SPAN_SORT_CFG 0 (cfg 0), the window of 96
    (order.py) with 0x101 / 0x10101; {run index: place}"""
    if cfg == 0:
        return {i: i for i in range(len(rs))}
    at = {r: i for i, r in enumerate(rs)}
    return {at[r]: j for j, r in enumerate(order.sort_runs(list(rs), order.WINDOW)[0])}


def line_times(rs, clk, fu):
    """per line: the clock of its earliest first-use run (the setups are issued in order), or of its earliest run"""
    t = []
    for y in range(32):
        c1 = [clk[i] for i, r in enumerate(rs) if r[1] == y and fu[i] and clk[i] is not None]
        c2 = [clk[i] for i, r in enumerate(rs) if r[1] == y and clk[i] is not None]
        t.append(min(c1) if c1 else min(c2) if c2 else None)
    return t


def reuse_misses(line, n_first, n_runs):
    """re-use misses a line from its time: 0 when the line is as long as its runs make it, else what is left over the
    first-use runs' misses, in misses"""
    if line <= 32 + RUN * n_runs + 24:
        return 0.0
    return (line - MISS * n_first) / MISS


def rows_from_shade(rs, shade):
    """a model's shade clock a run as the palette clock's pixels (each pixel of a run one clock after the one before),
    so that a model's prediction is read by the same counters as a console log (cpw 1)"""
    rows = [[0] * 32 for _ in range(32)]
    for i, (n, y, x, w) in enumerate(rs):
        for d in range(w):
            rows[y][x + d] = shade[i] + d
    return rows


def h_stats(rs, rows, cpw, cfg, lo=2, hi=30):
    """(line clocks, first-use runs a line, runs a line, re-use misses a line, passed by re-used primitive, t)"""
    clk = [rows[y][x] for (n, y, x, w) in rs]
    fu = first_use(rs)
    t = line_times(rs, clk, fu)
    line = (t[hi] - t[lo]) * cpw / (hi - lo) if t[hi] is not None and t[lo] is not None else float("nan")
    nf = sum(1 for i, r in enumerate(rs) if fu[i] and lo <= r[1] < hi) / (hi - lo)
    nr = sum(1 for r in rs if lo <= r[1] < hi) / (hi - lo)
    pos = model_order(rs, cfg)
    passed = {}
    for i, (n, y, x, w) in enumerate(rs):
        if fu[i] or not (lo <= y <= hi):
            continue
        passed.setdefault(n, []).append(sum(1 for j in range(len(rs)) if fu[j] and pos[j] < pos[i] and clk[j] > clk[i]))
    return line, nf, nr, reuse_misses(line, nf, nr), passed, t, clk


def two_lines(t, cpw, y):
    """family 3: the spans of lines y and y + 1 less 7 misses each, in misses (a miss of M lands in one of them)"""
    if any(t[v] is None for v in (y, y + 2)):
        return float("nan")
    return ((t[y + 2] - t[y]) * cpw - 14 * MISS) / MISS


def fmt_scene(fam, a, kk, c):
    if fam == 1:
        return f"pos {a} k {kk:2d} per {c}"
    if fam == 2:
        return f"h {a} k {kk:2d}"
    if fam == 3:
        return f"f {a:2d} g {kk}"
    if fam == 5:
        return f"{['1x2 new', 'bbox+1 new', 'cols 1x16', 'cols 1x4, W H last'][a]} k {kk:2d}"
    if fam == 7:
        return f"1x{a % 100} from {a // 100:2d} k {kk:2d}"
    if fam == 6:
        return f"{['HfnW', 'WfnH', 'fnWH', 'nWHf', 'nWHf-stag', 'WHnf', 'WHnf-stag'][a // 1000]} 1x{(a // 100) % 10} s {a % 100:2d} k {kk:2d} per {c}"
    return f"v {a} k {kk:2d}"


def lsq(pts):
    n = len(pts)
    if n < 2:
        return float("nan"), float("nan")
    mx = sum(p[0] for p in pts) / n
    my = sum(p[1] for p in pts) / n
    sxx = sum((p[0] - mx) ** 2 for p in pts)
    s = sum((p[0] - mx) * (p[1] - my) for p in pts) / sxx if sxx else float("nan")
    return s, my - s * mx


def line_starts(rs, rows):
    """per line: the clock of its earliest run"""
    t = [None] * 32
    for (n, y, x, w) in rs:
        c = rows[y][x]
        t[y] = c if t[y] is None else min(t[y], c)
    return t


def table_E(logs):
    print("E. Part 3, family 7 (sort off): k columns 1 x h from line y0, W over the rest. Clocks a line (in misses, 48) over the")
    print("   columns' re-use lines y0 + 1 .. y0 + h - 1 (line starts; lines 1 .. 31), against 'hit' = the runs' bound")
    print("   (32 + 12 (k + 1) + 24) / 48 and 'miss' = k (every column misses a line). kept = (miss - line) / (miss - hit),")
    print("   1 every column re-used without a miss, 0 none. E-BOTTOM: kept iff the column reaches the tile's last line (31).")
    ids = sorted({i for _, D, _ in logs for i, d in D.items() if d[0] == 7})
    for i in ids:
        row = []
        fam, a, kk, c = next(D[i] for _, D, _ in logs if i in D)
        y0, h = a // 100, a % 100
        for _, D, O in logs:
            if i not in O:
                row.append("-")
                continue
            rs = runs(tags(scene(fam, a, kk, c)))
            cpw = clocks(O[i])
            t = line_starts(rs, O[i]["rows"])
            lo, hi = max(1, y0 + 1), min(31, y0 + h - 1)
            if hi - lo < 1:
                row.append("(one re-use line)")
                continue
            line = (t[hi] - t[lo]) * cpw / (hi - lo) / MISS
            hit = (32 + RUN * (kk + 1) + 24) / MISS
            kept = (kk - line) / (kk - hit)
            row.append(f"lines {lo:2d}-{hi:2d}: {line:5.2f} misses a line (hit {hit:4.2f}, miss {kk}) kept {kept:5.2f}")
        pred = "kept" if y0 + h >= 32 else "miss"
        print(f"   {i:4d} {fmt_scene(fam, a, kk, c):20s} ends {y0 + h - 1:2d}  E-BOTTOM {pred:4s}  " + "  ||  ".join(row))


def table_A(logs):
    print("A. Look-ahead (d19a). cfg 0 0x101, 1 0x10101 (cache bypassed), 2 0 (sort off); block b 0 one 565 sprite 32x8 texels")
    print("   8 apart, 1 four 8x8, 2 eight 4x8, 3 untextured 32x8 cut into 31 runs a line (run-start paced); burst u 0 x 0 .. N-1")
    print("   of line 24, 1 even x of lines 24 / 25 (16 a line), 2 two lines, 3 line 0 of the next tile (block over 24-31), 4 1x2,")
    print("   6 1x2, N / 2 on lines 24-25 and N / 2 on 26-27 (the store knee at N 32: review 2, P4).")
    print("   dcalc: N - (DCalcCtrl 1 - 0) / 5 a tile ('mean' N >= 16); plain: clocks a sprite between successive N (DCalcCtrl 0),")
    print("   slopes N 8..12 / N >= 20, and the knee (sprites before the burst pays ~40 a sprite: set up ahead)")
    keys = sorted({(k[1], k[2]) for T, _, _ in logs for k in T if k[0] == "d19a"})
    for (ci, bu) in keys:
        Ns = sorted({k[3] for T, _, _ in logs for k in T if k[0] == "d19a" and k[1] == ci and k[2] == bu})
        print(f"   cfg {ci} b {bu // 10} u {bu % 10}:            N " + " ".join(f"{N:6d}" for N in Ns))
        for li, (T, _, _) in enumerate(logs):
            out, m, sl, pts, spr = [], [], [], [], []
            prev = None
            for N in Ns:
                v = [T.get(("d19a", ci, bu, N, d)) for d in (0, 1)]
                if None in v:
                    out.append("     -")
                    sl.append("     -")
                    prev = None
                    continue
                t0, t1 = v[0][2] / 2 / 64, v[1][2] / 2 / 64
                ah = N - (t1 - t0) / 5
                # review P6: the repeat spread in the log itself (TSP median - min of the REPS renders, clocks a tile,
                # the larger of DCalcCtrl 0 / 1), as sprites of the estimator (/ 5)
                spr.append(max(v[0][3] - v[0][2], v[1][3] - v[1][2]) / 2 / 64 / 5)
                out.append(f"{ah:6.1f}")
                if N >= 16:
                    m.append(ah)
                sl.append(f"{(t0 - prev[1]) / (N - prev[0]):6.1f}" if prev else "     .")
                prev = (N, t0)
                pts.append((N, t0))
            if not pts:
                continue
            mean = f"{sum(m) / len(m):6.2f}" if m else "     -"
            if len(m) >= 2:
                sd = (sum((x - sum(m) / len(m)) ** 2 for x in m) / (len(m) - 1)) ** 0.5
                mean += f" (sd over N {sd:4.2f}, error of the mean ~{sd / len(m) ** 0.5:4.2f})"
            c, ci0 = lsq([p for p in pts if p[0] <= 12])
            s, si0 = lsq([p for p in pts if p[0] >= 20])
            knee = (ci0 - si0) / (s - c) if s == s and c == c and s != c else float("nan")
            print(f"     log {li} dcalc ahead       " + " ".join(out) + f"   mean {mean}")
            ms = [x for x, N in zip(spr, [N for N in Ns if None not in [T.get(("d19a", ci, bu, N, d)) for d in (0, 1)]]) if N >= 16]
            print(f"           spread (sprites)   " + " ".join(f"{x:6.2f}" for x in spr) +
                  (f"   mean N>=16 {sum(ms) / len(ms):5.2f}: a mean of {len(ms)} points moves about"
                   f" {sum(ms) / len(ms) / max(1, len(ms)) ** 0.5:4.2f}" if ms else ""))
            print(f"           plain clk/sprite   " + " ".join(sl) + f"   slope {c:5.1f} / {s:5.1f}  knee {knee:5.1f}"
                  f"  tile(N {pts[0][0]}) {pts[0][1]:7.1f}")


SHAPES = [101, 104, 404, 208, 408, 108]


def sprite_runs(wh, cut):
    """runs a sprite of w x h covering the tile (x multiple of w), averaged; cut: the 1-pixel cuts at x 1, 5, .. 29"""
    w, h = wh // 100, wh % 100
    tot, n = 0, 0
    for x0 in range(0, 32, w):
        b = {x0, x0 + w}
        if cut:
            for c in range(1, 32, 4):
                for e in (c, c + 1):
                    if x0 < e < x0 + w:
                        b.add(e)
        tot += (len(b) - 1) * h
        n += 1
    return tot / n


def table_S(logs):
    print("S. Sprite cells (d19s): clocks a sprite (scene - twin + 1035) / sprites, DCalcCtrl 0, and what 1 adds;")
    print("   m 0 0x101, 1 0x10101, 2 0 (sort off), 3 0x101 with 8 cheap-shadow cuts (x 1, 5, .. 29: the twin's background cut")
    print("   too). 'cut' = (m3 - m0) - the same for 1x1 (the runs of 1x1 do not change); runs a sprite m0 -> m3; predictions:")
    print("   SP-pitch (run start's pitch, per run 5.55 untextured / 7.0 565 from table 21's 2x8 / 4x8): the cell becomes")
    print("   max(setup, runs x pitch), DCalcCtrl's +5 hides behind it; SP-burst (a per-sprite setup burst, runs do not matter):")
    print("   cut 0 and the m0 cell and +5 unchanged. Only 2x8 and 4x4 decide (4x8's DCalcCtrl addition is +1.5 / +0.6 already)")
    for f in (0, 2):
        setup, pitch = (39.0, 5.55) if f == 0 else (48.1, 7.0)
        print(f"   {'untextured flat' if f == 0 else '565 flat'}")
        hdr = "   " + "w x h".rjust(7) + "  runs m0>m3 " + "".join(f"m{m}".rjust(15) for m in range(4)) + "      cut  pitch-pred"
        for li, (T, _, _) in enumerate(logs):
            if not any(k[0] == "d19s" for k in T):
                continue
            print(hdr + f"   (log {li})")
            base = {}
            for wh in SHAPES:
                n = 1024 // ((wh // 100) * (wh % 100))
                cells, val = [], {}
                for m in range(4):
                    v = [[T.get(("d19s", m, f, wh, 10 * d + c)) for c in (0, 1)] for d in (0, 1)]
                    if any(x is None for r in v for x in r):
                        cells.append("-".rjust(15))
                        continue
                    w = [(v[d][0][2] - v[d][1][2]) / 2 / n + 1035 / n for d in (0, 1)]
                    val[m] = (w[0], w[1] - w[0], (v[0][0][2] - v[0][1][2]) / 2 / n)
                    cells.append(f"{w[0]:7.1f} {w[1] - w[0]:+6.2f}".rjust(15))
                r0, r3 = sprite_runs(wh, False), sprite_runs(wh, True)
                if 0 in val and 3 in val:
                    base[wh] = val[3][2] - val[0][2]
                cut = (base[wh] - base[101]) if wh in base and 101 in base else float("nan")
                pp = max(setup, r3 * pitch) - max(setup, r0 * pitch)
                print(f"   {wh // 100:3d}x{wh % 100:<3d}  {r0:4.1f} > {r3:4.1f} " + "".join(cells) + f"  {cut:+7.1f}  {pp:+7.1f}")


def table_H(logs):
    print("H. Palette clock, families 1, 2, 3, 5, lines 2-30: line = clocks a line; first = first-use runs a line; reuse-miss =")
    print("   re-use misses a line from the line time (0: none; ~1: one re-used primitive misses on every line); passed = mean")
    print("   raster-earlier first-use runs a re-used run is shaded before, by re-used primitive in the order sent (with 0x101 /")
    print("   0x10101: against order.py's window model, model-relative). Family 3: lines f + g and f + g + 1 less 14 misses, in")
    print("   misses, against the same lines of the g 0 scene (M never leaves); and the first-use runs M passed: HIT when it passed")
    print("   one (a miss is set up after them, in order), else MISS when the lines exceed g 0's by more than 0.5, else '?'")
    print("   Sorted rows (0x101 / 0x10101) carry NO PREDICTION (review P4: no model simulates the sorter; the MT4 RTL itself")
    print("   reads them very differently from sort off, e.g. 1x2 k 15 9.63 sort off, 0.40 at 0x101): read against the RTL only.")
    print("   Decision thresholds (review P3): re-use misses a line > 5 = thrash, < 2 = no thrash (families 1, 2, 5 at k >= 15);")
    print("   k 8 / 12 rows of family 5 v 0 do not decide (the counter's bias on alternating lines is as large as the")
    print("   separation). Family 6 is NOT read by a threshold: table F matches its five scenes jointly, less their controls.")
    ids = sorted({i for _, D, _ in logs for i, d in D.items() if d[0] in (1, 2, 3, 5, 6)})
    for i in ids:
        row = []
        for _, D, O in logs:
            if i not in D or i not in O or O[i]["rows"][0] is None:
                row.append("-")
                continue
            fam, a, kk, c = D[i]
            P = scene(fam, a, kk, c)
            rs = runs(tags(P))
            sc = O[i]
            if not any(any(r) for r in sc["rows"]):
                row.append("(no clock)")
                continue
            cpw = clocks(sc)
            line, nf, nr, rm, passed, t, clk = h_stats(rs, sc["rows"], cpw, i // 1000)
            ps = " ".join(f"{sum(v) / len(v):4.1f}" for n, v in sorted(passed.items())[:4])
            s = f"line {line:6.1f} first {nf:4.1f} reuse-miss {rm:4.2f} passed {ps}"
            if fam == 3:
                y = a + kk
                two = two_lines(t, cpw, y)
                j = next((j for j, e in D.items() if e == (3, a, 0, 0) and j // 1000 == i // 1000), None)
                ref = None
                if j is not None and j in O and O[j]["rows"][0] is not None:
                    rs0 = runs(tags(scene(3, a, 0, 0)))
                    t0 = h_stats(rs0, O[j]["rows"], clocks(O[j]), j // 1000)[5]
                    ref = two_lines(t0, clocks(O[j]), y)
                dd = two - ref if ref is not None else float("nan")
                fu = first_use(rs)
                pos = model_order(rs, i // 1000)
                jm = next(q for q, r in enumerate(rs) if r[0] == 0 and r[1] == y)
                pm = sum(1 for q in range(len(rs)) if fu[q] and pos[q] < pos[jm] and clk[q] > clk[jm])
                verdict = "HIT" if pm >= 1 else "MISS" if dd > 0.5 else "?"
                s += f" | M y{y}: passed {pm}, lines {y}-{y + 1} {two:+5.2f} - g0 {ref if ref is not None else float('nan'):+5.2f} = {dd:+5.2f} {verdict}"
            row.append(s)
        d = next(D[i] for _, D, _ in logs if i in D)
        tag = "" if i < 1000 else " [sorted: no prediction]"
        print(f"   {i:4d} {CFG_NAMES[i // 1000]:7s} {FAM_NAMES[d[0]]:20s} {fmt_scene(*d):18s} " + "  ||  ".join(row) + tag)


# ---- table F: family 6 (the replacement), read jointly against the store model's expected values ----
# fam6_search.py --table (polly2-rtl agents/mt4/d19/fam6_table.txt, 2026-12-11): re-use misses a line through table H's
# counter, min .. max over SRQ 24 / 32 / 48, P 0 / 8, R 6 / 7 / 8, overtaking L2 / L3 / P64, side buffer 16 / 20 / 24 and
# the results limit B 11 one-line / shared (rand: 4 seeds a setting), every store hypothesis that survives T6 and
# table 23: NA (one-line primitives outside the store) x policy among unpinned entries, without (na) and with (nafree)
# freeing an entry at its primitive's last line. Policies: lru, fifo, slru (never-hit first), plru (tree pseudo-LRU),
# nru (clock / reference bit), rand.
# ---- table F (review 3, P1-P3) ----
# Family 6 is read through STRUCTURES. A structure is one (s, c, stagger): a k-calibration series (W H first, small k),
# probes (new ones first, larger k) and the probes' matched layouts (W H first, the probe's own k); inside one only k or
# only the order differs. For a hypothesis h the counter's reading of scene i is modelled as
#     r_i = v_i + b_S + x_i d / 48,   x_i = k / 2 (1x2 first-uses a line, staggered or not)
# where v is ONE of h's prediction vectors (every scene under one unpinned setting and, for rand, one seed: the settings
# are not independent from scene to scene; d19_fam6.json, from polly2-rtl agents/mt4/d19/fam6_search.py --vectors),
# b_S the counter's bias on the structure and d what a 1x2 first-use costs above T6's 48 (one d for all structures;
# T6 pins 48 only for 1x1 / column first-uses), both fitted. h is consistent when for one of its vectors some d in
# FAM6_D_RANGE and b_S put every scene within mm_i of its model, mm_i = FAM6_M0 + the scene's repeat spread (median -
# min of its D19_F6_REPS renders). FAM6_M0 is a single scene's margin: T6's sort-off validation reads 0 +- 0.06 a
# scene; a difference of two scenes (the old controls) carries twice it.


FAM6_JSON = os.path.join(os.path.dirname(os.path.abspath(__file__)), "d19_fam6.json")
FAM6_STRUCT = {   # name: (calibration ids, probe ids, matched ids)
    "nWHf s18 per 1": ((93, 94, 89), (84, 88), (109, 110)),
    "nWHf s17 per 2": ((95, 96, 92), (97, 98), (111, 112)),
    "stag s16 per 1": ((99, 100, 91), (101, 102), (113, 114)),
    "stag s24 per 2": ((103, 104), (85,), (115,)),
    "stag s17 per 1": ((105, 106), (86,), (116,)),
    "stag s17 per 2": ((107, 108), (87,), (117,)),
}
FAM6_M0 = 0.08              # a single scene's margin before its repeat spread is added (T6 validation +-0.06 a scene)
FAM6_D_RANGE = (-24.0, 24.0)   # d searched, clocks: within half a miss. A d of +48 is a 1x2 that misses on BOTH its lines
                               # (its re-use a miss: the MT4 RTL, every primitive in the store, reads exactly that), so
                               # the fit must not reach it: such readings fit no hypothesis (checked again with the
                               # range FAM6_D_WIDE and reported as the store rule NA refuted for 1x2)
FAM6_D_WIDE = (-24.0, 96.0)
FAM6_PAIRS = [("lru/na", "lru/nafree"), ("plru/na", "lru/nafree"), ("fifo/na", "lru/nafree"), ("slru/na", "lru/nafree"),
              ("nru/na", "lru/nafree"), ("rand/na", "lru/nafree"), ("lru/na", "fifo/na"), ("lru/na", "slru/na"),
              ("fifo/na", "slru/na"), ("lru/na", "plru/na"), ("plru/na", "fifo/na"), ("fifo/na", "nru/na"),
              ("fifo/na", "rand/na"), ("slru/na", "rand/na"), ("lru/na", "rand/na"), ("plru/na", "slru/na"),
              ("nru/na", "slru/na")]
_F6 = None


def fam6_data():
    """(ids, {id: scene}, {hypothesis: numpy array vectors x ids}, x a scene (k / 2), structure index a scene)"""
    global _F6
    if _F6 is None:
        import numpy as np
        j = _json.load(open(FAM6_JSON))
        ids = j["ids"]
        sc = {int(i): tuple(v) for i, v in j["scenes"].items()}
        V = {h: np.array(v, dtype=float).reshape(-1, len(ids)) for h, v in j["vectors"].items()}
        x = np.array([sc[i][2] / 2.0 for i in ids])
        st = np.full(len(ids), -1)
        for k, grp in enumerate(FAM6_STRUCT.values()):
            for i in grp[0] + grp[1] + grp[2]:
                st[ids.index(i)] = k
        _F6 = (ids, sc, V, x, st)
    return _F6


def _excess(U, lo_m, hi_m, st):
    """U: (..., n) residuals before the bias; the smallest over b_S of max_i (|U_i - b_S| - mm_i), every structure:
    max_S (max_{i in S} (U_i - mm_i) - min_{i in S} (U_i + mm_i)) / 2"""
    import numpy as np
    e = None
    for k in range(int(st.max()) + 1):
        m = st == k
        ek = ((U[..., m] - lo_m[m]).max(-1) - (U[..., m] + hi_m[m]).min(-1)) / 2
        e = ek if e is None else np.maximum(e, ek)
    return e


def _golden(f, a, b, n, it=60):
    """the minimum over t in [a, b] of n convex functions f(t) (t: an array of n): (values, argmins)"""
    import numpy as np
    g = (5 ** 0.5 - 1) / 2
    lo, hi = np.full(n, float(a)), np.full(n, float(b))
    for _ in range(it):
        c = hi - g * (hi - lo)
        d = lo + g * (hi - lo)
        fc, fd = f(c), f(d)
        left = fc < fd
        hi = np.where(left, d, hi)
        lo = np.where(left, lo, c)
    t = (lo + hi) / 2
    return f(t), t


def fam6_fit(h, r, mm, drange=None):
    """(consistent, best excess (<= 0: consistent), best d, d range over the consistent vectors or None, best vector)"""
    import numpy as np
    ids, sc, V, x, st = fam6_data()
    R = np.array([r[i] for i in ids])
    M = np.array([mm[i] for i in ids])
    Vh = V[h]
    drange = drange or FAM6_D_RANGE

    def fv(d):     # d: one d a vector
        return _excess(R[None, :] - Vh - x[None, :] * d[:, None] / MISS, M, M, st)
    ev, dv = _golden(fv, drange[0], drange[1], len(Vh))
    best = int(np.argmin(ev))
    ok = ev <= 1e-9
    drng = None
    if ok.any():
        # each consistent vector's d interval: bisection either side of its argmin (the sublevel set is an interval)
        lo_all, hi_all = [], []
        for vi in np.nonzero(ok)[0]:
            g = lambda d: _excess((R - Vh[vi] - x * d / MISS)[None, :], M, M, st)[0]
            for side, out in ((drange[0], lo_all), (drange[1], hi_all)):
                a, b = dv[vi], side
                if g(b) <= 1e-9:
                    out.append(b)
                    continue
                for _ in range(40):
                    c = (a + b) / 2
                    a, b = (c, b) if g(c) <= 1e-9 else (a, c)
                out.append(a)
        drng = (min(lo_all), max(hi_all))
    return bool(ok.any()), float(ev[best]), float(dv[best]), drng, Vh[best]


def fam6_dist(h1, h2, chunk=20000):
    """the smallest L-infinity distance between what h1 and what h2 can make the counter read (each a vector of its
    own, its own d and b_S): a log tells them apart when every scene's margin is below half of it"""
    import numpy as np
    ids, sc, V, x, st = fam6_data()
    A, B = V[h1], V[h2]
    W = (B[None, :, :] - A[:, None, :]).reshape(-1, len(ids))
    W = np.unique(np.round(W, 3), axis=0)
    zero = np.zeros(len(ids))
    best = float("inf")
    span = FAM6_D_RANGE[1] - FAM6_D_RANGE[0]
    for s0 in range(0, len(W), chunk):
        Wc = W[s0:s0 + chunk]
        e, _ = _golden(lambda t: _excess(Wc - x[None, :] * t[:, None] / MISS, zero, zero, st), -span, span, len(Wc))
        best = min(best, float(e.min()))
    return max(best, 0.0)


def fam6_reading(rec, i):
    rs = runs(tags(scene(*fam6_data()[1][i])))
    return h_stats(rs, rec["rows"], clocks(rec), 0)[3]


def fam6_readings(D, O):
    """{id: (median, repeat spread = median - min, renders)} for the family 6 scenes, sort off"""
    ids, sc, _, _, _ = fam6_data()
    out = {}
    for i in ids:
        if i not in O or i not in D:
            continue
        if tuple(D[i]) != sc[i]:
            raise SystemExit(f"family 6 id {i}: the log's scene {D[i]} is not d19_fam6.json's {sc[i]} (main.c and the "
                             "predictions differ)")
        v = sorted(fam6_reading(rec, i) for rec in O[i]["reps"] if None not in rec["rows"])
        if not v:
            continue
        med = v[(len(v) - 1) // 2]
        out[i] = (med, med - v[0], len(v))
    return out


def fam6_verdict(r, mm, out=print):
    ids, sc, V, x, st = fam6_data()
    cons = {}
    for h in V:
        ok, ex, d, drng, v = fam6_fit(h, r, mm)
        if ok:
            cons[h] = drng
            out(f"     {h:12s} CONSISTENT for d {drng[0]:+.2f} .. {drng[1]:+.2f} clocks (best {d:+.2f})")
        else:
            out(f"     {h:12s} out: short by {ex:.2f} a scene at best (d {d:+.2f})")
    free = [h for h in cons if h.endswith("nafree")]
    na = [h for h in cons if h.endswith("/na")]
    if not cons:
        out("     verdict: NO hypothesis of the store model fits (the model, not just the policy, is off: report)")
        wide = [(h, fam6_fit(h, r, mm, FAM6_D_WIDE)) for h in V]
        wide = [(h, f) for h, f in wide if f[0]]
        if wide:
            lo = min(f[3][0] for _, f in wide)
            hi = max(f[3][1] for _, f in wide)
            out(f"     with d up to {FAM6_D_WIDE[1]:+.0f}: " + ", ".join(h for h, _ in wide) + f" fit for d {lo:+.2f} .. {hi:+.2f}:" +
                (" about one miss more a 1x2 a line, a 1x2's re-use on its second line misses (the store rule NA refuted"
                 " for 1x2; the MT4 RTL's every-primitive-in-the-store reads this)" if hi >= 36 else
                 " a 1x2 first-use of more than half a miss above 48 (report)"))
    elif na and not free:
        out("     verdict: no freeing at the last line; policy among unpinned entries one of " + ", ".join(na))
    elif free and not na:
        out("     verdict: freeing at the last line (dead entries the victims); the policy among LIVE entries is not placed")
    else:
        out("     verdict: not decided between " + ", ".join(cons))
    if cons:
        lo = min(v[0] for v in cons.values())
        hi = max(v[1] for v in cons.values())
        out(f"     d (a 1x2 first-use's clocks above 48) over the consistent hypotheses: {lo:+.2f} .. {hi:+.2f}")
    return cons


_DIST = {}


def fam6_dists():
    if not _DIST:
        V = fam6_data()[2]
        for h1, h2 in FAM6_PAIRS:
            if h1 in V and h2 in V:
                _DIST[(h1, h2)] = fam6_dist(h1, h2)
    return _DIST


def table_F(logs):
    import numpy as np
    ids, sc, V, x, st = fam6_data()
    print("F. Family 6, the store's replacement among unpinned entries (sort off). Six structures (s, c, stagger): a")
    print("   k-calibration series (c, W H first), probes (p, new ones first) and their matched layouts (m, W H first, the")
    print("   probe's k). Reading r_i = v_i + b_S + (k / 2) d / 48, v one of the hypothesis's prediction vectors (one setting")
    print("   for every scene), b_S a bias a structure, d one for all (a 1x2 first-use's clocks above 48), both fitted;")
    print(f"   consistent when some vector, d in {FAM6_D_RANGE[0]:+.0f} .. {FAM6_D_RANGE[1]:+.0f} (half a miss: +48 is a 1x2 missing on both its")
    print("   lines, the store rule NA refuted) and b_S put every scene within mm_i,")
    print(f"   mm_i = {FAM6_M0} + its repeat spread (median - min of its renders). d is reported.")
    hs = list(V)
    print("   expected (min .. max over the vectors):")
    for k, (name, grp) in enumerate(FAM6_STRUCT.items()):
        gi = [(t, i) for t, g in zip("cpm", grp) for i in g]
        print(f"     {name:15s}" + "".join(f"{t + str(i) + ' k' + str(sc[i][2]):>11s}" for t, i in gi))
        for h in hs:
            col = [ids.index(i) for _, i in gi]
            print("       " + h.ljust(13) + "".join(f"{V[h][:, c].min():4.2f}..{V[h][:, c].max():4.2f}".rjust(11) for c in col))
    dist = fam6_dists()
    print("   what separates what: D = the smallest L-infinity distance between two hypotheses' readings (each its own")
    print("   vector, d, b_S); a log separates them when every scene's margin mm_i is below D / 2, i.e. every repeat spread")
    print(f"   below D / 2 - {FAM6_M0}:")
    for (h1, h2), D in dist.items():
        budget = D / 2 - FAM6_M0
        print(f"     {h1:10s} vs {h2:10s}: D {D:4.2f}  " +
              (f"holds while every repeat spread < {budget:4.2f}" if budget > 0 else "NOT separated even with no repeat spread"))
    for li, (_, D, O) in enumerate(logs):
        R = fam6_readings(D, O)
        if not all(i in R for i in ids if st[ids.index(i)] >= 0):
            continue
        r = {i: v[0] for i, v in R.items()}
        mm = {i: FAM6_M0 + v[1] for i, v in R.items()}
        print(f"   log {li}: readings (median / repeat spread / renders)")
        for name, grp in FAM6_STRUCT.items():
            print(f"     {name:15s} " + "  ".join(f"{i}: {R[i][0]:5.2f}/{R[i][1]:4.2f}/{R[i][2]}" for g in grp for i in g))
        if 90 in R:
            print(f"     (90, W H first s 24 per 2, no structure: {R[90][0]:5.2f})")
        mx = max(mm[i] for i in ids if st[ids.index(i)] >= 0)
        print(f"     largest margin {mx:4.2f}; separations that hold at it: " +
              (", ".join(f"{a} / {b}" for (a, b), v in dist.items() if v > 2 * mx) or "none") +
              "; that do not: " + (", ".join(f"{a} / {b}" for (a, b), v in dist.items() if v <= 2 * mx) or "none"))
        fam6_verdict(r, mm)


def fam6_synth(h, d, noise=0.0, seed=1, vec=None):
    """review 3 self-check: readings made by one of hypothesis h's vectors (random, or index vec) with a 1x2 first-use
    of 48 + d clocks, a bias of +0.1 on every other structure and uniform noise +- noise, through table F's fit"""
    import random
    ids, sc, V, x, st = fam6_data()
    rnd = random.Random(seed)
    v = V[h][vec if vec is not None else rnd.randrange(len(V[h]))]
    r = {i: v[n] + 0.1 * (st[n] % 2) + x[n] * d / MISS + rnd.uniform(-noise, noise) for n, i in enumerate(ids)}
    mm = {i: FAM6_M0 + noise for i in ids}
    print(f"synthetic: {h} (vector of {len(V[h])}), d {d:+.1f} clocks, noise +-{noise}")
    return fam6_verdict(r, mm)


# ---- table P ----
def reader_value(px, kind):
    """the kept alpha a reader's pixel shows: R its alpha; F blue = 255 a >> 8 = a - 1 for a >= 2, 0 'none'"""
    if kind == "R":
        return (px >> 24) & 0xff
    b = px & 0xff
    return None if b == 0 else b + 1


def decode(al, y, kk, code, h63):
    """(label, line offset or None, setter place or None)"""
    if al is None:
        return "none", None, None
    if al == 255:
        return "own", None, None
    if h63 and al == 63:
        return "H", None, None
    v = al - 2
    if v < 0:
        return "?", None, None
    if code == "fine":
        ly, i = v >> 5, v & 31
        if i >= kk:
            return "?", None, None
        dy = ((ly - y + 4) & 7) - 4
        return f"{dy:+d}:{i}", dy, i
    if v % 8:
        return "?", None, None
    dy = v // 8 - y
    return f"{dy:+d}", dy, None


def p_lines(O, i, a, kk):
    rows = O[i]["rows"]
    kind = "F" if a in (5, 8) else "R"
    code = "coarse" if a in (7, 8) else "fine"
    out = []
    for y in range(2, 31):
        px = rows[y][31]
        out.append((px,) + decode(reader_value(px, kind), y, kk, code, a == 1))
    return out


def hist(labels):
    h = {}
    for l in labels:
        h[l] = h.get(l, 0) + 1
    return " ".join(f"{k} x{v}" for k, v in sorted(h.items(), key=lambda kv: -kv[1])[:4])


def table_P(logs):
    print("P. Pixels by the order (family 4), lines 2-30: what W(y) read, as (line offset):(setter place) for the fine code,")
    print("   (line offset) for the coarse one; raster order (refsw3 sort off) gives +0:k-1 / +0; 'none' (fog reader, blue 0),")
    print("   '?' not a legal value; raw = the kept alpha (R) or blue (F) of lines 2..9; the fine / coarse pair of one k combined")
    print("   (coarse offset, fine place; 'agree' = lines whose offsets agree mod 8)")
    ids = sorted({i for _, D, _ in logs for i, d in D.items() if d[0] == 4})
    for i in ids:
        d = next(D[i] for _, D, _ in logs if i in D)
        fam, a, kk, c = d
        row = []
        for _, D, O in logs:
            if i not in O or O[i]["rows"][0] is None:
                row.append("-")
                continue
            rows = O[i]["rows"]
            if a in (0, 1, 5, 7, 8):
                L = p_lines(O, i, a, kk)
                raw = " ".join(f"{(p >> 24) & 255 if a not in (5, 8) else p & 255:02x}" for p, *_ in L[:8])
                row.append(f"{hist([l[1] for l in L])} [raw {raw}]")
            elif a in (2, 6):
                kind = "F" if a == 6 else "R"
                ok = sum(1 for y in range(32) if all(reader_value(rows[y][x], kind) == coarse(y) for x in range(1, 32)))
                row.append(f"calibration {ok} of 32 lines")
            else:
                al = [(rows[y][31] >> 24) & 0xff for y in range(32)]
                first0 = next((y for y in range(32) if al[y] == 0), None)
                hal = [(rows[y][0] >> 24) & 0xff for y in range(32)]
                row.append(f"W alpha 0 from line {first0}; H(17) {hal[17]:02x}; W(16) {al[16]:02x}; zeros {sum(1 for v in al if v == 0)}")
        print(f"   {i:4d} {CFG_NAMES[i // 1000]:7s} {fmt_scene(*d):12s} " + "  ||  ".join(row))
    # the fine / coarse pairs (v 0 with v 7 of the same k and cfg)
    print("   pairs (v 0 fine + v 7 coarse):")
    for li, (_, D, O) in enumerate(logs):
        for i, d in sorted(D.items()):
            if d[0] != 4 or d[1] != 0 or i not in O:
                continue
            j = next((j for j, e in D.items() if e[0] == 4 and e[1] == 7 and e[2] == d[2] and j // 1000 == i // 1000), None)
            if j is None or j not in O or O[i]["rows"][0] is None or O[j]["rows"][0] is None:
                continue
            Lf, Lc = p_lines(O, i, 0, d[2]), p_lines(O, j, 7, d[2])
            lab, absl, agree = [], [], 0
            for y, (f_, c_) in enumerate(zip(Lf, Lc), 2):
                if f_[2] is not None and c_[2] is not None:
                    agree += (f_[2] - c_[2]) % 8 == 0
                    lab.append(f"{c_[2]:+d}:{f_[3]}")
                    absl.append(f"line {y + c_[2]}:{f_[3]}")
                else:
                    lab.append(f"{c_[1]}/{f_[1]}")
                    absl.append(lab[-1])
            print(f"     log {li} cfg {CFG_NAMES[i // 1000]:7s} k {d[2]:2d}: {hist(lab)}  agree {agree}/29;  absolute: {hist(absl)}")


def check(path):
    """an emission of tm-d19c (own colours, cfg 0) through refsw3-offline: every pixel's primitive against scene()"""
    _, D, O = load(path)
    bad = 0
    for i, d in sorted(D.items()):
        if i not in O or O[i]["rows"][0] is None:
            print(f"scene {i} {d}: no readback")
            bad += 1
            continue
        P = scene(*d)
        g = tags(P)
        m, mi, ok = {}, {}, True
        for y in range(32):
            for x in range(32):
                v = O[i]["rows"][y][x]
                n = (((v >> 16) & 255) | (((v >> 8) & 255) << 8)) // 2 if (v & 0xff) == 0x80 else -1
                if n != g[y][x]:
                    ok = False
        lost = [n for n in range(len(P)) if all(n not in r for r in g) and P[n][0] != "X"]
        print(f"scene {i:3d} {fmt_scene(*d):18s} {'ok' if ok else 'DIFFERENT'} ({len(P)} primitives, {len(lost)} not seen)")
        bad += (not ok) + (len(lost) > 0)
    print(f"{len(D)} scenes, {bad} bad")
    return bad


def t6_validate(path):
    """table H's counters on T6's sort-off scenes: the re-use miss counter must give 0 where T6 has no misses (period
    q <= 15, hot / cold every k) and q + 1 where every run misses (period q >= 16)"""
    import t6
    S = t6.load(path)
    print("T6 sort off through table H's counters (lines 2-30): line, first-use runs a line, runs a line, re-use misses a line,")
    print("passed by H / W (every earlier first-use run; t6.py's own-line count in brackets)")
    for k in sorted(S):
        if not (50 <= k < 64 or 70 <= k < 84):
            continue
        rs = t6.runs(k)
        cpw = S[k]["counts"] / 2.0 / S[k]["writes"]
        rows = S[k]["tiles"][0]
        rs4 = [(p if not isinstance(p, tuple) else p, y, x, n) for (p, y, x, n) in rs]
        line, nf, nr, rm, passed, t, clk = h_stats(rs4, rows, cpw, 0)
        what = f"period q {t6.PER[k - 50]:2d}" if k < 64 else f"hot / cold k {t6.HC[k - 70]:2d}"
        expect = (t6.PER[k - 50] + 1 if t6.PER[k - 50] >= 16 else 0) if k < 64 else 0
        ps = ""
        if k >= 70:
            own = {}
            for idx, (p, y, x, n) in enumerate(rs):
                if p in (0, 1) and 2 <= y <= 30:
                    o = sum(1 for j in range(idx) if rs[j][0] not in (0, 1) and clk[j] > clk[idx] and rs[j][1] == (y - 1 if p == 0 else y))
                    own.setdefault(p, []).append(o)
            ps = " ".join(f"{sum(passed[p]) / len(passed[p]):5.1f} ({sum(own[p]) / len(own[p]):4.1f})" for p in (0, 1))
        print(f"  {what}: line {line:7.1f} first {nf:4.1f} runs {nr:4.1f} reuse-miss {rm:5.2f} (T6: {expect}) {ps}")


if __name__ == "__main__":
    a = sys.argv[1:]
    if a and a[0] == "--t6":
        t6_validate(a[1])
        sys.exit(0)
    if a and a[0] == "--f6-synth":     # review 3 self-check: --f6-synth <hypothesis> <d clocks> [noise]
        fam6_synth(a[1], float(a[2]), float(a[3]) if len(a) > 3 else 0.0)
        sys.exit(0)
    if a and a[0] == "--check":
        sys.exit(1 if check(a[1]) else 0)
    logs = [load(p) for p in a]
    for i, p in enumerate(a):
        print(f"log {i}: {p}")
    table_A(logs)
    print()
    table_S(logs)
    print()
    table_H(logs)
    print()
    table_E(logs)
    print()
    table_F(logs)
    print()
    table_P(logs)
