#!/usr/bin/env python3
"""D20B (TM_D20B, 2026-12-13): the second D20 (1) console probe (polly2-rtl docs/PLAN.md D20 (1), the owner's «Δεύτερο
probe + D21 τώρα»; main.c "D20B"): what refsw3 needs to implement A1B1 bit-exactly, the store's side.

    python3 pvr-tests/timemeas/d20b.py <log>[+<log>...] [--ref <refsw3-offline log>]
                                                    tables K30 / CLS / V0 / LTN / WR from a console log (slices joined
                                                    with '+'); --ref: refsw3-offline's run of tm-d20b (v 14 s 4 / 5 / 8's
                                                    full-colour light)
    python3 pvr-tests/timemeas/d20b.py --check <own-colour log>  the geometry: tm-d20bc through refsw3-offline, every
                                                    pixel's primitive against scene(), every scene's id against SCN
    python3 pvr-tests/timemeas/d20b.py --self <refsw3-offline log> the REF model against refsw3 4f3efe15's own pixels
    python3 pvr-tests/timemeas/d20b.py --predict    every scene's predictions without a log
    python3 pvr-tests/timemeas/d20b.py --emit-c     main.c's scn[] table (SCN is the one source of the scene list)

The known-good check of the run is D20's own K30 scene (TM_D20 -DD20_CFG=0 -DD20_SI0=3 -DD20_SI1=3, v 2: W x 8 .. 31,
lines 0 .. 30), read with d20.py: the same geometry as run 76, so K30 is re-anchored on the day.

The rule D20 (1) pinned (A1B1): one last-offset-colour register, written by the SET-UP of a setter (a hit writes
nothing), in the queue order of the misses; a reader (a bump map without the offset bit) copies it at each of its own
set-ups. Which uses are set-ups is the store: kept entries (16, FIFO) for primitives that are kept, the last LTN keys
looked up for the others, nothing kept with SPAN_SORT_CFG 0x10101. This probe asks:

(1) K30, which primitives that do not reach line 31 are kept (v 10 readers, pixels; v 11 other classes, the line
    period). The keep rules (each a predicate on the primitive; every one keeps what reaches line 31):
      EB      y + h >= 32 only (E-BOTTOM as MT4 has it; D20 (1) refuted it for the 24 x 31 reader)
      K30R    a READER ending on line 30 too (d20.py K30, the class)
      WIDE    any primitive wider than 1 ending on line 30 (the cross-check's wide31: the width)
      MULTIR  a reader of more than one line anywhere (the cross-check's multiR: a class rule, no boundary)
      TALLR   a reader from line 0 ending on line 30 (the height: 31 lines)
      BOT30   any primitive ending on line 30 (D19's 1x31 palette refutes it; listed for the classes)
      ER      E-RIGHT: any primitive with a corner at or beyond x 32 OR y 32 (x + w >= 32 or y + h >= 32), every
              class. Both of D20's kept readers touched x 31; every unkept column of D19 was at x 0 .. k - 1. With
              16 FIFO entries it also gives v 0's re-setups (below) with no other mechanism
      ERR     E-RIGHT for readers only (EB for every other class)
      ERR31   ER, and a READER kept at x + w >= 31 too (the x-side boundary one column further left for readers)
      ER31    any primitive at x + w >= 31 (a foil: D20 (1) v 0's 1x1 palette setters at x 25 .. 30 were not kept, and
              the archived T6 / order logs read every palette column at x 30 a miss, below)
    v 10 / v 11 put T at x 5 (off the right edge) or flush right (x 32 - w .. 31): the pairs split ER / ERR from
    K30R / WIDE / TALLR (1 x 31 at x 5: K30R keeps, ER not; 24 x 16 flush right: ER keeps, K30R not). v 10 d 2 (review
    item 1) puts the reader ENDING AT x 30 (x 31 - w .. 30, a kept clock column at x 31): 24 x 31 at x 7 and 1 x 31
    at x 30 ending on line 30, 1 x 16 at x 30 on lines 0-15, sort off and 0x101: ER / ERR keep none, ERR31 all
    three, K30R the two ending on line 30. It isolates the x-side boundary for readers (every reader before reached x
    31 or ended at x 28 or less), so that v 13's T (ending at x 30 in layouts 1 / 3) is read with the right keep rule
    (ERR31 is in v 13's combinations).
    The archived data, before this probe (polly2-rtl agents/mt4v/d20b/er16x, review item 2; no console):
      T6 / order logs (run45, timemeas_spansort0_order): every palette column (sprites 1 x 2 / 4 / 16, quads 8 x 8)
      touching x 31 and ending above line 31 is HIT (shaded 120-740 clk before the run ahead of it: it overtook) on
      132 / 132 runs, and the same columns at x 30 MISS (37-50 clk) on 111 / 111 runs (one line, order scene 11 line
      12, reads as a swap: x 31 overtook both x 29 and x 30): ER 241 / 243 by the deltas, EB 111, ER31 132. For
      palette sprites and quads the boundary is x + w = 32 exactly. (The pixel box is not the keep box: a
      column covered on odd lines, scenes 15 / 16, and the quads of 39 / 40 / 122 / 124 keep by what was sent.)
      D19 (c) part 2/3 sort off: on the 54 scenes with primitives that touch x 31 and end above line 31 (family 1
      pos 3, family 3, family 6) the extra misses fall exactly where ER16 FIFO puts them (W and H re-set up on
      lines 15 and 30: intervals 14 / 29, 1-2 misses each; per 2 single misses on 14 / 15 / 29): 54 / 54 scenes, EB16
      30, ER15 15, ER17 36, ER16 LRU 30, NRU 36, tree PLRU 30. This is family 6's unexplained +0.13 a line (WHnf
      +0.14, nWHf +0.07: ER16 gives both) and family 1 pos 3's 0.13-0.23. Family 4's pixels: every store alike
      (1248 / 1248 runs). So ER16 with FIFO replacement is consistent with every archived console log; the policy
      among kept entries is FIFO (LRU / NRU / PLRU and 15 / 17 entries are out); v 12 re-tests it.
(2) v 0's periodic re-setup of a kept reader W (v 12; every store is scored with each replacement policy, review
    item 3: fifo, lru, nru (clock) at 15 / 16 / 17 entries and tree PLRU at 16). D20 (1): sort off, 7 one-pixel setters a line to W's right
    (the last at x 31), W set up again on lines 15 and 30 (14:6, 29:6), 0x101 once on line 25; with the setters to
    W's left (v 1 / 6 / 7) never.
      ER16    E-RIGHT, 16 FIFO entries: the setter at x 31 is kept, one new kept entry a line, so W (inserted first)
              is evicted after 15 more and set up again; with 0x101 the sorter's order gives line 25. Reproduces every
              D20 (1) scene (polly2-rtl agents/mt4v/d20b/eright/er_d20.py: 1705 of 1726 lines, the 21 left are v 7's
              stuck-alpha lines every hypothesis misses); ER15 / ER17 do not (v 0, v 4)
      CNT     W set up again at its first run after N misses since its last set-up (N 100 / 105 from v 0; refuted by
              v 6 / v 7 already); a count control
      LEADL   after 12 lines whose hit H(y) passes more than 15 waiting misses (v 0: lines 4-15, 19-30), counted from
              the scene's own clock; W set up again at its run on the line that completes the 12
      EXC     after an excess sum(lead - 15) of 36 over those lines (v 0: 12 x 3), from the clock
    The lead: setter misses of earlier lines shaded after H(y), H(y) the hit at x 0 on line y (the hot column; with nh
    0 the background, a kept palette clock: also a hit with a clock). It is read from the clocks only, so it means the
    same with 0x101 (whatever queued H(y) ahead of them: the overtaking or the sorter). With 0x101 the sorter drains
    H's runs in batches and the lead climbs without bound (D20 run 78: 7 a line to 109); there LEADL / EXC with D20's
    constants miss D20's own 0x101 v 0 already (20 / 19 of 32 W lines; ER16 and CNT 32 / 32: polly2-rtl
    agents/mt4v/d20b/eright/v0_d20_tables.txt), so the 0x101 scenes test ER16 and CNT; the lead rules are only
    printed there. LEADL and EXC are the same
    rule wherever the lead plateaus at 18 (D20's v 0); they split only where the plateau moves. k 5 / 10, nh 3 and K
    4 (the ISP slowed) are expected to move it, but no model predicts by how much: LEADL vs EXC may stay undecided.
    ER16 against the lead rules is decided regardless: edge 1 (a kept full-height column at x 31, the setters one place
    left: no new kept entry a line; ER16 no re-setup, the lead rules theirs from the clock) and edge 2 (the x 31 setter
    on even lines only: ER16 about every 30 lines).
(3) LTN (v 13, sort off): n keys between T's runs on two lines, T never touching x 31 or line 31 (no rule keeps it,
    MULTIR aside for the reader). Layout 1: s(y) x 0, n - 1 one-pixel clocks, T, a kept column at x 31; layout 2:
    n - 1 clocks, T, s(y) at x 31 (kept under ER, not under the other rules); layout 3 (palette T, timed): a kept
    column at x 0, T, a kept column at x 31, no setter; layout 0: D20 v 3's (T to x 31: kept under ER). A second
    dimension: LK, whether a KEPT run's key enters the last-keys list (d20.py's model: yes). Every (rule, LTN, LK) is
    predicted. Under ER: layout 1 n 1 (one kept key, one not) re-sets T up for LTN 1 (either LK) and LTN 2 / LK;
    layout 2 n 1 (s(y) the one key, kept) for LTN 1 / LK only; layout 3 (two kept keys, none other) for LTN 1 / LK and
    LTN 2 / LK only. So L1 n 1 + L2 n 1 + L3 tell the four (LTN 1 / 2) x (LK / nLK) apart; L1 n 1 + L2 n 1 alone leave
    LTN 1 / nLK = LTN 2 / LK (one kept key between in both). n 2 / 3 add LTN 3.
    The palette scenes are timed against a control with T ending on line 31 (kept): R(n) = P(n) - P_ctl(n) is T's
    re-setup a line (u, a palette set-up 39) or 0; also the n 1 -> 2 step against n 2 -> 3 (LTN 1: c and c; LTN 2:
    c + u and c, c a one-pixel clock's miss; the threshold u / 2).
(4) the writer / reader classes (v 14), one-line readers R(y) after s(y) (a palette setter) and X(y):
      s 0  X 565 with the offset bit:      W565 R = X (refsw3: a textured setter)  / N565 R = s
      s 1  X untextured with the offset bit: WUNT R = X  / NUNT R = s (refsw3: only textured primitives write)
      s 2  X a bump map WITH the offset bit (writes / reads): BOW writes, lit by its own (refsw3: R = X, X = X);
           BON writes nothing, its own (R = s, X = X); BOREG writes, lit by the register (R = X, X = s); BORN neither
           (R = s, X = s)
      s 3  X a second reader:               A1B1 R = s / RWRITE R = the first reader's own colour (0xff: 'own')
      s 4  s(y) with K3 (green) 0x30 / 0x50, zero texels; s 5 s(y) with K2 (red) 0x40 / 0x60, texels 0x40; s 8 s(y)
           with K3 0x20 and Q (blue) 0x00 / 0x40 alternating, zero texels (Q enters through cos(R - Q): with Q 0x40,
           a quarter turn, the K3 term vanishes): FULL the register keeps all four channels (the reader's light =
           refsw3-offline's, --ref) / ALPHA K1 only (the light = the alpha code) / NOQ (s 8) K1-K3 but not Q (odd
           lines lit as the even ones: the code + K3's term). The raw alpha is printed next to each; a line is
           counted when at least two of the hypotheses differ on it (lines where all give the same value, and lines
           FULL saturates (255: s 4's top lines), are not; on s 8 ALPHA and NOQ can agree on a counted line, so
           their scores share lines, FULL's is still decided alone); FULL +-1 is printed too (an LSB of bump
           arithmetic would otherwise leave both at 0)
      s 6  X a 565 Gouraud triangle with the offset bit, vertex offset alphas (0x18, 0x78, 0xe8) on even lines,
           (0x28, 0x98, 0xf8) odd: LAST (v2, refsw3: the last vertex as sent) / V0 / V1 / PLANE at the first pixel /
           PLANE at the tile origin / NONE (R = s)
      s 7  the same as a quad strip (two triangles, vertices 0x18 0x78 0xe8 0xa8 / 0x28 0x98 0xf8 0xc8): LAST (v3
           of the second triangle, set up last) / T2V1 / V2 / PLANE (the second triangle's at its first pixel) /
           PLANE0 / NONE. V2 stands for two rules with the same pixels: the first triangle's last vertex with the
           second triangle writing nothing (T1LAST), and the second triangle writing its v2 (T2V2) — the same vertex
           of the strip, so whether the strip's second triangle writes is NOT split by s 7 unless LAST / T2V1 hold
Review round 3 (scenes 131-149, appended): v 10 d 3 readers ending at x 29 (ERR30 vs ERR31); v 10 d 4 / v 11 right 2
flush right with the right edge at x 31.75 (main.c rect_dx4: column 31 covered, no vertex at 32.0: ER vs ERV); v 13
L 4-6 (T ending at x 29; L 4 n 1 has one key not kept and two kept between T's runs, the only layout where LTN 2 / nLK
and LTN 3 / LK differ; L 5 / 6 the reader analogues of L 2 / L 3 that ERR31 cannot keep); v 14 s 9 (s 7's strip with
its first triangle overdrawn: T1LAST vs T2V2). Palette L 3 has no setter: its lines are shading-bound and a re-setup
hides under the shading (its period cannot decide; read the readers and L 2 / L 4).
Codes: 7 y + i + 2 = "y:i", 240 P0, 255 'own', 0 'zero'."""
import os
import statistics
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import order  # noqa: E402  (the span sorter's window model)

CFG_NAMES = {0: "0", 1: "0x101", 2: "0x10101"}
KEEP_RULES = ["EB", "K30R", "WIDE", "MULTIR", "TALLR", "BOT30", "ER", "ERR", "ERR31", "ER31", "ERV", "ERR30"]
SU = {"C": 39.0, "S": 64.0, "R": 49.0, "T0": 39.0, "T1": 39.0, "T2": 20.0, "T3": 40.0}   # set-up lengths (clk), docs/timing.md 15-16:
#     only thresholds (half a set-up) for reading a line period, never a prediction
GAP = 900.0            # a line delta over this is a collapse gap (D20: 1685 on v 0, ~1000 on v 1's line 9): dropped, printed
VA = {6: [(0x18, 0x78, 0xe8), (0x28, 0x98, 0xf8)], 7: [(0x18, 0x78, 0xe8, 0xa8), (0x28, 0x98, 0xf8, 0xc8)]}
BG = ("C", 0, 0, 32, 32, 0, "bg")      # the background (a palette clock over the tile: kept), tag -1
LIGHT_S = (4, 5, 8)


def ac(y, i):
    return 7 * y + i + 2


# ---- the scene list: (cfg, v, a, b, c, d, solo); main.c's scn[] is printed from it (--emit-c) ----
SCN = []


def _add(cfg, v, a, b=0, c=0, d=0, solo=0):
    SCN.append((cfg, v, a, b, c, d, solo))


# v 10 (w, y0, e, right): readers, pixels
V10 = [(24, 0, 30, 0), (1, 0, 30, 0), (2, 0, 30, 0), (8, 0, 30, 0), (24, 0, 29, 0), (24, 0, 23, 0), (24, 0, 15, 0),
       (1, 0, 15, 0), (24, 16, 30, 0), (24, 8, 30, 0), (24, 24, 30, 0), (24, 0, 31, 0), (1, 0, 31, 0),
       (24, 0, 30, 1), (1, 0, 30, 1), (24, 0, 15, 1), (1, 0, 15, 1)]
for _cfg in (0, 1):
    for _t in V10:
        _add(_cfg, 10, *_t)
for _t in ((24, 0, 30, 0), (1, 0, 30, 0), (24, 0, 15, 1)):
    _add(2, 10, *_t)                    # 0x10101: nothing kept (the control)
# v 11 (class + 10 right, w, y0, e): other classes, timed, sort off
for _cls in range(4):
    _nw = 2 if _cls == 3 else 1
    for _r, _w, _e in ((0, 24, 30), (0, 24, 31), (0, _nw, 30), (0, _nw, 31), (0, 24, 15),
                       (1, 24, 15), (1, 24, 31), (1, _nw, 30), (1, _nw, 31)):
        _add(0, 11, _cls + 10 * _r, _w, 0, _e)
# v 12 (k, 100 nh + 10 sw + m, K, side + 2 edge): v 0 of D20 (1) varied
for _t in ((7, 110, 0, 0), (7, 110, 0, 2), (7, 110, 0, 4), (5, 110, 0, 0), (5, 110, 0, 2), (10, 110, 0, 0),
           (10, 110, 0, 2), (7, 10, 0, 0), (7, 10, 0, 2), (7, 310, 0, 0), (7, 310, 0, 2), (7, 120, 0, 0),
           (7, 113, 0, 0), (7, 110, 0, 1)):
    _add(0, 12, *_t)
for _t in ((7, 110, 0, 0), (7, 110, 0, 2), (7, 10, 0, 0), (7, 310, 0, 0)):
    _add(1, 12, *_t)
# v 13 (class, e, n + 10 layout): LTN, sort off
for _t in ((0, 15, 1), (0, 15, 11), (0, 15, 12), (0, 15, 13), (0, 15, 21), (0, 15, 22), (0, 15, 23),
           (1, 15, 21), (1, 15, 22), (1, 15, 23), (1, 31, 21), (1, 31, 22), (1, 31, 23), (1, 15, 30), (1, 31, 30)):
    _add(0, 13, *_t)
# v 14 (s): the writer / reader classes; s 2 (a bump map with the offset bit) only in a slice of its own
for _cfg in (0, 1):
    for _s in range(9):
        _add(_cfg, 14, _s, solo=1 if _s == 2 else 0)
# v 12 with the ISP slowed (4 compare-NEVER quads after each setter), sort off: a slice of its own
_add(0, 12, 7, 110, 4, 0, solo=1)
# v 10 with d 2 (review of the design, item 1): readers ENDING AT x 30 (x 31 a kept clock column), the x-side boundary
# for readers: ER keeps none of them, ERR31 (a reader kept at x + w >= 31) all three; sort off and 0x101
for _cfg in (0, 1):
    for _t in ((24, 0, 30, 2), (1, 0, 30, 2), (1, 0, 15, 2)):
        _add(_cfg, 10, *_t)
# review round 3 (2026-12-14), appended so the earlier ids stay:
# item 2: v 10 d 3, readers ENDING AT x 29 (x 30 - w .. 29, a kept 2-wide clock column at x 30 .. 31): ERR31 keeps
# none, ERR30 (a reader kept at x + w >= 30) all three; sort off and 0x101
for _cfg in (0, 1):
    for _t in ((24, 0, 30, 3), (1, 0, 30, 3), (1, 0, 15, 3)):
        _add(_cfg, 10, *_t)
# item 3: v 10 d 4 / v 11 right 2: flush right with the right edge at x 31.75 (covers pixel column 31, every vertex
# below 32.0): ER (the pixels / bounding box reach column 31) keeps, ERV (a vertex at x >= 32.0) does not
for _t in ((24, 0, 30, 4), (1, 0, 30, 4)):
    _add(0, 10, *_t)
for _e in (30, 31):
    _add(0, 11, 20, 1, 0, _e)
# item 1: v 13 layouts 4-6 (T ending at x 29, so ERR31 does not keep a reader T either): L 4 s(y) x 0, n - 1 clocks,
# T, kept columns at x 30 AND x 31 (two kept keys); L 5 n - 1 clocks, T from line 1, s(y) 2 wide at x 30 .. 31 (one
# kept key); L 6 the same with a kept column at x 30 and s(y) at x 31 (two kept keys). LTN 2 / nLK finds T over
# (nk 1, kk 2), LTN 3 / LK does not
for _t in ((0, 15, 41), (0, 15, 42), (0, 15, 51), (0, 15, 52), (0, 15, 61), (1, 15, 41), (1, 31, 41)):
    _add(0, 13, *_t)
# item 4: v 14 s 9, s 7's quad strip with its FIRST triangle overdrawn by a clock sent after it (x 1): only the second
# triangle is shaded, so T1LAST (the second triangle writes nothing: R = s) and T2V2 (R = v2) split
for _cfg in (0, 1):
    _add(_cfg, 14, 9)
SOLO = tuple(i for i, t in enumerate(SCN) if t[6])


def scene(v, a, b, c, d):
    """[(kind, x, y, w, h, code, cls)] in the order sent. kind: C clock, S setter (code: its offset alpha), R reader,
    T a timed non-reader (cls 'T0'..'T3'), X a v 14 writer candidate (cls 's0'/'s1'), B a bump map with the offset bit
    (a quad strip: two triangles, one code), G a Gouraud setter (s 6 a triangle over x 1, 2; s 7 a quad strip, x 1 the
    first triangle, x 2 the second)"""
    P = []
    add = lambda kind, x, y, w, h, code=0, cls="": P.append((kind, x, y, w, h, code, cls))
    if v in (10, 11):
        if v == 10:
            w, y0, e, rt, cls = a, b, c, d, -1
        else:
            w, y0, e, rt, cls = b, c, d, a // 10, a % 10
            rt = 4 if rt == 2 else rt   # v 11 right 2: v 10's d 4 (the right edge at x 31.75)
        tx = 31 - w if rt == 2 else 30 - w if rt == 3 else 32 - w if rt else 5
        dq = 1 if rt == 4 else 0        # quarter pixels taken off the right edge (main.c rect_dx4 = -1)
        if rt == 2:                     # T ending at x 30 (x 31 - w .. 30), a kept clock column at x 31
            if w < 26:
                add("C", 5, 0, 26 - w, 32)
            add("C", 31, 0, 1, 32)
        elif rt == 3:                   # T ending at x 29 (x 30 - w .. 29), a kept 2-wide clock column at x 30 .. 31
            if w < 25:
                add("C", 5, 0, 25 - w, 32)
            add("C", 30, 0, 2, 32)
        elif rt:
            if w < 27:
                add("C", 5, 0, 27 - w, 32)
        elif 5 + w < 32:
            add("C", 5 + w, 0, 27 - w, 32)
        if v == 10:
            P.append(("R", tx, y0, w, e - y0 + 1, 0, "", dq))
        else:
            P.append(("T", tx, y0, w, e - y0 + 1, 0, "T%d" % cls, dq))
        if y0:
            add("C", tx, 0, w, y0)
        if e < 31:
            add("C", tx, e + 1, w, 31 - e)
        for y in range(32):
            for j in range(5):
                add("S", j, y, 1, 1, ac(y, j))
    elif v == 12:
        k, nh, sw, m = a, b // 100, (b // 10) % 10, b % 10
        side, edge = d & 1, d >> 1
        xw, kl = (nh if nh else 1), (k // 2 if side else 0)
        xe = 31 if edge == 1 else 32
        xr = xe - (k - kl) * sw - m
        ww = xr - xw - kl * sw
        add("S", 0, 0, 1, 1, 240)
        if nh:
            add("C", 0, 1, 1, 31)
        for j in range(1, nh):
            add("C", j, 0, 1, 32)
        add("R", xw + kl * sw, 0, ww, 32)
        if edge == 1:
            add("C", 31, 0, 1, 32)
        for y in range(32):
            for j in range(k):
                if edge == 2 and (y & 1) and j == k - 1:
                    continue
                x = xw + j * sw if j < kl else xr + (j - kl) * sw
                add("S", x, y, sw, 1, ac(y, j % 7))
            for j in range(m):
                add("C", xe - m + j, y, 1, 1)
    elif v == 13:
        e, n, L = b, c % 10, c // 10
        kind, tc = ("R", "") if a == 0 else ("T", "T0")
        if L == 0:
            add(kind, n, 0, 32 - n, e + 1, 0, tc)
            if e < 31:
                add("C", 0, e + 1, 32, 31 - e)
        elif L == 1:
            add(kind, n, 0, 31 - n, e + 1, 0, tc)
            add("C", 31, 0, 1, 32)
            if e < 31:
                add("C", 0, e + 1, 31, 31 - e)
        elif L == 2:                    # T from line 1: line 0 a clock and s(0) at x 31 (T(1)'s first set-up reads s(0))
            add(kind, n - 1, 1, 32 - n, e, 0, tc)
            add("C", 0, 0, 31, 1)
            if e < 31:
                add("C", 0, e + 1, 32, 31 - e)
        elif L == 3:
            add("C", 0, 0, 1, 32)
            add(kind, 1, 0, 30, e + 1, 0, tc)
            add("C", 31, 0, 1, 32)
            if e < 31:
                add("C", 1, e + 1, 30, 31 - e)
        elif L == 4:                    # T x n .. 29, kept columns at x 30 and x 31
            add(kind, n, 0, 30 - n, e + 1, 0, tc)
            add("C", 30, 0, 1, 32)
            add("C", 31, 0, 1, 32)
            if e < 31:
                add("C", 0, e + 1, 30, 31 - e)
        else:                           # L 5 / 6: T x n - 1 .. 29 from line 1, line 0 a clock over x 0 .. 29
            add(kind, n - 1, 1, 31 - n, e, 0, tc)
            add("C", 0, 0, 30, 1)
            if L == 6:
                add("C", 30, 0, 1, 32)
            if e < 31:
                add("C", 0, e + 1, 30, 31 - e)
        if L in (0, 1, 4):
            for y in range(e + 1):
                add("S", 0, y, 1, 1, ac(y, 0))
                for j in range(1, n):
                    add("C", j, y, 1, 1)
        elif L == 2:
            for y in range(e + 1):
                for j in range(n - 1 if y else 0):
                    add("C", j, y, 1, 1)
                add("S", 31, y, 1, 1, ac(y, 0))
        elif L in (5, 6):               # s(y) 2 wide at x 30 .. 31 (L 5) or 1 wide at x 31 (L 6)
            for y in range(e + 1):
                for j in range(n - 1 if y else 0):
                    add("C", j, y, 1, 1)
                if L == 5:
                    add("S", 30, y, 2, 1, ac(y, 0))
                else:
                    add("S", 31, y, 1, 1, ac(y, 0))
    elif v == 14:
        add("C", 6, 0, 26, 32)
        for y in range(32):
            add("S", 0, y, 1, 1, ac(y, 0))
            if a in (0, 1):
                add("X", 1, y, 2, 1, ac(y, 1), "s%d" % a)
            elif a == 2:
                add("B", 1, y, 2, 1, ac(y, 1))
            elif a == 3:
                add("R", 1, y, 2, 1)
            elif a in (6, 7, 9):
                add("G", 1, y, 2, 1, 0, "s%d" % (7 if a == 9 else a))
                if a == 9:              # the first triangle (x 1) overdrawn by a clock sent after the strip
                    add("C", 1, y, 1, 1)
            else:
                add("C", 1, y, 2, 1)
            add("R", 3, y, 2, 1)
            add("C", 5, y, 1, 1)
    return P


CLS_NAMES = ["palette", "565", "untextured", "565 Gouraud strip"]


def fmt(v, a, b, c, d):
    if v == 10:
        return f"v10 reader {a}x{c - b + 1} lines {b}-{c}" + {0: "", 1: " RIGHT", 2: " to x30", 3: " to x29",
                                                                  4: " RIGHT edge 31.75"}[d]
    if v == 11:
        return f"v11 {CLS_NAMES[a % 10]} {b}x{d - c + 1} lines {c}-{d}" + {0: "", 1: " RIGHT", 2: " RIGHT edge 31.75"}[a // 10]
    if v == 12:
        return (f"v12 k{a} nh{b // 100} sw{(b // 10) % 10} m{b % 10}" + (f" NEVER x{c}" if c else "") +
                (" split" if d & 1 else "") + {0: "", 1: " edge1(col31)", 2: " edge2(x31 even)"}[d >> 1])
    if v == 13:
        return f"v13 {'reader' if a == 0 else 'palette'} L{c // 10} lines 0-{b} keys {c % 10}"
    return "v14 s%d %s" % (a, ["565 offset", "untextured offset", "bump with offset", "reader, reader", "RGB K3",
                               "RGB K2", "Gouraud triangle", "Gouraud quad", "RGB K3 + Q", "Gouraud quad, tri 1 hidden"][a])


def tags(P):
    g = [[-1] * 32 for _ in range(32)]
    for n, pr in enumerate(P):
        kind, x, y, w, h = pr[:5]
        for yy in range(y, y + h):
            for xx in range(x, x + w):
                g[yy][xx] = n
    return g


def runs(g, P):
    """queued runs (n, y, x, w, part): the quad strips of v 14 s 7 / s 2 split into their two triangles (part 1 / 2)"""
    out = []
    for y in range(32):
        x = 0
        while x < 32:
            e = x
            while e < 32 and g[y][e] == g[y][x]:
                e += 1
            n = g[y][x]
            if n >= 0 and P[n][0] in "GB" and (P[n][0] == "B" or P[n][6] == "s7") and e - x == 2:
                out.append((n, y, x, 1, 1))
                out.append((n, y, x + 1, 1, 2))
            elif n >= 0 and P[n][0] == "G" and P[n][6] == "s7" and e - x == 1:
                out.append((n, y, x, 1, 1 if x == P[n][1] else 2))     # s 9: one triangle of the strip seen
            else:
                out.append((n, y, x, e - x, 0))
            x = e
    return out


def queue(rs, cfg):
    if cfg == 0:
        return list(rs)
    # order.sort_runs takes (n, y, x, w); a strip's two triangles keep their order (as one primitive's runs)
    base = [(r[0] * 4 + r[4], r[1], r[2], r[3]) for r in rs]
    q = order.sort_runs(base, order.WINDOW)[0]
    return [(n // 4, y, x, w, n % 4) for (n, y, x, w) in q]


def kept_rule(rule, pr, cfg):
    kind, x, y, w, h = pr[:5]
    if cfg == 2:
        return False
    if y + h >= 32:
        return True
    end30 = y + h == 31
    right = x + w >= 32                 # covers pixel column 31 (integer geometry: also a corner at 32.0)
    xv = x + w - (pr[7] if len(pr) > 7 else 0) / 4.0     # the right-most vertex
    if rule == "EB":
        return False
    if rule == "K30R":
        return kind == "R" and end30
    if rule == "WIDE":
        return w > 1 and end30
    if rule == "MULTIR":
        return kind == "R" and h > 1
    if rule == "TALLR":
        return kind == "R" and end30 and y == 0
    if rule == "BOT30":
        return end30
    if rule == "ER":
        return right
    if rule == "ERR":
        return kind == "R" and right
    if rule == "ERR31":
        return right or (kind == "R" and x + w >= 31)
    if rule == "ER31":
        return x + w >= 31
    if rule == "ERV":                   # ER by the vertices: a vertex at x >= 32.0 (v 10 d 4 / v 11 right 2 split it)
        return xv >= 32
    if rule == "ERR30":                 # ER, and a READER kept at x + w >= 30 (v 10 d 3 brackets ERR31 from below)
        return right or (kind == "R" and x + w >= 30)
    raise ValueError(rule)


POLICIES = ("fifo", "lru", "nru", "plru")     # the replacement among kept entries (D19 left it open)


class Kept:
    """the kept entries: nkept slots and a replacement policy. fifo: the oldest fill goes; lru: the oldest use (a hit
    is a use); nru: clock / reference bit (set by a fill or a hit; the hand clears set bits and takes the first slot with
    the bit clear); plru: tree pseudo-LRU over 16 slots (a touch points every node on its path away from it; the victim
    follows the bits). A new entry takes the lowest free slot (as polly2-rtl agents/mt4/d19/store_model.py)."""

    def __init__(self, nkept=16, policy="fifo"):
        if policy == "plru" and nkept & (nkept - 1):
            raise ValueError("plru needs a power-of-two store")
        self.n, self.policy = nkept, policy
        self.slot, self.slots = {}, [None] * nkept
        self.fill, self.use, self.ref, self.tree, self.hand, self.t = {}, {}, [0] * nkept, [0] * (2 * nkept), 0, 0

    def __contains__(self, key):
        return key in self.slot

    def _touch(self, key):
        self.t += 1
        self.use[key] = self.t
        s = self.slot[key]
        self.ref[s] = 1
        m = s + self.n
        while m > 1:
            self.tree[m >> 1] = 0 if m & 1 else 1
            m >>= 1

    def hit(self, key):
        self._touch(key)

    def _victim(self):
        if self.policy == "fifo":
            return min(self.slot, key=lambda k: self.fill[k])
        if self.policy == "lru":
            return min(self.slot, key=lambda k: self.use[k])
        if self.policy == "nru":
            while True:
                s = self.hand
                self.hand = (s + 1) % self.n
                if self.ref[s]:
                    self.ref[s] = 0
                else:
                    return self.slots[s]
        m = 1
        while m < self.n:
            m = 2 * m + self.tree[m]
        return self.slots[m - self.n]

    def insert(self, key):
        """a set-up of a kept primitive (re-set up: its entry refilled in place)"""
        if key in self.slot:
            self.t += 1
            self.fill[key] = self.t
            self._touch(key)
            return
        if None not in self.slots:
            v = self._victim()
            self.slots[self.slot.pop(v)] = None
        s = self.slots.index(None)
        self.slots[s] = key
        self.slot[key] = s
        self.t += 1
        self.fill[key] = self.t
        self._touch(key)


def store(Q, P, cfg, rule="ER", ltn=2, nkept=16, resetup=None, lk=True, policy="fifo"):
    """per queued run: True if it is a set-up. resetup: {(n, y)} reader runs forced to be set-ups (v 12's hypotheses);
    lk: a kept run's key enters the last-keys list too (d20.py's model); policy: POLICIES"""
    kept, lt, out = Kept(nkept, policy), [], []
    for (n, y, x, w, part) in Q:
        key = (n, part)
        pr = P[n] if n >= 0 else BG
        k = kept_rule(rule, pr, cfg)
        if k:
            miss = key not in kept
            if resetup and (n, y) in resetup and pr[0] == "R":
                miss = True
            if miss:
                kept.insert(key)
            else:
                kept.hit(key)
        else:
            miss = key not in lt[-ltn:]
        out.append(miss)
        if lk or not k:
            lt.append(key)
    return out


def writes(pr, part, y, hyp):
    """the value a SET-UP of this primitive writes under one writer hypothesis, None if it writes nothing"""
    kind, code, cls = pr[0], pr[5], pr[6]
    if kind == "S":
        return code
    if kind == "X":
        if cls == "s0":
            return None if hyp == "N565" else code
        return code if hyp == "WUNT" else None
    if kind == "B":
        return None if hyp in ("BON", "BORN") else code
    if kind == "R":
        return 255 if hyp == "RWRITE" else None
    if kind == "G":
        return gouraud_value(cls, y, part, hyp)
    return None


def plane(vs, x, y):
    """a plane through three (x, y, a) points, at (x, y)"""
    (x0, y0, a0), (x1, y1, a1), (x2, y2, a2) = vs
    det = (x1 - x0) * (y2 - y0) - (x2 - x0) * (y1 - y0)
    l1 = ((x - x0) * (y2 - y0) - (x2 - x0) * (y - y0)) / det
    l2 = ((x1 - x0) * (y - y0) - (x - x0) * (y1 - y0)) / det
    return a0 + l1 * (a1 - a0) + l2 * (a2 - a0)


def gouraud_value(cls, y, part, hyp):
    al = VA[int(cls[1])][y & 1]
    clamp = lambda t: max(0, min(255, int(t)))
    if hyp == "NONE":
        return None
    if cls == "s6":                     # v0 (1, y), v1 (5, y), v2 (1, y + 1)
        vs = [(1, y, al[0]), (5, y, al[1]), (1, y + 1, al[2])]
        return {"LAST": al[2], "V0": al[0], "V1": al[1], "PLANE": clamp(plane(vs, 1.5, y + 0.5)),
                "PLANE0": clamp(plane(vs, 0, 0))}.get(hyp, al[2])
    # s7: triangle 1 (v0 (1, y), v1 (3, y), v2 (1, y + 1)), triangle 2 (v1, v2, v3 (3, y + 1)); V2: T1LAST = T2V2
    t1 = [(1, y, al[0]), (3, y, al[1]), (1, y + 1, al[2])]
    t2 = [(3, y, al[1]), (1, y + 1, al[2]), (3, y + 1, al[3])]
    if part == 1:
        return {"LAST": al[2], "V2": al[2], "T2V1": al[2], "T1LAST": al[2], "T2V2": al[2],
                "PLANE": clamp(plane(t1, 1.5, y + 0.5)), "PLANE0": clamp(plane(t1, 0, 0))}.get(hyp, al[2])
    if hyp == "T1LAST":                 # the strip's second triangle writes nothing
        return None
    return {"LAST": al[3], "V2": al[2], "T2V1": al[1], "T2V2": al[2], "PLANE": clamp(plane(t2, 2.5, y + 0.5)),
            "PLANE0": clamp(plane(t2, 0, 0))}.get(hyp, al[3])


def a1b1(P, cfg, rule="ER", ltn=2, whyp="", resetup=None, nkept=16, lk=True, policy="fifo"):
    """A1B1 with a keep rule, the LTN depth and a writer hypothesis: {(n, y): code} for every reader / B pixel line"""
    Q = queue(runs(tags(P), P), cfg)
    miss = store(Q, P, cfg, rule, ltn, nkept, resetup=resetup, lk=lk, policy=policy)
    reg, ent, out = None, {}, {}
    for i, (n, y, x, w, part) in enumerate(Q):
        pr = P[n] if n >= 0 else BG
        if pr[0] == "R":
            if miss[i] or n not in ent:
                ent[n] = reg
            out[(n, y)] = ent[n]
        if pr[0] == "B" and part == 1:        # its own pixels: its own light (BOOWN) or the register (BOREG)
            out[(n, y)] = reg if whyp in ("BOREG", "BORN") else pr[5]
        if miss[i]:
            wv = writes(pr, part, y, whyp)
            if wv is not None:
                reg = wv
    return out, Q, miss


def t_resetups(P, cfg, rule, ltn, lk, nkept=16):
    """the lines on which the primitive T / R of a v 11 / v 13 scene is set up again (its set-ups after the first)"""
    tn = next(n for n, pr in enumerate(P) if pr[0] in "TR")
    Q = queue(runs(tags(P), P), cfg)
    miss = store(Q, P, cfg, rule, ltn, nkept, lk=lk)
    ys = [q[1] for j, q in enumerate(Q) if q[0] == tn and miss[j]]
    return ys[1:]


def ref(P, cfg):
    """refsw3 4f3efe15: offsKept = the last vertex's offset colour of the last TEXTURED primitive with the offset bit
    shaded, in the queue order, every run (hits too); a reader's pixel reads it; a bump map with the bit its own"""
    Q = queue(runs(tags(P), P), cfg)
    reg, out = None, {}
    for (n, y, x, w, part) in Q:
        pr = P[n] if n >= 0 else BG
        if pr[0] == "R":
            out[(n, y)] = reg
        if pr[0] == "B" and part == 1:
            out[(n, y)] = pr[5]
        if pr[0] in "SB" or (pr[0] == "X" and pr[6] == "s0"):
            reg = pr[5]
        if pr[0] == "G":
            reg = gouraud_value(pr[6], y, part, "LAST")
    return out


# ---- logs ----
def load(path):
    D, O = {}, {}
    cur, rec = None, None
    lines = (ln for q in path.split("+") for ln in open(q, errors="replace"))
    for line in lines:
        p = line.split()
        if not p:
            continue
        if p[0] == "D" and len(p) >= 9 and p[2] == "9":
            cur = int(p[1])
            D[cur] = tuple(int(x) for x in p[3:9])
        elif p[0] == "O" and len(p) >= 4 and p[1] == "d20b":
            cur = int(p[2])
            rec = {"writes": int(p[5]) if len(p) > 7 else 0, "counts": int(p[7]) if len(p) > 7 else 0, "rows": [None] * 32}
            O[cur] = rec
        elif p[0] == "R" and cur is not None and cur in O and len(p) >= 35 and int(p[1]) == 0:
            O[cur]["rows"][int(p[2])] = [int(x, 16) for x in p[3:35]]
    for i in list(O):
        if None in O[i]["rows"]:
            del O[i]
    return D, O


def label(c):
    if c is None:
        return "-"
    if c == 255:
        return "own"
    if c == 240:
        return "P0"
    if c == 0:
        return "zero"
    if 2 <= c < 2 + 7 * 32:
        return f"{(c - 2) // 7}:{(c - 2) % 7}"
    return f"?{c:02x}"


def measured(P, rec, kinds="RB"):
    """{(n, y): alpha} from a log: a reader's (or B's first pixel's) alpha on the line (None if its pixels disagree)"""
    out = {}
    for n, pr in enumerate(P):
        if pr[0] not in kinds:
            continue
        kind, x, y0, w, h = pr[:5]
        for y in range(y0, y0 + h):
            xs = [x] if kind == "B" else range(x, x + w)
            a = {rec["rows"][y][xx] >> 24 for xx in xs}
            out[(n, y)] = a.pop() if len(a) == 1 else None
    return out


def clock(rec, x, y):
    return rec["rows"][y][x] & 0xffffff


def has_clock(rec):
    vals = {clock(rec, x, y) for y in range(32) for x in range(32)}
    return len(vals) > 64


def cpw(rec):
    return rec["counts"] / 2.0 / rec["writes"] if rec.get("writes") else 12.4


def collapse(seq):
    parts, i = [], 0
    while i < len(seq):
        j = i
        while j + 1 < len(seq) and seq[j + 1][1] == seq[i][1]:
            j += 1
        parts.append(f"{seq[i][0]}{'-%d' % seq[j][0] if j > i else ''} {seq[i][1]}")
        i = j + 1
    return ", ".join(parts)


def score(pred, meas, skip=()):
    keys = [k for k in meas if meas[k] is not None and k[1] not in skip]
    return sum(1 for k in keys if pred.get(k) == meas[k]), len(keys)


def period(rec, x, ys):
    """the line period (clk) at column x over lines ys: per-line deltas clock(x, y + 1) - clock(x, y); deltas over GAP
    (a collapse: D20 v 0 1685, v 1 ~1000) are dropped and listed. Returns {"med": median of the kept deltas, "mean":
    their mean (the telescoped mean over the kept lines: a finer resolution than one clock step), "d": all deltas,
    "drop": the dropped (line, delta)}. A verdict needs med and mean to agree (pverdict)"""
    ys = list(ys)
    if not ys:
        return None
    d = [(y, (clock(rec, x, y + 1) - clock(rec, x, y)) * cpw(rec)) for y in ys]
    kept = [v for _, v in d if v <= GAP]
    if not kept:
        return {"med": None, "mean": None, "d": d, "drop": d}
    return {"med": statistics.median(kept), "mean": sum(kept) / len(kept), "d": d,
            "drop": [(y, v) for y, v in d if v > GAP]}


def pfmt(p):
    if p is None or p["med"] is None:
        return "no period"
    s = f"{p['mean']:.0f} (median {p['med']:.0f})"
    if p["drop"]:
        s += " dropped " + " ".join(f"{y}:{v:.0f}" for y, v in p["drop"])
    return s


def pdeltas(p):
    return " ".join(f"{v:.0f}" for _, v in p["d"])


def pverdict(dmean, dmed, su):
    """a re-setup a line from a period difference (mean and median, against the control): both >= su / 2 'SET UP AGAIN',
    both <= su / 4 'no re-setup', else 'undecided'"""
    if dmean >= su / 2 and dmed >= su / 2:
        return "SET UP AGAIN each line"
    if dmean <= su / 4 and dmed <= su / 4:
        return "no re-setup"
    return "undecided"


# ---- tables ----
def table_k30(D, O, out):
    out("K30. Readers that do not reach line 31 (v 10): the reader's line codes, per keep rule the lines it predicts")
    out("     right, and the line period (s(y) at x 4: kept-delta mean, median, dropped collapse gaps; per-line deltas)")
    tot = {r: [0, 0] for r in KEEP_RULES}
    for i in sorted(D):
        cfg, v, a, b, c, d = D[i]
        if v != 10 or i not in O:
            continue
        P = scene(v, a, b, c, d)
        meas = measured(P, O[i])
        n = next(n for n, pr in enumerate(P) if pr[0] == "R")
        seq = [(y, label(meas[(n, y)])) for y in range(b, c + 1)]
        res = []
        for r in KEEP_RULES:
            g, t = score(a1b1(P, cfg, r)[0], meas)
            tot[r][0] += g
            tot[r][1] += t
            res.append(f"{r} {'*' if g == t else g}")
        out(f"   {i:3d} cfg {CFG_NAMES[cfg]:7s} {fmt(v, a, b, c, d):34s} {collapse(seq)}")
        out("        " + "  ".join(res))
        if has_clock(O[i]) and c - b >= 3:
            p = period(O[i], 4, range(b + 1, c - 1))
            out(f"        period {pfmt(p)} clk (bump set-up {SU['R']:.0f}); deltas: {pdeltas(p)}")
    out("   all: " + "  ".join(f"{r} {g}/{t}" for r, (g, t) in tot.items()))


def table_cls(D, O, out):
    out("CLS. Other classes (v 11, sort off): the line period over T's lines (s(y + 1) - s(y) at x 4) against the control")
    out("     of the same width and place ending on line 31 (kept by every rule), both over the SAME lines (1 .. e - 2: T's")
    out("     lines; review item 4); a T not kept is set up again each line")
    byk = {}
    for i in sorted(D):
        cfg, v, a, b, c, d = D[i]
        if v != 11 or i not in O:
            continue
        if not has_clock(O[i]):
            out(f"   {i:3d} {fmt(v, a, b, c, d)}: no clock in this log")
            continue
        p = period(O[i], 4, range(1, min(d, 31) - 1))
        byk[(a, b, d)] = O[i]
        out(f"   {i:3d} {fmt(v, a, b, c, d):40s} period {pfmt(p)}; deltas: {pdeltas(p)}")
    for a in sorted({k[0] for k in byk}):
        cls, rt = a % 10, a // 10
        nw = 2 if cls == 3 else 1
        for w, e in ((24, 30), (nw, 30), (24, 15)):
            rc, rg = byk.get((a, w, 31)), byk.get((a, w, e))
            if rc is None or rg is None:
                continue
            ys = range(1, e - 1)
            ctl, got = period(rc, 4, ys), period(rg, 4, ys)
            if ctl["med"] is None or got["med"] is None:
                continue
            dm, dd = got["mean"] - ctl["mean"], got["med"] - ctl["med"]
            su = SU["T%d" % cls] * (2 if cls == 3 else 1)
            P = scene(11, a, w, 0, e)
            q = next(q for q in P if q[0] == "T")
            kr = [r for r in KEEP_RULES if kept_rule(r, q, 0)]
            out(f"   class {cls} {w}x{e + 1}{' RIGHT' if rt else ''}: {dm:+.0f} clk (median {dd:+.0f}) against the control"
                f" over lines 1-{e - 2} (a set-up ~{su:.0f}): {pverdict(dm, dd, su)}; kept by " + (", ".join(kr) or "no rule"))


def lead_of(P, rec):
    """per line y 1..31: the setter misses of earlier lines shaded after H(y), H(y) the hit at x 0 (the hot column, or
    the background with nh 0); from the clocks only (the same meaning sort off and with 0x101)"""
    st = [(pr[2], pr[1]) for pr in P if pr[0] == "S" and pr[5] != 240]
    sc = [(yy, clock(rec, xx, yy)) for (yy, xx) in st]
    out = {}
    for y in range(1, 32):
        h = clock(rec, 0, y)
        out[y] = sum(1 for (yy, cc) in sc if yy < y and cc > h)
    return out


LEAD_RULES = {"LEADL": (12, lambda ld: 1), "EXC": (36, lambda ld: ld - 15)}


def lead_resetups(ld, rule):
    """LEADL / EXC: W's re-setup lines from a measured lead (D20 v 0's constants: 15 waiting misses, 12 lines / 36)"""
    lim, inc = LEAD_RULES[rule]
    acc, res = 0, []
    for y in range(1, 32):
        if ld[y] > 15:
            acc += inc(ld[y])
        if acc >= lim:
            res.append(y)
            acc = 0
    return res


def cnt_resetups(P, cfg, N):
    """CNT: W's re-setup lines with N misses since its last set-up (the queue order, K30R's store: W never evicted)"""
    Q = queue(runs(tags(P), P), cfg)
    miss = store(Q, P, cfg, "K30R")
    since, res, wn = None, [], next(n for n, pr in enumerate(P) if pr[0] == "R")
    for i, (n, y, x, w, part) in enumerate(Q):
        if n == wn:
            if since is None:
                since = 0
            elif since >= N:
                res.append(y)
                since = 0
        elif miss[i] and since is not None:
            since += 1
    return res


def resetup_pred(P, cfg, lines):
    """A1B1's W codes given W's re-setup lines (K30R's store: W itself never evicted)"""
    wn = next(n for n, pr in enumerate(P) if pr[0] == "R")
    return a1b1(P, cfg, "K30R", resetup={(wn, y) for y in lines})[0]


def store_resetups(P, cfg, rule, nkept=16, policy="fifo"):
    """the lines W is set up again on under a store (eviction)"""
    wn = next(n for n, pr in enumerate(P) if pr[0] == "R")
    _, Q, miss = a1b1(P, cfg, rule, nkept=nkept, policy=policy)
    ys = [q[1] for j, q in enumerate(Q) if q[0] == wn and miss[j]]
    return ys[1:]


# (keep rule, entries, policy): ER16 = E-RIGHT, 16 entries, FIFO; the other policies among kept entries (review item 3:
# D19 left the policy open; the archived D19 positions already pick FIFO, polly2-rtl agents/mt4v/d20b/er16x) at 15 / 16 /
# 17 entries (tree PLRU at 16 only); K30R16 = no eviction of W at all (LRU's prediction too: W is hit every line)
V12_STORES = [("ER", 16, "fifo"), ("ER", 15, "fifo"), ("ER", 17, "fifo"), ("ER", 16, "lru"), ("ER", 16, "nru"),
              ("ER", 15, "nru"), ("ER", 17, "nru"), ("ER", 16, "plru"), ("K30R", 16, "fifo")]


def store_name(rule, nk, pol):
    return f"{rule}{nk}" + ("" if pol == "fifo" else "/" + pol)


def table_v0(D, O, out):
    out("V0. A kept reader set up again (v 12): W's codes and re-setup lines (where the code changes); per hypothesis its")
    out("    predicted re-setup lines and the W lines right: the stores (keep rule, entries, policy: ER16 = FIFO; /lru /nru")
    out("    /plru the other policies; K30R16 = W never evicted, LRU's outcome), CNT, and LEADL / EXC")
    out("    computed from this scene's own lead (setter misses H(y) passes, x 0's clock)")
    tot = {}
    for i in sorted(D):
        cfg, v, a, b, c, d = D[i]
        if v != 12 or i not in O:
            continue
        P = scene(v, a, b, c, d)
        rec = O[i]
        meas = measured(P, rec)
        wn = next(n for n, pr in enumerate(P) if pr[0] == "R")
        wm = {k: m for k, m in meas.items() if k[0] == wn}
        seq = [(y, label(meas[(wn, y)])) for y in range(32)]
        rs = [y for y in range(1, 32) if meas[(wn, y)] != meas[(wn, y - 1)]]
        out(f"   {i:3d} cfg {CFG_NAMES[cfg]:7s} {fmt(v, a, b, c, d):40s} W: {collapse(seq)}   re-set up on {rs or 'none'}")
        res = []
        for rule, nk, pol in V12_STORES:
            g, t = score(a1b1(P, cfg, rule, nkept=nk, policy=pol)[0], wm)
            nm = store_name(rule, nk, pol)
            res.append(f"{nm} {store_resetups(P, cfg, rule, nk, pol) or '-'} {'*' if g == t else g}")
            tot.setdefault(nm, [0, 0])
            tot[nm][0] += g
            tot[nm][1] += t
        for N in (100, 105):
            cl = cnt_resetups(P, cfg, N)
            g, t = score(resetup_pred(P, cfg, cl), wm)
            res.append(f"CNT{N} {cl or '-'} {'*' if g == t else g}")
            tot.setdefault(f"CNT{N}", [0, 0])
            tot[f"CNT{N}"][0] += g
            tot[f"CNT{N}"][1] += t
        if has_clock(rec):
            ld = lead_of(P, rec)
            for lr in LEAD_RULES:
                cl = lead_resetups(ld, lr)
                g, t = score(resetup_pred(P, cfg, cl), wm)
                res.append(f"{lr} {cl or '-'} {'*' if g == t else g}")
                tot.setdefault(lr, [0, 0])
                tot[lr][0] += g
                tot[lr][1] += t
            out("        " + "  ".join(res))
            out("        lead y1..31: " + " ".join(str(ld[y]) for y in range(1, 32)))
            gaps = [(y, (clock(rec, 0, y + 1) - clock(rec, 0, y)) * cpw(rec)) for y in range(1, 31)]
            big = [f"{y}:{g:.0f}" for y, g in gaps if g > GAP]
            out(f"        H(y + 1) - H(y) over {GAP:.0f} clk (a collapse) after lines: {big or 'none'}")
        else:
            out("        " + "  ".join(res) + "  (LEADL / EXC: no clock in this log)")
    out("   all: " + "  ".join(f"{h} {g}/{t}" for h, (g, t) in tot.items()))


LTN_COMBOS = [(r, l, lk) for r in ("ER", "ERR31", "K30R", "EB", "MULTIR") for l in (1, 2, 3) for lk in (True, False)]


def combo_name(c):
    return f"{c[0]}/LTN{c[1]}/{'LK' if c[2] else 'nLK'}"


def ltn_lines(P):
    """the T lines a v 13 reader scene scores: all but its first (its first set-up reads the setter before it in every
    hypothesis)"""
    tn = next(n for n, pr in enumerate(P) if pr[0] in "TR")
    return tn, list(range(P[tn][2] + 1, P[tn][2] + P[tn][4]))


def table_ltn(D, O, out):
    out("LTN. n keys between T's runs on two lines (v 13, sort off). Readers: T's codes, per (keep rule, LTN, LK) the")
    out("     lines right (1 .. e). Palette: T's re-setup a line R(n) = P(n) - P_ctl(n) against the kept control (T to")
    out("     line 31), u = a palette set-up; the n 1 -> 2 step against n 2 -> 3 (LTN 1: c, c; LTN 2: c + u, c);")
    out("     every (rule, LTN, LK)'s predicted re-setups next to it")
    good = {cb: [0, 0] for cb in LTN_COMBOS}
    pal = {}
    for i in sorted(D):
        cfg, v, a, b, c, d = D[i]
        if v != 13 or i not in O:
            continue
        P = scene(v, a, b, c, d)
        rec = O[i]
        if a == 0:
            meas = measured(P, rec)
            tn, ys = ltn_lines(P)
            seq = [(y, label(meas[(tn, y)])) for y in range(P[tn][2], P[tn][2] + P[tn][4])]
            right = []
            for cb in LTN_COMBOS:
                pr = a1b1(P, cfg, cb[0], cb[1], lk=cb[2])[0]
                g, t = score(pr, {k: m for k, m in meas.items() if k[0] == tn and k[1] in ys})
                good[cb][0] += g == t
                good[cb][1] += 1
                if g == t:
                    right.append(combo_name(cb))
            out(f"   {i:3d} {fmt(v, a, b, c, d):34s} {collapse(seq)}")
            out(f"        fully right: {', '.join(right) or 'none'}")
        elif has_clock(rec):
            p = period(rec, 0 if c // 10 in (1, 3, 4) else 31, range(1, min(b, 31) - 1))
            pal[(c // 10, c % 10, b)] = p
            out(f"   {i:3d} {fmt(v, a, b, c, d):34s} period {pfmt(p)}; deltas: {pdeltas(p)}")
        else:
            out(f"   {i:3d} {fmt(v, a, b, c, d):34s} no clock in this log")
    if any(t for _, t in good.values()):
        out("   readers, scenes fully right per combination: " +
            "  ".join(f"{combo_name(cb)} {g}/{t}" for cb, (g, t) in good.items() if t))
    u = SU["T0"]
    verd = {}
    for (L, n, e) in sorted(pal):
        if e != 15 or (L, n, 31) not in pal:
            continue
        got, ctl = pal[(L, n, 15)], pal[(L, n, 31)]
        if got["med"] is None or ctl["med"] is None:
            continue
        dm, dd = got["mean"] - ctl["mean"], got["med"] - ctl["med"]
        verd[(L, n)] = pverdict(dm, dd, u)
        out(f"   palette L{L} keys {n}: R = {dm:+.0f} clk (median {dd:+.0f}), u {u:.0f}: {verd[(L, n)]}")
    if all((2, n, 15) in pal for n in (1, 2, 3)):
        p1, p2, p3 = (pal[(2, n, 15)]["mean"] for n in (1, 2, 3))
        d12, d23 = p2 - p1, p3 - p2
        cc = [pal[(2, n, 31)]["mean"] for n in (1, 2) if (2, n, 31) in pal]
        cmeas = f", c from the controls {cc[1] - cc[0]:.0f}" if len(cc) == 2 else ""
        split = d12 - d23
        out(f"   L2 steps: n1->2 {d12:.0f}, n2->3 {d23:.0f}{cmeas}; n1->2 - n2->3 = {split:+.0f} (threshold u / 2 ="
            f" {u / 2:.0f}): " + ("re(1..3) = 0 1 1: T found again at n 1 only" if split >= u / 2 else
                                  "re(1..3) = 0 0 1: T found again at n 1 and 2" if split <= -u / 2 else
                                  "re(1..3) = 1 1 1 or 0 0 0 (R against the controls decides)" if abs(split) <= u / 4
                                  else "undecided") + " (the combinations: --predict, 'the L2 steps')")
    if verd:
        ok = []
        for cb in LTN_COMBOS:
            fine = True
            for (L, n), vd in verd.items():
                if vd == "undecided":
                    continue
                P = scene(13, 1, 15, 10 * L + n, 0)
                re = len(t_resetups(P, 0, cb[0], cb[1], cb[2])) > 0
                fine &= re == vd.startswith("SET")
            if fine:
                ok.append(combo_name(cb))
        out("   palette: combinations consistent with every decided R: " + (", ".join(ok) or "none"))


WHYP = {0: ("W565", "N565"), 1: ("WUNT", "NUNT"), 2: ("BOW", "BON", "BOREG", "BORN"), 3: ("A1B1", "RWRITE"),
        4: ("FULL", "ALPHA"), 5: ("FULL", "ALPHA"), 8: ("FULL", "ALPHA", "NOQ"),
        6: ("LAST", "V0", "V1", "PLANE", "PLANE0", "NONE"),
        7: ("LAST", "T2V1", "V2", "PLANE", "PLANE0", "NONE"),
        9: ("LAST", "T2V1", "T2V2", "T1LAST", "PLANE", "PLANE0", "NONE")}


def light_map(Oref, Dref):
    """v 14 s 4 / 5 / 8: (s, setter code, line parity) -> the reader's alpha with the full colour, from refsw3-offline's
    sort-off scene"""
    m = {}
    for i, t in Dref.items():
        if t[1] == 14 and t[2] in LIGHT_S and t[0] == 0 and i in Oref:
            P = scene(*t[1:])
            meas = measured(P, Oref[i], "R")
            for (n, y), al in meas.items():
                if P[n][2] == y and P[n][1] == 3:
                    m[(t[2], ac(y, 0))] = al
    return m


def table_wr(D, O, out, lm=None):
    out("WR. Writer / reader classes (v 14): R(y)'s codes and per hypothesis the lines right (B: its own pixels too);")
    out("    s 4 / 5 / 8: per line the raw alpha, FULL's (refsw3-offline's light, --ref), ALPHA's (and NOQ's, s 8); a line is")
    out("    counted when at least two hypotheses differ on it (lines where all agree, and FULL-saturated lines, are not);")
    out("    FULL+-1 tolerates an LSB of bump arithmetic")
    for i in sorted(D):
        cfg, v, a, b, c, d = D[i]
        if v != 14 or i not in O:
            continue
        P = scene(v, a, b, c, d)
        meas = measured(P, O[i])
        rn = [n for n, pr in enumerate(P) if pr[0] == "R" and pr[1] == 3]
        if a in LIGHT_S:
            alpha = a1b1(P, cfg)[0]
            # NOQ (s 8 only): the register keeps K2 / K3 but not Q: every line lit as an even line (Q 0), i.e. the
            # code + the even lines' FULL - code (refsw3-offline's K3 term at Q 0)
            dq = [lm[(a, ac(y, 0))] - ac(y, 0) for y in range(0, 32, 2) if lm and (a, ac(y, 0)) in lm and
                  lm[(a, ac(y, 0))] < 255] if a == 8 else []
            dq = int(round(statistics.median(dq))) if dq else None
            hyps = ("FULL", "ALPHA", "NOQ") if a == 8 else ("FULL", "ALPHA")
            raw = []
            g = {h: 0 for h in hyps}
            g1 = {h: 0 for h in hyps}
            cnt = 0
            for n in rn:
                y = P[n][2]
                m, pa = meas[(n, y)], alpha.get((n, y))
                pv = {"ALPHA": pa,
                      "FULL": lm.get((a, pa)) if lm and pa is not None else None,
                      "NOQ": (min(255, pa + dq) if (y & 1) else (lm.get((a, pa)) if lm else None))
                      if dq is not None and pa is not None else None}
                raw.append(f"{y}:{'-' if m is None else m}/" + "/".join('?' if pv[h] is None else str(pv[h]) for h in hyps))
                if pv["FULL"] is not None and pv["FULL"] >= 255:
                    raw[-1] += "(sat)"          # saturated: the light cannot be told from a brighter one
                    continue
                if m is None or any(pv[h] is None for h in hyps) or len({pv[h] for h in hyps}) == 1:
                    continue
                cnt += 1
                for h in hyps:
                    g[h] += m == pv[h]
                    g1[h] += abs(m - pv[h]) <= 1
            out(f"   {i:3d} cfg {CFG_NAMES[cfg]:7s} {fmt(v, a, b, c, d):26s} line:raw/{'/'.join(hyps)} " + " ".join(raw))
            out("        " + ("  ".join(f"{h} {g[h]}/{cnt} (+-1: {g1[h]})" for h in hyps) +
                              " (lines where the hypotheses differ)" if lm else "FULL / NOQ need --ref"))
            continue
        seq = [(y, label(meas[(n, y)]) if a not in (6, 7, 9) else "%02x" % (meas[(n, y)] or 0)) for n in rn for y in [P[n][2]]]
        res = []
        for h in WHYP[a]:
            pr, _, _ = a1b1(P, cfg, whyp=h)
            g, t = score(pr, meas)
            res.append(f"{h} {'*' if g == t else g}/{t}")
        g, t = score(ref(P, cfg), meas)
        res.append(f"REF {'*' if g == t else g}/{t}")
        out(f"   {i:3d} cfg {CFG_NAMES[cfg]:7s} {fmt(v, a, b, c, d):26s} R(y): {collapse(seq)}")
        out("        " + "  ".join(res))


def check(path):
    D, O = load(path)
    bad = 0
    for i, t in sorted(D.items()):
        if i >= len(SCN) or tuple(SCN[i][:6]) != t:
            print(f"scene {i}: D line {t} is not SCN's {SCN[i][:6] if i < len(SCN) else None}")
            bad += 1
            continue
        if i not in O:
            print(f"scene {i} no readback")
            bad += 1
            continue
        P = scene(*t[1:])
        g = tags(P)
        ok = True
        for y in range(32):
            for x in range(32):
                c = O[i]["rows"][y][x]
                n = (((c >> 16) & 255) | (((c >> 8) & 255) << 8)) // 2 if (c & 0xff) == 0x80 else -1
                ok &= n == g[y][x]
        lost = [n for n in range(len(P)) if all(n not in r for r in g)]
        print(f"scene {i:3d} cfg {CFG_NAMES[t[0]]:7s} {fmt(*t[1:]):40s} {'ok' if ok else 'DIFFERENT'} ({len(P)} primitives,"
              f" {len(lost)} not seen)")
        bad += (not ok) + (len(lost) > 0)
    print(f"{len(D)} scenes, {bad} bad")
    return bad


def self_check(path):
    D, O = load(path)
    bad = n_all = skipped = 0
    for i, t in sorted(D.items()):
        P = scene(*t[1:])
        meas = measured(P, O[i])
        pr = ref(P, t[0])
        if t[1] == 14 and t[2] in LIGHT_S:
            skipped += len(meas)
            print(f"scene {i:3d} {fmt(*t[1:]):40s} light from all four channels: not a code (skipped)")
            continue
        miss = [k for k, c in meas.items() if pr.get(k) != c]
        n_all += len(meas)
        bad += len(miss)
        print(f"scene {i:3d} cfg {CFG_NAMES[t[0]]:7s} {fmt(*t[1:]):40s} "
              f"{'REF ok' if not miss else 'REF differs on %d lines %s' % (len(miss), miss[:4])}")
    print(f"{n_all} reader lines, {bad} differ ({skipped} light lines skipped)")
    return bad


def predict_all(out=print):
    """every scene's predictions from the order model alone (no clock: LEADL / EXC need the scene's own lead)"""
    for i, t in enumerate(SCN):
        cfg = t[0]
        P = scene(*t[1:6])
        v, a = t[1], t[2]
        out(f"   {i:3d} cfg {CFG_NAMES[cfg]:7s} {fmt(*t[1:6])}{'   (a slice of its own)' if t[6] else ''}")
        groups = {}
        if v == 10:
            n = next(n for n, q in enumerate(P) if q[0] == "R")
            for r in KEEP_RULES:
                pr = a1b1(P, cfg, r)[0]
                groups.setdefault(collapse([(y, label(pr[(n, y)])) for y in range(P[n][2], P[n][2] + P[n][4])]),
                                  []).append(r)
        elif v == 11:
            q = next(q for q in P if q[0] == "T")
            for r in KEEP_RULES:
                groups.setdefault("kept (the control's period)" if kept_rule(r, q, cfg) else
                                  "set up again each line (the control's period + a set-up)", []).append(r)
        elif v == 12:
            for rule, nk, pol in V12_STORES:
                groups.setdefault(f"re-setups {store_resetups(P, cfg, rule, nk, pol) or 'none'}", []).append(
                    store_name(rule, nk, pol))
            for N in (100, 105):
                groups.setdefault(f"re-setups {cnt_resetups(P, cfg, N) or 'none'}", []).append(f"CNT{N}")
            groups.setdefault("from the scene's own lead (lead_resetups; D20 v 0: 15, 30)", []).append("LEADL / EXC")
        elif v == 13:
            if a == 0:
                tn, ys = ltn_lines(P)
                for cb in LTN_COMBOS:
                    pr = a1b1(P, cfg, cb[0], cb[1], lk=cb[2])[0]
                    groups.setdefault(collapse([(y, label(pr[(tn, y)])) for y in ys]), []).append(combo_name(cb))
            else:
                e = t[3]
                for cb in LTN_COMBOS:
                    nre = len(t_resetups(P, cfg, cb[0], cb[1], cb[2]))
                    groups.setdefault(f"T set up again on {nre} of {e} lines" +
                                      (": P = P_ctl + u" if nre and e < 31 else ": P = P_ctl" if e < 31 else ""),
                                      []).append(combo_name(cb))
        else:
            rn = [n for n, q in enumerate(P) if q[0] == "R" and q[1] == 3]
            for h in WHYP[a]:
                if a in LIGHT_S and h == "FULL":
                    groups.setdefault("the light of all four channels (refsw3-offline's pixels, --ref)", []).append(h)
                    continue
                if h == "NOQ":
                    groups.setdefault("even lines FULL's, odd lines the code + the even lines' K3 term (Q dropped)",
                                      []).append(h)
                    continue
                pr = a1b1(P, cfg, whyp=h if a not in LIGHT_S else "")[0]
                key = collapse([(P[n][2], label(pr[(n, P[n][2])]) if a not in (6, 7, 9) else "%02x" % (pr[(n, P[n][2])] or 0))
                                for n in rn])
                if a == 2:
                    bn = [n for n, q in enumerate(P) if q[0] == "B"]
                    key += " | B: " + collapse([(P[n][2], label(pr.get((n, P[n][2])))) for n in bn])
                groups.setdefault(key, []).append(h)
            rf = ref(P, cfg)
            key = collapse([(P[n][2], label(rf[(n, P[n][2])]) if a not in (6, 7, 9) else "%02x" % (rf[(n, P[n][2])] or 0))
                            for n in rn])
            groups.setdefault(key + ("" if a not in LIGHT_S else " (codes; the light: refsw3-offline)"), []).append("REF")
        for txt, hs in groups.items():
            out(f"        {' = '.join(hs)}")
            out(f"              {txt}")
        if v == 13 and a == 1 and t[5 - 1] % 10 == 3 and t[5 - 1] // 10 == 2 and t[3] == 15:
            out("        the L2 steps (P(n) = P + (n - 1) c + u re(n); n1->2 - n2->3 = u (2 re(2) - re(1) - re(3)),"
                f" u {SU['T0']:.0f}, decided at u / 2):")
            sp = {}
            for cb in LTN_COMBOS:
                re = [len(t_resetups(scene(13, 1, 15, 20 + n, 0), 0, cb[0], cb[1], cb[2])) > 0 for n in (1, 2, 3)]
                sp.setdefault((tuple(int(x) for x in re), 2 * re[1] - re[0] - re[2]), []).append(combo_name(cb))
            for (re, k), hs in sp.items():
                out(f"          re(1..3) {re}: split {k * SU['T0']:+.0f} clk: {' = '.join(hs)}")


def emit_c(out=print):
    out("        static const short scn[][7] = {         /* cfg, v, a, b, c, d, solo: printed by d20b.py --emit-c */")
    for j in range(0, len(SCN), 4):
        out("            " + " ".join("{ %d, %d, %d, %d, %d, %d, %d }," % t for t in SCN[j:j + 4]))
    out("        };")


if __name__ == "__main__":
    a = sys.argv[1:]
    if a and a[0] == "--check":
        sys.exit(1 if check(a[1]) else 0)
    if a and a[0] == "--self":
        sys.exit(1 if self_check(a[1]) else 0)
    if a and a[0] == "--predict":
        predict_all()
        sys.exit(0)
    if a and a[0] == "--emit-c":
        emit_c()
        sys.exit(0)
    lm = None
    if "--ref" in a:
        j = a.index("--ref")
        r = a[j + 1]
        a = a[:j] + a[j + 2:]
        Dr, Or = load(r)
        lm = light_map(Or, Dr)
    for path in a:
        print(f"log: {path}")
        D, O = load(path)
        for t in (table_k30, table_cls, table_v0, table_ltn):
            t(D, O, print)
        table_wr(D, O, print, lm)
