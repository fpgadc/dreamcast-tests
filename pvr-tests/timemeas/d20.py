#!/usr/bin/env python3
"""D20 (TM_D20, 2026-12-13): the console probe of polly2-rtl docs/PLAN.md D20 (1) (main.c "D20"): K-OWN's capture point.

    python3 pvr-tests/timemeas/d20.py <log> [<log> ...]          table K, one block a log (console, refsw3-offline,
                                                                p2-offline through tm_log.py); a log given as a+b+...:
                                                                one run's slices read as one log
    python3 pvr-tests/timemeas/d20.py --check <own-colour log>   the geometry: tm-d20c (TM_D20_OWN) through refsw3-offline,
                                                                every pixel's primitive against scene()
    python3 pvr-tests/timemeas/d20.py --self <refsw3-offline log> the model's REF prediction against refsw3 4f3efe15's own
                                                                pixels (must be every line of every scene)
    python3 pvr-tests/timemeas/d20.py --predict                  every scene's predictions without a log (the order model
                                                                alone: hits in their queue place)

The hypotheses (each a full rule for the reader's offset colour; D19 (c) family 4 refuted reading it per pixel):
  A1B1  "set-up register": the setters' SET-UPS write the last offset colour (a hit writes nothing); a reader's set-up
        copies it into its set-up (kept or transient), used by all its runs until it is set up again. Timing-free given
        the store (which runs are set-ups): the set-up order is the queue order of the misses.
  A1B2  setters write at set-up; a reader takes it at its FIRST RUN after its set-up (the set-ups done ahead in
        between count: la, 10 behind the slow block, 0 elsewhere).
  A2B2  setters write when SHADED (every run, hits too: refsw3's offsKept, in the clocked order); a reader takes it at
        its first run after each set-up (PLAN D20 (1)'s proposal: "the offset colour its first run read").
  A2B1  setters write when shaded; a reader takes it at its set-up (before its first run by la set-ups).
  STICKY A1B1, but a primitive keeps its first capture in the tile across its later set-ups.
  ONE   A1B1, but one latch for every reader (the last reader set-up's capture).
  lt1   A1B1 with one last key a volume instead of two (polly2-rtl LTN 2 is [I]).
  allk  A1B1 with every set-up kept (no E-BOTTOM, no transient set-ups; 16 entries FIFO).
  cbp   A1B1 with a polygon's CacheBypass bit honoured (its set-ups never kept; every other hypothesis ignores the bit).
  KT1   "kept only" (PLAN D20's proposal in its own words): only a KEPT set-up carries a captured colour (taken at its
        first run); a TRANSIENT set-up carries none, each of its runs reads the live register when shaded. KT1: the
        register written by the setters' set-ups (A1; la set-ups ahead behind the block as A1B2).
  KT2   the same with the register written when a setter is shaded (A2, the clocked order: offsKept as refsw3 has it,
        cached only in kept entries).
  A3B1  setters write when a MISS is shaded (a hit writes nothing; the write in the clocked order), a reader takes it at
        its set-up (la misses before its first run). A3B2 (the same, taken at the first run) is not listed: misses are
        shaded in their queue order, so a reader's first run comes after every miss queued before it and before every
        one after: its pixels are A1B1's in every scene, with no timing.
  K30   A1B1 with a reader ending on line 30 kept too (E-BOTTOM's boundary moved: added after the console run, the
        v 2 / v 3 readers ending on line 30 showed kept pixels and no re-set-up in the line period).
  REF   refsw3 4f3efe15 as it is: every pixel reads the last setter pixel in the sorter's order (no overtaking).
Capture points (the owner's three: W's set-up, its first run, its first pixel): B1 = the set-up, B2 = the first run;
"first pixel" gives B2's pixels in every scene: a run is shaded whole (no setter run is shaded between two pixels of
one run), and the reader's first pixel is its first run's. With a clock, a B1 hypothesis captures at SOME time of the
reader's set-up, [lo, its first run] (lo the latest measured miss queued before it), so a setter hit shaded inside it
leaves both codes open; a B2 hypothesis captures at the first run, +-AMB undecided. v 8 p 3 splits A1 from A2 with no
timing at all: KS(y) is queued between s(y) (17 misses back) and R(y), two misses before R.
The order: SPAN_SORT_CFG 0 raster, 0x101 / 0x10101 order.py's window of 96; the store: kept iff the primitive reaches
the tile's last line (E-BOTTOM), 16 kept entries FIFO, none with the cache bypassed (0x10101), a transient set-up found
again only by one of the last two keys looked up. The clocked order (A2*) is read from the log: every setter run's
palette clock (hits that passed waiting misses show it); a reader's first run sits after the latest measured miss
queued before it. Where a log has no clock (refsw3-offline), the queue order is used.
The setters' codes: 7 y + i + 2 = "y:i" (line, place), 240 P0, 250 KS, 200 + j "s<j>" (v 9 only); 255 'own' (a reader
that read its own offset colour), 0 'zero' (the stuck alpha, v 7)."""
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import order  # noqa: E402  (the span sorter's window model)

CFG_NAMES = {0: "0", 1: "0x101", 2: "0x10101"}
HYPS = ["A1B1", "A1B2", "A2B2", "A2B1", "STICKY", "ONE", "lt1", "allk", "cbp", "KT1", "KT2", "A3B1", "REF", "K30"]
LA_BLOCK = 10          # set-ups done ahead behind the block (12 transient rows less s_0 and R; d19a ~11 sprites ahead):
#                        the default for a log WITHOUT a clock only; a log with one: each v 9 scene's own clock (scene_la)


def load(path):
    D, O = {}, {}
    cur, rec = None, None
    lines = (ln for q in path.split("+") for ln in open(q, errors="replace"))
    for line in lines:
        p = line.split()
        if not p:
            continue
        if p[0] == "D" and len(p) >= 6 and p[2] == "8":
            D[int(p[1])] = tuple(int(x) for x in p[3:6])
            cur = None
        elif p[0] == "O" and len(p) >= 4 and p[1] == "d20":
            cur = int(p[2])
            rec = {"writes": int(p[5]) if len(p) > 7 else 0, "counts": int(p[7]) if len(p) > 7 else 0, "rows": [None] * 32}
            O.setdefault(cur, rec)
        elif p[0] == "R" and cur is not None and len(p) >= 35 and int(p[1]) == 0:
            rec["rows"][int(p[2])] = [int(x, 16) for x in p[3:35]]
    for i in list(O):
        if None in O[i]["rows"]:
            del O[i]
    return D, O


# ---- the geometry: main.c's D20 scenes, primitive by primitive in the order they are sent ----
def ac(y, i):
    return 7 * y + i + 2


def scene(v, k, p):
    """[(kind, x, y, w, h, code, cbp)] in the order sent: C clock, S setter (code), R reader, B block, X stuck trigger"""
    P = []
    add = lambda kind, x, y, w, h, code=0, cbp=0: P.append((kind, x, y, w, h, code, cbp))
    if v == 0:
        add("C", 0, 1, 1, 31)
        add("S", 0, 0, 1, 1, 240)
        add("R", 1, 0, 31 - k, 32)
        for y in range(32):
            for j in range(k):
                add("S", 32 - k + j, y, 1, 1, ac(y, j))
    elif v in (1, 2, 6, 7):
        y0 = p if v == 1 else 0
        h = 31 - y0 if v == 2 else 32 - y0
        add("C", 0, 0, 1, 32)
        if y0:
            add("C", k + 1, 0, 31 - k, y0)
        add("R", k + 1, y0, 31 - k, h, 0, 1 if v == 6 else 0)
        if v == 2:
            add("C", k + 1, 31, 31 - k, 1)
        for y in range(32):
            for j in range(k):
                if v == 7 and y == 16 and j == k - 1:
                    add("X", 1 + j, y, 1, 1)
                else:
                    add("S", 1 + j, y, 1, 1, ac(y, j))
    elif v == 3:
        add("R", k, 0, 32 - k, 32 if p else 31)
        if not p:
            add("C", k, 31, 32 - k, 1)
        for y in range(32):
            for j in range(k):
                add("S", j, y, 1, 1, ac(y, j))
    elif v == 4:
        for j in range(p):
            add("C", j, 0, 1, 32)
        add("R", p + k, 0, 32 - p - k, 32)
        for y in range(32):
            for j in range(k):
                add("S", p + j, y, 1, 1, ac(y, j))
    elif v == 5:
        add("R", 1, 0, 12, 32)
        if p:
            add("C", 16, 0, 16, p)
        add("R", 16, p, 16, 32 - p)
        for y in range(32):
            add("S", 0, y, 1, 1, ac(y, 0))
            for j in range(k):
                add("S", 13 + j, y, 1, 1, ac(y, 1 + j))
    elif v == 8 and p == 3:
        add("S", 17, 0, 1, 32, 250)
        add("C", 25, 0, 7, 32)
        for y in range(32):
            add("S", 0, y, 1, 1, ac(y, 0))
            for j in range(16):
                add("C", 1 + j, y, 1, 1)
            for j in range(2):
                add("C", 18 + j, y, 1, 1)
            add("R", 20, y, 4, 1)
            add("C", 24, y, 1, 1)
    elif v == 8:
        if p != 1:
            add("S", 23 if p else 24, 0, 1, 32, 250)
        add("C", 25, 0, 7, 32)
        for y in range(32):
            add("S", 0, y, 1, 1, ac(y, 0))
            for j in range(18):
                add("C", 1 + j, y, 1, 1)
            add("R", 19, y, 4, 1)
            add("C", 24 if p == 2 else 23, y, 1, 1)
            if p == 1:
                add("S", 24, y, 1, 1, ac(y, 1))
    elif v == 9:
        add("C", 0, 0, 32, 15)
        add("S", 0, 15, 1, 1, 240)
        for j in range(14):
            add("C", 1 + j, 15, 1, 1)
        add("C", 15, 15, 17, 1)
        add("B" if p & 1 else "C", 0, 16, 32, 8)
        add("S", 0, 24, 1, 1, 200)
        add("R", 1, 24, 4, 1 if p & 2 else 8)
        for j in range(k):
            add("S", 5 + j, 24, 1, 1, 201 + j)
        add("C", 5 + k, 24, 27 - k, 1)
        if p & 2:
            add("C", 0, 25, 32, 7)
        else:
            add("C", 0, 25, 1, 7)
            add("C", 5, 25, 27, 7)
    return P


def fmt_scene(v, k, p):
    return {0: f"v0 W first (P0) k{k}", 1: f"v1 W from line {p}", 2: "v2 W ends line 30", 3: f"v3 lt k{k} {'kept' if p else 'ends 30'}",
            4: f"v4 evict h{p}", 5: f"v5 two readers W2 from {p}", 6: "v6 W CacheBypass", 7: "v7 stuck + reader",
            8: f"v8 KS {['hit setter', 'control', 'hit setter next to R', 'before R (timing-free)'][p] if v == 8 else ''}", 9: f"v9 {'block' if p & 1 else 'no block'} n{k} R {'1 line' if p & 2 else 'kept'}"}[v]


def tags(P):
    g = [[-1] * 32 for _ in range(32)]
    for n, pr in enumerate(P):
        kind, x, y, w, h = pr[:5]
        for yy in range(y, y + h):
            for xx in range(x, x + w):
                g[yy][xx] = n
    return g


def runs(g):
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


def queue(rs, cfg):
    return list(rs) if cfg == 0 else order.sort_runs(list(rs), order.WINDOW)[0]


def store(Q, P, cfg, ltn=2, nkept=16, allkept=False, cbp=False, bottom=32):
    """per queued run: True if it needs a set-up (a miss); bottom: a READER is kept iff y + h >= bottom (E-BOTTOM 32;
    K30 31: the 24 x 31 / 31 x 31 readers ending on line 30 kept too, as the console's v 2 / v 3 showed; the 1x1 setters
    on line 30 stay E-BOTTOM's: kept they would evict W on line 31 in scenes 7 / 20, which the console does not)"""
    kept, lt, out = [], [], []
    for (n, y, x, w) in Q:
        pr = P[n]
        keep = cfg != 2 and (allkept or pr[2] + pr[4] >= (bottom if pr[0] == "R" else 32)) and not (cbp and pr[6])
        if keep:
            miss = n not in kept
            if miss:
                kept.append(n)
                if len(kept) > nkept:
                    kept.pop(0)
        else:
            miss = n not in lt
        out.append(miss)
        lt.append(n)
        if len(lt) > ltn:
            lt.pop(0)
    return out


def label(code, v):
    if code is None:
        return "-"
    if code == 255:
        return "own"
    if code == 0:
        return "zero"
    if code == 240:
        return "P0"
    if code == 250:
        return "KS"
    if v == 9 and 200 <= code <= 214:
        return f"s{code - 200}"
    if v != 9 and 2 <= code < 2 + 7 * 32:
        return f"{(code - 2) // 7}:{(code - 2) % 7}"
    return f"?{code}"


def clocks_of(rec, Q, P):
    """the palette clock of each queued run (its first pixel), None for runs without one (readers, block, trigger)"""
    if rec is None:
        return None
    vals = []
    for (n, y, x, w) in Q:
        if P[n][0] in "CS":
            vals.append(rec["rows"][y][x] & 0xffffff)
        else:
            vals.append(None)
    meas = [c for c in vals if c is not None]
    if not meas or max(meas) == min(meas):
        return None               # no clock (refsw3-offline): the queue order
    return vals


OT_REACH = 15          # waiting misses a hit passes (T6 hot / cold: k up to 14-15; polly2-rtl OT_REACH)

# Set-up lengths (clocks) of the scenes' classes, polly2-rtl docs/timing.md section 15 / 16 (T6 / T7 / T7b; MT4's gated
# offset 64, textured 39, bump 49). Used only for the thresholds that read a clock (where to split "short" from "a
# set-up"), never as a prediction.
SU_OFS = 64.0          # a setter (8 bpp palette decal with an offset colour)
SU_TEX = 39.0          # a palette clock (8 bpp palette decal)
SU_BUMP = 49.0         # a reader (bump map)
CPW_DEF = 12.4         # clocks a palette clock step (a log's "writes w counts c": c / 2 / w) when the log gives none
AMB = 1.0              # palette clock steps around a reader's estimated time inside which a write's side is undecided


def cpw_of(rec):
    return rec["counts"] / 2.0 / rec["writes"] if rec is not None and rec.get("writes") else CPW_DEF


def times(Q, P, miss, clk, rfirst=0.0, lo_out=None):
    """A shading time per queued run (palette clock steps). With a clock: a measured run its clock (ties in the queue
    order); a READER MISS (unmeasured) at its FIRST RUN, lo + rfirst, lo = the clock of the latest measured miss queued
    before it, capped by hi = the clock of the first measured miss queued after it (misses are shaded in their queue
    order): in a set-up-bound tile the reader's set-up starts about when lo's set-up ends and lo is shaded (lo), and its
    first run follows its set-up (rfirst, table_K: from scene 14's lines); lo_out[i] gets lo (the start of the reader's
    set-up, for the B1 hypotheses' capture band); every other unmeasured run (a reader hit, the block, the trigger) just
    after lo. Without a clock: the queue place with every hit
    moved before the OT_REACH misses queued last before it (a set-up-bound tile: those are waiting; the model, not a
    measurement), never before its own primitive's latest set-up nor before an earlier hit."""
    if clk is None:
        t, mt, last_hit, own = [], [], -1.0, {}
        for i, r in enumerate(Q):
            n = r[0]
            if miss[i]:
                t.append(float(i))
                mt.append(float(i))
                own[n] = float(i)
            else:
                th = (mt[-OT_REACH] if len(mt) >= OT_REACH else mt[0] if mt else float(i)) - 0.5
                th = max(th, last_hit + 0.001, own.get(n, -1.0) + 0.001)
                t.append(th)
                last_hit = th
        return t
    nxt, hi = [None] * len(Q), None
    for i in range(len(Q) - 1, -1, -1):
        nxt[i] = hi
        if clk[i] is not None and miss[i]:
            hi = float(clk[i])
    t, last = [], 0.0
    for i in range(len(Q)):
        if clk[i] is not None:
            t.append(float(clk[i]) + i * 1e-4)
            if miss[i]:
                last = max(last, float(clk[i]))
        elif P[Q[i][0]][0] == "R" and miss[i]:
            tr = last + rfirst
            if lo_out is not None:
                lo_out[i] = last
            if nxt[i] is not None:
                tr = min(tr, nxt[i] - 0.5)
            t.append(max(tr, last) + i * 1e-4)
        else:
            t.append(last + i * 1e-4)
    return t


def is_kept(pr, cfg):
    """the store's rule: a primitive's set-ups are kept iff it reaches the tile's last line, never with 0x10101"""
    return cfg != 2 and pr[2] + pr[4] >= 32


LA_HYPS = ("A1B2", "KT1", "A2B1", "A3B1")       # the hypotheses whose pixels depend on the look-ahead


B1_HYPS = ("A2B1", "A3B1")          # capture at the reader's SET-UP: a band over it (a clock cannot say when in it)


def predict(P, cfg, v, rec, hyp, la=0, rfirst=0.0):
    """{(reader, line): frozenset of codes} under one hypothesis at one look-ahead depth la (set-ups done ahead of a
    reader's first run); more than one code where the clock cannot order a write against the reader (A2 / KT2 / A3)"""
    rs = runs(tags(P))
    Q = queue(rs, cfg)
    miss = store(Q, P, cfg, ltn=1 if hyp == "lt1" else 2, allkept=hyp == "allk", cbp=hyp == "cbp",
                 bottom=31 if hyp == "K30" else 32)
    out = {}
    if hyp in ("K30", "A1B1", "STICKY", "ONE", "lt1", "allk", "cbp", "A1B2", "KT1"):
        reg, ent, latch = None, {}, None

        def ahead(i, cap):          # the register after the la set-ups done ahead of queued run i
            cnt, j = 0, i + 1
            while j < len(Q) and cnt < la:
                if miss[j]:
                    cnt += 1
                    if P[Q[j][0]][0] == "S":
                        cap = P[Q[j][0]][5]
                j += 1
            return cap
        for i, (n, y, x, w) in enumerate(Q):
            kind, code = P[n][0], P[n][5]
            if kind == "S" and miss[i]:
                reg = code
            if kind == "R":
                if hyp == "KT1" and not is_kept(P[n], cfg):
                    out[(n, y)] = frozenset([ahead(i, reg)])     # transient: the live register when the run is shaded
                    continue
                if miss[i]:
                    cap = reg
                    if hyp in ("A1B2", "KT1") and la:
                        cap = ahead(i, cap)
                    if hyp == "STICKY" and n in ent:
                        cap = ent[n]
                    ent[n] = cap
                    latch = cap
                out[(n, y)] = frozenset([latch if hyp == "ONE" else ent[n]])
        return out
    if hyp == "REF":
        reg = None
        for (n, y, x, w) in Q:
            if P[n][0] == "S":
                reg = P[n][5]
            elif P[n][0] == "R":
                out[(n, y)] = frozenset([reg])
        return out
    # A2B2 / A2B1 / KT2 / A3B1: the clocked order
    clk = clocks_of(rec, Q, P)
    lo_of = {}
    t = times(Q, P, miss, clk, rfirst, lo_of)
    amb = AMB if clk is not None else 0.0
    writes = sorted((t[i], P[n][5], i, miss[i]) for i, (n, y, x, w) in enumerate(Q)
                    if P[n][0] == "S" and (miss[i] or hyp != "A3B1"))

    def reg_at(tt, a=amb, iq=None):
        """the codes the register may hold at time tt: the last write before it and every write it cannot order. iq:
        the queue index of a reader MISS shaded at tt: a setter miss is then ordered by the queue (misses are shaded in
        their queue order), only a setter HIT by its clock, undecided within a of tt"""
        base, mid = None, set()
        for (ts, code, qi, wm) in writes:
            if iq is not None and wm:
                if qi < iq:
                    base = code
            elif ts < tt - a:
                base = code
            elif a and ts <= tt + a:
                mid.add(code)
        return frozenset({base} | mid)

    def reg_band(lo, tt, iq):
        """B1 with a clock: the codes the register may hold at any time of the reader's set-up, from its start (lo: a
        setter hit with a clock under lo, one step or more, was shaded before it) to its first run (tt, +-amb): the
        setter misses by the queue, the hits whose clocks fall in [lo, tt + amb] all possible"""
        base, mid = None, set()
        for (ts, code, qi, wm) in writes:
            if wm:
                if qi < iq:
                    base = code
            elif ts < lo - 0.5:
                base = code
            elif ts <= tt + amb:
                mid.add(code)
        return frozenset({base} | mid)
    ent = {}
    for i, (n, y, x, w) in enumerate(Q):
        if P[n][0] != "R":
            continue
        if hyp == "KT2" and not is_kept(P[n], cfg):
            # transient: the live register when the run is shaded (a hit, unmeasured: just after lo, the clock's ties in
            # the queue order, no window [I]; a miss: the reader's time split, with the window)
            out[(n, y)] = reg_at(t[i], amb, i) if miss[i] else reg_at(t[i], 0.0)
            continue
        if miss[i]:
            if hyp in ("A2B2", "KT2"):
                ent[n] = reg_at(t[i], amb, i)          # B2: at the first run (a run is shaded whole: = its first pixel)
            elif la == 0:
                ent[n] = reg_band(lo_of[i], t[i], i) if (clk is not None and i in lo_of) else reg_at(t[i], amb, i)
            else:
                prev = [j for j in range(i) if miss[j]]      # set up while the la-th miss before it was shaded
                ent[n] = reg_at(t[prev[-la]] + 5e-5, 0.0) if len(prev) >= la else frozenset([None])
        out[(n, y)] = ent[n]
    return out


def predict_set(P, cfg, v, rec, hyp, la_set=(0,), rfirst=0.0):
    """predict() united over the look-ahead depths a scene's clock allows (la_set)"""
    out = {}
    for la in (la_set if hyp in LA_HYPS else (min(la_set),)):
        for key, s in predict(P, cfg, v, rec, hyp, la, rfirst).items():
            out[key] = out.get(key, frozenset()) | s
    return out


def measured(P, rec):
    """{(reader, line): code} from a log: the reader's pixels on the line (None if they disagree)"""
    out = {}
    for n, pr in enumerate(P):
        if pr[0] != "R":
            continue
        kind, x, y0, w, h = pr[:5]
        for y in range(y0, y0 + h):
            vals = {(rec["rows"][y][xx] >> 24) & 0xff for xx in range(x, x + w)}
            out[(n, y)] = vals.pop() if len(vals) == 1 else None
    return out


def collapse(seq):
    """[(line, label)] -> 'L0-31 0:6, L32 ...' runs of one label"""
    parts, i = [], 0
    while i < len(seq):
        j = i
        while j + 1 < len(seq) and seq[j + 1][1] == seq[i][1] and seq[j + 1][0] == seq[j][0] + 1:
            j += 1
        a, b = seq[i][0], seq[j][0]
        parts.append(f"{a}{'-' + str(b) if b != a else ''} {seq[i][1]}")
        i = j + 1
    return ", ".join(parts)


def set_label(s, v):
    return "|".join(sorted(label(c, v) for c in s)) if s else "-"


def stuck_line(meas, n, h0):
    ys = sorted(y for (m, y) in meas if m == n)
    return next((y for y in ys if meas[(n, y)] == 0), None)


def stuck_visit(P, cfg, st):
    """v 7: W's first run queued after the trigger X: its queue index, line and, with the sorter (0x101 / 0x10101), the
    visit (order.py drain) it is in and its place in it (0: it starts the visit), against the measured stuck line st"""
    rs = runs(tags(P))
    if cfg == 0:
        Q, drains = list(rs), None
    else:
        Q, drains = order.sort_runs(list(rs), order.WINDOW)
    ix = next(i for i, r in enumerate(Q) if P[r[0]][0] == "X")
    iw = next((i for i in range(ix + 1, len(Q)) if P[Q[i][0]][0] == "R"), None)
    if iw is None:
        return "no reader run queued after the trigger"
    r = Q[iw]
    txt = f"queue: X #{ix}, W's first run after it #{iw} (line {r[1]})"
    if drains is not None:
        k = 0
        for d, (tp, rr) in enumerate(drains):
            if r in rr:
                place = rr.index(r)
                txt += (f", visit {d} of {len(drains)} (W's visit; place {place}"
                        f"{': the visit starts with it' if place == 0 else ': inside the visit'})")
                prev_w = [q[1] for q in rr[:place] if P[q[0]][0] == "R"]
                if prev_w:
                    txt += f" [W's runs before it in the visit: lines {prev_w[0]}-{prev_w[-1]}]"
                break
            k += len(rr)
    else:
        txt += ", raster (no visits)"
    if st is not None:
        txt += f"; measured alpha 0 from line {st}: " + ("the same line" if st == r[1] else f"NOT W's first run after X")
    return txt


def rfirst_of(D, O, cfg):
    """R's first run (palette clock steps after lo) at one configuration, from scene 14 (v 8 p 1, no KS) on lines
    1 .. 31: g = the median of hi - lo around R(y) (lo the latest measured miss queued before it, hi the first queued
    after it: x 23's clock), less hi's own set-up (a palette clock, SU_TEX): R's set-up and its 4 pixels (gr); R's set-up
    spans [lo, lo + gr - 4 pixels] and its first run (= its first pixel: a run is shaded whole) is at rfirst = gr - 4
    pixels (one clock a pixel). (rfirst, text)"""
    for i, (v, k, p) in D.items():
        if i // 1000 == cfg and (v, k, p) == (8, 0, 1) and i in O:
            P = scene(v, k, p)
            Q = queue(runs(tags(P)), cfg)
            miss = store(Q, P, cfg)
            clk = clocks_of(O[i], Q, P)
            if clk is None:
                break
            cpw = cpw_of(O[i])
            gs = []
            for y in range(1, 32):
                ir = next(j for j, r in enumerate(Q) if P[r[0]][0] == "R" and r[1] == y)
                lo = next((clk[j] for j in range(ir - 1, -1, -1) if clk[j] is not None and miss[j]), None)
                hi = next((clk[j] for j in range(ir + 1, len(Q)) if clk[j] is not None and miss[j]), None)
                if lo is not None and hi is not None:
                    gs.append(hi - lo)
            if not gs:
                break
            gs.sort()
            g = gs[len(gs) // 2]
            gr = max(g - SU_TEX / cpw, 2 * AMB + 1)
            rf = gr - R_PIX / cpw
            return rf, (f"scene {i}: hi - lo median {g} steps ({g * cpw:.0f} clk), less a clock's set-up "
                        f"{SU_TEX:.0f}: R {gr * cpw:.0f} clk; R's set-up lo .. lo + {rf:.2f} steps, its first run at "
                        f"lo + {rf:.2f} (+-{AMB:.0f} undecided)")
    cpw = CPW_DEF
    rf = SU_BUMP / cpw
    return rf, (f"no scene 14 with a clock at this configuration: R's set-up = a bump set-up ({SU_BUMP:.0f} clk), "
                f"its first run at lo + {rf:.2f} steps")


R_PIX = 4.0            # R(y)'s pixels in v 8 (one clock a pixel)


def ks_evidence(P, rec, cfg, rfirst):
    """v 8 p 0 / 2: per line 1 .. 31, when the hit KS(y) was shaded against R(y). '.' KS(y) is QUEUED before R(y) (the
    sorter's visits at 0x101 / 0x10101: queue order, not overtaking; such lines say nothing on A1 / A2); else KS(y)'s
    clock d steps after lo (the latest measured miss queued before R(y): R's set-up starts there): '2' d <= -1 (before
    R's set-up began: A1 against every A2, B1 or B2), 'B' 0 <= d < rfirst - AMB (during R's set-up, before its first run:
    A1 against A2B2 only, A2B1 undecided), '?' within AMB of R's first run, 'A' d > rfirst + AMB (after R: says nothing)"""
    rows = rec["rows"]
    Q = queue(runs(tags(P)), cfg)
    miss = store(Q, P, cfg)
    ks_n = next(n for n, pr in enumerate(P) if pr[0] == "S" and pr[5] == 250)
    ck = lambda r: rows[r[1]][r[2]] & 0xffffff
    s = ""
    for y in range(1, 32):
        iq_r = next(i for i, r in enumerate(Q) if P[r[0]][0] == "R" and r[1] == y)
        iq_k = next(i for i, r in enumerate(Q) if r[0] == ks_n and r[1] == y)
        if iq_k < iq_r:
            s += "."
            continue
        lo = next((ck(Q[j]) for j in range(iq_r - 1, -1, -1) if P[Q[j][0]][0] in "CS" and miss[j]), None)
        d = ck(Q[iq_k]) - (lo if lo is not None else 0)
        s += "2" if d <= -1 else "B" if d < rfirst - AMB else "A" if d > rfirst + AMB else "?"
    return s


def p3_evidence(P, rec, cfg):
    """v 8 p 3: per line 1 .. 31, the order the clock shows: s(y) < KS(y) < lo (x 19, the last miss queued before R(y),
    where R's set-up starts) by one step or more on each side: '+' both (A1 against every A2, whatever B), 's' KS(y) not
    after s(y) (it passed s(y): the line then says nothing), 'l' KS(y) not before lo (its pass of R's set-up not shown:
    the line then splits A1 from A2B2 only), '.' KS(y) queued after R(y) (the sorter)"""
    rows = rec["rows"]
    Q = queue(runs(tags(P)), cfg)
    miss = store(Q, P, cfg)
    ks_n = next(n for n, pr in enumerate(P) if pr[0] == "S" and pr[5] == 250)
    ck = lambda r: rows[r[1]][r[2]] & 0xffffff
    out = ""
    for y in range(1, 32):
        iq_r = next(i for i, r in enumerate(Q) if P[r[0]][0] == "R" and r[1] == y)
        iq_k = next(i for i, r in enumerate(Q) if r[0] == ks_n and r[1] == y)
        iq_s = next(i for i, r in enumerate(Q) if P[r[0]][0] == "S" and P[r[0]][5] == ac(y, 0))
        if iq_k > iq_r:
            out += "."
            continue
        lo = next((ck(Q[j]) for j in range(iq_r - 1, -1, -1) if P[Q[j][0]][0] in "CS" and miss[j]), None)
        k_, s_ = ck(Q[iq_k]), ck(Q[iq_s])
        out += "s" if k_ < s_ + 1 else "l" if lo is not None and k_ > lo - 1 else "+"
    return out


def v9_steps(rec, k):
    """v 9 line 24: the steps s_0 > s_1 > .. > s_n > the clock after, in clocks"""
    r = rec["rows"][24]
    cpw = cpw_of(rec)
    c = [r[0] & 0xffffff] + [r[5 + m - 1] & 0xffffff for m in range(1, k + 1)] + [r[5 + k] & 0xffffff]
    return [(b - a) * cpw for a, b in zip(c, c[1:])]


def scene_la(rec, P, v, k, cfg):
    """the look-ahead depths a scene allows for A1B2 / KT1 / A2B1 / A3B1, read from ITS OWN clock: (la_set, text, L).
    v 0 .. 8: {0} (every run 1 .. 32 pixels against set-ups of 39 .. 64 clocks: set-up bound, nothing runs ahead
    [I]). v 9: the steps s_{j-1} > s_j for j = 2 .. n (the step into s_1 also holds R's own runs: 4 pixels sort off,
    its 8 lines in one visit sorted, so it is not read); s_j counts as set up ahead when its step is under half a
    setter's set-up (SU_OFS / 2): s_2 .. s_{L} in a row from s_2 (L = n when every one is short; s_1 is ahead whenever s_2
    is: set-ups are done in the queue order). Those set-ups were done by the time s_1 was shaded, right after R's first
    run; R's runs (4 .. 38 clocks) are shorter than one set-up, so at most one of them finished during R: la in {L - 1,
    L}. L 1 (s_2's step long): {0, 1}. Without a clock (refsw3-offline, p2-offline through tm_log.py with no clock):
    LA_BLOCK behind the block, 0 elsewhere (the model's default, not a reading)."""
    if v != 9:
        return (0,), None, None
    block = any(pr[0] == "B" for pr in P)
    Q = queue(runs(tags(P)), cfg)
    if rec is None or clocks_of(rec, Q, P) is None:
        return ((LA_BLOCK,) if block else (0,)), "no clock in this log: the model's default", None
    st = v9_steps(rec, k)
    inner = st[1:k]
    thr = SU_OFS / 2
    lead = next((m for m, x in enumerate(inner) if x >= thr), len(inner))
    L = k if lead == len(inner) else lead + 1
    las = tuple(sorted({max(0, L - 1), L}))
    txt = ("steps s0>s1..sn>C " + " ".join(f"{x:.0f}" for x in st)
           + f"; s2..s{k} under {thr:.0f} clk in a row from s2: {lead} of {len(inner)}"
           + (" (every one: the look-ahead covers every setter)" if lead == len(inner) else "")
           + f" -> L {L}, la in {{{', '.join(map(str, las))}}}")
    return las, txt, L


def la_evidence(rec, P, v, k, cfg, D=None, O=None, i=None):
    """v 9: the look-ahead reading and its verdict: YES when L >= 2 (A1B2 / KT1 then predict s_{L-1} | s_L, never A1B1's
    s_0: the scene splits B1 from B2), NO when L <= 1 (B1 and B2 give the same pixels here)"""
    Q = queue(runs(tags(P)), cfg)
    if rec is None or clocks_of(rec, Q, P) is None:
        return "no clock in this log (or the whole render on one palette clock step): no reading"
    las, txt, L = scene_la(rec, P, v, k, cfg)
    txt += ("; YES: the look-ahead passed R (A1B2 / KT1 predict s%d|s%d, A1B1 s0)" % (max(0, L - 1), L) if L >= 2 else
            "; NO: the look-ahead did not pass R by a full set-up (A1B1 and A1B2 give the same pixels here)")
    # the tail after the look-ahead ran out: the scene's own full set-up, a cross-check of SU_OFS (not used)
    st = v9_steps(rec, k)
    tail = [x for x in st[L:k]] if L < k else []
    if tail:
        tail = sorted(tail)
        txt += f"; tail s{L + 1}..s{k} median {tail[len(tail) // 2]:.0f} clk a step (against SU_OFS {SU_OFS:.0f})"
    if D is not None and i is not None:
        j = la_from_pixels(D, O, i)
        if j is not None:
            txt += (f"; the pixels read s{j} (reported only: the depth is not fitted to them; with n = 6 every la >= 6"
                    f" gives s6, so only n = 14 tells the depth from the pixels)")
    return txt


def la_from_pixels(D, O, i):
    """v 9 n 14: the s_j the reader shows on line 24 (a cross-check of the clock's L, never used as the depth)"""
    v, k, p = D[i]
    if v != 9 or k != 14 or i not in O:
        return None
    P = scene(v, k, p)
    n = next(n for n, pr in enumerate(P) if pr[0] == "R")
    c = measured(P, O[i]).get((n, 24))
    return c - 200 if c is not None and 200 <= c <= 214 else None


def ltn_timing(D, O):
    """the last-two-keys lookup in time (sort off): scene 4 (v 3 k 1, W ends on line 30: transient) against scene 6 (W
    kept: a hit on every line). Line period = S(y + 1)'s clock - S(y)'s, median over y 1 .. 29, in clocks. W found again
    on every line (LTN 2) adds nothing; W set up again on every line (LTN 1, lt1) adds its set-up (a bump map, SU_BUMP):
    a set-up-bound line. This splits lt1 from KT1, whose pixels are the same in every scene when the look-ahead does not
    pass R (PLAN D20 (1) design, point 4)"""
    def period(i):
        v, k, p = D[i]
        P = scene(v, k, p)
        Q = queue(runs(tags(P)), 0)
        if clocks_of(O[i], Q, P) is None:
            return None
        rows = O[i]["rows"]
        ps = sorted(((rows[y + 1][0] & 0xffffff) - (rows[y][0] & 0xffffff)) * cpw_of(O[i]) for y in range(1, 30))
        return ps[len(ps) // 2]
    a = next((i for i, d in D.items() if i < 1000 and d == (3, 1, 0) and i in O), None)
    b = next((i for i, d in D.items() if i < 1000 and d == (3, 1, 1) and i in O), None)
    if a is None or b is None:
        return None
    pa, pb = period(a), period(b)
    if pa is None or pb is None:
        return f"scenes {a} / {b}: no clock in this log"
    dlt = pa - pb
    cpw = cpw_of(O[a])
    verdict = ("W SET UP AGAIN on every line (LTN 1: lt1, not KT1 / A1B1 with LTN 2)" if dlt >= SU_BUMP / 2 + cpw else
               "W not set up again on any line: LTN 2, OR W kept (K30: the console keeps a reader ending on line 30, so"
               " this pair does not split LTN 1 from 2 if K30 holds)" if dlt <= SU_BUMP / 2 - cpw else
               "undecided (within a step of half a bump set-up)")
    return (f"scene {a} line period {pa:.0f} clk, scene {b} (W kept) {pb:.0f} clk: +{dlt:.0f} clk against a bump set-up "
            f"{SU_BUMP:.0f}: {verdict}")


def table_K(D, O, out=print):
    out("K. The readers' offset colour by line (decoded setter: line:place, P0, KS, s<j>), and per hypothesis the lines")
    out("   it predicts right (of the reader's lines; v 7: the lines before the stuck alpha); '*' = every line; '(u N)':")
    out("   N of them right only as one of two or more codes the clock or the look-ahead reading leaves open")
    tot = {h: [0, 0, 0] for h in HYPS}
    rh = {}
    for c in (0, 1, 2):
        if any(j // 1000 == c and j in O for j in D):
            rh[c] = rfirst_of(D, O, c)
            out(f"   cfg {CFG_NAMES[c]}: the reader's set-up and first run: {rh[c][1]}")
    lt = ltn_timing(D, O)
    if lt:
        out(f"   LTN (sort off): {lt}")
    for i in sorted(D):
        if i not in O:
            continue
        v, k, p = D[i]
        cfg = i // 1000
        P = scene(v, k, p)
        rec = O[i]
        meas = measured(P, rec)
        readers = [n for n, pr in enumerate(P) if pr[0] == "R"]
        out(f"   {i:4d} cfg {CFG_NAMES[cfg]:7s} {fmt_scene(v, k, p)}")
        st = {n: stuck_line(meas, n, P[n][2]) for n in readers} if v == 7 else {}
        for n in readers:
            seq = [(y, label(c, v)) for (m, y), c in sorted(meas.items(), key=lambda kv: kv[0][1]) if m == n]
            out(f"        reader {n}: {collapse(seq)}" + (f"   [alpha 0 from line {st[n]}]" if v == 7 else ""))
        las, _, _ = scene_la(rec, P, v, k, cfg)
        res = []
        for h in HYPS:
            pr = predict_set(P, cfg, v, rec, h, las, rh[cfg][0])
            good = cnt = und = 0
            for key, c in meas.items():
                if v == 7 and st.get(key[0]) is not None and key[1] >= st[key[0]]:
                    continue
                cnt += 1
                s = pr.get(key, frozenset())
                if c in s:
                    good += 1
                    und += len(s) > 1
            tot[h][0] += good
            tot[h][1] += cnt
            tot[h][2] += und
            res.append(f"{h} {'*' if good == cnt else good}" + (f" (u {und})" if und else ""))
        out("        " + "  ".join(res))
        if v == 7:
            out(f"        stuck alpha: {stuck_visit(P, cfg, st[readers[0]])}")
        has_clk = clocks_of(rec, queue(runs(tags(P)), cfg), P) is not None
        if v == 8 and p in (0, 2, 3) and not has_clk:
            out("        KS(y): no clock in this log")
        elif v == 8 and p in (0, 2):
            out(f"        KS(y) against R(y), lines 1-31: {ks_evidence(P, rec, cfg, rh[cfg][0])}  (2 before R's set-up,"
                f" B during it, ? at R's first run, A after; . queued before R)")
        elif v == 8 and p == 3:
            out(f"        KS(y) between s(y) and R's set-up, lines 1-31: {p3_evidence(P, rec, cfg)}  (+ both by a step,"
                f" s not after s(y), l not before lo, . queued after R)")
        if v == 9:
            out(f"        look-ahead: {la_evidence(rec, P, v, k, cfg, D, O, i)}")
    out("   all scenes: " + "  ".join(f"{h} {g}/{c}" + (f" (u {u})" if u else "") for h, (g, c, u) in tot.items()))
    return tot


def grouped(P, cfg, v, rec, la_set=None):
    """[(hypotheses, prediction text)]: hypotheses that predict the same lines grouped"""
    readers = [n for n, pr in enumerate(P) if pr[0] == "R"]
    one_line = all(P[n][4] == 1 for n in readers) and len(readers) > 1
    if la_set is None:
        la_set = scene_la(rec, P, v, 0, cfg)[0]
    groups = {}
    for h in HYPS:
        pr = predict_set(P, cfg, v, rec, h, la_set)
        if one_line:
            txt = "R(y): " + collapse([(y, set_label(c, v)) for (m, y), c in sorted(pr.items(), key=lambda kv: kv[0][1])])
        else:
            txt = " | ".join(f"R{n}: " + collapse([(y, set_label(c, v)) for (m, y), c in sorted(pr.items(),
                                                                                                 key=lambda kv: kv[0][1])
                                                    if m == n]) for n in readers)
        groups.setdefault(txt, []).append(h)
    res = [(hs, txt) for txt, hs in groups.items()]
    if v == 7:
        res.append((["stuck"], stuck_pred(P, cfg)))
    return res


def stuck_pred(P, cfg):
    """v 7: the reader's first line shaded after the trigger: in the queue order (refsw3) and with the hits moved by the
    overtaking model (the console's clocked order, D19 v 3 / 9: sort off 18, sorted as the queue)"""
    rs = runs(tags(P))
    Q = queue(rs, cfg)
    miss = store(Q, P, cfg)
    tq = [float(i) for i in range(len(Q))]
    to = times(Q, P, miss, None)
    res = []
    for name, t in (("queue", tq), ("overtaking model", to)):
        tx = next(t[i] for i, r in enumerate(Q) if P[r[0]][0] == "X")
        ys = sorted(r[1] for i, r in enumerate(Q) if P[r[0]][0] == "R" and t[i] > tx)
        res.append(f"{name}: alpha 0 from line {ys[0] if ys else None}")
    return "; ".join(res) + "; " + stuck_visit(P, cfg, None)


SCN = [(0, 7, 0), (1, 7, 8), (1, 7, 20), (2, 7, 0), (3, 1, 0), (3, 2, 0), (3, 1, 1), (4, 4, 14), (4, 4, 16),
       (5, 3, 0), (5, 3, 16), (6, 7, 0), (7, 7, 0), (8, 0, 0), (8, 0, 1), (9, 6, 1), (9, 14, 1), (9, 6, 0), (9, 6, 3),
       (8, 0, 2), (8, 0, 3)]


def show_predictions(out=print, la=None):
    """every scene's predictions from the order model alone (no log: hits in their queue place; la: LA_BLOCK behind the
    block and 0 elsewhere, or the depth given with --la on every v 9 scene)"""
    for cfg in (0, 1, 2):
        for si, (v, k, p) in enumerate(SCN):
            if v == 6 and cfg == 2:
                continue
            P = scene(v, k, p)
            out(f"   {1000 * cfg + si:4d} cfg {CFG_NAMES[cfg]:7s} {fmt_scene(v, k, p)}")
            ls = (la,) if (la is not None and v == 9) else None
            for hs, txt in grouped(P, cfg, v, None, ls):
                out(f"        {' = '.join(hs):40s} {txt}")


def identities(la=None, out=print):
    """the hypothesis pairs whose pixels agree in EVERY scene (no clock: hits in their queue place), at the model's
    default look-ahead or at --la on every v 9 scene: what pixels alone cannot split"""
    same = {(a, b): True for ai, a in enumerate(HYPS) for b in HYPS[ai + 1:]}
    split_by = {key: [] for key in same}
    for cfg in (0, 1, 2):
        for si, (v, k, p) in enumerate(SCN):
            if v == 6 and cfg == 2:
                continue
            P = scene(v, k, p)
            ls = (la,) if (la is not None and v == 9) else scene_la(None, P, v, k, cfg)[0]
            pr = {h: predict_set(P, cfg, v, None, h, ls) for h in HYPS}
            for (a, b) in same:
                if pr[a] != pr[b]:
                    same[(a, b)] = False
                    split_by[(a, b)].append(1000 * cfg + si)
    out(f"   look-ahead: {'LA_BLOCK behind the block, 0 elsewhere' if la is None else la} ")
    out("   never split: " + ", ".join(f"{a}={b}" for (a, b), s in same.items() if s))
    for key in (("A1B1", "A1B2"), ("A1B1", "A3B1"), ("A2B2", "A2B1"), ("lt1", "KT1"), ("A1B1", "A2B2"), ("A2B2", "KT2")):
        out(f"   {key[0]} / {key[1]}: split by scenes {split_by[key] or 'none'}")


def check(path):
    D, O = load(path)
    bad = 0
    for i, (v, k, p) in sorted(D.items()):
        if i not in O:
            print(f"scene {i} no readback")
            bad += 1
            continue
        P = scene(v, k, p)
        g = tags(P)
        ok = True
        for y in range(32):
            for x in range(32):
                c = O[i]["rows"][y][x]
                n = (((c >> 16) & 255) | (((c >> 8) & 255) << 8)) // 2 if (c & 0xff) == 0x80 else -1
                ok &= n == g[y][x]
        lost = [n for n in range(len(P)) if all(n not in r for r in g)]
        print(f"scene {i:3d} {fmt_scene(v, k, p):28s} {'ok' if ok else 'DIFFERENT'} ({len(P)} primitives, {len(lost)} not seen)")
        bad += (not ok) + (len(lost) > 0)
    print(f"{len(D)} scenes, {bad} bad")
    return bad


def self_check(path):
    """refsw3-offline's own pixels against the model's REF (every reader line of every scene)"""
    D, O = load(path)
    bad = n_all = 0
    for i, (v, k, p) in sorted(D.items()):
        P = scene(v, k, p)
        meas = measured(P, O[i])
        pr = {key: next(iter(s)) for key, s in predict(P, i // 1000, v, None, "REF").items()}
        st = None
        if v == 7:
            n = next(n for n, q in enumerate(P) if q[0] == "R")
            st = stuck_line(meas, n, 0)
        miss = [key for key, c in meas.items() if not (st is not None and key[1] >= st) and pr.get(key) != c]
        n_all += len(meas)
        bad += len(miss)
        print(f"scene {i:4d} {fmt_scene(v, k, p):28s} {'REF ok' if not miss else 'REF differs on %d lines' % len(miss)}"
              + (f" (alpha 0 from line {st})" if v == 7 else ""))
    print(f"{n_all} reader lines, {bad} differ")
    return bad


if __name__ == "__main__":
    a = sys.argv[1:]
    if a and a[0] == "--check":
        sys.exit(1 if check(a[1]) else 0)
    if a and a[0] == "--self":
        sys.exit(1 if self_check(a[1]) else 0)
    la_opt = int(a[a.index("--la") + 1]) if "--la" in a else None
    if a and a[0] == "--predict":
        show_predictions(la=la_opt)
        sys.exit(0)
    if a and a[0] == "--identities":
        identities(la_opt)
        sys.exit(0)
    for li, path in enumerate(a):
        print(f"log {li}: {path}")
        D, O = load(path)
        table_K(D, O)
