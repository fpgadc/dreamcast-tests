#!/usr/bin/env python3
"""t17_table.py <logs folder> <out folder> [rendertimes.txt] [csv]: the tables of a t17.sh run (polly2-rtl T17).

Reads the T17 lines of each <scene>.log (pvr-tests/dumprender main.c, t17_run) and writes into <out folder>:
  frames.tsv   a line a dump: the whole frame, display off and on (least of the repeats, and the spread), and
               pvr-renderer's display-on rendertimes.txt time where it has the scene
  tiles.tsv    a line a tile of every dump: the tile rendered alone (its region array entries only), display off
  summary.txt  medians, spreads, the slowest frames and tiles, timeouts, the four busy dumps per tile
Counts are of the CPU's cycle counter (5 ns); core clocks (100 MHz) = counts / 2. csv: the games chart's input
(scene, display-off clocks, display-off ms, display-on ms, rendertimes.txt display-on ms)."""
import sys, os, statistics as st

logs, out = sys.argv[1], sys.argv[2]
rt = {}
if len(sys.argv) > 3 and os.path.exists(sys.argv[3]):
    for l in open(sys.argv[3]):
        f = l.split()
        if l.startswith('#') or len(f) < 6:
            continue
        rt[f[0]] = (float(f[1]), f[5])
csv = sys.argv[4] if len(sys.argv) > 4 else None
BUSY = ("garou_intro", "garou_title", "gunbird2_title", "td6_menu")
os.makedirs(out, exist_ok=True)

def ms(counts):
    return counts * 5e-6

frames, tiles, timeouts, unfinished = {}, [], {}, []
for name in sorted(os.listdir(logs)):
    if not name.endswith('.log'):
        continue
    s = name[:-4]
    F = {'off': [], 'on': []}
    info = None
    ended = False
    for l in open(os.path.join(logs, name), errors='replace'):
        f = l.split()
        if not f or f[0] != 'T17':
            continue
        if f[1] == 'info':
            info = (int(f[2]), int(f[3]), int(f[4]), f[5])
        elif f[1] == 'F':
            F[f[2]].append(tuple(int(x) for x in f[4:7]))         # isp, tsp, video
        elif f[1] == 'P':
            x, y, n, isp, tsp, vid, tmax = (int(v) for v in f[2:9])
            tiles.append((s, x, y, n, isp, tsp, vid, tmax))
        elif f[1] == 'timeout':
            timeouts[s] = ' '.join(f[2:])
        elif f[1] == 'end':
            ended = True
    if not ended:
        unfinished.append(s)
    frames[s] = (info, F)

rows = []
for s, (info, F) in sorted(frames.items()):
    r = {'scene': s, 'entries': info[0] if info else '', 'tiles': info[2] if info else '', 'fb_r_ctrl': info[3] if info else ''}
    for m in ('off', 'on'):
        t = [v[1] for v in F[m]]
        if t:
            lo = min(t)
            best = min(F[m], key=lambda v: v[1])
            r[m] = lo
            r[m + '_isp'] = best[0]
            r[m + '_vid'] = best[2]
            r[m + '_spread'] = max(t) - lo
            r[m + '_n'] = len(t)
    r['rt'] = rt.get(s, (None, None))
    r['status'] = 'timeout ' + timeouts[s] if s in timeouts else ('unfinished' if s in unfinished else 'ok')
    rows.append(r)

def f3(v):
    return '' if v is None else f'{v:.3f}'

with open(os.path.join(out, 'frames.tsv'), 'w') as o:
    o.write('# scene\tentries\ttiles\tFB_R_CTRL\toff_tsp_counts\toff_clocks\toff_ms\toff_isp_ms\toff_video_ms\toff_spread_counts'
            '\ton_tsp_counts\ton_ms\ton_spread_counts\ton/off\trendertimes_on_ms\trendertimes/off\tstatus\n')
    for r in rows:
        off, on, rton = r.get('off'), r.get('on'), r['rt'][0]
        o.write('\t'.join(str(x) for x in (
            r['scene'], r['entries'], r['tiles'], r['fb_r_ctrl'],
            off if off else '', off // 2 if off else '', f3(ms(off)) if off else '',
            f3(ms(r['off_isp'])) if off else '', f3(ms(r['off_vid'])) if off and r['off_vid'] else '',
            r.get('off_spread', ''), on if on else '', f3(ms(on)) if on else '', r.get('on_spread', ''),
            f3(on / off) if on and off else '', f3(rton / 1000) if rton else '',
            f3(rton / 1000 / ms(off)) if rton and off else '', r['status'])) + '\n')

with open(os.path.join(out, 'tiles.tsv'), 'w') as o:
    o.write('# scene\tx\ty\tentries\tisp_counts\ttsp_counts\tvideo_counts\ttsp_max_counts\ttsp_us\n')
    for t in tiles:
        o.write('\t'.join(str(v) for v in t) + f'\t{t[5] * 0.005:.2f}\n')

if csv:
    with open(csv, 'w') as o:
        o.write('scene,display_off_clocks,display_off_ms,display_on_ms,rendertimes_display_on_ms,status\n')
        for r in rows:
            off, on, rton = r.get('off'), r.get('on'), r['rt'][0]
            o.write(','.join(str(x) for x in (r['scene'], off // 2 if off else '', f3(ms(off)) if off else '',
                                              f3(ms(on)) if on else '', f3(rton / 1000) if rton else '',
                                              r['status'].split()[0])) + '\n')

S = []
ok = [r for r in rows if r.get('off')]
S.append(f'{len(rows)} dumps with a log: {len(ok)} timed with the display off, {len(timeouts)} timed out, '
         f'{len(unfinished)} unfinished')
if ok:
    offs = [ms(r['off']) for r in ok]
    S.append(f"display off: median {st.median(offs):.3f} ms, least {min(offs):.3f}, most {max(offs):.3f}")
    sp = [r['off_spread'] for r in ok]
    S.append(f"spread of the repeats, display off (most - least, counts of 5 ns): median {st.median(sp)}, "
             f"90th percentile {sorted(sp)[int(0.9 * len(sp))]}, most {max(sp)} ({max(ok, key=lambda r: r['off_spread'])['scene']})")
    both = [r for r in ok if r.get('on')]
    if both:
        rat = [r['on'] / r['off'] for r in both]
        S.append(f"display on / off (this run, the dump's own video mode): median {st.median(rat):.4f}, "
                 f"least {min(rat):.4f}, most {max(rat):.4f} over {len(both)} dumps")
        spn = [r['on_spread'] for r in both]
        S.append(f"spread of the repeats, display on: median {st.median(spn)}, most {max(spn)}")
    wrt = [r for r in ok if r['rt'][0]]
    if wrt:
        rr = [r['rt'][0] / 1000 / ms(r['off']) for r in wrt]
        S.append(f"rendertimes.txt (display on, one pass) / display off: median {st.median(rr):.4f}, "
                 f"least {min(rr):.4f}, most {max(rr):.4f} over {len(wrt)} dumps")
        w2 = [r for r in wrt if r.get('on')]
        if w2:
            rr = [r['rt'][0] / 1000 / ms(r['on']) for r in w2]
            S.append(f"rendertimes.txt / this run's display on: median {st.median(rr):.4f}, least {min(rr):.4f}, most {max(rr):.4f}")
    S.append('')
    S.append('slowest frames, display off (ms; display on ms; tiles):')
    for r in sorted(ok, key=lambda r: -r['off'])[:20]:
        S.append(f"  {r['scene']:28s} {ms(r['off']):8.3f}  {f3(ms(r['on'])) if r.get('on') else '-':>8s}  {r['tiles']}")
if timeouts:
    S.append('')
    S.append('timeouts (T17 timeout <F|P> ...):')
    for s, t in sorted(timeouts.items()):
        S.append(f'  {s}: {t}')
if unfinished:
    S.append('unfinished: ' + ' '.join(unfinished))
if tiles:
    S.append('')
    S.append('slowest tiles alone, display off (TSP bit, us; entries of the tile; the frame display off, ms):')
    for t in sorted(tiles, key=lambda t: -t[5])[:30]:
        fr = frames[t[0]][1]['off']
        S.append(f"  {t[0]:28s} ({t[1]:2d},{t[2]:2d}) {t[5] * 0.005:9.1f} us  entries {t[3]}  frame "
                 f"{f3(ms(min(v[1] for v in fr))) if fr else '-'}")
    S.append('')
    S.append('the frame against its tiles alone (sum of the tiles alone / frame, display off): tiles overlap in the '
             'pipeline, and each alone pays the start and the write-out; median over the dumps:')
    sums = {}
    for t in tiles:
        sums[t[0]] = sums.get(t[0], 0) + t[5]
    rat = [sums[r['scene']] / r['off'] for r in ok if r['scene'] in sums]
    if rat:
        S.append(f'  {st.median(rat):.3f} (least {min(rat):.3f}, most {max(rat):.3f})')
    for b in BUSY:
        bt = [t for t in tiles if t[0] == b]
        if not bt:
            continue
        tot = sum(t[5] for t in bt)
        S.append('')
        S.append(f'{b}: {len(bt)} tiles, the slowest 12 (us alone, share of the sum of the tiles):')
        for t in sorted(bt, key=lambda t: -t[5])[:12]:
            S.append(f'  ({t[1]:2d},{t[2]:2d}) {t[5] * 0.005:9.1f} us  {100 * t[5] / tot:5.1f} %  entries {t[3]}')
open(os.path.join(out, 'summary.txt'), 'w').write('\n'.join(S) + '\n')
print('\n'.join(S))
