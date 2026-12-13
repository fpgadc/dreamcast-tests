/* How long the core takes: the ISP and the TSP per triangle, per span and per pixel, by format.
   (Timing exists on a console only. A PC run draws the pages and measures nothing.)

   Method. The region array used for timing has ONE tile, tile (0, 0). Interrupts and the display are off
   while it runs. The "end of render" bits of the interrupt status are polled, and the cycle counter of the
   CPU (200 MHz: 5 ns) is read when each appears; the poll loop takes about 140 ns a turn. A scene is sent to
   the tile accelerator once and rendered REPS times; the least and the middle time of each are printed
   (lines "T ..."; the times are in 5 ns counts from the write to STARTRENDER). analyze.py makes the tables;
   REPORT.md is what they say.

   Only the TSP's bit is a usable event: it is the end of the tile's write-out. The ISP's bit is not the end
   of the ISP's work (it comes later when small triangles are seen). So every cost is a difference of two
   scenes' TSP bits:
     ISP   the background polygon alone, against N objects behind it (the TSP's work is the same);
     TSP   a scene against its twin with the same polygons behind the background (the ISP's work is the same).
     runs  the same scene with a modifier volume closed as "inside" and as "outside". Punch through polygons
           inside an opaque modifier volume are shaded twice, so there the difference is the TSP's work
           alone. Opaque polygons are shaded once; there the part of a polygon inside a volume is a
           triangle of its own to the TSP, which gives the cost of runs.
   The background polygon is always shaded by the TSP where nothing covers it, in every region array entry,
   also one that draws nothing and is not written out; it is flat and untextured here, the cheapest.

   TSP scenes: a format (texture, shading, list: formats[]) times a layout: the tile's 1024 pixels covered by
   polygons of that format in different ways, so that the numbers of pixels, of runs (pixels of one triangle
   next to each other on one line) and of triangles change independently. The pages of this test are the
   layouts drawn once each with every triangle in its own colour. */
/* #define TM_CUT */                   /* only the cut scenes (how fast the ISP's side makes runs): a few seconds */
/* #define TM_ORDER */                 /* only the order scenes (the palette clock: when each pixel is shaded): a few seconds */
/* #define TM_SORTOFF */               /* with TM_ORDER: order scenes 32-42 instead (SPAN_SORT_CFG off: when a line's last run
                                          goes early, what sets up runs before shading starts, strips and offset colours;
                                          README "spansortcfg") */
/* #define TM_SETUPK */                /* with TM_ORDER: order scenes 25-31 instead (q = 9 .. 15 columns of 1 pixel and one
                                          polygon over the rest: q + 1 primitives a line; with SPAN_SORT_CFG 0 how many
                                          primitives the TSP keeps set up, README "spansortcfg") */
/* #define TM_PFETCH */                /* only the pfetch scenes (a shared parameter fetch?): a few seconds */
/* #define TM_ROWS */                  /* only the rows scenes (shared setup engine or span stage?): a few seconds */
/* #define TM_ISPQ */                  /* only the ispq scenes (how far the ISP runs ahead): a few seconds */
/* #define TM_QUICK */                 /* only the scenes before the TM_QUICK line in run_all: a few seconds */
/* #define TM_DCALC */                 /* only the dcalc scenes: a few seconds */
/* #define TM_AHEAD */                 /* only the ahead scenes: a few seconds */
/* #define TM_SPAN */                  /* only the spanahead scenes: a few seconds */
/* #define TM_SPANFMT */               /* only the spanfmt scenes: a few seconds */
/* #define TM_LINE */                  /* only the lineshare scenes: a few seconds */
/* #define TM_VOL2 */                  /* only the vol2off and vol2pitch scenes: a few seconds */
/* #define TM_OFFS */                  /* only the offs2 and offs3 scenes: a few seconds */
/* #define TM_SHARE */                 /* only the share scenes: a few seconds */
/* #define TM_SPANTEX */               /* only the spantex scenes: a few seconds */
/* #define TM_SPANTEX3 */              /* only the spantex3 scenes: about 20 seconds */
/* #define TM_ALLF */                  /* only the allf scenes (every feature, two volumes): a few seconds */
/* #define TM_SPAN2 */                 /* only the T7 scenes (2026-12-10): planes (the setup of 1024 one-pixel triangles by
                                          shading instruction, offset, bump, mip, 16-bit UV, SupSample, vertex fog, list
                                          and DCalcCtrl) and share2 (a setup's part on the arithmetic that run starts use,
                                          by the injected primitive's format): about a minute */
/* #define TM_T7B */                   /* only the T7b scenes (2026-12-10): planes2 (T7's planes with SPAN_SORT_CFG 0x101,
                                          0x10101 and the polygons' CacheBypass bit) and trk (one-pixel triangles with K
                                          quads that never pass after each: the ISP slowed; opaque, translucent pre-sorted
                                          and sorted per pixel): about two minutes */
/* #define TM_SETUPK2 */               /* only the T6 scenes (2026-12-10): palette clock scenes 3 .. 123 against the store
                                          of set-up primitives (period, hot and cold, pinning, punch through, two tiles,
                                          formats); run with SPAN_SORT_CFG 0 (run2.sh timemeas+030=0) and as it is, never
                                          0x100 / 0x10001 (they hang): a few seconds */
/* #define TM_D19 */                   /* only the D19 (c) probe (2026-12-11, polly2-rtl docs/PLAN.md D19): the look-ahead's
                                          ~11 (ahead scenes with the TSP cache bypassed, with blocks of several primitives
                                          and run-start-paced blocks, bursts split or with background runs between), the
                                          sprite table and dcalcs cells by SPAN_SORT_CFG and with cut runs, and palette clock
                                          scenes (T6's hot / cold with H and W at other places, several hot ones, the
                                          survival of a primitive over n setups, and pixels read through offsKept and
                                          tspAlphaStuck); SPAN_SORT_CFG is set by the program to 0x101, 0x10101 or 0 only
                                          (never 0x100 / 0x10001: they hang). TM_D19_PART 1: the measured scenes only, 2:
                                          the palette clock scenes only. pvr-tests/timemeas/d19.py reads them */
/* #define TM_D20 */                   /* only the D20 (1) probe (2026-12-13, polly2-rtl docs/PLAN.md D20 (1)): when the TSP's
                                          kept (cached) set-up of a bump map without the offset bit takes the offset colour
                                          it is lit by (K-OWN), and when it is taken again: the setters' write point (set-up
                                          or shading: a kept setter that hits), the reader's capture point (its set-up or its
                                          first run: set-ups run ahead behind a slow block), re-taking (a reader that ends
                                          above the tile's last line, eviction, the last-two-keys lookup, the CacheBypass
                                          bit, a reader from a later line, two kept readers) and the stuck alpha on the
                                          same reader; SPAN_SORT_CFG 0, 0x101 and 0x10101 only, set by the program (never
                                          0x100 / 0x10001: they hang); D20_CFG / D20_SI0 / D20_SI1 one slice a run (scene
                                          11, v 6, the CacheBypass bit on a bump sprite, only in a slice of its own).
                                          pvr-tests/timemeas/d20.py reads the log */
/* #define TM_D20B */                  /* only the second D20 (1) probe (2026-12-13, polly2-rtl docs/PLAN.md D20 (1), the
                                          owner's «Δεύτερο probe + D21 τώρα»): what refsw3 needs for A1B1, the store's
                                          side: which readers ending above the tile's last line are kept (K30: width,
                                          height, end line, class), v 0's periodic re-setup of a kept reader (setter
                                          count, width, misses a line, hits a line, the ISP's pace), the last-two-keys
                                          lookup (LTN 1 / 2), and the writer / reader classes (565 offset, untextured
                                          offset, a bump map with the offset bit, a reader's own set-up, the RGB
                                          channels, a Gouraud setter's per-vertex offset colours); SPAN_SORT_CFG 0,
                                          0x101 and 0x10101 only, set by the program (never 0x100 / 0x10001: they
                                          hang); D20B_SI0 / D20B_SI1 one slice a run (the scenes marked solo only in a
                                          slice of their own). pvr-tests/timemeas/d20b.py reads the log */
#if defined(TM_SETUPK2) || defined(TM_D19) || defined(TM_D20) || defined(TM_D20B)
#define TM_ORDER
#endif
#define NUM_LAYOUTS 17
#define NUM_PAGES NUM_LAYOUTS
#define TEST_MODIFIERS              /* the two modifier volume lists exist */
#include "pvrtest2.h"
#ifdef _arch_dreamcast
#include <arch/irq.h>
#include <dc/perfctr.h>
#endif

/* TM_EMIT (a PC build: gcc -DTM_EMIT, make -C pvr-tests/timemeas emit): the timed scenes for a simulator of the core
   (polly2-rtl's p2-offline). The scenes are sent as on a console, but nothing is timed here: each measured render is
   preceded by "echo T <what> <a> <b> <c> <d>" (each palette clock render by "echo O <what> <k> <tiles>", then its
   pixels "echo R <tile> <y> ..." read back), and the simulator's own clocks of the renders that follow make the
   console's "T ... W ..." line (polly2-rtl tools/timing/tm_log.py), so that analyze.py, order.py and the rest read a
   simulated run as they read a console's log. Every other line the console prints (F, L, P, "T end") is echoed too.
   TM_REPS (1): renders of each scene; with more, the first is a warm-up as on a console and the rest are timed. The
   pages are not drawn. */
#if defined(TM_EMIT) && defined(_arch_dreamcast)
#error "TM_EMIT is the PC emission of the timed scenes"
#endif
#if defined(_arch_dreamcast) || defined(TM_EMIT)
#define TM_TIMED
#endif
/* a register read or written outside pvrsetup.h's sequence: directly on a console, through pvrio on a PC */
#ifdef _arch_dreamcast
#define TM_REG_RD(a)    (*(volatile uint32_t *)(0xa05f8000 + (a)))
#define TM_REG_WR(a, v) (*(volatile uint32_t *)(0xa05f8000 + (a)) = (v))
#else
#define TM_REG_RD(a)    pvrio_reg_last(a)
#define TM_REG_WR(a, v) pvrio_reg((a), (v))
#endif

#define ONE_TILE    0x3e0000u       /* 32 bit area, unused: the region array of one tile */
#define ONE_TILE_NW 0x3e0100u       /* the same with the tile not written out */
#define MANY_TILES  0x3e0200u       /* region arrays of n tiles */
#define ONE_VAR     0x3e1000u       /* the one tile with a chosen number of entries that draw nothing in front */
#define REPS 11

static uint32_t tex;                /* 256 KB that every texture format reads in its own way */

typedef struct { const char *name; int list, textured, gouraud, offset, PixelFmt, ScanOrder, VQ, MipMapped, filter, scale, fog; } format_t;
#define OP ListType_Opaque
#define PT ListType_Punch_Through
#define TR ListType_Translucent
#define P0 FilterMode_Point
#define BI FilterMode_Bilinear
static const format_t formats[] = {
    /*                                           list tex gou ofs  format           scan vq mip filter         texels/pixel fog */
    { "untextured flat",                          OP, 0, 0, 0, 0,                0, 0, 0, P0, 1, 0 },
    { "untextured gouraud",                       OP, 0, 1, 0, 0,                0, 0, 0, P0, 1, 0 },
    { "565 flat",                                 OP, 1, 0, 0, PixelFmt_565,     0, 0, 0, P0, 1, 0 },
    { "565 gouraud",                              OP, 1, 1, 0, PixelFmt_565,     0, 0, 0, P0, 1, 0 },
    { "565 flat offset",                          OP, 1, 0, 1, PixelFmt_565,     0, 0, 0, P0, 1, 0 },
    { "565 gouraud offset",                       OP, 1, 1, 1, PixelFmt_565,     0, 0, 0, P0, 1, 0 },
    { "565 gouraud bilinear",                     OP, 1, 1, 0, PixelFmt_565,     0, 0, 0, BI, 1, 0 },
    { "565 gouraud mipmapped point",              OP, 1, 1, 0, PixelFmt_565,     0, 0, 1, P0, 1, 0 },
    { "565 gouraud mipmapped bilinear",           OP, 1, 1, 0, PixelFmt_565,     0, 0, 1, BI, 1, 0 },
    { "565 gouraud trilinear A",                  OP, 1, 1, 0, PixelFmt_565,     0, 0, 1, FilterMode_TrilinearA, 1, 0 },
    { "565 gouraud trilinear B",                  OP, 1, 1, 0, PixelFmt_565,     0, 0, 1, FilterMode_TrilinearB, 1, 0 },
    { "1555 gouraud",                             OP, 1, 1, 0, PixelFmt_1555,    0, 0, 0, P0, 1, 0 },
    { "4444 gouraud",                             OP, 1, 1, 0, PixelFmt_4444,    0, 0, 0, P0, 1, 0 },
    { "YUV422 gouraud",                           OP, 1, 1, 0, PixelFmt_YUV422,  0, 0, 0, P0, 1, 0 },
    { "bump gouraud offset",                      OP, 1, 1, 1, PixelFmt_BumpMap, 0, 0, 0, P0, 1, 0 },
    { "palette 4 bpp gouraud",                    OP, 1, 1, 0, PixelFmt_Pal4,    0, 0, 0, P0, 1, 0 },
    { "palette 8 bpp gouraud",                    OP, 1, 1, 0, PixelFmt_Pal8,    0, 0, 0, P0, 1, 0 },
    { "565 VQ gouraud",                           OP, 1, 1, 0, PixelFmt_565,     0, 1, 0, P0, 1, 0 },
    { "565 VQ mipmapped gouraud",                 OP, 1, 1, 0, PixelFmt_565,     0, 1, 1, P0, 1, 0 },
    { "565 not twiddled gouraud",                 OP, 1, 1, 0, PixelFmt_565,     1, 0, 0, P0, 1, 0 },
    { "YUV422 gouraud bilinear",                  OP, 1, 1, 0, PixelFmt_YUV422,  0, 0, 0, BI, 1, 0 },
    { "palette 8 bpp gouraud bilinear",           OP, 1, 1, 0, PixelFmt_Pal8,    0, 0, 0, BI, 1, 0 },
    { "565 VQ gouraud bilinear",                  OP, 1, 1, 0, PixelFmt_565,     0, 1, 0, BI, 1, 0 },
    { "565 gouraud, 8 texels a pixel",            OP, 1, 1, 0, PixelFmt_565,     0, 0, 0, P0, 8, 0 },
    { "565 gouraud mipmapped, 8 texels a pixel",  OP, 1, 1, 0, PixelFmt_565,     0, 0, 1, P0, 8, 0 },
    { "565 gouraud trilinear A, 6 texels a pixel", OP, 1, 1, 0, PixelFmt_565,    0, 0, 1, FilterMode_TrilinearA, 6, 0 },
    { "565 gouraud, fog table",                   OP, 1, 1, 0, PixelFmt_565,     0, 0, 0, P0, 1, 1 },
    { "565 gouraud, punch through list",          PT, 1, 1, 0, PixelFmt_565,     0, 0, 0, P0, 1, 0 },
    { "565 gouraud, translucent list",            TR, 1, 1, 0, PixelFmt_565,     0, 0, 0, P0, 1, 0 },
    { "untextured gouraud, translucent list",     TR, 0, 1, 0, 0,                0, 0, 0, P0, 1, 0 },
    /* added later (30 ..): the code above this line refers to formats by their numbers */
    { "YUV422 not twiddled gouraud",              OP, 1, 1, 0, PixelFmt_YUV422,  1, 0, 0, P0, 1, 0 },
    { "YUV422 not twiddled gouraud bilinear",     OP, 1, 1, 0, PixelFmt_YUV422,  1, 0, 0, BI, 1, 0 },
    { "565 not twiddled gouraud bilinear",        OP, 1, 1, 0, PixelFmt_565,     1, 0, 0, BI, 1, 0 },
    { "1555 gouraud bilinear",                    OP, 1, 1, 0, PixelFmt_1555,    0, 0, 0, BI, 1, 0 },
    { "4444 gouraud bilinear",                    OP, 1, 1, 0, PixelFmt_4444,    0, 0, 0, BI, 1, 0 },
    { "YUV422 gouraud mipmapped bilinear",        OP, 1, 1, 0, PixelFmt_YUV422,  0, 0, 1, BI, 1, 0 },
    { "YUV422 gouraud, 8 texels a pixel",         OP, 1, 1, 0, PixelFmt_YUV422,  0, 0, 0, P0, 8, 0 },
    { "YUV422 gouraud bilinear, 8 texels a pixel", OP, 1, 1, 0, PixelFmt_YUV422, 0, 0, 0, BI, 8, 0 },
    { "565 gouraud bilinear, 8 texels a pixel",   OP, 1, 1, 0, PixelFmt_565,     0, 0, 0, BI, 8, 0 },
    { "YUV422 VQ gouraud",                        OP, 1, 1, 0, PixelFmt_YUV422,  0, 1, 0, P0, 1, 0 },
    { "YUV422 VQ gouraud bilinear",               OP, 1, 1, 0, PixelFmt_YUV422,  0, 1, 0, BI, 1, 0 },
    { "palette 4 bpp VQ gouraud",                 OP, 1, 1, 0, PixelFmt_Pal4,    0, 1, 0, P0, 1, 0 },
    { "palette 8 bpp VQ gouraud",                 OP, 1, 1, 0, PixelFmt_Pal8,    0, 1, 0, P0, 1, 0 },
    { "palette 8 bpp VQ gouraud bilinear",        OP, 1, 1, 0, PixelFmt_Pal8,    0, 1, 0, BI, 1, 0 },
    { "palette 4 bpp gouraud bilinear",           OP, 1, 1, 0, PixelFmt_Pal4,    0, 0, 0, BI, 1, 0 },
    { "565 VQ gouraud, 8 texels a pixel",         OP, 1, 1, 0, PixelFmt_565,     0, 1, 0, P0, 8, 0 },
    { "palette 8 bpp gouraud, 8 texels a pixel",  OP, 1, 1, 0, PixelFmt_Pal8,    0, 0, 0, P0, 8, 0 },
    { "565 gouraud offset, 8 texels a pixel",     OP, 1, 1, 1, PixelFmt_565,     0, 0, 0, P0, 8, 0 },
    { "565 gouraud offset mipmapped point",       OP, 1, 1, 1, PixelFmt_565,     0, 0, 1, P0, 1, 0 },
};
#define NUM_FORMATS ((int)(sizeof(formats) / sizeof(formats[0])))

static const char *layout_names[NUM_LAYOUTS] = {
    "nothing (the background)", "1 sprite 32x32", "1 quad 32x32", "32 quads 32x1", "32 quads 1x32", "1024 quads 1x1",
    "32 sprites 32x1", "32 sprites 1x32", "1024 sprites 1x1", "16 quads 8x8", "64 quads 4x4", "256 quads 2x2",
    "4 quads 8x32", "4 quads 32x8", "1 quad 32x16", "1 quad 16x32", "256 sprites 2x2",
};
static int layout_has_sprites(int L) { return L == 1 || L == 6 || L == 7 || L == 8 || L == 16; }

static void test_setup(void) {
    static uint8_t data[1 << 18];
    uint32_t words[12], s = 12345;
    RegionArrayEntry e;
    ListPointer *p[5] = { &e.opaque, &e.opaque_mod, &e.trans, &e.trans_mod, &e.puncht };
    int i;

    for(i = 0; i < (int)sizeof(data); i++) {        /* any bytes are texels, indices and code books */
        s = s * 1664525u + 1013904223u;
        data[i] = (uint8_t)(s >> 24);
    }
    tex = pvr_tex_alloc(sizeof(data));
    pvr_tex_load(tex, data, sizeof(data));
    pvr_pal_format(PAL_RAM_CTRL_ARGB8888);
    for(i = 0; i < 1024; i++)
        pvr_pal_entry(i, 0xff000000u | (uint32_t)i * 0x00040201u);

    memset(&e, 0, sizeof(e));                       /* the entry that draws nothing, as KallistiOS has it first */
    e.control.no_writeout = 1;
    for(i = 0; i < 5; i++) p[i]->empty = 1;
    memcpy(&words[0], &e, sizeof(e));
    memset(&e, 0, sizeof(e));
    e.control.last_region = 1;
    e.control.pre_sort = pvr_cfg.pre_sort;
    for(i = 0; i < 5; i++) {
        if(pvr_cfg.opb_words[i])
            p[i]->ptr_in_words = pvr_list_base[i] >> 2;
        else
            p[i]->empty = 1;
    }
    memcpy(&words[6], &e, sizeof(e));
    pvrio_w32(ONE_TILE, words, 12);
    e.control.no_writeout = 1;                      /* the same, but the tile is not written to the framebuffer */
    memcpy(&words[6], &e, sizeof(e));
    pvrio_w32(ONE_TILE_NW, words, 12);
}

static void test_describe(void) {
    int p;
    for(p = 0; p < NUM_PAGES; p++)
        label(p, 0, "layout %d: %s", p, layout_names[p]);
}

/* ---- one rectangle of the tile in a format: a strip of two triangles, or a sprite ---- */
static uint32_t own_colour(int n) { return 0xff000080u | (uint32_t)(n & 255) << 16 | (uint32_t)((n >> 8) & 255) << 8; }

static int shadow_bit;              /* polygons are sent with the shadow bit: modifier volumes act on them */
static int dcalc_ctrl;              /* the polygons' DCalcCtrl bit: where the mipmap level's numerators are taken */
static uint32_t sprite_offs = 0x00202020u;     /* a sprite's offset colour (pfetch: 0, which costs no setup) */
static int shad_decal;              /* textured polygons: decal instead of modulate (order: the texel as it is) */
static int two_volumes;             /* strips are sent "with two volumes": a second TSP, TCW and colours for inside */
static int vol1_blend;              /* the second volume blends 0: as the first; 1: ONE, ONE; 2: ZERO, ONE; 3: SRC_ALPHA, INV_SRC_ALPHA */
static int vol_flat;                /* colours 0x404040 outside and 0x202020 (blend 3: white, alpha 0x80) inside, to read the result */
static int sheet_list = ListType_Opaque_Modifier_Volume;
static int vol_m;                   /* vol_flat: the first volume's colour tells the scenes apart (a stale picture shows) */
static const uint32_t vol_tint[3] = { 0x00404040u, 0x00406080u, 0x00804020u };
static f32b sheet_z;                /* depth of the modifier sheet; 0: 2.0, in front of everything */
static int presort = -1;            /* one_tile_region: the entry's pre-sort bit; -1: the configuration's */
static uint32_t vol_a = 0xff000000u; /* its alpha: half in the translucent list, so that what is under it shows */
static int shad_over = -1;          /* T7: textured polygons' ShadInstr instead of the format's (-1: the format's) */
static int sup_on;                  /* T7: SupSample */
static int fog_vtx;                 /* T7: FogCtrl vertex (the offset colour's alpha is the fog density) */
static int uv16_on;                 /* T7: polygons with 16-bit UV (TA vertex type 4) */
static int cbp_on;                  /* T7b: the polygons' CacheBypass bit (ISP/TSP word bit 21) */
static int fog_vtx_any;             /* D19: FogCtrl vertex on untextured polygons too (with the offset bit: the kept offset
                                       colour's alpha is the fog density, refsw3 PixelFlush_tsp) */
static int stick_blend;             /* D19: SrcSelect = DstSelect = 1, ONE, ZERO (writes nothing; tspAlphaStuck) */
static int alpha_on;                /* D19: UseAlpha in the opaque list */
static uint32_t sprite_base;        /* D19: a sprite's base colour (0: the default white) */
static int rect_dy4;                 /* D19: quarter pixels added to a sprite's bottom edge (its bounding box reaches into the
                                       next line, its pixels do not: pixel centres are sampled) */
static int rect_dx4;                 /* D20B: quarter pixels added to a sprite's right edge (v 10 d 4 / v 11 right 2: -1, the
                                       edge at x 31.75: pixel column 31 covered, every vertex below 32.0) */
static uint32_t order_mask __attribute__((unused)) = 0xffffffu;     /* order_go's readback: the colour (0xffffffff: with the alpha, 8888) */

typedef struct {                    /* vertex, textured, packed colour, 32 bit UV, with two volumes (64 bytes) */
    PCW pcw;
    f32b xyz[3];
    f32b u0, v0;
    uint32_t BaseCol0, OffsCol0;
    f32b u1, v1;
    uint32_t BaseCol1, OffsCol1;
    uint32_t ignore[4];
} vertex11_t;

static void header(const format_t *f, int DepthMode, PCW *pcw, ISP_TSP *isp, TSP *tsp, TCW *tcw) {
    pcw->full = isp->full = tsp->full = tcw->full = 0;
    pcw->Shadow = shadow_bit;
    pcw->ListType = f->list;
    pcw->Texture = f->textured;
    pcw->Offset = f->offset;
    pcw->Gouraud = f->gouraud;
    isp->DepthMode = DepthMode;
    isp->CullMode = CullMode_None;
    isp->DCalcCtrl = dcalc_ctrl;
    isp->CacheBypass = cbp_on;
    tsp->FogCtrl = f->fog ? FogCtrl_Table : FogCtrl_None;
    if(fog_vtx_any) tsp->FogCtrl = FogCtrl_Vertex;
    if(f->list == ListType_Translucent) {
        tsp->SrcInstr = BlendInstr_SrcAlpha;
        tsp->DstInstr = BlendInstr_InvSrcAlpha;
        tsp->UseAlpha = 1;
    } else {
        tsp->SrcInstr = BlendInstr_One;
        tsp->DstInstr = BlendInstr_Zero;
        tsp->UseAlpha = f->list == ListType_Punch_Through || alpha_on;
    }
    if(stick_blend) {
        tsp->SrcSelect = tsp->DstSelect = 1;
        tsp->SrcInstr = BlendInstr_One;
        tsp->DstInstr = BlendInstr_Zero;
    }
    if(f->textured) {
        tsp->ShadInstr = shad_over >= 0 ? shad_over : shad_decal ? ShadInstr_Decal : ShadInstr_Modulate;
        tsp->SupSample = sup_on;
        if(fog_vtx) tsp->FogCtrl = FogCtrl_Vertex;
        tsp->FilterMode = f->filter;
        tsp->MipMapD = 4;
        tsp->TexU = 5;                          /* 256 texels */
        tsp->TexV = 5;
        tcw->PixelFmt = f->PixelFmt;
        tcw->ScanOrder = f->ScanOrder;
        tcw->VQ_Comp = f->VQ;
        tcw->MipMapped = f->MipMapped;
        tcw->TexAddr = tex >> 3;
    }
}

/* the offset colour of vertex k: offs_mode -1 the scene's own (dflt), 0 zero, 1 0x202020, 2 0x101010 (k + 1),
   3 0xff000000, 4 0x000020, 5 0x202020 at vertex 0 only, 6 at vertex 3 only */
static int offs_mode = -1;
static uint32_t offs_col(int k, uint32_t dflt) {
    switch(offs_mode) {
    case 0: return 0;
    case 1: return 0x00202020u;
    case 2: return 0x00101010u * (uint32_t)(k + 1);
    case 3: return 0xff000000u;                         /* alpha only */
    case 4: return 0x00000020u;                         /* blue only */
    case 5: return k == 0 ? 0x00202020u : 0;            /* the first vertex only */
    case 6: return k == 3 ? 0x00202020u : 0;            /* the last vertex only */
    default: return dflt;
    }
}

/* own: every triangle (or sprite) in a colour of its own, flat; otherwise four different corner colours */
static void rect(const format_t *f, int sprite, int DepthMode, int x, int y, int w, int h, f32b z, int n, int own) {
    static const uint32_t corner[4] = { 0xffff4040u, 0xff40ff40u, 0xff4040ffu, 0xffffffffu };
    PCW pcw; ISP_TSP isp; TSP tsp; TCW tcw;
    int k;

    header(f, DepthMode, &pcw, &isp, &tsp, &tcw);
    if(sprite) {
        TA_SpriteParam s;
        f32b xs[4] = { f32b_int(x), f32b_int(x + w), f32b_int(x + w), f32b_int(x) };
        f32b ys[4] = { f32b_int(y), f32b_int(y), f32b_int(y + h), f32b_int(y + h) };
        if(rect_dx4)
            xs[1] = xs[2] = f32b_scaled(4 * (x + w) + rect_dx4, -2);
        if(rect_dy4)
            ys[2] = ys[3] = f32b_scaled(4 * (y + h) + rect_dy4, -2);
        memset(&s, 0, sizeof(s));
        pcw.ParaType = ParamType_Sprite;
        pcw.Gouraud = 0;
        pcw.UV_16bit = 1;
        isp.Texture = f->textured;
        isp.Offset = f->offset;
        s.pcw = pcw; s.isp = isp; s.tsp = tsp; s.tcw = tcw;
        s.BaseCol = own ? own_colour(2 * n) : sprite_base ? sprite_base : corner[3];
        s.OffsCol = sprite_offs;
        ta_send(&s, sizeof(s));
        if(f->textured) {
            TA_Sprite1 v;
            memset(&v, 0, sizeof(v));
            v.pcw = pcw_vertex(1);
            v.x0 = xs[0]; v.y0 = ys[0]; v.z0 = z; v.x1 = xs[1]; v.y1 = ys[1]; v.z1 = z; v.x2 = xs[2]; v.y2 = ys[2]; v.z2 = z; v.x3 = xs[3]; v.y3 = ys[3];
            v.uv0 = uv16(f32b_scaled(x * f->scale, -8), f32b_scaled(y * f->scale, -8));
            v.uv1 = uv16(f32b_scaled((x + w) * f->scale, -8), f32b_scaled(y * f->scale, -8));
            v.uv2 = uv16(f32b_scaled((x + w) * f->scale, -8), f32b_scaled((y + h) * f->scale, -8));
            ta_send(&v, sizeof(v));
        } else {
            TA_Sprite0 v;
            memset(&v, 0, sizeof(v));
            v.pcw = pcw_vertex(1);
            v.x0 = xs[0]; v.y0 = ys[0]; v.z0 = z; v.x1 = xs[1]; v.y1 = ys[1]; v.z1 = z; v.x2 = xs[2]; v.y2 = ys[2]; v.z2 = z; v.x3 = xs[3]; v.y3 = ys[3];
            ta_send(&v, sizeof(v));
        }
        return;
    }
    pcw.ParaType = ParamType_Polygon_or_Modifier_Volume;
    pcw.Group_En = 1;
    pcw.Strip_Len = 1;
    if(two_volumes) {
        TA_PolyParam3 p;
        memset(&p, 0, sizeof(p));
        pcw.Shadow = 1;
        pcw.Volume = 1;
        p.pcw = pcw; p.isp = isp; p.tsp = tsp; p.tcw = tcw; p.tsp1 = tsp; p.tcw1 = tcw;
        if(vol1_blend) {
            p.tsp1.SrcInstr = vol1_blend == 1 ? BlendInstr_One : vol1_blend == 2 ? BlendInstr_Zero : BlendInstr_SrcAlpha;
            p.tsp1.DstInstr = vol1_blend == 3 ? BlendInstr_InvSrcAlpha : BlendInstr_One;
            p.tsp1.UseAlpha = 1;
        }
        ta_send(&p, sizeof(p));
        for(k = 0; k < 4; k++) {
            int vx = x + (k & 1) * w, vy = y + (k >> 1) * h;
            if(f->textured) {
                vertex11_t v;
                memset(&v, 0, sizeof(v));
                v.pcw = pcw_vertex(k == 3);
                v.xyz[0] = f32b_int(vx); v.xyz[1] = f32b_int(vy); v.xyz[2] = z;
                v.u0 = v.u1 = f32b_scaled(vx * f->scale, -8);
                v.v0 = v.v1 = f32b_scaled(vy * f->scale, -8);
                v.BaseCol0 = vol_flat ? vol_tint[vol_m] | vol_a : corner[k];
                v.BaseCol1 = !vol_flat ? corner[k] & 0xff7f7f7fu : vol1_blend == 3 ? 0x80ffffffu : 0xff202020u;
                v.OffsCol0 = v.OffsCol1 = offs_col(k, 0);
                ta_send(&v, sizeof(v));
            } else {
                TA_Vertex9 v;
                memset(&v, 0, sizeof(v));
                v.pcw = pcw_vertex(k == 3);
                v.xyz[0] = f32b_int(vx); v.xyz[1] = f32b_int(vy); v.xyz[2] = z;
                v.BaseCol0 = vol_flat ? vol_tint[vol_m] | vol_a : corner[k];
                v.BaseCol1 = !vol_flat ? corner[k] & 0xff7f7f7fu : vol1_blend == 3 ? 0x80ffffffu : 0xff202020u;
                ta_send(&v, sizeof(v));
            }
        }
        return;
    }
    if(f->textured && uv16_on) pcw.UV_16bit = 1;
    ta_polygon(pcw, isp, tsp, tcw);
    for(k = 0; k < 4; k++) {
        int vx = x + (k & 1) * w, vy = y + (k >> 1) * h;
        uint32_t c = vol_flat ? (vol_tint[vol_m] | vol_a) : own ? own_colour(2 * n + (k == 3)) : corner[k];
        if(f->textured && uv16_on)
            ta_vertex4(f32b_int(vx), f32b_int(vy), z, f32b_scaled(vx * f->scale, -8), f32b_scaled(vy * f->scale, -8), c, offs_col(k, 0x00101010u * (uint32_t)k), k == 3);
        else if(f->textured)
            ta_vertex3(f32b_int(vx), f32b_int(vy), z, f32b_scaled(vx * f->scale, -8), f32b_scaled(vy * f->scale, -8), c, offs_col(k, 0x00101010u * (uint32_t)k), k == 3);
        else
            ta_vertex0(f32b_int(vx), f32b_int(vy), z, c, k == 3);
    }
}

/* ---- the layouts: the tile covered by rectangles of one size, each a strip of two triangles or a sprite ---- */
static const format_t *cur;         /* the format polygons are sent in */
static int cur_own;                 /* every triangle in a colour of its own (the pages) */
static int vis = DepthMode_Always;  /* DepthMode_Greater, with the background's depth in front of them: the same
                                       polygons, but none of them is seen (the scene's twin) */

static void tiles(int sprite, int w, int h) {
    int x, y, n = 0;
    for(y = 0; y < 32; y += h)
        for(x = 0; x < 32; x += w)
            rect(cur, sprite, vis, x, y, w, h, F32B_ONE, n++, cur_own);
}

static void layout(int L) {
    switch(L) {
    case 1: tiles(1, 32, 32); break;
    case 2: tiles(0, 32, 32); break;
    case 3: tiles(0, 32, 1); break;
    case 4: tiles(0, 1, 32); break;
    case 5: tiles(0, 1, 1); break;
    case 6: tiles(1, 32, 1); break;
    case 7: tiles(1, 1, 32); break;
    case 8: tiles(1, 1, 1); break;
    case 9: tiles(0, 8, 8); break;
    case 10: tiles(0, 4, 4); break;
    case 11: tiles(0, 2, 2); break;
    case 12: tiles(0, 8, 32); break;
    case 13: tiles(0, 32, 8); break;
    case 14: rect(cur, 0, vis, 0, 0, 32, 16, F32B_ONE, 0, cur_own); break;
    case 15: rect(cur, 0, vis, 0, 0, 16, 32, F32B_ONE, 0, cur_own); break;
    case 16: tiles(1, 2, 2); break;
    default: break;                             /* 0: nothing but the background */
    }
}

#ifdef TM_TIMED
#ifndef _arch_dreamcast
/* TM_EMIT: what the console prints becomes "echo" lines of the command stream (the simulator prints them in order with
   its own lines); a line may be printed in pieces */
#include <stdarg.h>
#ifndef TM_REPS
#define TM_REPS 1
#endif
static char tm_line[8192];
static int tm_len;
static int tm_echo(const char *fmt, ...) {
    va_list ap;
    char *nl;
    int n;
    va_start(ap, fmt);
    n = vsnprintf(tm_line + tm_len, sizeof(tm_line) - (size_t)tm_len, fmt, ap);
    va_end(ap);
    if(n > 0) tm_len += n;
    if(tm_len > (int)sizeof(tm_line) - 1) tm_len = (int)sizeof(tm_line) - 1;
    while((nl = memchr(tm_line, '\n', (size_t)tm_len))) {
        *nl = 0;
        printf("echo %s\n", tm_line);
        tm_len -= (int)(nl + 1 - tm_line);
        memmove(tm_line, nl + 1, (size_t)tm_len);
    }
    return n;
}
#define printf(...) tm_echo(__VA_ARGS__)
#endif
/* ---- a render of the one tile, timed ---- */
typedef struct { uint32_t isp, tsp; } times_t;

/* pvr_frame_render of ../../common/pvrsetup.h up to the write to STARTRENDER (the region array is set by measure) */
static const format_t *bg_fmt;      /* the background polygon's format. NULL: untextured and flat, the cheapest */
static uint32_t bg_depth;           /* ISP_BACKGND_D of the next renders. 0: the frame's (behind everything) */
static uint32_t clip_x, clip_y;     /* FB_X_CLIP and FB_Y_CLIP of the next renders. 0: the frame's */
static int lists_present = 5;       /* one_tile_region: so many of the tile's five lists have a pointer */
static int bg_shadow;               /* the background polygon has the shadow bit */
static uint32_t bg_xor;             /* changes the background's colour (0xc0c0c0), to see that it was drawn */
static int bg_ustep = 1, bg_uofs;   /* the background's texture: texels per pixel along x, and texels of offset */
static int bg_vstep = 1, bg_vofs;   /* the same along y */
static int no_opaque;               /* one_tile_region: the opaque list's pointer is marked empty */
static uint32_t shad_scale = 1;     /* FPU_SHAD_SCALE. 0x180: cheap shadow, half intensity */

static void prepare(void) {
    static const int corner[3][2] = { { 0, 480 }, { 0, 0 }, { 640, 480 } };
    const format_t *bf = bg_fmt ? bg_fmt : &formats[0];
    PCW pcw; ISP_TSP isp; TSP tsp; TCW tcw;
    ISP_BACKGND_T_type tag = { .full = 0 };
    uint32_t bg[24], events = 0;
    int i, n = 3;

    if(pvr_list_open >= 0)
        ta_list_end();
    for(i = 0; i < 5; i++)
        if(pvr_cfg.opb_words[i]) {
            if(!(pvr_lists_sent & (1u << i))) { ta_list_begin(i); ta_list_end(); }
            events |= PVRIO_LIST_DONE(i);
        }
    pvrio_wait(events);
    /* the background polygon: the words of a polygon in the parameter memory, three corners; the tile's every
       pixel that nothing else covers is shaded from it by the TSP like any other polygon's */
    header(bf, DepthMode_Greater, &pcw, &isp, &tsp, &tcw);
    isp.CullMode = CullMode_Negative;
    isp.Texture = bf->textured;
    isp.Offset = bf->offset;
    isp.Gouraud = bf->gouraud;
    bg[0] = isp.full; bg[1] = tsp.full; bg[2] = tcw.full;
    for(i = 0; i < 3; i++) {
        bg[n++] = f32b_int(corner[i][0]); bg[n++] = f32b_int(corner[i][1]); bg[n++] = 0x34000000;
        if(bf->textured) {
            bg[n++] = f32b_scaled(corner[i][0] * bf->scale * bg_ustep + bg_uofs, -8);
            bg[n++] = f32b_scaled(corner[i][1] * bf->scale * bg_vstep + bg_vofs, -8);
        }
        bg[n++] = (0xff000000u | 0x00404040u * (uint32_t)(i + 1)) ^ bg_xor;
        if(bf->offset)
            bg[n++] = 0x00101010u * (uint32_t)i;
    }
    pvrio_w32(SETUP_BACKGROUND, bg, n);
    tag.param_offs_in_words = (SETUP_BACKGROUND - SETUP_PARAMS) >> 2;
    tag.skip = 1 + 2 * bf->textured + bf->offset;       /* words of a corner after x, y, z */
    tag.shadow = bg_shadow;
    pvrio_reg(FPU_SHAD_SCALE_addr, shad_scale);
    pvrio_reg(PARAM_BASE_addr, SETUP_PARAMS);
    pvrio_reg(FB_W_SOF1_addr, SETUP_FB);
    pvrio_reg(ISP_BACKGND_T_addr, tag.full);
    pvrio_reg(ISP_BACKGND_D_addr, bg_depth ? bg_depth : pvr_frame.bg_depth);
    pvrio_reg(FB_X_CLIP_addr, clip_x ? clip_x : pvr_frame.FB_X_CLIP);
    pvrio_reg(FB_Y_CLIP_addr, clip_y ? clip_y : pvr_frame.FB_Y_CLIP);
}

#ifndef _arch_dreamcast
static times_t go(void) {           /* TM_EMIT: the render; the simulator times it */
    times_t t = { 0, 0 };
    pvrio_reg(STARTRENDER_addr, 0xffffffff);
    pvrio_wait(PVRIO_RENDER_DONE);
    return t;
}
#else
static times_t go(void) {
    volatile uint32_t *status = (volatile uint32_t *)0xa05f6900;        /* SB_ISTNRM: bit 0 video, 1 ISP, 2 TSP */
    volatile uint32_t *start = (volatile uint32_t *)(0xa05f8000 + STARTRENDER_addr);
    times_t t = { 0, 0 };
    uint32_t seen = 0, polls = 0;
    uint64_t t0;
    int old = irq_disable();

    *status = 7;
    t0 = perf_cntr_count(PRFC0);
    *start = 0xffffffff;
    while((seen & 6) != 6 && polls < 200000) {
        uint32_t now = *status & 6 & ~seen;
        if(now) {
            uint32_t c = (uint32_t)(perf_cntr_count(PRFC0) - t0);
            if(now & 2) t.isp = c;
            if(now & 4) t.tsp = c;
            seen |= now;
        }
        polls++;
    }
    for(polls = 0; polls < 400 && !(*status & 1); polls++) ;           /* the video bit follows, when the tile is written out */
    *status = 7;
    irq_restore(old);
    return t;
}
#endif

static void sort(uint32_t *v, int n) {
    int i, j;
    for(i = 1; i < n; i++)
        for(j = i; j > 0 && v[j - 1] > v[j]; j--) { uint32_t s = v[j]; v[j] = v[j - 1]; v[j - 1] = s; }
}

static uint32_t region_addr = ONE_TILE;

/* a region array of the first n tiles in KallistiOS's order (column by column), at MANY_TILES */
static int region_nowo;            /* tiles_region: every tile's no-write-out bit */
static void tiles_region(int n) {
    static uint32_t words[6 * 65];
    RegionArrayEntry e;
    ListPointer *p[5] = { &e.opaque, &e.opaque_mod, &e.trans, &e.trans_mod, &e.puncht };
    int i, k;

    memset(&e, 0, sizeof(e));
    e.control.no_writeout = 1;
    for(i = 0; i < 5; i++) p[i]->empty = 1;
    memcpy(&words[0], &e, sizeof(e));
    for(k = 0; k < n; k++) {
        const int x = k / SETUP_TILES_Y, y = k % SETUP_TILES_Y;
        memset(&e, 0, sizeof(e));
        e.control.no_writeout = region_nowo && k != n - 1;     /* the last is written out: the TSP bit is its end */
        e.control.tilex = x;
        e.control.tiley = y;
        e.control.last_region = k == n - 1;
        e.control.pre_sort = pvr_cfg.pre_sort;
        for(i = 0; i < 5; i++) {
            if(pvr_cfg.opb_words[i])
                p[i]->ptr_in_words = (pvr_list_base[i] + (uint32_t)pvr_cfg.opb_words[i] * 4 * (uint32_t)(SETUP_TILES_X * y + x)) >> 2;
            else
                p[i]->empty = 1;
        }
        memcpy(&words[6 * (k + 1)], &e, sizeof(e));
    }
    pvrio_w32(MANY_TILES, words, 6 * (n + 1));
}

/* the one tile, with so many entries in front of its own that draw nothing and are not written out (ONE_TILE
   has one, as KallistiOS does) */
static void one_tile_region(int dummies) {
    static uint32_t words[6 * 9];
    RegionArrayEntry e;
    ListPointer *p[5] = { &e.opaque, &e.opaque_mod, &e.trans, &e.trans_mod, &e.puncht };
    int i, k;

    for(k = 0; k < dummies; k++) {
        memset(&e, 0, sizeof(e));
        e.control.no_writeout = 1;
        for(i = 0; i < 5; i++) p[i]->empty = 1;
        memcpy(&words[6 * k], &e, sizeof(e));
    }
    memset(&e, 0, sizeof(e));
    e.control.last_region = 1;
    e.control.pre_sort = presort >= 0 ? presort : pvr_cfg.pre_sort;
    for(i = 0; i < 5; i++) {
        if(pvr_cfg.opb_words[i] && i < lists_present && !(i == 0 && no_opaque))
            p[i]->ptr_in_words = pvr_list_base[i] >> 2;
        else
            p[i]->empty = 1;
    }
    memcpy(&words[6 * dummies], &e, sizeof(e));
    pvrio_w32(ONE_VAR, words, 6 * (dummies + 1));
}

/* Region arrays for the "keep Z" bit (z_keep): up to 8 entries, all of tile (0, 0). lists: 0 no list pointer;
   1 all five as usual; 2 the opaque pointer only; 3 the opaque pointer only, and it points to the objects of
   the TRANSLUCENT list (so that a second entry of the same tile can draw other polygons than the first). */
typedef struct { int z_keep, no_writeout, lists; } zk_entry_t;

static void zk_region(const zk_entry_t *en, int n) {
    static uint32_t words[6 * 8];
    RegionArrayEntry e;
    ListPointer *p[5] = { &e.opaque, &e.opaque_mod, &e.trans, &e.trans_mod, &e.puncht };
    int i, k;

    for(k = 0; k < n; k++) {
        memset(&e, 0, sizeof(e));
        e.control.last_region = k == n - 1;
        e.control.z_keep = en[k].z_keep;
        e.control.no_writeout = en[k].no_writeout;
        e.control.pre_sort = pvr_cfg.pre_sort;
        for(i = 0; i < 5; i++) {
            const int present = en[k].lists == 1 ? pvr_cfg.opb_words[i] != 0 : (i == 0 && en[k].lists >= 2);
            if(present)
                p[i]->ptr_in_words = pvr_list_base[en[k].lists == 3 ? ListType_Translucent : i] >> 2;
            else
                p[i]->empty = 1;
        }
        memcpy(&words[6 * k], &e, sizeof(e));
    }
    pvrio_w32(ONE_VAR, words, 6 * n);
}

/* The lists are sent: render REPS times; the least and the middle of the ISP's time, of the TSP's, and of TSP
   minus ISP. (A tile that is not written out, no_writeout in its region array entry, never raises the TSP's
   bit: that bit is the end of the write-out. So there is no measuring the TSP without it.) */
#ifndef _arch_dreamcast
static void measure(const char *what, int a, int b, int c, int d) {
    int k;
    prepare();
    pvrio_reg(REGION_BASE_addr, region_addr);
    printf("T %s %d %d %d %d\n", what, a, b, c, d);
    for(k = 0; k < TM_REPS; k++)
        go();
    pvr_frame_begin();
}
#else
static void measure(const char *what, int a, int b, int c, int d) {
    const volatile uint32_t *fb = (const volatile uint32_t *)(0xa5000000 + SETUP_FB);
    uint32_t isp[REPS], tsp[REPS], dif[REPS];
    int k;

    prepare();
    pvrio_reg(REGION_BASE_addr, region_addr);
    go();
    for(k = 0; k < REPS; k++) {
        times_t t = go();
        isp[k] = t.isp; tsp[k] = t.tsp; dif[k] = t.tsp - t.isp;
    }
    sort(isp, REPS); sort(tsp, REPS); sort(dif, REPS);
    printf("T %s %d %d %d %d W %lu %lu %lu %lu %lu %lu P %06lx %06lx\n", what, a, b, c, d, (unsigned long)isp[0], (unsigned long)isp[REPS / 2], (unsigned long)tsp[0],
           (unsigned long)tsp[REPS / 2], (unsigned long)dif[0], (unsigned long)dif[REPS / 2],
           (unsigned long)(fb[0] & 0xffffff), (unsigned long)(fb[20 * 640 + 20] & 0xffffff));       /* the 0888 pixels (0, 0) and (20, 20) */
    pvr_frame_begin();
}
#endif

/* The opaque list of the TSP scenes starts with 48 quads that never pass the depth test: ONE_TILE has an entry
   in front that draws nothing, whose background the TSP shades for about 2070 counts, and the ISP's work on
   the tile is free for that long. With the 48 quads the ISP is the later one in a scene and in its twin. */
static void prefix(void) {
    int n;
    ta_list_begin(ListType_Opaque);
    for(n = 0; n < 48; n++)
        rect(&formats[0], 0, DepthMode_Never, 0, 0, 1, 1, F32B_ONE, n, 0);
}

static void begin(int list) {
    prefix();
    if(list != ListType_Opaque)
        ta_list_begin(list);
}

/* an untextured strip of n triangles, each w wide and h tall (a zigzag of n + 2 corners) */
static void strip(int DepthMode, int cull, int n, int x, int y, int w, int h, f32b z) {
    PCW pcw; ISP_TSP isp; TSP tsp; TCW tcw;
    int k;
    header(&formats[0], DepthMode, &pcw, &isp, &tsp, &tcw);
    pcw.ParaType = ParamType_Polygon_or_Modifier_Volume;
    pcw.Group_En = 1;
    pcw.Strip_Len = 1;
    isp.CullMode = cull;
    ta_polygon(pcw, isp, tsp, tcw);
    for(k = 0; k < n + 2; k++)
        ta_vertex0(f32b_int(x + (k >> 1) * w), f32b_int(y + (k & 1) * h), z, 0xff000000u | 0x00404040u * (uint32_t)(k & 3), k == n + 1);
}

/* A modifier volume of one sheet in front of everything: the rectangle as two triangles (or, w = 0, one
   triangle that covers the tile). The last triangle carries the volume's mode: INSIDE_LAST puts the pixels
   under the sheet into the volume, OUTSIDE_LAST takes them out of it (none is in: nothing changes). */
static void sheet(int mode, int x, int y, int w, int h) {
    const f32b z = sheet_z ? sheet_z : f32b_int(2);
    int k;
    for(k = w ? 0 : 1; k < 2; k++) {
        TA_ModVolParam m;
        TA_ModVol v;
        memset(&m, 0, sizeof(m));
        m.pcw.ParaType = ParamType_Polygon_or_Modifier_Volume;
        m.pcw.ListType = sheet_list;
        m.isp.modvol.VolumeMode = k ? mode : VolumeMode_Normal;
        m.isp.modvol.CullMode = CullMode_None;
        ta_send(&m, sizeof(m));
        memset(&v, 0, sizeof(v));
        v.pcw = pcw_vertex(1);
        if(!w) {
            v.x0 = f32b_int(0);  v.y0 = f32b_int(0);  v.z0 = z;
            v.x1 = f32b_int(64); v.y1 = f32b_int(0);  v.z1 = z;
            v.x2 = f32b_int(0);  v.y2 = f32b_int(64); v.z2 = z;
        } else {
            v.x0 = f32b_int(x);              v.y0 = f32b_int(y);              v.z0 = z;
            v.x1 = f32b_int(x + w);          v.y1 = f32b_int(k ? y + h : y);  v.z1 = z;
            v.x2 = f32b_int(k ? x : x + w);  v.y2 = f32b_int(y + h);          v.z2 = z;
        }
        ta_send(&v, sizeof(v));
    }
}

/* spantex3: one scene of spantex / spantex2 (64 tiles): a 565 triangle T over each tile, a sprite U of 32 x K in
   format uf over lines 0 .. K - 1 (K 0: none), and 15 one-pixel sheets over lines 20 .. 20 + L - 1. */
static void spantex_scene(int uf, int K, int L) {
    const format_t *fm = &formats[3];
    const f32b z = F32B_ONE;
    int t, n;
    tiles_region(64);
    region_addr = MANY_TILES;
    ta_list_begin(ListType_Opaque);
    for(t = 0; t < 64; t++) {
        const int x0 = (t / SETUP_TILES_Y) * 32, y0 = (t % SETUP_TILES_Y) * 32;
        static const int cx[3] = { 0, 64, 0 }, cy[3] = { 0, 0, 64 };
        PCW pcw; ISP_TSP isp; TSP tsp; TCW tcw;
        header(fm, DepthMode_Always, &pcw, &isp, &tsp, &tcw);
        pcw.ParaType = ParamType_Polygon_or_Modifier_Volume;
        pcw.Group_En = 1;
        pcw.Strip_Len = 1;
        ta_polygon(pcw, isp, tsp, tcw);
        for(n = 0; n < 3; n++) {
            const int vx = x0 + cx[n], vy = y0 + cy[n];
            ta_vertex3(f32b_int(vx), f32b_int(vy), z, f32b_scaled(vx, -8), f32b_scaled(vy, -8), 0xffc0c0c0u, 0x00202020u, n == 2);
        }
        if(K)
            rect(&formats[uf], 1, DepthMode_Always, x0, y0, 32, K, z, 0, 0);
    }
    ta_list_begin(ListType_Opaque_Modifier_Volume);
    for(t = 0; t < 64; t++) {
        const int x0 = (t / SETUP_TILES_Y) * 32, y0 = (t % SETUP_TILES_Y) * 32;
        if(L)
            for(n = 0; n < 15; n++)
                sheet(VolumeMode_Inside_Last, x0 + 2 * n + 1, y0 + 20, 1, L);
    }
}

#if defined(TM_ORDER) && !defined(_arch_dreamcast)
/* TM_EMIT: the palette clock's render; the simulator writes palette entry 0 while it runs (polly2-rtl P2_TIMED_WRITES)
   and fills in "writes w counts c" */
static void order_go(const char *what, int k, int ntiles) {
    uint32_t line[32];
    int x, y, n;
    prepare();
    pvrio_reg(REGION_BASE_addr, region_addr);
    pvrio_reg(0x1000, 0xff000000u);         /* PALETTE_RAM[0] */
    printf("O %s %d %d\n", what, k, ntiles);
    go();
    for(n = 0; n < ntiles; n++) {
        const int tx = n / SETUP_TILES_Y, ty = n % SETUP_TILES_Y;
        for(y = 0; y < 32; y++) {
            pvrio_read32(SETUP_FB + (uint32_t)(((ty * 32 + y) * 640 + tx * 32) * 4), 32, line);
            printf("R %d %d", n, y);
            for(x = 0; x < 32; x++)
                printf(" %lx", (unsigned long)(line[x] & order_mask));
            printf("\n");
        }
    }
    pvr_frame_begin();
}
#elif defined(TM_ORDER)
/* The palette clock. Every pixel of the scene is an 8 bpp palette texel of index 0, decal, point sampled, and
   palette entry 0 (ARGB8888) is rewritten with a counter while the render runs. A pixel's colour is the
   counter when the TSP looked the entry up: when it was shaded. Lines "O what k tiles writes w counts c" (w
   writes in c 5 ns counts, STARTRENDER to the TSP's bit), then "R tile y" and the tile's 32 pixels of line y. */
static void order_go(const char *what, int k, int ntiles) {
    volatile uint32_t *status = (volatile uint32_t *)0xa05f6900;
    volatile uint32_t *start = (volatile uint32_t *)(0xa05f8000 + STARTRENDER_addr);
    volatile uint32_t *pal = (volatile uint32_t *)0xa05f9000;
    const volatile uint32_t *fb = (const volatile uint32_t *)(0xa5000000 + SETUP_FB);
    uint32_t v = 1, t;
    uint64_t t0;
    int old, x, y, n;

    prepare();
    pvrio_reg(REGION_BASE_addr, region_addr);
    old = irq_disable();
    pal[0] = 0xff000000u;
    *status = 7;
    t0 = perf_cntr_count(PRFC0);
    *start = 0xffffffff;
    while(!(*status & 4) && v < 0xff0000u) {
        pal[0] = 0xff000000u | v; v++; pal[0] = 0xff000000u | v; v++;
        pal[0] = 0xff000000u | v; v++; pal[0] = 0xff000000u | v; v++;
        pal[0] = 0xff000000u | v; v++; pal[0] = 0xff000000u | v; v++;
        pal[0] = 0xff000000u | v; v++; pal[0] = 0xff000000u | v; v++;
    }
    t = (uint32_t)(perf_cntr_count(PRFC0) - t0);
    for(n = 0; n < 400 && !(*status & 1); n++) ;
    *status = 7;
    irq_restore(old);
    printf("O %s %d %d writes %lu counts %lu\n", what, k, ntiles, (unsigned long)v, (unsigned long)t);
    for(n = 0; n < ntiles; n++) {
        const int tx = n / SETUP_TILES_Y, ty = n % SETUP_TILES_Y;
        for(y = 0; y < 32; y++) {
            printf("R %d %d", n, y);
            for(x = 0; x < 32; x++)
                printf(" %lx", (unsigned long)(fb[(ty * 32 + y) * 640 + tx * 32 + x] & order_mask));
            printf("\n");
        }
    }
    pvr_frame_begin();
}
#endif

#if defined(TM_D19) || defined(TM_D20) || defined(TM_D20B)
#ifndef D19_F6_REPS
#define D19_F6_REPS 4                   /* renders of each family 6 scene, sort off (review 3, P2: the repeat spread) */
#endif
/* D19's readers of the kept offset colour (refsw3 PixelFlush_tsp offsKept), a sprite over (x, y, w, h): fog 0, a bump
   map WITHOUT the offset bit over texels 0 (R 0, S 0), lit by the kept colour: with K2 = K3 = 0 (the setters' offset
   colours are alpha only) its intensity, written as the pixel's alpha (8888), is K1, the kept alpha itself
   (pvr-tests/offspersist, bumpfn); fog 1, an untextured sprite with the offset bit and vertex fog, black, FOG_COL_VERT
   0xff: blue = 255 a >> 8 of the kept alpha a (refsw3's rule, not measured on a console). Its own offset colour
   0xff000000 (a reader that read its own would show 255). */
static void d19_reader(int fog, int x, int y, int w, int h) {
    static const format_t bump = { "bump map decal", OP, 1, 0, 0, PixelFmt_BumpMap, 0, 0, 0, P0, 1, 0 };
    static const format_t unt_ofs = { "untextured offset", OP, 0, 0, 1, 0, 0, 0, 0, P0, 1, 0 };
    const uint32_t so = sprite_offs;
    sprite_offs = 0xff000000u;
    if(fog) {
        fog_vtx_any = 1; sprite_base = 0xff000000u;
        rect(&unt_ofs, 1, DepthMode_Always, x, y, w, h, F32B_ONE, 1, 0);
        fog_vtx_any = 0; sprite_base = 0;
    } else {
        alpha_on = 1;
        rect(&bump, 1, DepthMode_Always, x, y, w, h, F32B_ONE, 1, 0);
        alpha_on = 0;
    }
    sprite_offs = so;
}
#endif

#ifdef TM_D20B
/* D20B: one triangle (nv 3) or a quad strip of two (nv 4) in format f (565 Gouraud with the offset bit, formats[5],
   or a bump map with the offset bit), vertex k at (vx[k], vy[k]) with the offset colour ofs[k]; own: untextured flat
   in the colour of its own of primitive n (each triangle's last vertex carries it, d20b.py --check) */
static void d20b_strip(const format_t *f, int nv, const int *vx, const int *vy, const uint32_t *ofs, int n, int own) {
    static const format_t unt_flat = { "untextured", OP, 0, 0, 0, 0, 0, 0, 0, P0, 1, 0 };
    PCW pcw; ISP_TSP isp; TSP tsp; TCW tcw;
    int k;
    header(own ? &unt_flat : f, DepthMode_Always, &pcw, &isp, &tsp, &tcw);
    pcw.ParaType = ParamType_Polygon_or_Modifier_Volume;
    pcw.Group_En = 1;
    pcw.Strip_Len = 1;
    ta_polygon(pcw, isp, tsp, tcw);
    for(k = 0; k < nv; k++) {
        if(own)
            ta_vertex0(f32b_int(vx[k]), f32b_int(vy[k]), F32B_ONE, own_colour(2 * n + (k == nv - 1)), k == nv - 1);
        else
            ta_vertex3(f32b_int(vx[k]), f32b_int(vy[k]), F32B_ONE, f32b_scaled(vx[k], -8), f32b_scaled(vy[k], -8),
                       0xffffffffu, ofs[k], k == nv - 1);
    }
}
#endif

static void run_all(void) {
    static const int tsp_layouts[10] = { 0, 2, 14, 5, 10, 4, 3, 12, 1, 8 };
    static const int ks[14] = { 0, 1, 2, 3, 4, 6, 8, 12, 14, 16, 20, 24, 28, 32 };
    static const int pads[5] = { 0, 1, 2, 3, 5 };
    static const int blend_sizes[6][2] = { { 32, 32 }, { 32, 16 }, { 16, 16 }, { 8, 8 }, { 32, 1 }, { 1, 1 } };
    static const int heights[11] = { 1, 2, 4, 8, 12, 16, 17, 20, 24, 28, 32 };
    static const int places[10][2] = { { 0, 0 }, { 0, 8 }, { 0, 12 }, { 0, 16 }, { 0, 24 }, { 24, 0 }, { 24, 8 }, { 24, 12 }, { 24, 16 }, { 24, 24 } };
    static const int counts[2] = { 64, 256 };
    const f32b front = F32B_ONE;
    int f, L, i, k, n, p, v, c, s;

    /* The display reads the framebuffer once a scan line, and the core waits while it does: with the display on,
       times jitter in steps of about 600 counts (3 microseconds). So the display is off while this runs. */
    const uint32_t fb_r = TM_REG_RD(FB_R_CTRL_addr);
    TM_REG_WR(FB_R_CTRL_addr, fb_r & ~1u);
    printf("T display %lx off\n", (unsigned long)fb_r);
    for(f = 0; f < NUM_FORMATS; f++) printf("F %d %s\n", f, formats[f].name);
    for(L = 0; L < NUM_LAYOUTS; L++) printf("L %d %s\n", L, layout_names[L]);

#ifdef TM_SPAN2
    /* ---- T7 (TM_SPAN2, 2026-12-10): the setup unit's structure (polly2-rtl docs/PLAN.md D16 (b)).
       planes v list d L twin*2+pass: the TSP's time for 1024 one-pixel triangles (layout 5: quads of 1x1, one seen
       triangle each; layout 8: sprites of 1x1) against their twin behind the background, so per seen triangle
       (difference + B) / 1024. v: the variant (t7v below: the setup's planes changed one thing at a time: shading
       instruction (decal drops the base colour from the pixel), offset colour, bump, mipmaps, 16-bit UV,
       SupSample, vertex fog, the clock's own palette format); list 0 opaque, 2 translucent, 4 punch through;
       d DCalcCtrl. pvr-tests/timemeas/span2.py makes the tables. */
    {
        static const struct { const char *name; int fmt, shad, offs, uv16, sup, fogv; } t7v[] = {
            { "untextured gouraud",               1, -1, -1, 0, 0, 0 },
            { "565 gouraud modulate",             3, -1, -1, 0, 0, 0 },
            { "565 gouraud decal",                3, ShadInstr_Decal, -1, 0, 0, 0 },
            { "565 gouraud decal alpha",          3, ShadInstr_DecalAlpha, -1, 0, 0, 0 },
            { "565 gouraud modulate alpha",       3, ShadInstr_ModulateAlpha, -1, 0, 0, 0 },
            { "565 gouraud offset modulate",      5, -1, -1, 0, 0, 0 },
            { "565 gouraud offset decal",         5, ShadInstr_Decal, -1, 0, 0, 0 },
            { "565 gouraud offset, vertex fog",   5, -1, -1, 0, 0, 1 },
            { "bump gouraud offset",             14, -1, -1, 0, 0, 0 },
            { "565 gouraud mipmapped bilinear",   8, -1, -1, 0, 0, 0 },
            { "565 gouraud offset mipmapped",    48, -1, -1, 0, 0, 0 },
            { "565 gouraud 16-bit UV",            3, -1, -1, 1, 0, 0 },
            { "565 gouraud offset 16-bit UV",     5, -1, -1, 1, 0, 0 },
            { "565 gouraud SupSample",            3, -1, -1, 0, 1, 0 },
            { "palette 8 bpp gouraud decal",     16, ShadInstr_Decal, -1, 0, 0, 0 },
            { "565 gouraud offset 0",             5, -1,  0, 0, 0, 0 },
        };
        static const int nv = (int)(sizeof(t7v) / sizeof(t7v[0]));
        static const int sprv[5] = { 0, 1, 2, 5, 9 };          /* the variants sent as sprites too */
        static const int lists[3] = { ListType_Opaque, ListType_Translucent, ListType_Punch_Through };
        format_t fm;
        int pass, vi, li, d, tw, sp;
        for(vi = 0; vi < nv; vi++) printf("V %d %s\n", vi, t7v[vi].name);
        for(pass = 0; pass < 2; pass++)
            for(sp = 0; sp < 2; sp++)
                for(vi = 0; vi < nv; vi++) {
                    if(sp && vi != sprv[0] && vi != sprv[1] && vi != sprv[2] && vi != sprv[3] && vi != sprv[4]) continue;
                    for(li = 0; li < 3; li++)
                        for(d = 0; d < 2; d++)
                            for(tw = 0; tw < 2; tw++) {
                                fm = formats[t7v[vi].fmt];
                                fm.list = lists[li];
                                cur = &fm; cur_own = 0;
                                shad_over = t7v[vi].shad; offs_mode = t7v[vi].offs; uv16_on = t7v[vi].uv16;
                                sup_on = t7v[vi].sup; fog_vtx = t7v[vi].fogv; dcalc_ctrl = d;
                                vis = tw ? DepthMode_Greater : DepthMode_Always; bg_depth = tw ? f32b_int(2) : 0;
                                begin(lists[li]);
                                layout(sp ? 8 : 5);
                                measure("planes", vi, lists[li], d, (sp ? 8 : 5) * 100 + tw * 2 + pass);
                            }
                }
        shad_over = -1; offs_mode = -1; uv16_on = 0; sup_on = 0; fog_vtx = 0; dcalc_ctrl = 0;
        vis = DepthMode_Always; bg_depth = 0; cur = &formats[0];

        /* share2 p i v L pass: share (below) with the pacing triangle in format p (0 untextured flat, 2 565 flat, 4 565
           flat offset) and the injected sprites in variant i of t7v (i + 100: with DCalcCtrl 1; the pacing triangle
           keeps 0). 64 tiles, a pacing triangle over each with the shadow bit, cheap shadow; on lines 0 .. L - 1:
           v 1: 16 one-pixel sheets at columns 1, 3, .. 31 (32 runs a line, all of the triangle; i 0);
           v 2: 15 sheets (columns 1 .. 29) and a sprite of 1x1 at column 31 on each line (a setup a line);
           v 5: 15 sheets and one sprite of 1 x L at column 31 (the triangle changes of v 2, one setup a tile).
           A line of v 2 less one of v 1 is what a setup takes out of a line paced by run starts. */
        {
            const uint32_t fbw = TM_REG_RD(FB_W_CTRL_addr);
            static const int pf[3] = { 0, 2, 4 }, iv[7] = { 0, 1, 2, 5, 8, 9, 10 }, sL[4] = { 8, 16, 24, 32 };
            int pi, ii, vv, lj, t, y, n, idc;
            TM_REG_WR(FB_W_CTRL_addr, (fbw & ~15u) | 1u);
            shadow_bit = 1; shad_scale = 0x180;
            for(pass = 0; pass < 2; pass++)
                for(pi = 0; pi < 3; pi++)
                    for(ii = 0; ii < 7; ii++)
                        for(idc = 0; idc < 2; idc++)
                            for(vv = 1; vv <= 5; vv++) {
                                if(vv == 3 || vv == 4) continue;
                                if(vv == 1 && (ii || idc)) continue;
                                for(lj = 0; lj < 4; lj++) {
                                    const format_t *pm = &formats[pf[pi]];
                                    const int L = sL[lj], v = iv[ii];
                                    fm = formats[t7v[v].fmt];
                                    tiles_region(64);
                                    region_addr = MANY_TILES;
                                    ta_list_begin(ListType_Opaque);
                                    for(t = 0; t < 64; t++) {
                                        const int x0 = (t / SETUP_TILES_Y) * 32, y0 = (t % SETUP_TILES_Y) * 32;
                                        static const int cx[3] = { 0, 64, 0 }, cy[3] = { 0, 0, 64 };
                                        PCW pcw; ISP_TSP isp; TSP tsp; TCW tcw;
                                        dcalc_ctrl = 0;
                                        header(pm, DepthMode_Always, &pcw, &isp, &tsp, &tcw);
                                        pcw.ParaType = ParamType_Polygon_or_Modifier_Volume;
                                        pcw.Group_En = 1;
                                        pcw.Strip_Len = 1;
                                        ta_polygon(pcw, isp, tsp, tcw);
                                        for(n = 0; n < 3; n++) {
                                            const int vx = x0 + cx[n], vy = y0 + cy[n];
                                            if(pm->textured)
                                                ta_vertex3(f32b_int(vx), f32b_int(vy), front, f32b_scaled(vx, -8), f32b_scaled(vy, -8),
                                                           0xffc0c0c0u, 0x00202020u * (uint32_t)(n + 1), n == 2);
                                            else
                                                ta_vertex0(f32b_int(vx), f32b_int(vy), front, 0xffc0c0c0u, n == 2);
                                        }
                                        shad_over = t7v[v].shad; offs_mode = t7v[v].offs; dcalc_ctrl = idc;
                                        if(vv == 2)
                                            for(y = 0; y < L; y++)
                                                rect(&fm, 1, DepthMode_Always, x0 + 31, y0 + y, 1, 1, front, 0, 0);
                                        if(vv == 5)
                                            rect(&fm, 1, DepthMode_Always, x0 + 31, y0, 1, L, front, 0, 0);
                                        shad_over = -1; offs_mode = -1; dcalc_ctrl = 0;
                                    }
                                    ta_list_begin(ListType_Opaque_Modifier_Volume);
                                    for(t = 0; t < 64; t++) {
                                        const int x0 = (t / SETUP_TILES_Y) * 32, y0 = (t % SETUP_TILES_Y) * 32;
                                        for(n = 0; n < (vv == 1 ? 16 : 15); n++)
                                            sheet(VolumeMode_Inside_Last, x0 + 2 * n + 1, y0, 1, L);
                                    }
                                    measure("share2", pf[pi], v + 100 * idc, vv, L * 10 + pass);
                                }
                            }
            shadow_bit = 0; shad_scale = 1;
            TM_REG_WR(FB_W_CTRL_addr, fbw);
            region_addr = ONE_TILE;
        }
    }
    TM_REG_WR(FB_R_CTRL_addr, fb_r);
    printf("T end\n");
    return;
#endif

#ifdef TM_T7B
    /* ---- T7b (TM_T7B, 2026-12-10): where the opaque per-class setup cost lives (polly2-rtl docs/PLAN.md D17 (b)).
       planes2 v list d code, code = cfg * 1000 + layout * 100 + twin * 2 + pass: T7's planes (1024 one-pixel quads,
       layout 5, or sprites, layout 8, against their twin) with cfg 0: SPAN_SORT_CFG 0x101 (as T7), 1: 0x10101 (the
       TSP cache bypassed; never 0x100 / 0x10001: they hang), 2: 0x101 with every polygon's CacheBypass bit set.
       trk v mode (d + 10 K) code, code = sprite * 10000 + (n == 1024) * 1000 + twin * 2 + pass: n one-pixel quads
       or sprites (lines first, so n 256 is lines 0-7), each followed by K untextured quads at its pixel that never
       pass (compare NEVER: the ISP's work, 34 clocks a quad, no TSP work), in the scene and in its twin alike; mode
       0 opaque, 1 translucent pre-sorted (the entry's bit 1), 2 translucent sorted per pixel (bit 0; K 0 only).
       If the ISP and the TSP overlap per primitive, the quads after a seen one hide part of its TSP time and the
       difference to the twin falls with K; if one waits for the other, it does not. With mode 2 the ISP's pass
       is done before the TSP starts: the translucent TSP's time alone. v: 0 untextured gouraud, 1 565 gouraud
       modulate, 2 565 gouraud offset, 3 bump, 4 565 mipmapped bilinear (formats 1, 3, 5, 14, 8). "E" lines: the
       error interrupts (SB_ISTERR bits) seen during the scene before (ISP out of cache when sorted per pixel). */
    {
        static const int t7f[5] = { 1, 3, 5, 14, 8 };
        static const char *t7n[5] = { "untextured gouraud", "565 gouraud modulate", "565 gouraud offset", "bump gouraud offset",
                                      "565 gouraud mipmapped bilinear" };
        static const int lists[3] = { ListType_Opaque, ListType_Translucent, ListType_Punch_Through };
        static const int ks[4] = { 0, 1, 2, 4 };
        format_t fm, fl;
        int pass, cfg, sp, vi, li, d, tw, mode, ki, ni, i, kk;
        for(vi = 0; vi < 5; vi++) printf("V %d %s\n", vi, t7n[vi]);
        for(pass = 0; pass < 2; pass++)
            for(cfg = 0; cfg < 3; cfg++) {
                TM_REG_WR(SPAN_SORT_CFG_addr, cfg == 1 ? 0x10101u : 0x101u);
                for(sp = 0; sp < 2; sp++)
                    for(vi = 0; vi < 5; vi++) {
                        if(sp && vi > 2) continue;
                        for(li = 0; li < 3; li++)
                            for(d = 0; d < 2; d++)
                                for(tw = 0; tw < 2; tw++) {
                                    fm = formats[t7f[vi]];
                                    fm.list = lists[li];
                                    cur = &fm; cur_own = 0; dcalc_ctrl = d; cbp_on = cfg == 2;
                                    vis = tw ? DepthMode_Greater : DepthMode_Always; bg_depth = tw ? f32b_int(2) : 0;
                                    begin(lists[li]);
                                    layout(sp ? 8 : 5);
                                    cbp_on = 0;
                                    measure("planes2", vi, lists[li], d, cfg * 1000 + (sp ? 8 : 5) * 100 + tw * 2 + pass);
                                }
                    }
            }
        TM_REG_WR(SPAN_SORT_CFG_addr, 0x101u);
        for(pass = 0; pass < 2; pass++)
            for(mode = 0; mode < 3; mode++)
                for(sp = 0; sp < 2; sp++)
                    for(vi = 0; vi < 3; vi++)
                        for(d = 0; d < 2; d++)
                            for(ni = 0; ni < 2; ni++)
                                for(ki = 0; ki < 4; ki++) {
                                    const int n = ni ? 1024 : 256, K = ks[ki];
                                    if(K && (mode == 2 || !ni)) continue;
                                    for(tw = 0; tw < 2; tw++) {
                                        const int list = mode ? ListType_Translucent : ListType_Opaque;
                                        fm = formats[t7f[vi]];
                                        fm.list = list;
                                        fl = formats[0];
                                        fl.list = list;
                                        presort = mode == 0 ? -1 : mode == 1;
                                        one_tile_region(1);
                                        region_addr = ONE_VAR;
                                        cur = &fm; cur_own = 0; dcalc_ctrl = d;
                                        vis = tw ? DepthMode_Greater : DepthMode_Always; bg_depth = tw ? f32b_int(2) : 0;
                                        begin(list);
                                        for(i = 0; i < n; i++) {
                                            rect(cur, sp, vis, i & 31, i >> 5, 1, 1, F32B_ONE, i, 0);
                                            for(kk = 0; kk < K; kk++)
                                                rect(&fl, 0, DepthMode_Never, i & 31, i >> 5, 1, 1, F32B_ONE, 0, 0);
                                        }
                                        measure("trk", vi, mode, d + 10 * K, sp * 10000 + ni * 1000 + tw * 2 + pass);
#ifdef _arch_dreamcast
                                        if(pvrio_seen_errors) {
                                            printf("E %08lx\n", (unsigned long)pvrio_seen_errors);
                                            pvrio_seen_errors = 0;
                                        }
#endif
                                    }
                                }
        presort = -1; one_tile_region(0); region_addr = ONE_TILE;
        dcalc_ctrl = 0; vis = DepthMode_Always; bg_depth = 0; cur = &formats[0];
    }
    TM_REG_WR(FB_R_CTRL_addr, fb_r);
    printf("T end\n");
    return;
#endif

#ifdef TM_D19
    /* ---- D19 (TM_D19, 2026-12-11): the console probe of polly2-rtl docs/PLAN.md D19 (c), before MT4 is taken up again:
       where the look-ahead's ~11 primitives are held, the store's replacement among unpinned entries and the issue rule
       (overtaking), the sprite table's and the dcalcs bursts' dependence on run start, and pixels that depend on the
       order through the kept offset colour (offsKept) and the stuck alpha (tspAlphaStuck). SPAN_SORT_CFG is written by
       the program, 0x101, 0x10101 or 0 only (0x100 / 0x10001 hang). pvr-tests/timemeas/d19.py reads the log. */
    {
        const uint32_t fbw = TM_REG_RD(FB_W_CTRL_addr);
        int ci, k;
#if !defined(TM_D19_PART) || TM_D19_PART == 1
        static const uint32_t cfgs[3] = { 0x101u, 0x10101u, 0x0u };
        int t;
        /* d19a cfg (10 b + u) N d: ahead2 (the first 64 tiles, 16 bit framebuffer; table 23's 11.2) with a block over
           lines 16-23 of each tile, then N untextured sprites of one pixel that need their setups at once, DCalcCtrl d
           on those only: (N - added / 5) were set up ahead. cfg 0 0x101, 1 0x10101 (the TSP cache bypassed), 2 0
           (sort off; b 0 u 0 only). b, the block: 0 one 565 sprite 32x8, texels 8 apart (as ahead2 a 1); 1 the same as
           4 sprites 8x8 and 2 as 8 sprites 4x8 (B primitives in use on line 23, the same pixels); 3 one untextured
           sprite 32x8 cut into 31 runs a line by 15 cheap-shadow sheets (paced by run starts, about as long). u, the
           burst: 0 at x 0 .. N - 1 of line 24 (as ahead2); 1 at the even x of lines 24 and 25 (a background run
           between two; the first 16 on line 24, the rest on line 25); 2 N / 2 at x 0 .. on line 24 and N / 2 on line
           25; 3 the hand-over to the next tile: the block over lines 24-31 and the burst at x 0 .. N - 1 of line 0, so
           that tile t's block is followed by tile t + 1's burst (b 0 and 3; with cfg 2 b 0 too; tile 0's burst has no
           block before it); 4 N sprites of 1x2 at x 0 .. N - 1 of lines 24-25 (each on two lines; b 0 only); 6 (review 2,
           P4: a second multi-line burst whose store knee is at N 32, not 16) N / 2 sprites of 1x2 at x 0 .. on lines
           24-25 and N / 2 at x 0 .. on lines 26-27 (b 0 only). u 5 is not sent. */
        {
            static const int Ns[9] = { 8, 10, 12, 14, 16, 20, 24, 28, 32 };
            int b, u, ni, p, n;
            TM_REG_WR(FB_W_CTRL_addr, (fbw & ~15u) | 1u);
            for(ci = 0; ci < 3; ci++) {
                TM_REG_WR(SPAN_SORT_CFG_addr, cfgs[ci]);
                for(b = 0; b < 4; b++)
                    for(u = 0; u < 7; u++)
                        for(ni = 0; ni < 9; ni++)
                            for(p = 0; p < 2; p++) {
                                const int nn = Ns[ni];
                                if(ci == 2 && (b || u == 1 || u == 2)) continue;
                                if(u == 3 && b && b != 3) continue;
                                if(u == 5 || (u >= 4 && b)) continue;
                                tiles_region(64);
                                region_addr = MANY_TILES;
                                ta_list_begin(ListType_Opaque);
                                for(t = 0; t < 64; t++) {
                                    const int x0 = (t / SETUP_TILES_Y) * 32, y0 = (t % SETUP_TILES_Y) * 32;
                                    const int nb = b == 1 ? 4 : b == 2 ? 8 : 1, yb = u == 3 ? 24 : 16;
                                    dcalc_ctrl = 0;
                                    shadow_bit = b == 3;
                                    for(n = 0; n < nb; n++)
                                        rect(&formats[b == 3 ? 0 : 23], 1, DepthMode_Always, x0 + n * (32 / nb), y0 + yb, 32 / nb, 8, front, n, 0);
                                    shadow_bit = 0;
                                    dcalc_ctrl = p;
                                    for(k = 0; k < nn; k++) {
                                        const int bx = u == 1 ? 2 * (k & 15) : (u == 2 || u == 6) && k >= nn / 2 ? k - nn / 2 : k;
                                        const int by = u == 3 ? 0 : u == 1 ? 24 + k / 16 : u == 2 && k >= nn / 2 ? 25 :
                                                       u == 6 && k >= nn / 2 ? 26 : 24;
                                        rect(&formats[0], 1, DepthMode_Always, x0 + bx, y0 + by, 1, u >= 4 ? 2 : 1, front, k + 1, 0);
                                    }
                                    dcalc_ctrl = 0;
                                }
                                if(b == 3) {
                                    ta_list_begin(ListType_Opaque_Modifier_Volume);
                                    for(t = 0; t < 64; t++) {
                                        const int x0 = (t / SETUP_TILES_Y) * 32, y0 = (t % SETUP_TILES_Y) * 32;
                                        for(n = 0; n < 15; n++)
                                            sheet(VolumeMode_Inside_Last, x0 + 2 * n + 1, y0 + (u == 3 ? 24 : 16), 1, 8);
                                    }
                                }
                                shad_scale = b == 3 ? 0x180 : 1;
                                measure("d19a", ci, 10 * b + u, nn, p);
                                shad_scale = 1;
                            }
            }
            TM_REG_WR(FB_W_CTRL_addr, fbw);
            region_addr = ONE_TILE;
        }
        /* d19s m f (100 w + h) (10 d + twin): the sprite table / dcalcs cells (tables 7 and 21: one tile covered by
           sprites of w x h, untextured f 0 or 565 f 2, DCalcCtrl d, against the twin behind the background) under m 0
           0x101 (as tables 7 / 21), 1 0x10101, 2 0 (sort off), 3 0x101 with the tile cut by 8 cheap-shadow sheets of
           1x32 at x 1, 5, .. 29 (the sprites and the background with the shadow bit: runs split, the setups the same). */
        {
            static const int sh[6][2] = { { 1, 1 }, { 1, 4 }, { 4, 4 }, { 2, 8 }, { 4, 8 }, { 1, 8 } };
            static const int sf[2] = { 0, 2 };
            int m, i, p, c, j;
            for(m = 0; m < 4; m++) {
                TM_REG_WR(SPAN_SORT_CFG_addr, cfgs[m == 3 ? 0 : m]);
                for(i = 0; i < 2; i++)
                    for(k = 0; k < 6; k++)
                        for(p = 0; p < 2; p++)
                            for(c = 0; c < 2; c++) {
                                dcalc_ctrl = p;
                                vis = c ? DepthMode_Greater : DepthMode_Always; bg_depth = c ? f32b_int(2) : 0;
                                cur = &formats[sf[i]]; cur_own = 0;
                                shadow_bit = bg_shadow = m == 3;
                                begin(ListType_Opaque);
                                tiles(1, sh[k][0], sh[k][1]);
                                shadow_bit = 0;
                                if(m == 3) {
                                    sheet_z = f32b_int(3);
                                    ta_list_begin(ListType_Opaque_Modifier_Volume);
                                    for(j = 0; j < 8; j++)
                                        sheet(VolumeMode_Inside_Last, 4 * j + 1, 0, 1, 32);
                                    sheet_z = 0;
                                }
                                shad_scale = m == 3 ? 0x180 : 1;
                                measure("d19s", m, sf[i], sh[k][0] * 100 + sh[k][1], 10 * p + c);
                                shad_scale = 1; bg_shadow = 0;
                            }
            }
            dcalc_ctrl = 0; vis = DepthMode_Always; bg_depth = 0; cur = &formats[0];
        }
#endif
#if !defined(TM_D19_PART) || TM_D19_PART == 2
        /* Palette clock scenes (order_go, as T6): "D id family a b c" then "O d19 id 1 ...", id = 1000 cfg + scene, cfg
           0 SPAN_SORT_CFG 0 (raster order), 1 0x101, 2 0x10101 (the TSP cache bypassed). One tile, 8 bpp palette decal
           sprites (the clock) unless said; all at one depth with compare ALWAYS (the one sent last is seen). H, W (hot)
           are sent first, then the new ones line by line:
           family 1 (pos, k, per), hot / cold with H and W elsewhere: pos 0 H x 0, k new x 1 .. k, W x k + 1 .. 31 (T6);
             1 H in the middle (x k / 2, new on both sides), W x k + 1 ..; 2 W x 0 .. 30 - k, new, H x 31; 3 H x 0, W
             x 1 .. 31 - k, the new ones last. per: H only on every per-th line (a new one in its place on the others).
           family 2 (h, k, 0): h hot columns x 0 .. h - 1, k new, W over the rest.
           family 3 (f, g, 0): survival. M a column at x 31, W x 7 .. 30, 7 new a line at x 0 .. 6; on lines f .. f + g - 1
             a new one over M at x 31 (8 new a line): M comes back on line f + g after 8 g + 7 setups.
           family 5 (v, k, 0), the store and a primitive's extent in lines (as family 1 pos 0 unless said): v 0 the new
             ones 1x2 sprites (lines y, y + 1 for even y: each used on two lines); v 1 the new ones 1x1 sprites whose
             bottom edge is at y + 1.25 (the bounding box reaches into line y + 1, the pixels do not); v 2 k columns 1x16
             at x 0 .. k - 1 on lines 0-15, k others there on lines 16-31, W over x k .. 31 (columns that end mid-tile);
             v 3 k columns 1x4 at x 0 .. k - 1 (a new set every 4 lines), W over x k .. 30, H at x 31: a control (at k 8 /
             12 the live entries fit and the look-ahead pins H and W: no hypothesis misses; review P2).
           family 6 (a = 1000 o + 100 hh + s, k, c), the replacement among unpinned entries (review P2): k new ones of
             1 x hh (multi-line: store entries under NA), s fillers of 1x1 a line (one-line: side buffer), H a hot column
             (on every c-th line; a 1x1 over it on the others), W the rest; o 3: along the line new ones, W, H, then the
             s fillers (17 or more fillers at a line's end hold the next line's look-ups back until H and W are issued, so
             both are unpinned when the next new ones need entries: LRU keeps them, FIFO evicts them, the oldest filled);
             o 4: the same with the new ones in two staggered sets (k / 2 starting on lines 0, hh, .., k / 2 on lines
             hh / 2, ..: entries filled and not yet hit, which SLRU evicts first); o 5 / 6 (review 2, P2) the ZERO
             CONTROLS of o 3 / 4: the same kinds of primitive with W and H FIRST on the line (W, H, new ones, fillers),
             so the next line's H and W are looked up (pinned) before its new ones need entries. Review 3: they are
             k-CALIBRATION SERIES, not zero controls: each probe structure (s, c, stagger) has W-H-first layouts of the
             same s, c and stagger at k 2, 4 (and 6) and at the probe's own k (its matched layout), which differ from
             the probe only in k or only in the order, so the reading's slope in
             k / 2 (1x2 first-uses a line) gives d, what a 1x2 first-use costs above T6's 48 (pinned only for 1x1), and
             d19.py table F fits d and each structure's bias jointly with every store hypothesis's own predictions of
             all of them (non-staggered series read 0 under every hypothesis; staggered s >= 17 ones do not). Each
             family 6 scene is rendered D19_F6_REPS times sort off (the repeat spread). d19.py scene() is the reference.
           family 4 (v, k, 0), pixels by the order (8888 framebuffer, the readback with the alpha): the setters are 8 bpp
             palette decal with an offset colour of alpha only, "fine" 32 (y & 7) + i + 2 (i the new one's place on
             line y) or "coarse" 8 y + 2; the reader W (d19_reader) shows the kept alpha. v 0 hot / cold (pos 0, H not
             a setter) fine, v 7 the same coarse; v 1 H a setter too (alpha 63), fine; v 2 calibration: on line y a
             setter at x 0 (8 y + 2) and a reader over x 1 .. 31; v 3 the stuck alpha: hot / cold k 8, H and W
             untextured with alpha 0x80 (UseAlpha), the last new one of line 16 SrcSelect = DstSelect, ONE, ZERO
             (tspAlphaStuck); v 4 the same without the stuck one; v 9 = v 3 with the stuck one UNTEXTURED (the
             trigger measured to work on a console; v 3's textured trigger never was: README, TODO C8); v 5 (fine), v 8 (coarse), v 6 (calibration) with the
             untextured vertex fog reader (blue = 255 a >> 8, refsw3's rule: a setter's alpha a >= 2 shows as a - 1,
             blue 0 = nothing kept). The bump map readers are twiddled and point sampled: bumphang (non-twiddled bilinear
             bump maps) cannot trigger.
           TM_D19_OWN (emission only): families 1, 2, 3 and 5 untextured in colours of their own (main.c own_colour of the
           primitive's place in the order sent), cfg 0 only: d19.py --check compares them with its geometry. */
        {
            static const format_t pal_fmt = { "palette 8 bpp decal", OP, 1, 0, 0, PixelFmt_Pal8, 0, 0, 0, P0, 1, 0 };
            static const format_t pal_ofs = { "palette 8 bpp decal offset", OP, 1, 0, 1, PixelFmt_Pal8, 0, 0, 0, P0, 1, 0 };
            static const format_t unt = { "untextured", OP, 0, 0, 0, 0, 0, 0, 0, P0, 1, 0 };
            static const short scn[][4] = {       /* family, a, b, c */
                { 1, 0, 8, 1 }, { 1, 0, 15, 1 }, { 1, 0, 24, 1 },
                { 1, 1, 8, 1 }, { 1, 1, 12, 1 }, { 1, 1, 15, 1 }, { 1, 1, 18, 1 }, { 1, 1, 24, 1 },
                { 1, 2, 8, 1 }, { 1, 2, 12, 1 }, { 1, 2, 15, 1 }, { 1, 2, 18, 1 }, { 1, 2, 24, 1 },
                { 1, 3, 8, 1 }, { 1, 3, 12, 1 }, { 1, 3, 15, 1 }, { 1, 3, 18, 1 }, { 1, 3, 24, 1 },
                { 1, 0, 8, 2 }, { 1, 0, 12, 2 }, { 1, 0, 15, 2 }, { 1, 0, 18, 2 }, { 1, 0, 24, 2 },
                { 1, 0, 8, 4 }, { 1, 0, 15, 4 }, { 1, 0, 24, 4 },
                { 2, 4, 8, 0 }, { 2, 4, 11, 0 }, { 2, 4, 12, 0 }, { 2, 4, 16, 0 }, { 2, 4, 20, 0 },
                { 2, 8, 4, 0 }, { 2, 8, 7, 0 }, { 2, 8, 8, 0 }, { 2, 8, 12, 0 }, { 2, 8, 16, 0 },
                { 3, 1, 0, 0 }, { 3, 1, 1, 0 }, { 3, 1, 2, 0 }, { 3, 1, 3, 0 }, { 3, 1, 4, 0 }, { 3, 1, 6, 0 },
                { 3, 4, 0, 0 }, { 3, 4, 1, 0 }, { 3, 4, 2, 0 }, { 3, 4, 3, 0 }, { 3, 4, 4, 0 }, { 3, 4, 6, 0 },
                { 3, 16, 0, 0 }, { 3, 16, 1, 0 }, { 3, 16, 2, 0 }, { 3, 16, 3, 0 }, { 3, 16, 4, 0 }, { 3, 16, 6, 0 },
                { 4, 0, 4, 0 }, { 4, 0, 8, 0 }, { 4, 0, 14, 0 }, { 4, 0, 20, 0 },
                { 4, 1, 4, 0 }, { 4, 1, 8, 0 }, { 4, 1, 14, 0 }, { 4, 1, 20, 0 },
                { 4, 2, 0, 0 }, { 4, 3, 8, 0 }, { 4, 4, 8, 0 }, { 4, 5, 8, 0 }, { 4, 6, 0, 0 },
                { 5, 0, 8, 0 }, { 5, 0, 12, 0 }, { 5, 0, 15, 0 }, { 5, 0, 18, 0 }, { 5, 0, 24, 0 },
                { 5, 1, 15, 0 }, { 5, 1, 24, 0 }, { 5, 2, 14, 0 }, { 5, 2, 15, 0 },
                { 4, 7, 4, 0 }, { 4, 7, 8, 0 }, { 4, 7, 14, 0 }, { 4, 7, 20, 0 }, { 4, 8, 8, 0 },
                { 5, 3, 8, 0 }, { 5, 3, 12, 0 },
                { 4, 9, 8, 0 },
                { 6, 3218, 8, 1 }, { 6, 4224, 6, 2 }, { 6, 4217, 12, 1 }, { 6, 4217, 12, 2 }, { 6, 3218, 12, 1 },
                { 6, 5218, 6, 1 }, { 6, 5224, 4, 2 }, { 6, 6216, 6, 1 }, { 6, 5217, 6, 2 },     /* their zero controls */
                /* review 3: the k-calibration series (W H first, the same s, c and stagger as their probes, only k
                   differs: a 1x2 first-use's clocks above 48) and two more probe structures (ids 93 .. 108) */
                { 6, 5218, 2, 1 }, { 6, 5218, 4, 1 }, { 6, 5217, 2, 2 }, { 6, 5217, 4, 2 },
                { 6, 3217, 8, 2 }, { 6, 3217, 12, 2 }, { 6, 6216, 2, 1 }, { 6, 6216, 4, 1 },
                { 6, 4216, 8, 1 }, { 6, 4216, 10, 1 }, { 6, 6224, 2, 2 }, { 6, 6224, 4, 2 },
                { 6, 6217, 2, 1 }, { 6, 6217, 4, 1 }, { 6, 6217, 2, 2 }, { 6, 6217, 4, 2 },
                /* the probes' matched layouts (W H first, the same k, s, c and stagger; ids 109 .. 117) */
                { 6, 5218, 8, 1 }, { 6, 5218, 12, 1 }, { 6, 5217, 8, 2 }, { 6, 5217, 12, 2 },
                { 6, 6216, 8, 1 }, { 6, 6216, 10, 1 }, { 6, 6224, 6, 2 }, { 6, 6217, 12, 1 }, { 6, 6217, 12, 2 },
                /* part 3 (2026-12-11, ids 118 .. 150, run sort off only: D19_CFG=0 D19_SI0=118): what part 2 found, a
                   multi-line primitive is re-used without a miss only when it reaches the tile's last line (1x2, 1x4 and
                   the 1x16 on lines 0-15 miss on every line; H, W, M and the 1x16 on lines 16-31 hit). Family 7 (a =
                   100 y0 + h, k): k columns 1 x h from line y0 at x 0 .. k - 1, W over x k .. 31 (all lines): which
                   extents are kept (ending on line 31 or not, start, height). Family 2 with h up to 28 hot full-height
                   columns (all reaching line 31: kept) and k 0 / 2 new ones a line: how many such live entries the store
                   keeps and which it evicts when there are more (a cyclic re-use: LRU and FIFO miss on every one) */
                { 7, 32, 12, 0 }, { 7, 31, 12, 0 }, { 7, 131, 12, 0 }, { 7, 30, 12, 0 }, { 7, 230, 12, 0 },
                { 7, 16, 12, 0 }, { 7, 1616, 12, 0 }, { 7, 816, 12, 0 }, { 7, 1615, 12, 0 }, { 7, 2408, 12, 0 },
                { 7, 2308, 12, 0 }, { 7, 2804, 12, 0 }, { 7, 1220, 12, 0 }, { 7, 24, 12, 0 }, { 7, 824, 12, 0 },
                { 2, 12, 0, 0 }, { 2, 14, 0, 0 }, { 2, 15, 0, 0 }, { 2, 16, 0, 0 }, { 2, 17, 0, 0 }, { 2, 18, 0, 0 },
                { 2, 20, 0, 0 }, { 2, 24, 0, 0 }, { 2, 28, 0, 0 },
                { 2, 12, 2, 0 }, { 2, 14, 2, 0 }, { 2, 15, 2, 0 }, { 2, 16, 2, 0 }, { 2, 17, 2, 0 }, { 2, 18, 2, 0 },
                { 2, 20, 2, 0 }, { 2, 24, 2, 0 }, { 2, 28, 2, 0 },
            };
            static uint8_t zeros[65536];
            const uint32_t tex_keep = tex, so_keep = sprite_offs;
            int si, y, rep, d19_n = 0, d19_own_on = 0;
#ifdef TM_D19_OWN
            const int ncfg = 1;
#else
            const int ncfg = 3;
#endif
#define D19R(fmt, x, y_, w, h) rect(d19_own_on ? &unt : (fmt), 1, DepthMode_Always, x, y_, w, h, front, d19_n++, d19_own_on)
            tex = pvr_tex_alloc(sizeof(zeros));
            pvr_tex_load(tex, zeros, sizeof(zeros));
            shad_decal = 1;
            bg_fmt = &pal_fmt;
            region_addr = ONE_TILE;
            TM_REG_WR(FOG_COL_VERT_addr, 0x000000ffu);
            /* D19_CFG (0 / 1 / 2) and D19_SI0 .. D19_SI1 (scene indices, inclusive): one slice of part 2 a console run
               (2026-12-11: run49 was stopped by a console restart; a stop now costs one slice). Unset: all of it. */
#ifndef D19_SI0
#define D19_SI0 0
#endif
#ifndef D19_SI1
#define D19_SI1 9999
#endif
            for(ci = 0; ci < ncfg; ci++) {
#ifdef D19_CFG
                if(ci != D19_CFG) continue;
#endif
                TM_REG_WR(SPAN_SORT_CFG_addr, ci == 2 ? 0x10101u : ci ? 0x101u : 0u);
                for(si = D19_SI0; si <= D19_SI1 && si < (int)(sizeof(scn) / sizeof(scn[0])); si++) {
                    const int fam = scn[si][0], a = scn[si][1], kk = scn[si][2], c = scn[si][3];
                    const int id = 1000 * ci + si;
                    const int coarse = fam == 4 && (a == 7 || a == 8);
#ifdef TM_D19_OWN
                    if(fam == 4) continue;
                    d19_own_on = 1;
#endif
                    /* review 3, P2: family 6 sort off is rendered D19_F6_REPS times (the same id; d19.py reads the median
                       and the repeat spread, median - min, of each scene) */
                    for(rep = 0; rep < (fam == 6 && ci == 0 && !d19_own_on ? D19_F6_REPS : 1); rep++) {
                    d19_n = 0;
                    printf("D %d %d %d %d %d\n", id, fam, a, kk, c);
                    ta_list_begin(ListType_Opaque);
                    sprite_offs = 0;
                    if(fam == 1) {                      /* a = pos, kk = k, c = per */
                        const int hx = a == 0 || a == 3 ? 0 : a == 1 ? kk / 2 : 31;
                        const int wx = a == 2 ? 0 : a == 3 ? 1 : kk + 1, ww = 31 - kk;
                        const int nx = a == 2 ? 31 - kk : a == 3 ? 32 - kk : a == 1 ? 0 : 1;
                        D19R(&pal_fmt, hx, 0, 1, 32);
                        D19R(&pal_fmt, wx, 0, ww, 32);
                        for(y = 0; y < 32; y++) {
                            for(k = 0; k < kk; k++)
                                D19R(&pal_fmt, nx + k + (a == 1 && k >= kk / 2), y, 1, 1);
                            if(y % c)                   /* a line without H: a new one in its place */
                                D19R(&pal_fmt, hx, y, 1, 1);
                        }
                    }
                    if(fam == 2) {                      /* a = h, kk = k */
                        for(k = 0; k < a; k++)
                            D19R(&pal_fmt, k, 0, 1, 32);
                        D19R(&pal_fmt, a + kk, 0, 32 - a - kk, 32);
                        for(y = 0; y < 32; y++)
                            for(k = 0; k < kk; k++)
                                D19R(&pal_fmt, a + k, y, 1, 1);
                    }
                    if(fam == 7) {                      /* a = 100 y0 + h, kk = k: columns 1 x h from line y0, W */
                        for(k = 0; k < kk; k++)
                            D19R(&pal_fmt, k, a / 100, 1, a % 100);
                        D19R(&pal_fmt, kk, 0, 32 - kk, 32);
                    }
                    if(fam == 3) {                      /* a = f, kk = g */
                        D19R(&pal_fmt, 31, 0, 1, 32);
                        D19R(&pal_fmt, 7, 0, 24, 32);
                        for(y = 0; y < 32; y++) {
                            for(k = 0; k < 7; k++)
                                D19R(&pal_fmt, k, y, 1, 1);
                            if(y >= a && y < a + kk)
                                D19R(&pal_fmt, 31, y, 1, 1);
                        }
                    }
                    if(fam == 5 && a <= 1) {            /* hot / cold, the new ones 1x2 (v 0) or reaching into the next line (v 1) */
                        D19R(&pal_fmt, 0, 0, 1, 32);
                        D19R(&pal_fmt, kk + 1, 0, 31 - kk, 32);
                        for(y = 0; y < 32; y += a == 0 ? 2 : 1) {
                            rect_dy4 = a == 1;
                            for(k = 0; k < kk; k++)
                                D19R(&pal_fmt, 1 + k, y, 1, a == 0 ? 2 : 1);
                            rect_dy4 = 0;
                        }
                    }
                    if(fam == 5 && a == 3) {            /* columns of 1x4 first on the line, W and H last */
                        D19R(&pal_fmt, 31, 0, 1, 32);
                        D19R(&pal_fmt, kk, 0, 31 - kk, 32);
                        for(y = 0; y < 32; y += 4)
                            for(k = 0; k < kk; k++)
                                D19R(&pal_fmt, k, y, 1, 4);
                    }
                    if(fam == 5 && a == 2) {            /* columns that end mid-tile */
                        for(k = 0; k < kk; k++)
                            D19R(&pal_fmt, k, 0, 1, 16);
                        for(k = 0; k < kk; k++)
                            D19R(&pal_fmt, k, 16, 1, 16);
                        D19R(&pal_fmt, kk, 0, 32 - kk, 32);
                    }
                    if(fam == 4 && (a <= 1 || a == 5 || a == 7 || a == 8)) {    /* hot / cold, setters and a reader */
                        if(a == 1) { sprite_offs = 63u << 24; rect(&pal_ofs, 1, DepthMode_Always, 0, 0, 1, 32, front, 0, 0); }
                        else rect(&pal_fmt, 1, DepthMode_Always, 0, 0, 1, 32, front, 0, 0);
                        d19_reader(a == 5 || a == 8, kk + 1, 0, 31 - kk, 32);
                        for(y = 0; y < 32; y++)
                            for(k = 0; k < kk; k++) {
                                sprite_offs = (uint32_t)(coarse ? 8 * y + 2 : 32 * (y & 7) + k + 2) << 24;
                                rect(&pal_ofs, 1, DepthMode_Always, 1 + k, y, 1, 1, front, 2, 0);
                            }
                    }
                    if(fam == 4 && (a == 2 || a == 6)) {    /* calibration */
                        for(y = 0; y < 32; y++) {
                            sprite_offs = (uint32_t)(8 * y + 2) << 24;
                            rect(&pal_ofs, 1, DepthMode_Always, 0, y, 1, 1, front, 0, 0);
                            d19_reader(a == 6, 1, y, 31, 1);
                        }
                    }
                    if(fam == 6) {                      /* a = 1000 o + 100 hh + s, kk = k, c = per (d19.py scene()) */
                        const int o = a / 1000, hh = (a / 100) % 10, s = a % 100, ww = 32 - 1 - s - kk;
                        /* o 3 / 4: new ones, W, H, fillers; o 5 / 6 (the controls): W, H, new ones, fillers */
                        const int ctl = o >= 5, stag = o == 4 || o == 6;
                        const int xw = ctl ? 0 : kk, xh = xw + ww, xn = ctl ? ww + 1 : 0, xf = kk + ww + 1;
                        D19R(&pal_fmt, xh, 0, 1, 32);
                        D19R(&pal_fmt, xw, 0, ww, 32);
                        for(y = 0; y < 32; y++) {
                            if(stag) {
                                for(k = 0; k < kk; k++) {
                                    const int y0 = k < kk / 2 ? 0 : hh / 2;
                                    if(y >= y0 && (y - y0) % hh == 0)
                                        D19R(&pal_fmt, xn + k, y, 1, 32 - y < hh ? 32 - y : hh);
                                    else if(y == 0 && y0)
                                        D19R(&pal_fmt, xn + k, 0, 1, y0);
                                }
                            } else if(y % hh == 0)
                                for(k = 0; k < kk; k++)
                                    D19R(&pal_fmt, xn + k, y, 1, 32 - y < hh ? 32 - y : hh);
                            for(k = 0; k < s; k++)
                                D19R(&pal_fmt, xf + k, y, 1, 1);
                            if(y % c)
                                D19R(&pal_fmt, xh, y, 1, 1);
                        }
                    }
                    if(fam == 4 && (a == 3 || a == 4 || a == 9)) {    /* the stuck alpha */
                        alpha_on = 1; sprite_base = 0x80404040u;
                        rect(&unt, 1, DepthMode_Always, 0, 0, 1, 32, front, 0, 0);
                        rect(&unt, 1, DepthMode_Always, kk + 1, 0, 31 - kk, 32, front, 1, 0);
                        alpha_on = 0; sprite_base = 0;
                        for(y = 0; y < 32; y++)
                            for(k = 0; k < kk; k++) {
                                stick_blend = (a == 3 || a == 9) && y == 16 && k == kk - 1;
                                rect(a == 9 && stick_blend ? &unt : &pal_fmt, 1, DepthMode_Always, 1 + k, y, 1, 1, front, 2, 0);
                                stick_blend = 0;
                            }
                    }
                    if(fam == 4) {                      /* the alpha read back: 8888 */
                        TM_REG_WR(FB_W_CTRL_addr, (fbw & ~7u) | 6u);
                        order_mask = 0xffffffffu;
                    }
                    order_go("d19", id, 1);
                    TM_REG_WR(FB_W_CTRL_addr, fbw);
                    order_mask = 0xffffffu;
                    }
                }
            }
#undef D19R
            (void)d19_n; (void)d19_own_on;
            TM_REG_WR(FOG_COL_VERT_addr, 0x007f7f7fu);
            sprite_offs = so_keep;
            shad_decal = 0;
            bg_fmt = NULL;
            tex = tex_keep;
        }
#endif
        TM_REG_WR(SPAN_SORT_CFG_addr, 0x101u);
    }
    TM_REG_WR(FB_R_CTRL_addr, fb_r);
    printf("T end\n");
    return;
#endif

#ifdef TM_D20
    /* ---- D20 (TM_D20, 2026-12-13): the console probe of polly2-rtl docs/PLAN.md D20 (1) (owner: «Probe kai meta
       refsw3»), before refsw3 takes K-OWN. D19 (c) family 4 found that a bump map drawn without the offset bit (the
       reader, d19_reader: its alpha in the 8888 readback is the kept alpha K1) shows, sort off and with 0x101, the offset
       colour of the setter before its FIRST set-up on every line (K-OWN), and with the TSP cache bypassed (0x10101) the
       setter before each of its set-ups (refsw3's sorter order). Which of two registers carries it, and when the kept
       set-up takes it, decide what refsw3 and polly2-rtl implement:
         A  where the last offset colour is written: A1 by a setter's SET-UP (a kept setter that hits writes nothing;
            the register's time line is the set-up order), or A2 by a setter's SHADING (every run, hits too: refsw3's
            offsKept, but in the clocked order);
         B  when a reader's set-up takes it: B1 at its set-up, or B2 at its first run (later by the set-ups done ahead).
       Every scene is one tile of sprites at one depth, compare ALWAYS, no two overlapping; palette clock sprites (C,
       order_go) and setters (S, 8 bpp palette decal with an offset colour of alpha only: their pixels are the clock
       too); the setters' alpha codes are absolute: 7 y + i + 2 (line y, place i < 7 on the line), 240 P0, 250 KS,
       200 + j the block scene's s_j. "D id 8 v k p", id = 1000 cfg + scene, cfg 0 SPAN_SORT_CFG 0, 1 0x101, 2 0x10101.
       d20.py scene() is the reference and has each hypothesis's prediction.
         v 0 (k 7)  W first on line 0: P0 at (0, 0), W x 1 .. 24 (all lines, kept), k setters a line at x 25 .. 31, H a
                    clock column x 0 lines 1 .. 31: W's set-up is before every line's setters (K-OWN: P0 on all lines)
         v 1 (7, y0) W from line y0 (kept): H x 0, k setters x 1 .. 7, W x 8 .. 31 lines y0 .. 31 (a clock above)
         v 2 (7, 0) W ends on line 30 (a transient set-up, E-BOTTOM): set up again on every line it is not found
         v 3 (k, p)  the last-two-keys lookup: k setters x 0 .. k - 1, W the rest, lines 0 .. 30 (p 0) or 0 .. 31 (p 1,
                    kept); k 1: W is one of the last two keys at each of its look-ups
         v 4 (4, h)  eviction: h kept clock columns, 4 setters, W (h 14: 15 kept entries; h 16: 17, every one misses)
         v 5 (3, y0) two kept readers: a setter at x 0, W1 x 1 .. 12, 3 setters x 13 .. 15, W2 x 16 .. 31 from line y0
         v 6 (7, 0)  v 1 with y0 0 and W's CacheBypass bit (ISP/TSP word bit 21). NOT run before on a console in this
                    combination: T7b set the bit only with SPAN_SORT_CFG 0x101, on sprites only untextured / 565 / 565
                    offset, on bump maps only as quads; never a bump sprite, never with 0 / 0x10101. So v 6 is emitted on
                    a console only in a slice of its own (D20_CFG set, D20_SI0 = D20_SI1 = 11), never with 0x10101
                    (the cache is bypassed there anyway: no hypothesis tells it apart), and run last (0x101, then 0)
         v 7 (7, 0)  v 1 with y0 0 and the stuck alpha (D19 v 9's untextured trigger in the last setter's place on line
                    16): the reader shows its kept alpha until its first pixel after the trigger, 0 from there
         v 8 (0, p)  A: line y: s(y) x 0, 18 one-pixel clocks x 1 .. 18, a one-line reader R(y) x 19 .. 22, a clock x 23,
                    KS a kept setter column x 24 (p 0; p 1: one-line setters there, the control), a kept clock block
                    x 25 .. 31: KS(y) is a hit and passes the waiting misses before it (T6), R(y) among them, s(y) not
                    (20 runs back): A1 R(y) = s(y), A2 R(y) = KS where KS(y) was shaded before R(y); p 2: the margin
                    scene, KS at x 23 directly after R(y) (it passes R(y) alone) and the clock at x 24. R(y) is not
                    measured: d20.py puts it between the clocks around it by R's set-up, measured on p 1's lines;
                    p 3: the timing-free split of A1 from A2 (review round 3, P2): line y: s(y) x 0, 16 one-pixel
                    clocks x 1 .. 16 (s(y) 17 misses back: more than the overtaking's reach of 15), KS x 17 (kept,
                    a hit from line 1), 2 one-pixel clocks x 18 .. 19, R(y) x 20 .. 23, a clock x 24, the kept clock
                    block x 25 .. 31: KS(y) is queued after s(y) and before R(y), so it is shaded after s(y) and
                    before R(y)'s set-up starts, whatever B is: A1 R(y) = s(y), A2 (B1 or B2) R(y) = KS
         v 9 (n, p)  B: a clock over lines 0 .. 14, line 15: P0 at x 0, 14 one-pixel clocks, a clock (P0 is 17 set-ups
                    before R, more than the look-ahead), a slow block over lines 16 .. 23 (p bit 0: 565,
                    8 texels a pixel, D19's d19a block b 0, ~11 set-ups done ahead behind it; else a clock), line 24:
                    s_0 x 0, R x 1 .. 4 (lines 24 .. 31; p bit 1: line 24 only), n setters s_1 .. s_n, a clock; A1 B1
                    R = s_0, A2 B2 s_0, A1 B2 s_{L-1} | s_L and A2 B1 the setter L set-ups before R, L the set-ups done
                    ahead read from EACH scene's own clock steps on line 24 (d20.py scene_la; the no-block control's 32 x 8
                    clock lets set-ups run ahead too). B splits only where L >= 2 (expected behind the block); else
                    B1 and B2 are the same pixels everywhere
       TM_D20_OWN (emission only): every primitive untextured in a colour of its own (d20.py --check). */
    {
        static const format_t pal_fmt = { "palette 8 bpp decal", OP, 1, 0, 0, PixelFmt_Pal8, 0, 0, 0, P0, 1, 0 };
        static const format_t pal_ofs = { "palette 8 bpp decal offset", OP, 1, 0, 1, PixelFmt_Pal8, 0, 0, 0, P0, 1, 0 };
        static const format_t unt = { "untextured", OP, 0, 0, 0, 0, 0, 0, 0, P0, 1, 0 };
        static const short scn[][3] = {         /* v, k, p */
            { 0, 7, 0 }, { 1, 7, 8 }, { 1, 7, 20 }, { 2, 7, 0 }, { 3, 1, 0 }, { 3, 2, 0 }, { 3, 1, 1 },
            { 4, 4, 14 }, { 4, 4, 16 }, { 5, 3, 0 }, { 5, 3, 16 }, { 6, 7, 0 }, { 7, 7, 0 },
            { 8, 0, 0 }, { 8, 0, 1 }, { 9, 6, 1 }, { 9, 14, 1 }, { 9, 6, 0 }, { 9, 6, 3 }, { 8, 0, 2 }, { 8, 0, 3 },
        };
        static uint8_t zeros20[65536];
        const uint32_t fbw = TM_REG_RD(FB_W_CTRL_addr);
        const uint32_t tex_keep = tex, so_keep = sprite_offs;
        int ci, si, y, j, n20 = 0, own20 = 0;
#ifdef TM_D20_OWN
        const int ncfg = 1;
        own20 = 1;
#else
        const int ncfg = 3;
#endif
#define AC20(y_, i_) (7 * (y_) + (i_) + 2)
#define D20C(x, y_, w, h) rect(own20 ? &unt : &pal_fmt, 1, DepthMode_Always, x, y_, w, h, front, n20++, own20)
#define D20S(code, x, y_, w, h) do { sprite_offs = (uint32_t)(code) << 24; \
            rect(own20 ? &unt : &pal_ofs, 1, DepthMode_Always, x, y_, w, h, front, n20++, own20); sprite_offs = 0; } while(0)
#define D20R(x, y_, w, h) do { if(own20) rect(&unt, 1, DepthMode_Always, x, y_, w, h, front, n20, 1); \
            else d19_reader(0, x, y_, w, h); \
            n20++; } while(0)
#define D20B(x, y_, w, h) rect(own20 ? &unt : &formats[23], 1, DepthMode_Always, x, y_, w, h, front, n20++, own20)
#define D20X(x, y_) do { stick_blend = !own20; rect(&unt, 1, DepthMode_Always, x, y_, 1, 1, front, n20++, own20); \
            stick_blend = 0; } while(0)
        /* 128 KB of zeros: the clocks' and readers' texels (64 KB) and the 565 block's (256 x 256 x 2) */
        tex = pvr_tex_alloc(2 * (int)sizeof(zeros20));
        pvr_tex_load(tex, zeros20, sizeof(zeros20));
        pvr_tex_load(tex + sizeof(zeros20), zeros20, sizeof(zeros20));
        shad_decal = 1;
        bg_fmt = &pal_fmt;
        region_addr = ONE_TILE;
#ifndef D20_SI0
#define D20_SI0 0
#endif
#ifndef D20_SI1
#define D20_SI1 9999
#endif
        for(ci = 0; ci < ncfg; ci++) {
#ifdef D20_CFG
            if(ci != D20_CFG) continue;
#endif
            TM_REG_WR(SPAN_SORT_CFG_addr, ci == 2 ? 0x10101u : ci ? 0x101u : 0u);
            for(si = D20_SI0; si <= D20_SI1 && si < (int)(sizeof(scn) / sizeof(scn[0])); si++) {
                const int v = scn[si][0], kk = scn[si][1], pp = scn[si][2];
                const int id = 1000 * ci + si;
                if(v == 6 && ci == 2)
                    continue;               /* the bit with the cache bypassed: never (and nothing to tell apart) */
#if !defined(TM_EMIT) && !(defined(D20_CFG) && D20_SI0 == 11 && D20_SI1 == 11)
                if(v == 6)
                    continue;               /* never run on a console: only in a slice of its own, run last */
#endif
                n20 = 0;
                printf("D %d 8 %d %d %d\n", id, v, kk, pp);
                ta_list_begin(ListType_Opaque);
                sprite_offs = 0;
                if(v == 0) {
                    D20C(0, 1, 1, 31);
                    D20S(240, 0, 0, 1, 1);
                    D20R(1, 0, 31 - kk, 32);
                    for(y = 0; y < 32; y++)
                        for(j = 0; j < kk; j++)
                            D20S(AC20(y, j), 32 - kk + j, y, 1, 1);
                }
                if(v == 1 || v == 2 || v == 6 || v == 7) {
                    const int y0 = v == 1 ? pp : 0, h = v == 2 ? 31 - y0 : 32 - y0;
                    D20C(0, 0, 1, 32);
                    if(y0)
                        D20C(kk + 1, 0, 31 - kk, y0);
                    cbp_on = v == 6;
                    D20R(kk + 1, y0, 31 - kk, h);
                    cbp_on = 0;
                    if(v == 2)
                        D20C(kk + 1, 31, 31 - kk, 1);
                    for(y = 0; y < 32; y++)
                        for(j = 0; j < kk; j++) {
                            if(v == 7 && y == 16 && j == kk - 1)
                                D20X(1 + j, y);
                            else
                                D20S(AC20(y, j), 1 + j, y, 1, 1);
                        }
                }
                if(v == 3) {
                    D20R(kk, 0, 32 - kk, pp ? 32 : 31);
                    if(!pp)
                        D20C(kk, 31, 32 - kk, 1);
                    for(y = 0; y < 32; y++)
                        for(j = 0; j < kk; j++)
                            D20S(AC20(y, j), j, y, 1, 1);
                }
                if(v == 4) {
                    for(j = 0; j < pp; j++)
                        D20C(j, 0, 1, 32);
                    D20R(pp + kk, 0, 32 - pp - kk, 32);
                    for(y = 0; y < 32; y++)
                        for(j = 0; j < kk; j++)
                            D20S(AC20(y, j), pp + j, y, 1, 1);
                }
                if(v == 5) {
                    D20R(1, 0, 12, 32);
                    if(pp)
                        D20C(16, 0, 16, pp);
                    D20R(16, pp, 16, 32 - pp);
                    for(y = 0; y < 32; y++) {
                        D20S(AC20(y, 0), 0, y, 1, 1);
                        for(j = 0; j < kk; j++)
                            D20S(AC20(y, 1 + j), 13 + j, y, 1, 1);
                    }
                }
                if(v == 8 && pp == 3) {
                    D20S(250, 17, 0, 1, 32);
                    D20C(25, 0, 7, 32);
                    for(y = 0; y < 32; y++) {
                        D20S(AC20(y, 0), 0, y, 1, 1);
                        for(j = 0; j < 16; j++)
                            D20C(1 + j, y, 1, 1);
                        for(j = 0; j < 2; j++)
                            D20C(18 + j, y, 1, 1);
                        D20R(20, y, 4, 1);
                        D20C(24, y, 1, 1);
                    }
                }
                if(v == 8 && pp != 3) {
                    if(pp != 1)
                        D20S(250, pp ? 23 : 24, 0, 1, 32);
                    D20C(25, 0, 7, 32);
                    for(y = 0; y < 32; y++) {
                        D20S(AC20(y, 0), 0, y, 1, 1);
                        for(j = 0; j < 18; j++)
                            D20C(1 + j, y, 1, 1);
                        D20R(19, y, 4, 1);
                        D20C(pp == 2 ? 24 : 23, y, 1, 1);
                        if(pp == 1)
                            D20S(AC20(y, 1), 24, y, 1, 1);
                    }
                }
                if(v == 9) {
                    D20C(0, 0, 32, 15);
                    D20S(240, 0, 15, 1, 1);
                    for(j = 0; j < 14; j++)             /* P0 more set-ups before R than the look-ahead */
                        D20C(1 + j, 15, 1, 1);
                    D20C(15, 15, 17, 1);
                    if(pp & 1)
                        D20B(0, 16, 32, 8);
                    else
                        D20C(0, 16, 32, 8);
                    D20S(200, 0, 24, 1, 1);
                    D20R(1, 24, 4, pp & 2 ? 1 : 8);
                    for(j = 0; j < kk; j++)
                        D20S(201 + j, 5 + j, 24, 1, 1);
                    D20C(5 + kk, 24, 27 - kk, 1);
                    if(pp & 2)
                        D20C(0, 25, 32, 7);
                    else {
                        D20C(0, 25, 1, 7);
                        D20C(5, 25, 27, 7);
                    }
                }
                TM_REG_WR(FB_W_CTRL_addr, (fbw & ~7u) | 6u);     /* the alpha read back: 8888 */
                order_mask = 0xffffffffu;
                order_go("d20", id, 1);
                TM_REG_WR(FB_W_CTRL_addr, fbw);
                order_mask = 0xffffffu;
            }
        }
#undef AC20
#undef D20C
#undef D20S
#undef D20R
#undef D20B
#undef D20X
        (void)n20; (void)own20;
        sprite_offs = so_keep;
        shad_decal = 0;
        bg_fmt = NULL;
        tex = tex_keep;
        TM_REG_WR(SPAN_SORT_CFG_addr, 0x101u);
    }
    TM_REG_WR(FB_R_CTRL_addr, fb_r);
    printf("T end\n");
    return;
#endif

#ifdef TM_D20B
    /* ---- D20B (TM_D20B, 2026-12-13): the second console probe of polly2-rtl docs/PLAN.md D20 (1) (owner: «Δεύτερο
       probe + D21 τώρα»), before refsw3 takes A1B1. D20 (1) (TM_D20) pinned the capture rule: one last-offset-colour
       register written by the SET-UPS of setters in queue order (a hit writes nothing), copied by a reader (a bump map
       without the offset bit, d19_reader: its 8888 alpha is the kept K1) at each of its own set-ups. What decides which
       uses are set-ups is the store, and four things of it are open; each scene asks one (d20b.py scene() is the
       reference geometry and has each hypothesis's prediction):
         v 10 (w, y0, e, right)  K30, readers: line y: five setters at x 0 .. 4 (codes 7 y + 2 .. 7 y + 6), the
                    reader T over x 5 .. 4 + w (right 1: flush right, x 32 - w .. 31), lines y0 .. e (clocks above and
                    below it), a kept clock block beside it; six keys between T's runs on two lines, so a T that is not
                    kept is set up again on every line and shows that line's last setter, a kept T shows line y0's on
                    all its lines; the line is set-up bound (5 x 64 clk), so a re-setup also shows in the line period
                    (D19: palette 1x16 lines 0-15 and 1x31 from line 0 at x 0 .. k - 1 not kept; D20 (1): bump 24x31 /
                    31x31 from line 0 flush right kept). Width 1 / 2 / 8 / 24, end line 15 / 23 / 29 / 30 / 31, start
                    0 / 8 / 16 / 24, off the right edge and on it: the dimension, the boundary and E-RIGHT (a corner at
                    x 32 or y 32 kept, every class) apart; d 2 (scenes 125-130): T ENDING AT x 30 (x 31 - w .. 30, a
                    kept clock column at x 31: 24x31 at x 7 and 1x31 at x 30 to line 30, 1x16 at x 30 lines 0-15), the
                    x-side boundary for readers (E-RIGHT keeps none; a reader rule at x + w >= 31 all three); review round 3
                    (scenes 131-140): d 3 T ENDING AT x 29 (x 30 - w .. 29, a kept 2-wide column at x 30 .. 31), d 4
                    flush right with the right edge at x 31.75 (rect_dx4: column 31 covered, no vertex at 32.0)
         v 11 (c + 10 right, w, y0, e) K30, classes, timed (sort off): v 10's lines with T of class c 0 palette 8 bpp,
                    1 565, 2 untextured flat (sprites), 3 565 Gouraud, a quad strip (two triangles), at x 5 or flush
                    right; a T not kept is set up again on every line: the line period (set-up bound) grows by its
                    set-up against the control of the same width and place ending on line 31
         v 12 (k, 100 nh + 10 sw + m, K, side + 2 edge)  v 0 of D20 (1) varied: P0 at (0, 0), nh hot clock columns at
                    x 0 .. (x 0 from line 1), the kept reader W (all lines), k setters a line of width sw to its right
                    (side 1: k / 2 of them to its left), m one-pixel clocks after them, K compare-NEVER quads (the ISP's
                    work, no TSP work) after each setter; edge 0: the last setter (or clock) at x 31 as in D20; edge 1:
                    a kept full-height clock column at x 31, the rest one place left (nothing new touches x 31); edge 2:
                    the setter at x 31 on even lines only. D20 (1): k 7 sort off re-set up W on lines 15 and 30 (14:6,
                    29:6), 0x101 once on line 25; E-RIGHT with 16 FIFO entries gives exactly that (a new kept entry a
                    line: the x 31 setter), the lead hypotheses from the hits' lead
         v 13 (c, e, n + 10 L)  LTN: lines 0 .. e, T (c 0 a reader, 1 a palette clock) never touching x 31 or line 31
                    (L 0 excepted), lines e + 1 .. 31 a clock block; L 0: s(y) x 0, n - 1 one-pixel clocks, T to x 31
                    (D20 v 3's); L 1: the same with T to x 30 and a kept column at x 31; L 2: n - 1 clocks, T to x 30
                    (from line 1; line 0 a clock), s(y) at x 31; L 3: kept columns at x 0 and x 31, T between, no setter
                    (timed). n keys between T's runs on two lines (+ the kept ones): T found again iff fewer than LTN;
                    review round 3 (141-147): L 4 s(y) x 0, n - 1 clocks, T to x 29, kept columns at x 30 and x 31;
                    L 5 n - 1 clocks, T to x 29 from line 1, s(y) 2 wide at x 30 .. 31; L 6 the same with a kept
                    column at x 30 and s(y) at x 31
         v 14 (s)   writer and reader classes: line y: s(y) a setter (code 7 y + 2), X(y) over x 1, 2, a one-line reader
                    R(y) over x 3, 4, a clock, a kept clock block; X: s 0 565 with the offset bit (code 7 y + 3), 1
                    untextured with the offset bit (7 y + 3), 2 a bump map WITH the offset bit (7 y + 3; its own pixels
                    show which light it reads), 3 a second reader (does a reader's set-up write?), 4 a clock, s(y)'s
                    offset colour with K3 (green) 0x30 / 0x50 (zero texels: the K3 term shows), 5 a clock, s(y) with K2
                    (red) 0x40 / 0x60 and R(y) over texels 0x40 (the K2 term shows), 6 a 565 Gouraud triangle with the
                    offset bit and three vertex offset colours, 7 the same as a quad strip (four), 8 a clock, s(y) with
                    K3 0x20 and Q (blue) 0 / 0x40 (Q a quarter turn: the K3 term vanishes), 9 (148 / 149) s 7's strip
                    with its first triangle overdrawn by a clock sent after it (only the second triangle shaded)
       Every primitive is at one depth with compare ALWAYS, none overlapping; the readers are twiddled and point
       sampled (bumphang cannot trigger). "D id 9 cfg v a b c d", SPAN_SORT_CFG cfg 0 = 0, 1 = 0x101, 2 = 0x10101.
       TM_D20B_OWN (emission only): every primitive untextured in a colour of its own (d20b.py --check). The scenes
       marked solo in scn[] (v 14 s 2, the bump map with the offset bit, sent as a quad strip as pvr-tests/bump ran it;
       v 12 with K 4: compare-NEVER quads sort off) are combinations not run on a console before: emitted on a console
       only in a slice of their own (D20B_SI0 = D20B_SI1 = the index). scn[] is printed by d20b.py --emit-c. */
    {
        static const format_t pal_fmt = { "palette 8 bpp decal", OP, 1, 0, 0, PixelFmt_Pal8, 0, 0, 0, P0, 1, 0 };
        static const format_t pal_ofs = { "palette 8 bpp decal offset", OP, 1, 0, 1, PixelFmt_Pal8, 0, 0, 0, P0, 1, 0 };
        static const format_t unt = { "untextured", OP, 0, 0, 0, 0, 0, 0, 0, P0, 1, 0 };
        static const format_t unt_ofs = { "untextured offset", OP, 0, 0, 1, 0, 0, 0, 0, P0, 1, 0 };
        static const format_t bump_ofs = { "bump map decal offset", OP, 1, 0, 1, PixelFmt_BumpMap, 0, 0, 0, P0, 1, 0 };
        static const short scn[][7] = {         /* cfg, v, a, b, c, d, solo: printed by d20b.py --emit-c */
            { 0, 10, 24, 0, 30, 0, 0 }, { 0, 10, 1, 0, 30, 0, 0 }, { 0, 10, 2, 0, 30, 0, 0 }, { 0, 10, 8, 0, 30, 0, 0 },
            { 0, 10, 24, 0, 29, 0, 0 }, { 0, 10, 24, 0, 23, 0, 0 }, { 0, 10, 24, 0, 15, 0, 0 }, { 0, 10, 1, 0, 15, 0, 0 },
            { 0, 10, 24, 16, 30, 0, 0 }, { 0, 10, 24, 8, 30, 0, 0 }, { 0, 10, 24, 24, 30, 0, 0 }, { 0, 10, 24, 0, 31, 0, 0 },
            { 0, 10, 1, 0, 31, 0, 0 }, { 0, 10, 24, 0, 30, 1, 0 }, { 0, 10, 1, 0, 30, 1, 0 }, { 0, 10, 24, 0, 15, 1, 0 },
            { 0, 10, 1, 0, 15, 1, 0 }, { 1, 10, 24, 0, 30, 0, 0 }, { 1, 10, 1, 0, 30, 0, 0 }, { 1, 10, 2, 0, 30, 0, 0 },
            { 1, 10, 8, 0, 30, 0, 0 }, { 1, 10, 24, 0, 29, 0, 0 }, { 1, 10, 24, 0, 23, 0, 0 }, { 1, 10, 24, 0, 15, 0, 0 },
            { 1, 10, 1, 0, 15, 0, 0 }, { 1, 10, 24, 16, 30, 0, 0 }, { 1, 10, 24, 8, 30, 0, 0 }, { 1, 10, 24, 24, 30, 0, 0 },
            { 1, 10, 24, 0, 31, 0, 0 }, { 1, 10, 1, 0, 31, 0, 0 }, { 1, 10, 24, 0, 30, 1, 0 }, { 1, 10, 1, 0, 30, 1, 0 },
            { 1, 10, 24, 0, 15, 1, 0 }, { 1, 10, 1, 0, 15, 1, 0 }, { 2, 10, 24, 0, 30, 0, 0 }, { 2, 10, 1, 0, 30, 0, 0 },
            { 2, 10, 24, 0, 15, 1, 0 }, { 0, 11, 0, 24, 0, 30, 0 }, { 0, 11, 0, 24, 0, 31, 0 }, { 0, 11, 0, 1, 0, 30, 0 },
            { 0, 11, 0, 1, 0, 31, 0 }, { 0, 11, 0, 24, 0, 15, 0 }, { 0, 11, 10, 24, 0, 15, 0 }, { 0, 11, 10, 24, 0, 31, 0 },
            { 0, 11, 10, 1, 0, 30, 0 }, { 0, 11, 10, 1, 0, 31, 0 }, { 0, 11, 1, 24, 0, 30, 0 }, { 0, 11, 1, 24, 0, 31, 0 },
            { 0, 11, 1, 1, 0, 30, 0 }, { 0, 11, 1, 1, 0, 31, 0 }, { 0, 11, 1, 24, 0, 15, 0 }, { 0, 11, 11, 24, 0, 15, 0 },
            { 0, 11, 11, 24, 0, 31, 0 }, { 0, 11, 11, 1, 0, 30, 0 }, { 0, 11, 11, 1, 0, 31, 0 }, { 0, 11, 2, 24, 0, 30, 0 },
            { 0, 11, 2, 24, 0, 31, 0 }, { 0, 11, 2, 1, 0, 30, 0 }, { 0, 11, 2, 1, 0, 31, 0 }, { 0, 11, 2, 24, 0, 15, 0 },
            { 0, 11, 12, 24, 0, 15, 0 }, { 0, 11, 12, 24, 0, 31, 0 }, { 0, 11, 12, 1, 0, 30, 0 }, { 0, 11, 12, 1, 0, 31, 0 },
            { 0, 11, 3, 24, 0, 30, 0 }, { 0, 11, 3, 24, 0, 31, 0 }, { 0, 11, 3, 2, 0, 30, 0 }, { 0, 11, 3, 2, 0, 31, 0 },
            { 0, 11, 3, 24, 0, 15, 0 }, { 0, 11, 13, 24, 0, 15, 0 }, { 0, 11, 13, 24, 0, 31, 0 }, { 0, 11, 13, 2, 0, 30, 0 },
            { 0, 11, 13, 2, 0, 31, 0 }, { 0, 12, 7, 110, 0, 0, 0 }, { 0, 12, 7, 110, 0, 2, 0 }, { 0, 12, 7, 110, 0, 4, 0 },
            { 0, 12, 5, 110, 0, 0, 0 }, { 0, 12, 5, 110, 0, 2, 0 }, { 0, 12, 10, 110, 0, 0, 0 }, { 0, 12, 10, 110, 0, 2, 0 },
            { 0, 12, 7, 10, 0, 0, 0 }, { 0, 12, 7, 10, 0, 2, 0 }, { 0, 12, 7, 310, 0, 0, 0 }, { 0, 12, 7, 310, 0, 2, 0 },
            { 0, 12, 7, 120, 0, 0, 0 }, { 0, 12, 7, 113, 0, 0, 0 }, { 0, 12, 7, 110, 0, 1, 0 }, { 1, 12, 7, 110, 0, 0, 0 },
            { 1, 12, 7, 110, 0, 2, 0 }, { 1, 12, 7, 10, 0, 0, 0 }, { 1, 12, 7, 310, 0, 0, 0 }, { 0, 13, 0, 15, 1, 0, 0 },
            { 0, 13, 0, 15, 11, 0, 0 }, { 0, 13, 0, 15, 12, 0, 0 }, { 0, 13, 0, 15, 13, 0, 0 }, { 0, 13, 0, 15, 21, 0, 0 },
            { 0, 13, 0, 15, 22, 0, 0 }, { 0, 13, 0, 15, 23, 0, 0 }, { 0, 13, 1, 15, 21, 0, 0 }, { 0, 13, 1, 15, 22, 0, 0 },
            { 0, 13, 1, 15, 23, 0, 0 }, { 0, 13, 1, 31, 21, 0, 0 }, { 0, 13, 1, 31, 22, 0, 0 }, { 0, 13, 1, 31, 23, 0, 0 },
            { 0, 13, 1, 15, 30, 0, 0 }, { 0, 13, 1, 31, 30, 0, 0 }, { 0, 14, 0, 0, 0, 0, 0 }, { 0, 14, 1, 0, 0, 0, 0 },
            { 0, 14, 2, 0, 0, 0, 1 }, { 0, 14, 3, 0, 0, 0, 0 }, { 0, 14, 4, 0, 0, 0, 0 }, { 0, 14, 5, 0, 0, 0, 0 },
            { 0, 14, 6, 0, 0, 0, 0 }, { 0, 14, 7, 0, 0, 0, 0 }, { 0, 14, 8, 0, 0, 0, 0 }, { 1, 14, 0, 0, 0, 0, 0 },
            { 1, 14, 1, 0, 0, 0, 0 }, { 1, 14, 2, 0, 0, 0, 1 }, { 1, 14, 3, 0, 0, 0, 0 }, { 1, 14, 4, 0, 0, 0, 0 },
            { 1, 14, 5, 0, 0, 0, 0 }, { 1, 14, 6, 0, 0, 0, 0 }, { 1, 14, 7, 0, 0, 0, 0 }, { 1, 14, 8, 0, 0, 0, 0 },
            { 0, 12, 7, 110, 4, 0, 1 }, { 0, 10, 24, 0, 30, 2, 0 }, { 0, 10, 1, 0, 30, 2, 0 }, { 0, 10, 1, 0, 15, 2, 0 },
            { 1, 10, 24, 0, 30, 2, 0 }, { 1, 10, 1, 0, 30, 2, 0 }, { 1, 10, 1, 0, 15, 2, 0 }, { 0, 10, 24, 0, 30, 3, 0 },
            { 0, 10, 1, 0, 30, 3, 0 }, { 0, 10, 1, 0, 15, 3, 0 }, { 1, 10, 24, 0, 30, 3, 0 }, { 1, 10, 1, 0, 30, 3, 0 },
            { 1, 10, 1, 0, 15, 3, 0 }, { 0, 10, 24, 0, 30, 4, 0 }, { 0, 10, 1, 0, 30, 4, 0 }, { 0, 11, 20, 1, 0, 30, 0 },
            { 0, 11, 20, 1, 0, 31, 0 }, { 0, 13, 0, 15, 41, 0, 0 }, { 0, 13, 0, 15, 42, 0, 0 }, { 0, 13, 0, 15, 51, 0, 0 },
            { 0, 13, 0, 15, 52, 0, 0 }, { 0, 13, 0, 15, 61, 0, 0 }, { 0, 13, 1, 15, 41, 0, 0 }, { 0, 13, 1, 31, 41, 0, 0 },
            { 0, 14, 9, 0, 0, 0, 0 }, { 1, 14, 9, 0, 0, 0, 0 },
        };
#define D20B_NSCN ((int)(sizeof(scn) / sizeof(scn[0])))
        static uint8_t zeros20b[65536], t40[65536];
        const uint32_t fbw = TM_REG_RD(FB_W_CTRL_addr);
        const uint32_t tex_keep = tex, so_keep = sprite_offs;
        uint32_t tex0, tex40;
        int si, y, j, n20 = 0, own20 = 0;
#ifdef TM_D20B_OWN
        own20 = 1;
#endif
#define AC(y_, i_) (7 * (y_) + (i_) + 2)
#define BC(x, y_, w, h) rect(own20 ? &unt : &pal_fmt, 1, DepthMode_Always, x, y_, w, h, front, n20++, own20)
#define BS(col, x, y_, w, h) do { sprite_offs = (col); \
            rect(own20 ? &unt : &pal_ofs, 1, DepthMode_Always, x, y_, w, h, front, n20++, own20); sprite_offs = 0; } while(0)
#define BR(x, y_, w, h) do { if(own20) rect(&unt, 1, DepthMode_Always, x, y_, w, h, front, n20, 1); \
            else d19_reader(0, x, y_, w, h); \
            n20++; } while(0)
#define BF(fmt, col, x, y_, w, h) do { sprite_offs = (col); \
            rect(own20 ? &unt : (fmt), 1, DepthMode_Always, x, y_, w, h, front, n20++, own20); sprite_offs = 0; } while(0)
        memset(t40, 0x40, sizeof(t40));
        /* 192 KB: zeros (the clocks', setters' and readers' texels, 64 KB for 8 bpp, 128 KB for the 565 / bump
           sprites' 256 x 256 x 2), then 64 KB of 0x40 (v 14 s 5's reader: S = R = 0x40) */
        tex0 = pvr_tex_alloc(3 * (int)sizeof(zeros20b));
        pvr_tex_load(tex0, zeros20b, sizeof(zeros20b));
        pvr_tex_load(tex0 + sizeof(zeros20b), zeros20b, sizeof(zeros20b));
        tex40 = tex0 + 2 * sizeof(zeros20b);
        pvr_tex_load(tex40, t40, sizeof(t40));
        tex = tex0;
        shad_decal = 1;
        bg_fmt = &pal_fmt;
        region_addr = ONE_TILE;
#if !defined(TM_EMIT) || defined(D20B_SI0) || defined(D20B_SI1)
#define D20B_GUARD                      /* a console build or a slice: the solo scenes (108, 117, 124) only in a
                                           slice of their own */
#endif
#ifndef D20B_SI0
#define D20B_SI0 0
#endif
#ifndef D20B_SI1
#define D20B_SI1 9999
#endif
        for(si = D20B_SI0; si <= D20B_SI1 && si < D20B_NSCN; si++) {
            const int cfg = scn[si][0], v = scn[si][1], a = scn[si][2], b = scn[si][3], c = scn[si][4], d = scn[si][5];
#ifdef D20B_GUARD
            /* solo: not run on a console before in this combination (compare-NEVER quads sort off; a bump map with the
               offset bit sort off / 0x101 next to readers): each only in a slice of its own */
            if(scn[si][6] && !(D20B_SI0 == si && D20B_SI1 == si))
                continue;
#endif
            TM_REG_WR(SPAN_SORT_CFG_addr, cfg == 2 ? 0x10101u : cfg ? 0x101u : 0u);
            n20 = 0;
            printf("D %d 9 %d %d %d %d %d %d\n", si, cfg, v, a, b, c, d);
            ta_list_begin(ListType_Opaque);
            sprite_offs = 0;
            if(v == 10 || v == 11) {            /* v 10: a = w, b = y0, c = e, d = right; v 11: a = class + 10 right */
                const int w = v == 10 ? a : b, y0 = v == 10 ? b : c, e = v == 10 ? c : d;
                const int rt = v == 10 ? d : a / 10 == 2 ? 4 : a / 10, cls = a % 10;
                const int tx = rt == 2 ? 31 - w : rt == 3 ? 30 - w : rt ? 32 - w : 5;
                if(rt == 3) {                   /* T ending at x 29 (x 30 - w .. 29): the kept block to its left, a kept
                                                   2-wide clock column at x 30 .. 31 (review round 3, item 2) */
                    if(w < 25)
                        BC(5, 0, 25 - w, 32);
                    BC(30, 0, 2, 32);
                } else if(rt == 2) {                   /* T ending at x 30 (x 31 - w .. 30): the kept block to its left, a kept
                                                   clock column at x 31 */
                    if(w < 26)
                        BC(5, 0, 26 - w, 32);
                    BC(31, 0, 1, 32);
                } else if(rt) {                 /* T flush right (x 32 - w .. 31): the kept block to its left */
                    if(w < 27)
                        BC(5, 0, 27 - w, 32);
                } else if(5 + w < 32)
                    BC(5 + w, 0, 27 - w, 32);
                rect_dx4 = rt == 4 ? -1 : 0;   /* rt 4: flush right, the right edge at x 31.75 (item 3) */
                if(v == 10)
                    BR(tx, y0, w, e - y0 + 1);
                else if(cls == 0)
                    BC(tx, y0, w, e - y0 + 1);
                else if(cls == 1)
                    BF(&formats[2], 0, tx, y0, w, e - y0 + 1);
                else if(cls == 2)
                    BF(&unt, 0, tx, y0, w, e - y0 + 1);
                else                            /* a quad strip, 565 Gouraud */
                    rect(own20 ? &unt : &formats[3], 0, DepthMode_Always, tx, y0, w, e - y0 + 1, front, n20++, own20);
                rect_dx4 = 0;
                if(y0)
                    BC(tx, 0, w, y0);
                if(e < 31)
                    BC(tx, e + 1, w, 31 - e);
                for(y = 0; y < 32; y++)
                    for(j = 0; j < 5; j++)
                        BS((uint32_t)AC(y, j) << 24, j, y, 1, 1);
            }
            if(v == 12) {                       /* a = k, b = 100 nh + 10 sw + m, c = K, d = side + 2 edge */
                const int k = a, nh = b / 100, sw = (b / 10) % 10, m = b % 10, K = c, side = d & 1, edge = d >> 1;
                const int xw = nh ? nh : 1, kl = side ? k / 2 : 0;
                const int xe = edge == 1 ? 31 : 32;         /* edge 1: a kept column at x 31, the rest one place left */
                const int xr = xe - (k - kl) * sw - m;      /* the right-hand setters start here */
                const int ww = xr - xw - kl * sw;           /* W: x xw + kl sw .. xr - 1 */
                int kk;
                BS(240u << 24, 0, 0, 1, 1);
                if(nh)
                    BC(0, 1, 1, 31);
                for(j = 1; j < nh; j++)
                    BC(j, 0, 1, 32);
                BR(xw + kl * sw, 0, ww, 32);
                if(edge == 1)
                    BC(31, 0, 1, 32);
                for(y = 0; y < 32; y++) {
                    for(j = 0; j < k; j++) {
                        const int x = j < kl ? xw + j * sw : xr + (j - kl) * sw;
                        if(edge == 2 && (y & 1) && j == k - 1)
                            continue;           /* edge 2: the setter at x 31 on even lines only (the background) */
                        BS((uint32_t)AC(y, j % 7) << 24, x, y, sw, 1);
                        for(kk = 0; kk < K; kk++)
                            rect(&unt, 0, DepthMode_Never, x, y, 1, 1, front, 0, 0);
                    }
                    for(j = 0; j < m; j++)
                        BC(xe - m + j, y, 1, 1);
                }
            }
            if(v == 13) {                       /* a = class, b = e, c = n + 10 layout */
                const int e = b, nn = c % 10, L = c / 10;
#define BT(x, y_, w, h) do { if(a == 0) BR(x, y_, w, h); else BC(x, y_, w, h); } while(0)
                if(L == 0) {                    /* D20 v 3's: T to x 31 */
                    BT(nn, 0, 32 - nn, e + 1);
                    if(e < 31)
                        BC(0, e + 1, 32, 31 - e);
                } else if(L == 1) {             /* T x nn .. 30, a kept column at x 31 */
                    BT(nn, 0, 31 - nn, e + 1);
                    BC(31, 0, 1, 32);
                    if(e < 31)
                        BC(0, e + 1, 31, 31 - e);
                } else if(L == 2) {             /* T x nn - 1 .. 30 from line 1, s(y) at x 31; line 0 a clock */
                    BT(nn - 1, 1, 32 - nn, e);
                    BC(0, 0, 31, 1);
                    if(e < 31)
                        BC(0, e + 1, 32, 31 - e);
                } else if(L == 3) {             /* kept columns at x 0 and x 31, T between, no setter */
                    BC(0, 0, 1, 32);
                    BT(1, 0, 30, e + 1);
                    BC(31, 0, 1, 32);
                    if(e < 31)
                        BC(1, e + 1, 30, 31 - e);
                } else if(L == 4) {             /* T x nn .. 29, kept columns at x 30 and x 31 (review round 3) */
                    BT(nn, 0, 30 - nn, e + 1);
                    BC(30, 0, 1, 32);
                    BC(31, 0, 1, 32);
                    if(e < 31)
                        BC(0, e + 1, 30, 31 - e);
                } else {                        /* L 5 / 6: T x nn - 1 .. 29 from line 1, line 0 a clock over x 0 .. 29;
                                                   L 6 a kept column at x 30 */
                    BT(nn - 1, 1, 31 - nn, e);
                    BC(0, 0, 30, 1);
                    if(L == 6)
                        BC(30, 0, 1, 32);
                    if(e < 31)
                        BC(0, e + 1, 30, 31 - e);
                }
#undef BT
                if(L <= 1 || L == 4)
                    for(y = 0; y <= e; y++) {
                        BS((uint32_t)AC(y, 0) << 24, 0, y, 1, 1);
                        for(j = 1; j < nn; j++)
                            BC(j, y, 1, 1);
                    }
                else if(L == 2)
                    for(y = 0; y <= e; y++) {
                        for(j = 0; j < (y ? nn - 1 : 0); j++)
                            BC(j, y, 1, 1);
                        BS((uint32_t)AC(y, 0) << 24, 31, y, 1, 1);
                    }
                else if(L >= 5)                 /* L 5: s(y) 2 wide at x 30 .. 31; L 6: 1 wide at x 31 */
                    for(y = 0; y <= e; y++) {
                        for(j = 0; j < (y ? nn - 1 : 0); j++)
                            BC(j, y, 1, 1);
                        BS((uint32_t)AC(y, 0) << 24, L == 5 ? 30 : 31, y, L == 5 ? 2 : 1, 1);
                    }
            }
            if(v == 14) {                       /* a = s */
                BC(6, 0, 26, 32);
                for(y = 0; y < 32; y++) {
                    uint32_t so = (uint32_t)AC(y, 0) << 24;
                    if(a == 4)
                        so |= (uint32_t)(0x30 + 0x20 * (y & 1)) << 8;      /* K3 (green) */
                    if(a == 5)
                        so |= (uint32_t)(0x40 + 0x20 * (y & 1)) << 16;     /* K2 (red) */
                    if(a == 8)
                        so |= (0x20u << 8) | (uint32_t)(0x40 * (y & 1));  /* K3 (green) 0x20, Q (blue) 0 / 0x40 */
                    BS(so, 0, y, 1, 1);
                    if(a == 0)
                        BF(&formats[4], (uint32_t)AC(y, 1) << 24, 1, y, 2, 1);
                    else if(a == 1)
                        BF(&unt_ofs, (uint32_t)AC(y, 1) << 24, 1, y, 2, 1);
                    else if(a == 2) {           /* a quad strip as the bump pages ran it (never a bump sprite) */
                        const int vx4[4] = { 1, 3, 1, 3 }, vy4[4] = { y, y, y + 1, y + 1 };
                        uint32_t of[4];
                        for(j = 0; j < 4; j++)
                            of[j] = (uint32_t)AC(y, 1) << 24;
                        if(!own20) alpha_on = 1;
                        d20b_strip(&bump_ofs, 4, vx4, vy4, of, n20++, own20);
                        alpha_on = 0;
                    } else if(a == 3)
                        BR(1, y, 2, 1);
                    else if(a == 6 || a == 7 || a == 9) {
                        /* vertex offset alphas: even lines 0x18 0x78 0xe8 (0xa8), odd 0x28 0x98 0xf8 (0xc8) */
                        static const uint32_t al[2][4] = { { 0x18, 0x78, 0xe8, 0xa8 }, { 0x28, 0x98, 0xf8, 0xc8 } };
                        const int vx3[3] = { 1, 5, 1 }, vy3[3] = { y, y, y + 1 };
                        const int vx4[4] = { 1, 3, 1, 3 }, vy4[4] = { y, y, y + 1, y + 1 };
                        uint32_t of[4];
                        for(j = 0; j < 4; j++)
                            of[j] = al[y & 1][j] << 24;
                        if(a == 6)
                            d20b_strip(&formats[5], 3, vx3, vy3, of, n20++, own20);
                        else
                            d20b_strip(&formats[5], 4, vx4, vy4, of, n20++, own20);
                        if(a == 9)              /* s 9: the strip's first triangle (x 1) overdrawn by a clock */
                            BC(1, y, 1, 1);
                    } else
                        BC(1, y, 2, 1);
                    if(a == 5 && !own20) tex = tex40;
                    BR(3, y, 2, 1);
                    tex = tex0;
                    BC(5, y, 1, 1);
                }
            }
            TM_REG_WR(FB_W_CTRL_addr, (fbw & ~7u) | 6u);     /* the alpha read back: 8888 */
            order_mask = 0xffffffffu;
            order_go("d20b", si, 1);
            TM_REG_WR(FB_W_CTRL_addr, fbw);
            order_mask = 0xffffffu;
        }
#undef AC
#undef BC
#undef BS
#undef BR
#undef BF
        (void)n20; (void)own20; (void)tex40;
        sprite_offs = so_keep;
        shad_decal = 0;
        bg_fmt = NULL;
        tex = tex_keep;
        TM_REG_WR(SPAN_SORT_CFG_addr, 0x101u);
    }
    TM_REG_WR(FB_R_CTRL_addr, fb_r);
    printf("T end\n");
    return;
#endif

    /* ---- order k: the order in which the TSP shades a tile's pixels, read with the palette clock (order_go).
       One tile, opaque list, sprites of the palette format over a background of it, all at one depth with
       compare ALWAYS (the one sent last is seen). k 0 the background alone; 1 one sprite 32x32; 2 32 rows 32x1;
       3 32 columns 1x32 sent left to right; 4 the same sent right to left; 5 4 columns 8x32; 6 a sprite T 32x32,
       then columns 1x32 at x 8 and 16 over it (a line: T, S1, T, S2, T); 7 1024 sprites 1x1 sent line by line;
       8 the same sent in a shuffled order; 9 16 sprites 8x8 sent in a shuffled order (2026-11-17). Telling
       variants of the sorter apart (order.py): 10 T 32x32 under 95 sprites 1x1 on lines 0-2 but (0, 0); 11
       columns 1x16; 12 columns 1x2; 13 16 columns 1x32 and a sprite 16x32; 14 8 columns and a sprite 24x32;
       15 32 columns under rows 32x1 on the odd lines; 16 32 columns under sprites 1x1 on the odd lines; 17
       columns 1x4. 18 16 columns 1x32 at the even columns, the background between; 19 32 columns 1x32 in
       each of two tiles; 20 = 11 again; 21 = 11 with lines 16-31 one sprite 32x16; 22 = 3 again. Two tiles,
       one above the other, with primitives in both: 23 32 columns 1x64; 24 T 32x64, columns 1x32 at x 8 and 16
       in the first tile only. */
#ifndef TM_SETUPK2                  /* T6 runs its own scenes only */
    /* ---- allf c L v pass: the TSP's setup of a triangle with every feature, and with two volumes (2026-11-18). One
       tile, opaque list, polygons seen (v 0) and their twin behind the background (v 1); layouts 2 (1 quad over the
       tile), 11 (256 quads 2x2: 512 seen triangles of 2 pixels) and 5 (1024 quads 1x1: 1024 seen triangles of one
       pixel, setup-bound). c: 0 565 gouraud; 1 with an offset colour (0x101010 (k + 1) at vertex k: not 0, which
       would cost nothing); 2 also mipmapped bilinear; 3 also the fog table; 4 also DCalcCtrl 1 ("all"); 5 all, with
       two volumes (FPU_SHAD_SCALE 0x080, both sets alike, offset colours in both), outside any volume; 6 the same
       inside a modifier volume over the tile (the second set); 7 untextured gouraud (the report's 39 a triangle).
       pvr-tests/timemeas/allf.py makes the table. */
    {
        static const format_t af[4] = {
            { "565 gouraud",                                 OP, 1, 1, 0, PixelFmt_565, 0, 0, 0, P0, 1, 0 },
            { "565 gouraud offset",                          OP, 1, 1, 1, PixelFmt_565, 0, 0, 0, P0, 1, 0 },
            { "565 gouraud offset mipmapped bilinear",       OP, 1, 1, 1, PixelFmt_565, 0, 0, 1, BI, 1, 0 },
            { "565 gouraud offset mipmapped bilinear fog",   OP, 1, 1, 1, PixelFmt_565, 0, 0, 1, BI, 1, 1 },
        };
        static const int al[3] = { 2, 11, 5 };
        int pass, ac, li, av;
        for(pass = 0; pass < 2; pass++)
            for(ac = 0; ac < 8; ac++)
                for(li = 0; li < 3; li++)
                    for(av = 0; av < 2; av++) {
                        const int two = ac == 5 || ac == 6;
                        cur = ac == 7 ? &formats[1] : &af[ac < 4 ? ac : 3]; cur_own = 0;
                        offs_mode = ac >= 1 && ac <= 6 ? 2 : -1;
                        dcalc_ctrl = ac >= 4 && ac <= 6;
                        two_volumes = two; shadow_bit = two; shad_scale = two ? 0x080 : 1; bg_shadow = 0;
                        vis = av ? DepthMode_Greater : DepthMode_Always; bg_depth = av ? f32b_int(2) : 0;
                        begin(ListType_Opaque);
                        layout(al[li]);
                        if(ac == 6) {
                            ta_list_begin(ListType_Opaque_Modifier_Volume);
                            sheet(VolumeMode_Inside_Last, 0, 0, 32, 32);
                        }
                        measure("allf", ac, al[li], av, pass);
                    }
        offs_mode = -1; dcalc_ctrl = 0; two_volumes = 0; shadow_bit = 0; shad_scale = 1;
        vis = DepthMode_Always; bg_depth = 0; cur = &formats[0];
    }
    /* ---- allfs c L m pass: triangles that straddle a modifier volume. Stripes of volume, lines 2-3 of every 4
       (8 sheets of 32x2), over layouts 10 (64 quads 4x4, 128 triangles) and 9 (16 quads 8x8, 32 triangles): both
       triangles of every quad have pixels inside and outside. m 0: the stripes closed as INSIDE_LAST; 1: as
       OUTSIDE_LAST (nothing inside, the ISP's work the same); 2: the twin (polygons behind the background, stripes
       INSIDE_LAST). c 0: allf's "all" with two volumes; 1 untextured gouraud with two volumes; 2 "all" with one
       volume and the shadow bit (cheap shadow, FPU_SHAD_SCALE 0x180). */
    {
        static const format_t all = { "565 gouraud offset mipmapped bilinear fog", OP, 1, 1, 1, PixelFmt_565, 0, 0, 1, BI, 1, 1 };
        static const int sl[2] = { 10, 9 };
        int pass, sc, li, sm, j;
        for(pass = 0; pass < 2; pass++)
            for(sc = 0; sc < 3; sc++)
                for(li = 0; li < 2; li++)
                    for(sm = 0; sm < 3; sm++) {
                        cur = sc == 1 ? &formats[1] : &all; cur_own = 0;
                        offs_mode = sc == 1 ? -1 : 2;
                        dcalc_ctrl = sc != 1;
                        two_volumes = sc != 2; shadow_bit = 1; shad_scale = sc == 2 ? 0x180 : 0x080; bg_shadow = 0;
                        vis = sm == 2 ? DepthMode_Greater : DepthMode_Always; bg_depth = sm == 2 ? f32b_int(2) : 0;
                        begin(ListType_Opaque);
                        layout(sl[li]);
                        ta_list_begin(ListType_Opaque_Modifier_Volume);
                        for(j = 0; j < 8; j++)
                            sheet(sm == 1 ? VolumeMode_Outside_Last : VolumeMode_Inside_Last, 0, 4 * j + 2, 32, 2);
                        measure("allfs", sc, sl[li], sm, pass);
                    }
        offs_mode = -1; dcalc_ctrl = 0; two_volumes = 0; shadow_bit = 0; shad_scale = 1;
        vis = DepthMode_Always; bg_depth = 0; cur = &formats[0];
    }
#endif
#ifdef TM_ALLF
    TM_REG_WR(FB_R_CTRL_addr, fb_r);
    printf("T end\n");
    return;
#endif

#ifdef TM_ORDER
    {
        static const format_t pal_fmt = { "palette 8 bpp decal", OP, 1, 0, 0, PixelFmt_Pal8, 0, 0, 0, P0, 1, 0 };
        static const format_t pal_ofs = { "palette 8 bpp decal offset", OP, 1, 0, 1, PixelFmt_Pal8, 0, 0, 0, P0, 1, 0 };
        static uint8_t zeros[65536];
        static uint16_t perm[1024];
        const uint32_t tex_keep = tex;
        uint32_t r = 2463534242u;
        int ok, j, t, q = 0;

        tex = pvr_tex_alloc(sizeof(zeros));
        pvr_tex_load(tex, zeros, sizeof(zeros));
        shad_decal = 1;
        bg_fmt = &pal_fmt;
        region_addr = ONE_TILE;
#ifdef TM_SETUPK2
        static const int k2ids[] = { 3, 7, 11, 13, 18, 21, 50, 51, 52, 53, 54, 55, 56, 57, 58, 59, 60, 61, 62, 63,
                                     70, 71, 72, 73, 74, 75, 76, 77, 78, 79, 80, 81, 82, 83, 90, 91, 92, 93, 100, 101, 102,
                                     110, 111, 112, 120, 121, 122, 123, 124, 125, 126, 127, 128 };
        static const format_t pal_far = { "palette 8 bpp decal, 8 texels a pixel", OP, 1, 0, 0, PixelFmt_Pal8, 0, 0, 0, P0, 8, 0 };
        static const format_t pal_pt = { "palette 8 bpp decal, punch through", PT, 1, 0, 0, PixelFmt_Pal8, 0, 0, 0, P0, 1, 0 };
        int ki;
        for(ki = 0; ki < (int)(sizeof(k2ids) / sizeof(k2ids[0])); ki++) {
            ok = k2ids[ki];
#elif defined(TM_SETUPK)
        for(ok = 25; ok < 32; ok++) {
#elif defined(TM_SORTOFF)
        for(ok = 32; ok < 43; ok++) {
#else
        for(ok = 0; ok < 25; ok++) {
#endif
            ta_list_begin(ListType_Opaque);
#ifdef TM_SETUPK2
            /* ---- T6 (TM_SETUPK2, 2026-12-10): the store of set-up primitives (polly2-rtl docs/PLAN.md D16 (b)), read
               with the palette clock; meant for SPAN_SORT_CFG 0 (raster order: a line's runs one after the other, so
               the clock between two runs is the second's setup or its hit) and run as it is too. All 8 bpp palette
               decal sprites (the background too). Scenes 3, 7, 11, 13, 18, 21 as in TM_ORDER, and:
               50-63  period: q columns of 1x32 at x 0 .. q - 1 and one sprite over the rest (q + 1 primitives a
                      line, each line the same sequence), q 4 6 8 10 11 12 13 14 15 16 17 18 20 24;
               70-83  hot and cold: a column H of 1x32 at x 0, k sprites of 1x1 at x 1 .. k on every line (new
                      primitives, each seen once), one sprite W over the rest: H and W come back every line after k
                      new ones (LRU keeps them while k + 2 fit, FIFO drops them every few lines), k 1 2 4 6 8 10
                      11 12 13 14 15 16 20 24;
               90-93  pinning: scenes 52 / 55 / 57 / 59 (q 8 12 14 16) with W reading texels 8 apart (slow
                      pixels: more runs queued after run start);
               100-102 punch through: 32 columns 1x32 / 1024 sprites 1x1 / 16 columns and a sprite (as 3, 7, 13);
               110-112 two tiles, one above the other (two region array entries): q columns 1x64 and a sprite
                      over the rest of both, q 4 8 12 (does the store keep them across entries);
               120-124 scene 74 (k 8) with modulate (white base), with an offset colour (alpha only), as quads
                      (strips of two triangles), with DCalcCtrl 1, as quads with an offset colour (alpha only);
               125-128 scene 7 (every run a new primitive) with modulate, an offset colour, DCalcCtrl 1, as quads.
               pvr-tests/timemeas/t6.py reads them. */
            if(ok >= 50) {
                static const int per[14] = { 4, 6, 8, 10, 11, 12, 13, 14, 15, 16, 17, 18, 20, 24 };
                static const int hc[14] = { 1, 2, 4, 6, 8, 10, 11, 12, 13, 14, 15, 16, 20, 24 };
                static const int pin[4] = { 8, 12, 14, 16 }, two[3] = { 4, 8, 12 };
                const uint32_t so_keep = sprite_offs;
                const format_t *pf = &pal_fmt;
                int sprite = 1, kk = 0, mode = 0;       /* mode 1 period, 2 hot and cold, 3 one primitive a pixel */
                if(ok < 64) { q = per[ok - 50]; mode = 1; }
                else if(ok < 84) { kk = hc[ok - 70]; mode = 2; }
                else if(ok < 94) { q = pin[ok - 90]; mode = 1; }
                else if(ok >= 110 && ok < 113) { q = two[ok - 110]; mode = 4; }
                else if(ok >= 120 && ok < 125) { kk = 8; mode = 2; }
                else if(ok >= 125) mode = 3;
                if(ok == 120 || ok == 125) shad_over = ShadInstr_Modulate;
                if(ok == 121 || ok == 126 || ok == 124) { pf = &pal_ofs; sprite_offs = 0xff000000u; offs_mode = 3; }
                if(ok == 123 || ok == 127) dcalc_ctrl = 1;
                if(ok == 122 || ok == 124 || ok == 128) sprite = 0;
                if(ok >= 100 && ok < 103) {
                    ta_list_begin(ListType_Punch_Through);
                    if(ok == 100) for(j = 0; j < 32; j++) rect(&pal_pt, 1, DepthMode_Always, j, 0, 1, 32, front, j, 0);
                    if(ok == 101) for(j = 0; j < 1024; j++) rect(&pal_pt, 1, DepthMode_Always, j & 31, j >> 5, 1, 1, front, j, 0);
                    if(ok == 102) {
                        for(j = 0; j < 16; j++) rect(&pal_pt, 1, DepthMode_Always, j, 0, 1, 32, front, j, 0);
                        rect(&pal_pt, 1, DepthMode_Always, 16, 0, 16, 32, front, 16, 0);
                    }
                }
                if(mode == 1) {
                    for(j = 0; j < q; j++) rect(pf, 1, DepthMode_Always, j, 0, 1, 32, front, j, 0);
                    rect(ok >= 90 ? &pal_far : pf, 1, DepthMode_Always, q, 0, 32 - q, 32, front, q, 0);
                }
                if(mode == 4) {
                    for(j = 0; j < q; j++) rect(pf, 1, DepthMode_Always, j, 0, 1, 64, front, j, 0);
                    rect(pf, 1, DepthMode_Always, q, 0, 32 - q, 64, front, q, 0);
                }
                if(mode == 2) {
                    rect(pf, sprite, DepthMode_Always, 0, 0, 1, 32, front, 0, 0);
                    if(kk < 31) rect(pf, sprite, DepthMode_Always, kk + 1, 0, 31 - kk, 32, front, 1, 0);
                    for(j = 0; j < 32 * kk; j++) rect(pf, sprite, DepthMode_Always, 1 + j % kk, j / kk, 1, 1, front, 2 + j, 0);
                }
                if(mode == 3)
                    for(j = 0; j < 1024; j++) rect(pf, sprite, DepthMode_Always, j & 31, j >> 5, 1, 1, front, j, 0);
                sprite_offs = so_keep; shad_over = -1; offs_mode = -1; dcalc_ctrl = 0;
            } else
#endif
            if(ok >= 32) {              /* TM_SORTOFF */
                const int cols = ok == 35 ? 16 : ok == 41 ? 8 : 32, w = 32 / cols;
                if(ok == 36 || ok == 37)        /* 16 or 64 quads that never pass, before the columns */
                    for(j = 0; j < (ok == 36 ? 16 : 64); j++) rect(&pal_fmt, 1, DepthMode_Never, j & 31, 0, 1, 32, front, j, 0);
                if(ok == 42)                    /* the new primitive first in the list, column 0 one line shorter */
                    rect(&pal_fmt, 1, DepthMode_Always, 0, 31, 1, 1, front, 99, 0);
                if(ok == 39 || ok == 40) {      /* columns as strips of two triangles: lines 0-15 and 16-31 */
                    if(ok == 40) offs_mode = 3; /* offset alpha only: offset planes, the colour unchanged */
                    for(j = 0; j < 32; j++) rect(ok == 40 ? &pal_ofs : &pal_fmt, 0, DepthMode_Always, j, 0, 1, 32, front, j, 0);
                    offs_mode = -1;
                } else
                    for(j = 0; j < cols; j++) rect(&pal_fmt, 1, DepthMode_Always, j * w, 0, w, ok == 42 && j == 0 ? 31 : 32, front, j, 0);
                if(ok == 38)                    /* 64 that never pass, after */
                    for(j = 0; j < 64; j++) rect(&pal_fmt, 1, DepthMode_Never, j & 31, 0, 1, 32, front, j, 0);
                if(ok == 32 || ok == 35 || ok == 41) rect(&pal_fmt, 1, DepthMode_Always, 0, 31, 1, 1, front, 99, 0);
                if(ok == 33) rect(&pal_fmt, 1, DepthMode_Always, 31, 31, 1, 1, front, 99, 0);
                if(ok == 34) rect(&pal_fmt, 1, DepthMode_Always, 0, 16, 1, 1, front, 99, 0);
            } else if(ok >= 25) {       /* as 13 and 14 with q = ok - 16 */
                q = ok - 16;
                for(j = 0; j < q; j++) rect(&pal_fmt, 1, DepthMode_Always, j, 0, 1, 32, front, j, 0);
                rect(&pal_fmt, 1, DepthMode_Always, q, 0, 32 - q, 32, front, q, 0);
            }
            switch(ok) {
            case 0: break;
            case 1: rect(&pal_fmt, 1, DepthMode_Always, 0, 0, 32, 32, front, 0, 0); break;
            case 2: for(j = 0; j < 32; j++) rect(&pal_fmt, 1, DepthMode_Always, 0, j, 32, 1, front, j, 0); break;
            case 3: case 22: for(j = 0; j < 32; j++) rect(&pal_fmt, 1, DepthMode_Always, j, 0, 1, 32, front, j, 0); break;
            case 4: for(j = 31; j >= 0; j--) rect(&pal_fmt, 1, DepthMode_Always, j, 0, 1, 32, front, j, 0); break;
            case 5: for(j = 0; j < 4; j++) rect(&pal_fmt, 1, DepthMode_Always, 8 * j, 0, 8, 32, front, j, 0); break;
            case 6:
                rect(&pal_fmt, 1, DepthMode_Always, 0, 0, 32, 32, front, 0, 0);
                rect(&pal_fmt, 1, DepthMode_Always, 8, 0, 1, 32, front, 1, 0);
                rect(&pal_fmt, 1, DepthMode_Always, 16, 0, 1, 32, front, 2, 0);
                break;
            case 7: for(j = 0; j < 1024; j++) rect(&pal_fmt, 1, DepthMode_Always, j & 31, j >> 5, 1, 1, front, j, 0); break;
            case 8: case 9:
                q = ok == 8 ? 1024 : 16;
                for(j = 0; j < q; j++) perm[j] = (uint16_t)j;
                for(j = q - 1; j > 0; j--) {
                    r ^= r << 13; r ^= r >> 17; r ^= r << 5;
                    t = (int)(r % (uint32_t)(j + 1));
                    { const uint16_t sw = perm[j]; perm[j] = perm[t]; perm[t] = sw; }
                }
                printf("P %d", ok);
                for(j = 0; j < q; j++) printf(" %d", perm[j]);
                printf("\n");
                for(j = 0; j < q; j++) {
                    if(ok == 8) rect(&pal_fmt, 1, DepthMode_Always, perm[j] & 31, perm[j] >> 5, 1, 1, front, j, 0);
                    else rect(&pal_fmt, 1, DepthMode_Always, 8 * (perm[j] & 3), 8 * (perm[j] >> 2), 8, 8, front, j, 0);
                }
                break;
            case 10:
                rect(&pal_fmt, 1, DepthMode_Always, 0, 0, 32, 32, front, 0, 0);
                for(j = 1; j < 96; j++) rect(&pal_fmt, 1, DepthMode_Always, j & 31, j >> 5, 1, 1, front, j, 0);
                break;
            case 11: case 12: case 17: case 20:
                q = ok == 11 || ok == 20 ? 16 : ok == 12 ? 2 : 4;
                for(j = 0; j < 32 * (32 / q); j++) rect(&pal_fmt, 1, DepthMode_Always, j & 31, (j >> 5) * q, 1, q, front, j, 0);
                break;
            case 13: case 14:
                q = ok == 13 ? 16 : 8;
                for(j = 0; j < q; j++) rect(&pal_fmt, 1, DepthMode_Always, j, 0, 1, 32, front, j, 0);
                rect(&pal_fmt, 1, DepthMode_Always, q, 0, 32 - q, 32, front, q, 0);
                break;
            case 23: for(j = 0; j < 32; j++) rect(&pal_fmt, 1, DepthMode_Always, j, 0, 1, 64, front, j, 0); break;
            case 24:
                rect(&pal_fmt, 1, DepthMode_Always, 0, 0, 32, 64, front, 0, 0);
                rect(&pal_fmt, 1, DepthMode_Always, 8, 0, 1, 32, front, 1, 0);
                rect(&pal_fmt, 1, DepthMode_Always, 16, 0, 1, 32, front, 2, 0);
                break;
            case 18: for(j = 0; j < 16; j++) rect(&pal_fmt, 1, DepthMode_Always, 2 * j, 0, 1, 32, front, j, 0); break;
            case 19: for(j = 0; j < 64; j++) rect(&pal_fmt, 1, DepthMode_Always, j & 31, (j >> 5) * 32, 1, 32, front, j, 0); break;
            case 21:
                for(j = 0; j < 32; j++) rect(&pal_fmt, 1, DepthMode_Always, j, 0, 1, 16, front, j, 0);
                rect(&pal_fmt, 1, DepthMode_Always, 0, 16, 32, 16, front, 32, 0);
                break;
            case 15: case 16:
                for(j = 0; j < 32; j++) rect(&pal_fmt, 1, DepthMode_Always, j, 0, 1, 32, front, j, 0);
                for(j = 0; j < 16; j++) {
                    if(ok == 15) rect(&pal_fmt, 1, DepthMode_Always, 0, 2 * j + 1, 32, 1, front, 32 + j, 0);
                    else for(t = 0; t < 32; t++) rect(&pal_fmt, 1, DepthMode_Always, t, 2 * j + 1, 1, 1, front, 32 + 32 * j + t, 0);
                }
                break;
            }
            if(ok == 19 || ok == 23 || ok == 24 || (ok >= 110 && ok < 113)) {
                tiles_region(2);
                region_addr = MANY_TILES;
            }
            order_go("order", ok, ok == 19 || ok == 23 || ok == 24 || (ok >= 110 && ok < 113) ? 2 : 1);
            region_addr = ONE_TILE;
        }
        shad_decal = 0;
        bg_fmt = NULL;
        tex = tex_keep;
    }
    TM_REG_WR(FB_R_CTRL_addr, fb_r);
    printf("T end\n");
    return;
#endif

    /* ---- cut: how fast the ISP's side cuts the tag buffer into runs (2026-11-17). Twins: the same untextured
       sprites with compare ALWAYS (seen, so the background between them is cut into runs) and NEVER (only the
       background's 32 runs); the ISP's work is the same (section "ISP": failing or passing cost the same), so the
       difference of the ISP's bits is what the extra runs cost on its side, if anything. Placement k: K sprites
       1 x h at x = x0, x0 + 2, ... from line 0 (cut_place). Extra runs: 64, 128, 256, 384 (k 0-3, all 32 lines),
       128 in 16, 8 lines and 124 in 4 lines (k 4-6), 248 in 8 lines (k 7).
       cut k v 0 0: one tile; v 0 ALWAYS, 1 NEVER.
       cutn k W n d: the first n tiles (one above the other); one tile has placement k, the others W sprites 1x1
       that never pass (ISP work only, 19 each); d = v + 2 x (the placement's tile is the last, else the first). */
#ifdef TM_CUT
    {
        static const int cut_place[8][3] = { { 1, 32, 1 }, { 2, 32, 1 }, { 4, 32, 1 }, { 6, 32, 1 },
                                             { 4, 16, 1 }, { 8, 8, 1 }, { 16, 4, 0 }, { 16, 8, 0 } };     /* K, h, x0 */
        static const int cw[4] = { 0, 8, 16, 32 };
        int ck, cv, cn, wi, cl, t, j;
        for(ck = 0; ck < 8; ck++)
            for(cv = 0; cv < 2; cv++) {
                ta_list_begin(ListType_Opaque);
                for(j = 0; j < cut_place[ck][0]; j++)
                    rect(&formats[0], 1, cv ? DepthMode_Never : DepthMode_Always, cut_place[ck][2] + 2 * j, 0, 1, cut_place[ck][1], front, j, 0);
                measure("cut", ck, cv, 0, 0);
            }
        for(ck = 1; ck <= 2; ck++)
            for(cl = 0; cl < 2; cl++)
                for(cn = 2; cn <= 3; cn++) {
                    if(cl && cn == 3)
                        continue;
                    for(wi = 0; wi < 4; wi++) {
                        if(cl && (wi == 1 || wi == 2))
                            continue;
                        for(cv = 0; cv < 2; cv++) {
                            tiles_region(cn);
                            region_addr = MANY_TILES;
                            ta_list_begin(ListType_Opaque);
                            for(t = 0; t < cn; t++) {
                                const int x = (t / SETUP_TILES_Y) * 32, y = (t % SETUP_TILES_Y) * 32;
                                if(t == (cl ? cn - 1 : 0))
                                    for(j = 0; j < cut_place[ck][0]; j++)
                                        rect(&formats[0], 1, cv ? DepthMode_Never : DepthMode_Always, x + cut_place[ck][2] + 2 * j, y, 1, cut_place[ck][1], front, j, 0);
                                else
                                    for(j = 0; j < cw[wi]; j++)
                                        rect(&formats[0], 1, DepthMode_Never, x + (j & 31), y + (j >> 5), 1, 1, front, j, 0);
                            }
                            measure("cutn", ck, cw[wi], cn, cv + 2 * cl);
                        }
                    }
                }
        region_addr = ONE_TILE;
    }
    TM_REG_WR(FB_R_CTRL_addr, fb_r);
    printf("T end\n");
    return;
#endif

    /* ---- pfetch k n: is the per-primitive resource behind rows (run 36) a parameter fetch shared by ISP and
       TSP (2026-11-17)? 32 rows of 32x1 sprites a tile, n tiles (32, 64: the pace is the difference). Parameter
       size without setup work: an offset colour of 0 costs no setup (offs3, vol2off) but the sprite's parameters
       are 4 words longer. VRAM traffic beside it: the write-out (16 bit framebuffer: half; no write-out: none).
       k 0 untextured (as rows); 1 untextured, 565 framebuffer; 2 untextured, no write-out but the last tile;
       3 565; 4 565 with the offset bit and an offset colour of 0; 5 565 with an offset colour (as rows);
       6 untextured + 32 primitives that never pass, untextured; 7 the same with those 565 with an offset of 0. */
    {
        const uint32_t fbw = TM_REG_RD(FB_W_CTRL_addr);
        static const int pn[2] = { 32, 64 }, pf[8] = { 0, 0, 0, 2, 4, 4, 0, 0 };
        int pk, pi, t, j;
        for(pk = 0; pk < 8; pk++)
            for(pi = 0; pi < 2; pi++) {
                TM_REG_WR(FB_W_CTRL_addr, pk == 1 ? ((fbw & ~15u) | 1u) : fbw);
                region_nowo = pk == 2;
                sprite_offs = pk == 4 || pk == 7 ? 0 : 0x00202020u;
                tiles_region(pn[pi]);
                region_addr = MANY_TILES;
                ta_list_begin(ListType_Opaque);
                for(t = 0; t < pn[pi]; t++) {
                    const int x = (t / SETUP_TILES_Y) * 32, y = (t % SETUP_TILES_Y) * 32;
                    if(pk >= 6)
                        for(j = 0; j < 32; j++)
                            rect(&formats[pk == 7 ? 4 : 0], 1, DepthMode_Never, x + j, y, 1, 1, front, j, 0);
                    for(j = 0; j < 32; j++)
                        rect(&formats[pf[pk]], 1, DepthMode_Always, x, y + j, 32, 1, front, j, 0);
                }
                measure("pfetch", pk, pn[pi], 0, 0);
            }
        TM_REG_WR(FB_W_CTRL_addr, fbw);
        region_nowo = 0;
        sprite_offs = 0x00202020u;
        region_addr = ONE_TILE;
    }
#ifdef TM_PFETCH
    TM_REG_WR(FB_R_CTRL_addr, fb_r);
    printf("T end\n");
    return;
#endif

    /* ---- rows k n E: what makes 32 sprites of 32x1 a tile cost 1736 a tile in a render of many tiles (ispq)
       (2026-11-17)? 1736 / 32 = 54 a primitive = the TSP's setup (39) + the ISP's (~15), as if one setup engine
       served both; or a span stage that pays per change of primitive. E primitives that never pass the depth test
       (1x1 sprites, compare NEVER) are ISP work only, no runs and no TSP setup: with one shared engine each adds
       its ISP setup to the tile's time, with a span stage they add nothing (the ISP stays below the TSP's pace).
       n tiles (32, 64: the pace is the difference). k 0 32 rows of 32x1, untextured, E 0 16 32 64; 1 the same 565;
       2 565 with offset; 3 untextured with DCalcCtrl 1 (+5 of TSP setup); 4 the rows as quads (strips of two
       triangles); 5 control: 4 rows of 32x8 (write-out bound), E 0 32 64. */
    {
        static const int rn[2] = { 32, 64 }, rE[4] = { 0, 16, 32, 64 };
        static const int rf[5] = { 0, 2, 4, 0, 0 };
        int rk, ri, re, t, j;
        for(rk = 0; rk < 6; rk++)
            for(re = 0; re < 4; re++) {
                if((rk >= 1 && rk <= 4 && re > 0) || (rk == 5 && re == 1))
                    continue;
                for(ri = 0; ri < 2; ri++) {
                    dcalc_ctrl = rk == 3;
                    tiles_region(rn[ri]);
                    region_addr = MANY_TILES;
                    ta_list_begin(ListType_Opaque);
                    for(t = 0; t < rn[ri]; t++) {
                        const int x = (t / SETUP_TILES_Y) * 32, y = (t % SETUP_TILES_Y) * 32;
                        for(j = 0; j < rE[re]; j++)
                            rect(&formats[0], 1, DepthMode_Never, x + (j & 31), y + (j >> 5) * 2, 1, 1, front, j, 0);
                        if(rk == 5)
                            for(j = 0; j < 4; j++)
                                rect(&formats[0], 1, DepthMode_Always, x, y + 8 * j, 32, 8, front, j, 0);
                        else
                            for(j = 0; j < 32; j++)
                                rect(&formats[rk < 5 ? rf[rk < 4 ? rk : 0] : 0], rk != 4, DepthMode_Always, x, y + j, 32, 1, front, j, 0);
                    }
                    measure("rows", rk, rn[ri], rE[re], 0);
                }
            }
        dcalc_ctrl = 0;
        region_addr = ONE_TILE;
    }
#ifdef TM_ROWS
    TM_REG_WR(FB_R_CTRL_addr, fb_r);
    printf("T end\n");
    return;
#endif

    /* ---- ispq k n: how far the ISP runs ahead of the TSP, and in what unit (2026-11-17). The first n tiles
       (KallistiOS's order), each with: k 0 nothing but the background (0888 framebuffer); 1 the same with a 565
       framebuffer (the TSP's tile then takes ~1040, not ~1360); 2 one sprite over the tile (1 primitive, 32
       runs); 3 32 sprites of 32x1 (32 primitives, 32 runs); 4 4 sprites of 8x32 (4 primitives, 128 runs); 5 32
       sprites of 1x32 (32 primitives, 1024 runs); 6 4 sprites of 32x8 (4 primitives, 32 runs); 7 2 sprites of
       32x16 (2 primitives, 32 runs); 8 2 sprites of 16x32 (2 primitives, 64 runs). The ISP's bit against the TSP's: the ISP's lead in time, and
       in tiles of the TSP's pace. A queue of tiles leads by the same number of tiles in every k; a queue of runs
       by fewer tiles the more runs a tile has; a queue of primitives tells 2 from 3. */
    {
        const uint32_t fbw = TM_REG_RD(FB_W_CTRL_addr);
        static const int qn[4] = { 8, 16, 32, 64 };
        int qk, qi, t, j;
        for(qk = 0; qk < 9; qk++)
            for(qi = 0; qi < 4; qi++) {
                TM_REG_WR(FB_W_CTRL_addr, qk == 1 ? ((fbw & ~15u) | 1u) : fbw);
                tiles_region(qn[qi]);
                region_addr = MANY_TILES;
                ta_list_begin(ListType_Opaque);
                for(t = 0; t < qn[qi]; t++) {
                    const int x = (t / SETUP_TILES_Y) * 32, y = (t % SETUP_TILES_Y) * 32;
                    if(qk == 2)
                        rect(&formats[0], 1, DepthMode_Always, x, y, 32, 32, front, t, 0);
                    else if(qk == 3)
                        for(j = 0; j < 32; j++)
                            rect(&formats[0], 1, DepthMode_Always, x, y + j, 32, 1, front, j, 0);
                    else if(qk == 4)
                        for(j = 0; j < 4; j++)
                            rect(&formats[0], 1, DepthMode_Always, x + 8 * j, y, 8, 32, front, j, 0);
                    else if(qk == 5)
                        for(j = 0; j < 32; j++)
                            rect(&formats[0], 1, DepthMode_Always, x + j, y, 1, 32, front, j, 0);
                    else if(qk == 6 || qk == 7)
                        for(j = 0; j < (qk == 6 ? 4 : 2); j++)
                            rect(&formats[0], 1, DepthMode_Always, x, y + j * (qk == 6 ? 8 : 16), 32, qk == 6 ? 8 : 16, front, j, 0);
                    else if(qk == 8)
                        for(j = 0; j < 2; j++)
                            rect(&formats[0], 1, DepthMode_Always, x + 16 * j, y, 16, 32, front, j, 0);
                }
                measure("ispq", qk, qn[qi], 0, 0);
            }
        TM_REG_WR(FB_W_CTRL_addr, fbw);
        region_addr = ONE_TILE;
    }
#ifdef TM_ISPQ
    TM_REG_WR(FB_R_CTRL_addr, fb_r);
    printf("T end\n");
    return;
#endif

    /* ---- spantex3 (100 w + r) L pass K: is the write-out behind spantex's uneven steps and the cost of slow lines?
       w 0: 16 bit framebuffer, written out (as spantex); 1: 16 bit, not written out (no-write-out bit in every
       entry); 2: 0888 framebuffer, written out (about 1358 a tile instead of 1045). r: the lines before the burst,
       0 all T (565); 1 a 565 sprite over 0 .. 19; 2 8 texels a pixel over 0 .. 3; 3 8 texels a pixel over 0 .. 19. */
    {
        const uint32_t fbw = TM_REG_RD(FB_W_CTRL_addr);
        static const int rf[4] = { 3, 3, 23, 23 }, rK[4] = { 0, 20, 4, 20 }, xL[7] = { 0, 2, 4, 6, 8, 10, 12 };
        int ps, wo, ri, li;
        shadow_bit = 1; shad_scale = 0x180;
        for(ps = 0; ps < 2; ps++)
            for(wo = 0; wo < 3; wo++) {
                TM_REG_WR(FB_W_CTRL_addr, wo == 2 ? fbw : ((fbw & ~15u) | 1u));
                region_nowo = wo == 1;
                for(ri = 0; ri < 4; ri++)
                    for(li = 0; li < 7; li++) {
                        spantex_scene(rf[ri], rK[ri], xL[li]);
                        measure("spantex3", 100 * wo + ri, xL[li], ps, rK[ri]);
                    }
            }
        region_nowo = 0;
        shadow_bit = 0; shad_scale = 1;
        TM_REG_WR(FB_W_CTRL_addr, fbw);
        region_addr = ONE_TILE;
    }
#ifdef TM_SPANTEX3
    TM_REG_WR(FB_R_CTRL_addr, fb_r);
    printf("T end\n");
    return;
#endif
    /* ---- spantex f L pass: is texturing after the queue of runs started ahead (about 150 to 200 pixels)? 64 tiles,
       each: a 565 triangle T over the tile (shadow bit, cheap shadow), a sprite U of 32x20 over lines 0 .. 19 in
       format f (3: 565, 1.01 a pixel; 20: YUV422 bilinear, 2.00, a clock more once the texels are in; 23: 565 with
       8 texels a pixel, 3.27, texture memory), and 15 sheets of 1 x L at columns 1, 3, .. 29 over lines 20 .. 20 + L
       - 1: a burst of 30 L more runs of T right after U's lines. If the texturing is after the queue, U's pixels in
       it take longer to drain and more of the burst is hidden; if it is before, the same or less. */
    {
        const uint32_t fbw = TM_REG_RD(FB_W_CTRL_addr);
        static const int tf[3] = { 3, 20, 23 }, tL[7] = { 0, 2, 4, 6, 8, 10, 12 };
        int ps, fi, li, t;
        TM_REG_WR(FB_W_CTRL_addr, (fbw & ~15u) | 1u);
        shadow_bit = 1; shad_scale = 0x180;
        for(ps = 0; ps < 2; ps++)
            for(fi = 0; fi < 3; fi++)
                for(li = 0; li < 7; li++) {
                    const format_t *fm = &formats[3];
                    tiles_region(64);
                    region_addr = MANY_TILES;
                    ta_list_begin(ListType_Opaque);
                    for(t = 0; t < 64; t++) {
                        const int x0 = (t / SETUP_TILES_Y) * 32, y0 = (t % SETUP_TILES_Y) * 32;
                        static const int cx[3] = { 0, 64, 0 }, cy[3] = { 0, 0, 64 };
                        PCW pcw; ISP_TSP isp; TSP tsp; TCW tcw;
                        header(fm, DepthMode_Always, &pcw, &isp, &tsp, &tcw);
                        pcw.ParaType = ParamType_Polygon_or_Modifier_Volume;
                        pcw.Group_En = 1;
                        pcw.Strip_Len = 1;
                        ta_polygon(pcw, isp, tsp, tcw);
                        for(n = 0; n < 3; n++) {
                            const int vx = x0 + cx[n], vy = y0 + cy[n];
                            ta_vertex3(f32b_int(vx), f32b_int(vy), front, f32b_scaled(vx, -8), f32b_scaled(vy, -8),
                                       0xffc0c0c0u, 0x00202020u, n == 2);
                        }
                        rect(&formats[tf[fi]], 1, DepthMode_Always, x0, y0, 32, 20, front, 0, 0);     /* U */
                    }
                    ta_list_begin(ListType_Opaque_Modifier_Volume);
                    for(t = 0; t < 64; t++) {
                        const int x0 = (t / SETUP_TILES_Y) * 32, y0 = (t % SETUP_TILES_Y) * 32;
                        if(tL[li])
                            for(n = 0; n < 15; n++)
                                sheet(VolumeMode_Inside_Last, x0 + 2 * n + 1, y0 + 20, 1, tL[li]);
                    }
                    measure("spantex", tf[fi], tL[li], ps, 0);
                }
        /* spantex2 K L pass: the same with U (8 texels a pixel) over lines 0 .. K - 1 only, so that lines K .. 19 are
           T's, fast (565), right before the burst. If the queue is before the texturing, those lines fill it again
           and the burst is hidden as after 565 lines (K 0); if it is after, the fast lines cannot fill it (both ends
           go at a pixel a clock) and nothing is hidden, whatever K. */
        {
            static const int tK[5] = { 0, 4, 10, 16, 20 }, tL2[4] = { 0, 4, 8, 12 };
            int ki;
            for(ps = 0; ps < 2; ps++)
                for(ki = 0; ki < 5; ki++)
                    for(li = 0; li < 4; li++) {
                        const format_t *fm = &formats[3];
                        tiles_region(64);
                        region_addr = MANY_TILES;
                        ta_list_begin(ListType_Opaque);
                        for(t = 0; t < 64; t++) {
                            const int x0 = (t / SETUP_TILES_Y) * 32, y0 = (t % SETUP_TILES_Y) * 32;
                            static const int cx[3] = { 0, 64, 0 }, cy[3] = { 0, 0, 64 };
                            PCW pcw; ISP_TSP isp; TSP tsp; TCW tcw;
                            header(fm, DepthMode_Always, &pcw, &isp, &tsp, &tcw);
                            pcw.ParaType = ParamType_Polygon_or_Modifier_Volume;
                            pcw.Group_En = 1;
                            pcw.Strip_Len = 1;
                            ta_polygon(pcw, isp, tsp, tcw);
                            for(n = 0; n < 3; n++) {
                                const int vx = x0 + cx[n], vy = y0 + cy[n];
                                ta_vertex3(f32b_int(vx), f32b_int(vy), front, f32b_scaled(vx, -8), f32b_scaled(vy, -8),
                                           0xffc0c0c0u, 0x00202020u, n == 2);
                            }
                            if(tK[ki])
                                rect(&formats[23], 1, DepthMode_Always, x0, y0, 32, tK[ki], front, 0, 0);     /* U */
                        }
                        ta_list_begin(ListType_Opaque_Modifier_Volume);
                        for(t = 0; t < 64; t++) {
                            const int x0 = (t / SETUP_TILES_Y) * 32, y0 = (t % SETUP_TILES_Y) * 32;
                            if(tL2[li])
                                for(n = 0; n < 15; n++)
                                    sheet(VolumeMode_Inside_Last, x0 + 2 * n + 1, y0 + 20, 1, tL2[li]);
                        }
                        measure("spantex2", tK[ki], tL2[li], ps, 0);
                    }
        }
        shadow_bit = 0; shad_scale = 1;
        TM_REG_WR(FB_W_CTRL_addr, fbw);
        region_addr = ONE_TILE;
    }
#ifdef TM_SPANTEX
    TM_REG_WR(FB_R_CTRL_addr, fb_r);
    printf("T end\n");
    return;
#endif
    /* ---- share f v L pass: do triangle setup and run starts share the TSP's arithmetic? 64 tiles, f 2 (565) or 4
       (565 with offset colour), over each tile a triangle T as in spanshad (shadow bit, cheap shadow). On lines
       0 .. L - 1:
         v 0: 15 sheets of 1 x L at columns 1, 3, .. 29: 31 runs a line, paced by run starts
         v 1: v 0 and a 16th sheet at column 31: 32 runs, all of T
         v 2: v 0 and a sprite of 1x1 at column 31 on each line: 32 runs, one of a triangle of its own (a setup a line)
         v 3: only the sprites of v 2 (lines paced by shading and setups)
         v 4: only the 16th sheet of v 1
         v 5: v 0 and one sprite of 1 x L at column 31: the runs and triangle changes of v 2, one setup a tile
         v 6: only the sprite of v 5
       v 2 - v 1 a line is what a triangle's setup adds to a line paced by run starts: about a setup if the two share
       the arithmetic, little if the setup is made alongside. v 3 - v 4 the same on lines paced by shading. */
    {
        const uint32_t fbw = TM_REG_RD(FB_W_CTRL_addr);
        static const int sf[2] = { 2, 4 }, sL[4] = { 8, 16, 24, 32 };
        int ps, fi, vv, li, t, y;
        TM_REG_WR(FB_W_CTRL_addr, (fbw & ~15u) | 1u);
        shadow_bit = 1; shad_scale = 0x180;
        for(ps = 0; ps < 2; ps++)
            for(fi = 0; fi < 2; fi++)
                for(vv = 0; vv < 7; vv++)
                    for(li = 0; li < 4; li++) {
                        const format_t *fm = &formats[sf[fi]];
                        const int L = sL[li];
                        tiles_region(64);
                        region_addr = MANY_TILES;
                        ta_list_begin(ListType_Opaque);
                        for(t = 0; t < 64; t++) {
                            const int x0 = (t / SETUP_TILES_Y) * 32, y0 = (t % SETUP_TILES_Y) * 32;
                            static const int cx[3] = { 0, 64, 0 }, cy[3] = { 0, 0, 64 };
                            PCW pcw; ISP_TSP isp; TSP tsp; TCW tcw;
                            header(fm, DepthMode_Always, &pcw, &isp, &tsp, &tcw);
                            pcw.ParaType = ParamType_Polygon_or_Modifier_Volume;
                            pcw.Group_En = 1;
                            pcw.Strip_Len = 1;
                            ta_polygon(pcw, isp, tsp, tcw);
                            for(n = 0; n < 3; n++) {
                                const int vx = x0 + cx[n], vy = y0 + cy[n];
                                ta_vertex3(f32b_int(vx), f32b_int(vy), front, f32b_scaled(vx, -8), f32b_scaled(vy, -8),
                                           0xffc0c0c0u, 0x00202020u * (uint32_t)(n + 1), n == 2);
                            }
                            if(vv == 2 || vv == 3)
                                for(y = 0; y < L; y++)
                                    rect(fm, 1, DepthMode_Always, x0 + 31, y0 + y, 1, 1, front, 0, 0);
                            if(vv == 5 || vv == 6)
                                rect(fm, 1, DepthMode_Always, x0 + 31, y0, 1, L, front, 0, 0);
                        }
                        ta_list_begin(ListType_Opaque_Modifier_Volume);
                        for(t = 0; t < 64; t++) {
                            const int x0 = (t / SETUP_TILES_Y) * 32, y0 = (t % SETUP_TILES_Y) * 32;
                            if(vv <= 2 || vv == 5)
                                for(n = 0; n < 15; n++)
                                    sheet(VolumeMode_Inside_Last, x0 + 2 * n + 1, y0, 1, L);
                            if(vv == 1 || vv == 4)
                                sheet(VolumeMode_Inside_Last, x0 + 31, y0, 1, L);
                        }
                        measure("share", sf[fi], vv, L, ps);
                    }
        shadow_bit = 0; shad_scale = 1;
        TM_REG_WR(FB_W_CTRL_addr, fbw);
        region_addr = ONE_TILE;
    }
#ifdef TM_SHARE
    TM_REG_WR(FB_R_CTRL_addr, fb_r);
    printf("T end\n");
    return;
#endif
    /* ---- offs2 f q a b: does the offset colour share anything with mipmapping? 565 Gouraud f 3, offset 5,
       mipmapped point 7, offset mipmapped point 48. q 0: setup, one tile, a = layout (2: 1 quad, 5: 1024 quads of
       1x1), b 0; q 1: run pitch, 64 tiles, a triangle cut into 1-pixel runs by 15 cheap-shadow sheets over lines
       0 .. a - 1 (a 24 or 32), pass b; offset colours 0x202020 (n + 1). */
    {
        const uint32_t fbw = TM_REG_RD(FB_W_CTRL_addr);
        static const int of[4] = { 3, 5, 7, 48 };
        int fi, li, ps, t;
        for(fi = 0; fi < 4; fi++)
            for(li = 0; li < 2; li++) {
                cur = &formats[of[fi]]; cur_own = 0;
                ta_list_begin(ListType_Opaque);
                layout(li ? 5 : 2);
                measure("offs2", of[fi], 0, li ? 5 : 2, 0);
            }
        cur = &formats[0];
        TM_REG_WR(FB_W_CTRL_addr, (fbw & ~15u) | 1u);
        shadow_bit = 1; shad_scale = 0x180;
        for(ps = 0; ps < 2; ps++)
            for(fi = 0; fi < 4; fi++)
                for(li = 0; li < 2; li++) {
                    const format_t *fm = &formats[of[fi]];
                    const int L = li ? 32 : 24;
                    tiles_region(64);
                    region_addr = MANY_TILES;
                    ta_list_begin(ListType_Opaque);
                    for(t = 0; t < 64; t++) {
                        const int x0 = (t / SETUP_TILES_Y) * 32, y0 = (t % SETUP_TILES_Y) * 32;
                        static const int cx[3] = { 0, 64, 0 }, cy[3] = { 0, 0, 64 };
                        PCW pcw; ISP_TSP isp; TSP tsp; TCW tcw;
                        header(fm, DepthMode_Always, &pcw, &isp, &tsp, &tcw);
                        pcw.ParaType = ParamType_Polygon_or_Modifier_Volume;
                        pcw.Group_En = 1;
                        pcw.Strip_Len = 1;
                        ta_polygon(pcw, isp, tsp, tcw);
                        for(n = 0; n < 3; n++) {
                            const int vx = x0 + cx[n], vy = y0 + cy[n];
                            ta_vertex3(f32b_int(vx), f32b_int(vy), front, f32b_scaled(vx, -8), f32b_scaled(vy, -8),
                                       0xffc0c0c0u, 0x00202020u * (uint32_t)(n + 1), n == 2);
                        }
                    }
                    ta_list_begin(ListType_Opaque_Modifier_Volume);
                    for(t = 0; t < 64; t++) {
                        const int x0 = (t / SETUP_TILES_Y) * 32, y0 = (t % SETUP_TILES_Y) * 32;
                        for(n = 0; n < 15; n++)
                            sheet(VolumeMode_Inside_Last, x0 + 2 * n + 1, y0, 1, L);
                    }
                    measure("offs2", of[fi], 1, L, ps);
                }
        shadow_bit = 0; shad_scale = 1;
        TM_REG_WR(FB_W_CTRL_addr, fbw);
        region_addr = ONE_TILE;
    }
    /* ---- offs3 f o L: what makes an offset colour 0? One tile, 565 flat (f 2, 4 with offset) or Gouraud (3, 5 with
       offset), layout L 2 (1 quad) or 11 (256 quads of 2x2: both triangles of a quad seen), offset colours offs_mode o
       (0 zero, 1 0x202020, 3 alpha only, 4 blue only, 5 vertex 0 only, 6 vertex 3 only). A quad is a strip v0 (0,0),
       v1 (w,0), v2 (0,h), v3 (w,h): triangles v0 v1 v2 (flat colour of v2) and v1 v2 v3 (of v3). */
    {
        static const int o3[6] = { 0, 1, 3, 4, 5, 6 }, f3[4] = { 2, 4, 3, 5 };
        int fi, oi, li;
        for(fi = 0; fi < 4; fi++)
            for(oi = 0; oi < 6; oi++)
                for(li = 0; li < 2; li++) {
                    if((f3[fi] == 2 || f3[fi] == 3) && oi > 1)
                        continue;
                    offs_mode = o3[oi];
                    cur = &formats[f3[fi]]; cur_own = 0;
                    ta_list_begin(ListType_Opaque);
                    layout(li ? 11 : 2);
                    measure("offs3", f3[fi], o3[oi], li ? 11 : 2, 0);
                }
        offs_mode = -1; cur = &formats[0];
    }
#ifdef TM_OFFS
    TM_REG_WR(FB_R_CTRL_addr, fb_r);
    printf("T end\n");
    return;
#endif
    /* ---- vol2off k o f Lm: does a polygon with two volumes pay for its offset colour, and is the offset colour seen?
       k 0: ordinary polygons (shadow bit off, FPU_SHAD_SCALE 1); 1: with two volumes (FPU_SHAD_SCALE 0x080: not
       intensity mode). o: offset colour 0 zero, 1 0x202020, 2 0x101010 (k + 1) at vertex k (both sets alike). f 2 (565
       flat) or 4 (565 flat with offset colour). Lm = 10 L + m: layout 2 (1 quad) or 5 (1024 quads 1x1, 2048
       triangles); m 0 no volume, 1 inside a sheet over the tile (second set). One tile; the logged pixels show
       what was drawn. */
    {
        static const int vf[2] = { 2, 4 }, vl[2] = { 2, 5 };
        int kq, o, fi, li, m;
        for(kq = 0; kq < 2; kq++)
            for(o = 0; o < 3; o++)
                for(fi = 0; fi < 2; fi++)
                    for(li = 0; li < 2; li++)
                        for(m = 0; m < 2; m++) {
                            shad_scale = kq ? 0x080 : 1; shadow_bit = kq; bg_shadow = 0; two_volumes = kq;
                            offs_mode = o;
                            cur = &formats[vf[fi]]; cur_own = 0;
                            ta_list_begin(ListType_Opaque);
                            layout(vl[li]);
                            if(m) {
                                ta_list_begin(ListType_Opaque_Modifier_Volume);
                                sheet(VolumeMode_Inside_Last, 0, 0, 32, 32);
                            }
                            measure("vol2off", kq, o, vf[fi], 10 * vl[li] + m);
                        }
        offs_mode = -1; shad_scale = 1; shadow_bit = 0; two_volumes = 0; cur = &formats[0];
    }
    /* ---- vol2pitch f o L pass: spanshad's two-volume scenes (m 5, 6) again, now with FPU_SHAD_SCALE 0x080 (spanshad
       had 0x180, intensity mode, and drew them in the base colour only). 64 tiles, a 565 triangle with two volumes
       over each, cut into 1-pixel runs by 15 sheets of 1 x L at odd columns; f 2 or 4 (offset colour), o offset
       colour 0 or 0x202020 in both sets. 16 bit framebuffer as in spanshad. */
    {
        const uint32_t fbw = TM_REG_RD(FB_W_CTRL_addr);
        static const int sL[3] = { 16, 24, 32 };
        int ps, fi, o, li, t;
        TM_REG_WR(FB_W_CTRL_addr, (fbw & ~15u) | 1u);
        shadow_bit = 1; shad_scale = 0x080;
        for(ps = 0; ps < 2; ps++)
            for(fi = 0; fi < 2; fi++)
                for(o = 0; o < 2; o++)
                    for(li = 0; li < 3; li++) {
                        const format_t *fm = &formats[fi ? 4 : 2];
                        tiles_region(64);
                        region_addr = MANY_TILES;
                        ta_list_begin(ListType_Opaque);
                        for(t = 0; t < 64; t++) {
                            const int x0 = (t / SETUP_TILES_Y) * 32, y0 = (t % SETUP_TILES_Y) * 32;
                            static const int cx[3] = { 0, 64, 0 }, cy[3] = { 0, 0, 64 };
                            PCW pcw; ISP_TSP isp; TSP tsp; TCW tcw;
                            TA_PolyParam3 pp;
                            header(fm, DepthMode_Always, &pcw, &isp, &tsp, &tcw);
                            pcw.ParaType = ParamType_Polygon_or_Modifier_Volume;
                            pcw.Group_En = 1;
                            pcw.Strip_Len = 1;
                            pcw.Volume = 1;
                            isp.Texture = 1;
                            isp.Offset = fm->offset;
                            memset(&pp, 0, sizeof(pp));
                            pp.pcw = pcw; pp.isp = isp; pp.tsp = tsp; pp.tcw = tcw; pp.tsp1 = tsp; pp.tcw1 = tcw;
                            ta_send(&pp, sizeof(pp));
                            for(n = 0; n < 3; n++) {
                                const int vx = x0 + cx[n], vy = y0 + cy[n];
                                vertex11_t vv;
                                memset(&vv, 0, sizeof(vv));
                                vv.pcw = pcw_vertex(n == 2);
                                vv.xyz[0] = f32b_int(vx); vv.xyz[1] = f32b_int(vy); vv.xyz[2] = front;
                                vv.u0 = vv.u1 = f32b_scaled(vx, -8);
                                vv.v0 = vv.v1 = f32b_scaled(vy, -8);
                                vv.BaseCol0 = vv.BaseCol1 = 0xffc0c0c0u;
                                vv.OffsCol0 = vv.OffsCol1 = o ? 0x00202020u : 0;
                                ta_send(&vv, sizeof(vv));
                            }
                        }
                        ta_list_begin(ListType_Opaque_Modifier_Volume);
                        for(t = 0; t < 64; t++) {
                            const int x0 = (t / SETUP_TILES_Y) * 32, y0 = (t % SETUP_TILES_Y) * 32;
                            for(n = 0; n < 15; n++)
                                sheet(VolumeMode_Inside_Last, x0 + 2 * n + 1, y0, 1, sL[li]);
                        }
                        measure("vol2pitch", fi ? 4 : 2, o, sL[li], ps);
                    }
        shadow_bit = 0; shad_scale = 1;
        TM_REG_WR(FB_W_CTRL_addr, fbw);
        region_addr = ONE_TILE;
    }
#ifdef TM_VOL2
    TM_REG_WR(FB_R_CTRL_addr, fb_r);
    printf("T end\n");
    return;
#endif

    /* ---- lineshare v o L pass: is part of a run start made once per line and triangle? Untextured sprites, each tile
       of the first 64 the same, nine runs of the first L lines at columns o .. o + 9 and one to the end of the line:
         v 0 (R): a sprite T over the whole tile, sprites S1..S4 of 1 x L in front at o + 1, 3, 5, 7: on a line T has
                  five runs (its first and four more) and S1..S4 one each;
         v 1 (D): the same runs from nine sprites: U0 over columns 0 .. o, U1..U3 of 1 x L at o + 2, 4, 6, U4 from
                  o + 8 to the end of the line, and S1..S4: every run is a sprite's only run on the line.
       The lines from L on: T (R) or the background (D). o 0 or 16: the same runs further right. The slope over L
       is the cost of a line of these runs; the setups (5 against 9 sprites a tile) drop out. 16 bit framebuffer. */
    {
        const uint32_t fbw = TM_REG_RD(FB_W_CTRL_addr);
        static const int lL[4] = { 8, 16, 24, 32 };
        int vv, oi, li, ps, t;
        TM_REG_WR(FB_W_CTRL_addr, (fbw & ~15u) | 1u);
        for(ps = 0; ps < 2; ps++)
            for(vv = 0; vv < 2; vv++)
                for(oi = 0; oi < 2; oi++)
                    for(li = 0; li < 4; li++) {
                        const int o = oi * 16, L = lL[li];
                        tiles_region(64);
                        region_addr = MANY_TILES;
                        ta_list_begin(ListType_Opaque);
                        for(t = 0; t < 64; t++) {
                            const int x0 = (t / SETUP_TILES_Y) * 32, y0 = (t % SETUP_TILES_Y) * 32;
                            if(vv == 0)
                                rect(&formats[0], 1, DepthMode_Always, x0, y0, 32, 32, front, 0, 0);
                            else {
                                rect(&formats[0], 1, DepthMode_Always, x0, y0, o + 1, L, front, 1, 0);
                                for(n = 1; n <= 3; n++)
                                    rect(&formats[0], 1, DepthMode_Always, x0 + o + 2 * n, y0, 1, L, front, 1 + n, 0);
                                rect(&formats[0], 1, DepthMode_Always, x0 + o + 8, y0, 24 - o, L, front, 5, 0);
                            }
                            for(n = 0; n < 4; n++)
                                rect(&formats[0], 1, DepthMode_Always, x0 + o + 1 + 2 * n, y0, 1, L, front, 6 + n, 0);
                        }
                        measure("lineshare", vv, o, L, ps);
                    }
        /* lineshare2 f (10 K + v) L pass: the same, better made. Format f 0 (untextured) or 4 (565 with offset colour:
           run starts of about 8 clocks against about 45 of shading a line, so the lines are bound by run starts),
           K 3 or 4 sprites in front, and in D (v 1) a sprite T' over the whole tile behind everything, hidden on the
           first L lines, so that the lines from L on are the same in R and D (T, or T'). R has K + 1 first runs and K
           repeated runs of T a line, D has 2K + 1 first runs: R - D a line is K (repeated - first). Format 2 (565
           without offset colour) added later: 7 planes against 5 (format 0) and 11 (format 4). */
        {
            static const int fmt2[3] = { 0, 2, 4 };
            int fi2, K;
            for(ps = 0; ps < 2; ps++)
                for(fi2 = 0; fi2 < 3; fi2++)
                    for(K = 3; K <= 4; K++)
                        for(vv = 0; vv < 2; vv++)
                            for(li = 0; li < 4; li++) {
                                const format_t *fm = &formats[fmt2[fi2]];
                                const int L = lL[li];
                                tiles_region(64);
                                region_addr = MANY_TILES;
                                ta_list_begin(ListType_Opaque);
                                for(t = 0; t < 64; t++) {
                                    const int x0 = (t / SETUP_TILES_Y) * 32, y0 = (t % SETUP_TILES_Y) * 32;
                                    rect(fm, 1, DepthMode_Always, x0, y0, 32, 32, front, 0, 0);          /* T, or T' */
                                    if(vv == 1) {
                                        for(n = 0; n < K; n++)                                          /* U0 .. U(K-1) */
                                            rect(fm, 1, DepthMode_Always, x0 + 2 * n, y0, 1, L, front, 1 + n, 0);
                                        rect(fm, 1, DepthMode_Always, x0 + 2 * K, y0, 32 - 2 * K, L, front, 1 + K, 0);   /* UK */
                                    }
                                    for(n = 0; n < K; n++)                                              /* S1 .. SK */
                                        rect(fm, 1, DepthMode_Always, x0 + 1 + 2 * n, y0, 1, L, front, 8 + n, 0);
                                }
                                measure("lineshare2", fmt2[fi2], 10 * K + vv, L, ps);
                            }
        }
        /* lineshare3 4 (10 M + v) L pass: is what a repeated run saves kept for the line, or only for the last few
           triangles? 565 with offset colour. R (v 0): T over the tile behind M sprites of 1 x L at columns 1 .. M, so
           that a pattern line is T, S1 .. SM, T and T's second run comes after M other triangles' runs. D (v 1): T'
           behind everything, U0 at column 0, S1 .. SM, U1 from column M + 1: the same runs, every one a first run.
           R - D a line is (repeated - first) for one run: the same for every M if it is kept for the line, 0 from
           some M on if only the last few triangles' are kept. */
        {
            static const int mM[5] = { 1, 2, 4, 6, 8 };
            int mi;
            for(ps = 0; ps < 2; ps++)
                for(mi = 0; mi < 5; mi++)
                    for(vv = 0; vv < 2; vv++)
                        for(li = 0; li < 4; li++) {
                            const format_t *fm = &formats[4];
                            const int L = lL[li], M = mM[mi];
                            tiles_region(64);
                            region_addr = MANY_TILES;
                            ta_list_begin(ListType_Opaque);
                            for(t = 0; t < 64; t++) {
                                const int x0 = (t / SETUP_TILES_Y) * 32, y0 = (t % SETUP_TILES_Y) * 32;
                                rect(fm, 1, DepthMode_Always, x0, y0, 32, 32, front, 0, 0);              /* T, or T' */
                                if(vv == 1) {
                                    rect(fm, 1, DepthMode_Always, x0, y0, 1, L, front, 1, 0);            /* U0 */
                                    rect(fm, 1, DepthMode_Always, x0 + M + 1, y0, 31 - M, L, front, 2, 0);   /* U1 */
                                }
                                for(n = 0; n < M; n++)                                                  /* S1 .. SM */
                                    rect(fm, 1, DepthMode_Always, x0 + 1 + n, y0, 1, L, front, 8 + n, 0);
                            }
                            measure("lineshare3", 4, 10 * M + vv, L, ps);
                        }
        }
        /* lineshare4 k (10 M + v) L pass: what bounds the distance over which lineshare3's saving holds: spans, triangles
           or pixels? 565 with offset colour, T over the tile behind everything; a pattern line is T at column 0, a middle
           part, and from column e on T again (v 0, R) or a sprite U in front (v 1, R'). R - R' a line is what T's
           second run on the line saves. Middle parts:
             k 1: M sprites of 1 x L at columns 1 .. M (M spans, M triangles, M pixels between T's runs; as lineshare3)
             k 2: M sprites of 2 x L at columns 1 .. 2M (M spans, M triangles, 2M pixels)
             k 3: a sprite Q over columns 1 .. 2M + 1 behind M sprites of 1 x L at columns 2, 4, .. 2M (2M + 1 spans,
                  M + 1 triangles, 2M + 1 pixels) */
        {
            static const int kk[8] = { 1, 1, 2, 2, 2, 3, 3, 3 }, mm[8] = { 5, 7, 3, 4, 6, 2, 3, 4 };
            int ci;
            for(ps = 0; ps < 2; ps++)
                for(ci = 0; ci < 8; ci++)
                    for(vv = 0; vv < 2; vv++)
                        for(li = 0; li < 4; li++) {
                            const format_t *fm = &formats[4];
                            const int L = lL[li], k = kk[ci], M = mm[ci];
                            const int e = k == 1 ? M + 1 : 2 * M + 1 + (k == 3);
                            tiles_region(64);
                            region_addr = MANY_TILES;
                            ta_list_begin(ListType_Opaque);
                            for(t = 0; t < 64; t++) {
                                const int x0 = (t / SETUP_TILES_Y) * 32, y0 = (t % SETUP_TILES_Y) * 32;
                                rect(fm, 1, DepthMode_Always, x0, y0, 32, 32, front, 0, 0);              /* T */
                                if(k == 3)
                                    rect(fm, 1, DepthMode_Always, x0 + 1, y0, 2 * M + 1, L, front, 1, 0);    /* Q */
                                for(n = 0; n < M; n++) {
                                    if(k == 1)
                                        rect(fm, 1, DepthMode_Always, x0 + 1 + n, y0, 1, L, front, 8 + n, 0);
                                    else if(k == 2)
                                        rect(fm, 1, DepthMode_Always, x0 + 1 + 2 * n, y0, 2, L, front, 8 + n, 0);
                                    else
                                        rect(fm, 1, DepthMode_Always, x0 + 2 + 2 * n, y0, 1, L, front, 8 + n, 0);
                                }
                                if(vv == 1)
                                    rect(fm, 1, DepthMode_Always, x0 + e, y0, 32 - e, L, front, 2, 0);       /* U */
                            }
                            measure("lineshare4", k, 10 * M + vv, L, ps);
                        }
        }
        /* lineshare5 s (10 M + v) L pass: lineshare3 and 4 in one sweep, M 1 .. 8, at two parities. 565 with offset
           colour, T (T' for v 2) over the tile behind everything; a pattern line is a first part over columns 0 .. s,
           M sprites S1 .. SM of 1 x L at columns s + 1 .. s + M, and a tail from column s + M + 1:
             v 0 (R):  T, S1 .. SM, T          v 1 (R'): T, S1 .. SM, U          v 2 (D): U0, S1 .. SM, U */
        {
            int sh, M;
            for(ps = 0; ps < 2; ps++)
                for(sh = 0; sh < 2; sh++)
                    for(M = 1; M <= 8; M++)
                        for(vv = 0; vv < 3; vv++)
                            for(li = 0; li < 4; li++) {
                                const format_t *fm = &formats[4];
                                const int L = lL[li], e = sh + M + 1;
                                tiles_region(64);
                                region_addr = MANY_TILES;
                                ta_list_begin(ListType_Opaque);
                                for(t = 0; t < 64; t++) {
                                    const int x0 = (t / SETUP_TILES_Y) * 32, y0 = (t % SETUP_TILES_Y) * 32;
                                    rect(fm, 1, DepthMode_Always, x0, y0, 32, 32, front, 0, 0);          /* T, or T' */
                                    if(vv == 2)
                                        rect(fm, 1, DepthMode_Always, x0, y0, sh + 1, L, front, 1, 0);   /* U0 */
                                    for(n = 0; n < M; n++)                                              /* S1 .. SM */
                                        rect(fm, 1, DepthMode_Always, x0 + sh + 1 + n, y0, 1, L, front, 8 + n, 0);
                                    if(vv >= 1)
                                        rect(fm, 1, DepthMode_Always, x0 + e, y0, 32 - e, L, front, 2, 0);   /* U */
                                }
                                measure("lineshare5", sh, 10 * M + vv, L, ps);
                            }
        }
        TM_REG_WR(FB_W_CTRL_addr, fbw);
        region_addr = ONE_TILE;
    }
#ifdef TM_LINE
    TM_REG_WR(FB_R_CTRL_addr, fb_r);
    printf("T end\n");
    return;
#endif

    /* ---- spanfmt f L pass: what a run start costs by format. In each of the first 64 tiles one triangle of format f
       covers the tile (shadow bit, cheap shadow), 15 opaque modifier volumes of one pixel's width (columns 1, 3, ..
       29) cut lines 0 .. L - 1 into 31 runs (30 of one pixel), L 0, 8, 16, 24, 32. The volumes are the same for
       every L but 0; what L adds is runs: the slope over L is 30 run starts a line. 16 bit framebuffer. */
    {
        const uint32_t fbw = TM_REG_RD(FB_W_CTRL_addr);
        static const int ff[6] = { 0, 1, 2, 3, 4, 5 };
        static const int fL[5] = { 0, 8, 16, 24, 32 };
        int fi, li, ps, t;
        TM_REG_WR(FB_W_CTRL_addr, (fbw & ~15u) | 1u);
        shadow_bit = 1; shad_scale = 0x180;
        for(ps = 0; ps < 2; ps++)
            for(fi = 0; fi < 6; fi++)
                for(li = 0; li < 5; li++) {
                    const format_t *fm = &formats[ff[fi]];
                    tiles_region(64);
                    region_addr = MANY_TILES;
                    ta_list_begin(ListType_Opaque);
                    for(t = 0; t < 64; t++) {
                        const int x0 = (t / SETUP_TILES_Y) * 32, y0 = (t % SETUP_TILES_Y) * 32;
                        static const int cx[3] = { 0, 64, 0 }, cy[3] = { 0, 0, 64 };
                        static const uint32_t col[3] = { 0xffc04040u, 0xff40c040u, 0xff4040c0u };
                        PCW pcw; ISP_TSP isp; TSP tsp; TCW tcw;
                        header(fm, DepthMode_Always, &pcw, &isp, &tsp, &tcw);
                        pcw.ParaType = ParamType_Polygon_or_Modifier_Volume;
                        pcw.Group_En = 1;
                        pcw.Strip_Len = 1;
                        ta_polygon(pcw, isp, tsp, tcw);
                        for(n = 0; n < 3; n++) {
                            const int vx = x0 + cx[n], vy = y0 + cy[n];
                            if(fm->textured)
                                ta_vertex3(f32b_int(vx), f32b_int(vy), front, f32b_scaled(vx * fm->scale, -8), f32b_scaled(vy * fm->scale, -8),
                                           col[n], 0x00202020u * (uint32_t)(n + 1), n == 2);
                            else
                                ta_vertex0(f32b_int(vx), f32b_int(vy), front, col[n], n == 2);
                        }
                    }
                    ta_list_begin(ListType_Opaque_Modifier_Volume);
                    for(t = 0; t < 64; t++) {
                        const int x0 = (t / SETUP_TILES_Y) * 32, y0 = (t % SETUP_TILES_Y) * 32;
                        if(fL[li])
                            for(n = 0; n < 15; n++)
                                sheet(VolumeMode_Inside_Last, x0 + 2 * n + 1, y0, 1, fL[li]);
                    }
                    measure("spanfmt", ff[fi], fL[li], ps, 0);
                }
        /* spanshad m L pass: what the pitch of run starts depends on. 565 triangle, cut as above over lines 0 .. L - 1.
           m 0: modulate (format 2); 1: decal (the base colour not used); 2: modulate alpha; 3: offset, modulate
           (format 4); 4: offset, decal; 5: two volumes (both sets 565 modulate); 6: two volumes with offset. m 5 and 6
           with FPU_SHAD_SCALE 0x080 (two-volume mode) since run27; run21 had 0x180 and drew them in the base colour. */
        {
            static const int sL[3] = { 16, 24, 32 };
            for(ps = 0; ps < 2; ps++)
                for(fi = 0; fi < 7; fi++)
                    for(li = 0; li < 3; li++) {
                        const format_t *fm = &formats[fi == 3 || fi == 4 || fi == 6 ? 4 : 2];
                        shad_scale = fi >= 5 ? 0x080 : 0x180;
                        tiles_region(64);
                        region_addr = MANY_TILES;
                        ta_list_begin(ListType_Opaque);
                        for(t = 0; t < 64; t++) {
                            const int x0 = (t / SETUP_TILES_Y) * 32, y0 = (t % SETUP_TILES_Y) * 32;
                            static const int cx[3] = { 0, 64, 0 }, cy[3] = { 0, 0, 64 };
                            PCW pcw; ISP_TSP isp; TSP tsp; TCW tcw;
                            header(fm, DepthMode_Always, &pcw, &isp, &tsp, &tcw);
                            pcw.ParaType = ParamType_Polygon_or_Modifier_Volume;
                            pcw.Group_En = 1;
                            pcw.Strip_Len = 1;
                            tsp.ShadInstr = fi == 1 || fi == 4 ? ShadInstr_Decal : fi == 2 ? ShadInstr_ModulateAlpha : ShadInstr_Modulate;
                            if(fi >= 5) {
                                TA_PolyParam3 pp;
                                memset(&pp, 0, sizeof(pp));
                                pcw.Volume = 1;
                                isp.Texture = 1;
                                isp.Offset = fm->offset;
                                pp.pcw = pcw; pp.isp = isp; pp.tsp = tsp; pp.tcw = tcw; pp.tsp1 = tsp; pp.tcw1 = tcw;
                                ta_send(&pp, sizeof(pp));
                                for(n = 0; n < 3; n++) {
                                    const int vx = x0 + cx[n], vy = y0 + cy[n];
                                    vertex11_t vv;
                                    memset(&vv, 0, sizeof(vv));
                                    vv.pcw = pcw_vertex(n == 2);
                                    vv.xyz[0] = f32b_int(vx); vv.xyz[1] = f32b_int(vy); vv.xyz[2] = front;
                                    vv.u0 = vv.u1 = f32b_scaled(vx, -8);
                                    vv.v0 = vv.v1 = f32b_scaled(vy, -8);
                                    vv.BaseCol0 = vv.BaseCol1 = 0xffc0c0c0u;
                                    vv.OffsCol0 = vv.OffsCol1 = 0x00202020u;
                                    ta_send(&vv, sizeof(vv));
                                }
                                continue;
                            }
                            ta_polygon(pcw, isp, tsp, tcw);
                            for(n = 0; n < 3; n++) {
                                const int vx = x0 + cx[n], vy = y0 + cy[n];
                                ta_vertex3(f32b_int(vx), f32b_int(vy), front, f32b_scaled(vx, -8), f32b_scaled(vy, -8),
                                           0xffc0c0c0u, 0x00202020u * (uint32_t)(n + 1), n == 2);
                            }
                        }
                        ta_list_begin(ListType_Opaque_Modifier_Volume);
                        for(t = 0; t < 64; t++) {
                            const int x0 = (t / SETUP_TILES_Y) * 32, y0 = (t % SETUP_TILES_Y) * 32;
                            for(n = 0; n < 15; n++)
                                sheet(VolumeMode_Inside_Last, x0 + 2 * n + 1, y0, 1, sL[li]);
                        }
                        measure("spanshad", fi, sL[li], ps, 0);
                    }
        }
        shadow_bit = 0; shad_scale = 1;
        TM_REG_WR(FB_W_CTRL_addr, fbw);
        region_addr = ONE_TILE;
    }
#ifdef TM_SPANFMT
    TM_REG_WR(FB_R_CTRL_addr, fb_r);
    printf("T end\n");
    return;
#endif

    /* ---- spanahead v k f: how many runs ahead can the TSP start? In each of the first 64 tiles one triangle covers the
       whole tile (corners at the tile's origin, 64 to the right and 64 down), with the shadow bit, cheap shadow on.
       Every line of it is one run of 32 pixels, except line B, which k opaque modifier volumes of one pixel each
       (at columns 1, 3, .. 2k - 1) cut into 2k runs of one pixel (runs end where the volume state changes) and a
       last one. No other triangle: the runs need no setups. v 0: 565 with texels 8 apart (about 3.3 clocks a
       pixel), B 24; v 1: 565, B 24; v 2: 565, B 1. f: the triangle without offset colour, and with it (format
       47 / 5): a run costs at least about 6 without and 8 with, the pixels the same, so the offset colour adds 2
       for every run whose start the pixels wait for. 16 bit framebuffer: the TSP sets the pace.
       v 3: 565, the k volumes are columns of one pixel over all 32 lines: every line is cut into 2k + 1 runs
       (sustained: nothing to hide in). */
    {
        const uint32_t fbw = TM_REG_RD(FB_W_CTRL_addr);
        static const int sfm[4][2] = { { 23, 47 }, { 3, 5 }, { 3, 5 }, { 3, 5 } };
        static const int sB[4] = { 24, 24, 1, 0 };
        int t, q;
        TM_REG_WR(FB_W_CTRL_addr, (fbw & ~15u) | 1u);
        shadow_bit = 1; shad_scale = 0x180;
        for(v = 0; v < 4; v++)
            for(k = 0; k <= 15; k++)
                for(q = 0; q < 2; q++) {
                    const format_t *fm = &formats[sfm[v][q]];
                    tiles_region(64);
                    region_addr = MANY_TILES;
                    ta_list_begin(ListType_Opaque);
                    for(t = 0; t < 64; t++) {
                        const int x0 = (t / SETUP_TILES_Y) * 32, y0 = (t % SETUP_TILES_Y) * 32;
                        static const int cx[3] = { 0, 64, 0 }, cy[3] = { 0, 0, 64 };
                        PCW pcw; ISP_TSP isp; TSP tsp; TCW tcw;
                        header(fm, DepthMode_Always, &pcw, &isp, &tsp, &tcw);
                        pcw.ParaType = ParamType_Polygon_or_Modifier_Volume;
                        pcw.Group_En = 1;
                        pcw.Strip_Len = 1;
                        ta_polygon(pcw, isp, tsp, tcw);
                        for(n = 0; n < 3; n++) {
                            const int vx = x0 + cx[n], vy = y0 + cy[n];
                            ta_vertex3(f32b_int(vx), f32b_int(vy), front, f32b_scaled(vx * fm->scale, -8), f32b_scaled(vy * fm->scale, -8),
                                       0xffc0c0c0u, 0x00202020u, n == 2);
                        }
                    }
                    ta_list_begin(ListType_Opaque_Modifier_Volume);
                    for(t = 0; t < 64; t++) {
                        const int x0 = (t / SETUP_TILES_Y) * 32, y0 = (t % SETUP_TILES_Y) * 32;
                        for(n = 0; n < k; n++)       /* v 3: columns of one pixel over all 32 lines: every line cut */
                            sheet(VolumeMode_Inside_Last, x0 + 2 * n + 1, y0 + sB[v], 1, v == 3 ? 32 : 1);
                    }
                    measure("spanahead", v, k, sfm[v][q], 0);
                }
        /* spanburst L f: the same triangle (565, f as above), 15 columns of one pixel over lines 8 .. 8 + L - 1: L
           lines of 30 one-pixel runs and a last one; how many of the 30 L runs does the shading wait for? */
        {
            static const int Ls[12] = { 1, 2, 3, 4, 5, 6, 8, 10, 12, 16, 20, 24 };
            int li;
            for(li = 0; li < 12; li++)
                for(q = 0; q < 2; q++) {
                    const format_t *fm = &formats[q ? 5 : 3];
                    tiles_region(64);
                    region_addr = MANY_TILES;
                    ta_list_begin(ListType_Opaque);
                    for(t = 0; t < 64; t++) {
                        const int x0 = (t / SETUP_TILES_Y) * 32, y0 = (t % SETUP_TILES_Y) * 32;
                        static const int cx[3] = { 0, 64, 0 }, cy[3] = { 0, 0, 64 };
                        PCW pcw; ISP_TSP isp; TSP tsp; TCW tcw;
                        header(fm, DepthMode_Always, &pcw, &isp, &tsp, &tcw);
                        pcw.ParaType = ParamType_Polygon_or_Modifier_Volume;
                        pcw.Group_En = 1;
                        pcw.Strip_Len = 1;
                        ta_polygon(pcw, isp, tsp, tcw);
                        for(n = 0; n < 3; n++) {
                            const int vx = x0 + cx[n], vy = y0 + cy[n];
                            ta_vertex3(f32b_int(vx), f32b_int(vy), front, f32b_scaled(vx * fm->scale, -8), f32b_scaled(vy * fm->scale, -8),
                                       0xffc0c0c0u, 0x00202020u, n == 2);
                        }
                    }
                    ta_list_begin(ListType_Opaque_Modifier_Volume);
                    for(t = 0; t < 64; t++) {
                        const int x0 = (t / SETUP_TILES_Y) * 32, y0 = (t % SETUP_TILES_Y) * 32;
                        for(n = 0; n < 15; n++)
                            sheet(VolumeMode_Inside_Last, x0 + 2 * n + 1, y0 + 8, 1, Ls[li]);
                    }
                    measure("spanburst", Ls[li], q ? 5 : 3, 0, 0);
                }
        }
        /* spanpos B L pass: the same, plain 565, the 15 columns over lines B .. B + L - 1 (L 0: no cut). Does what is
           hidden depend on how many lines come before the cut lines? */
        {
            static const int Bs[3] = { 1, 8, 20 };
            static const int Ls[7] = { 0, 1, 2, 3, 4, 6, 8 };
            int bi, li, ps;
            for(ps = 0; ps < 2; ps++)
                for(bi = 0; bi < 3; bi++)
                    for(li = 0; li < 7; li++) {
                        const format_t *fm = &formats[3];
                        tiles_region(64);
                        region_addr = MANY_TILES;
                        ta_list_begin(ListType_Opaque);
                        for(t = 0; t < 64; t++) {
                            const int x0 = (t / SETUP_TILES_Y) * 32, y0 = (t % SETUP_TILES_Y) * 32;
                            static const int cx[3] = { 0, 64, 0 }, cy[3] = { 0, 0, 64 };
                            PCW pcw; ISP_TSP isp; TSP tsp; TCW tcw;
                            header(fm, DepthMode_Always, &pcw, &isp, &tsp, &tcw);
                            pcw.ParaType = ParamType_Polygon_or_Modifier_Volume;
                            pcw.Group_En = 1;
                            pcw.Strip_Len = 1;
                            ta_polygon(pcw, isp, tsp, tcw);
                            for(n = 0; n < 3; n++) {
                                const int vx = x0 + cx[n], vy = y0 + cy[n];
                                ta_vertex3(f32b_int(vx), f32b_int(vy), front, f32b_scaled(vx * fm->scale, -8), f32b_scaled(vy * fm->scale, -8),
                                           0xffc0c0c0u, 0x00202020u, n == 2);
                            }
                        }
                        ta_list_begin(ListType_Opaque_Modifier_Volume);
                        for(t = 0; t < 64; t++) {
                            const int x0 = (t / SETUP_TILES_Y) * 32, y0 = (t % SETUP_TILES_Y) * 32;
                            if(Ls[li])
                                for(n = 0; n < 15; n++)
                                    sheet(VolumeMode_Inside_Last, x0 + 2 * n + 1, y0 + Bs[bi], 1, Ls[li]);
                        }
                        measure("spanpos", Bs[bi], Ls[li], ps, 0);
                    }
        }
        /* spanq P L pass: the cut lines at 20 .. 20 + L - 1 as in spanpos, and lines 0-19 cut into P runs of 32 / P
           pixels (P 1, 2, 4; volumes over columns 16-31, or 8-15 and 24-31). Does the hidden part depend on how long
           the runs queued before the cut lines are (a queue of runs) or not (a queue of pixels)? */
        {
            static const int Ps[3] = { 1, 2, 4 };
            static const int Ls[4] = { 0, 4, 6, 8 };
            int pi, li, ps;
            for(ps = 0; ps < 2; ps++)
                for(pi = 0; pi < 3; pi++)
                    for(li = 0; li < 4; li++) {
                        const format_t *fm = &formats[3];
                        tiles_region(64);
                        region_addr = MANY_TILES;
                        ta_list_begin(ListType_Opaque);
                        for(t = 0; t < 64; t++) {
                            const int x0 = (t / SETUP_TILES_Y) * 32, y0 = (t % SETUP_TILES_Y) * 32;
                            static const int cx[3] = { 0, 64, 0 }, cy[3] = { 0, 0, 64 };
                            PCW pcw; ISP_TSP isp; TSP tsp; TCW tcw;
                            header(fm, DepthMode_Always, &pcw, &isp, &tsp, &tcw);
                            pcw.ParaType = ParamType_Polygon_or_Modifier_Volume;
                            pcw.Group_En = 1;
                            pcw.Strip_Len = 1;
                            ta_polygon(pcw, isp, tsp, tcw);
                            for(n = 0; n < 3; n++) {
                                const int vx = x0 + cx[n], vy = y0 + cy[n];
                                ta_vertex3(f32b_int(vx), f32b_int(vy), front, f32b_scaled(vx * fm->scale, -8), f32b_scaled(vy * fm->scale, -8),
                                           0xffc0c0c0u, 0x00202020u, n == 2);
                            }
                        }
                        ta_list_begin(ListType_Opaque_Modifier_Volume);
                        for(t = 0; t < 64; t++) {
                            const int x0 = (t / SETUP_TILES_Y) * 32, y0 = (t % SETUP_TILES_Y) * 32;
                            if(Ps[pi] == 2)
                                sheet(VolumeMode_Inside_Last, x0 + 16, y0, 16, 20);
                            if(Ps[pi] == 4) {
                                sheet(VolumeMode_Inside_Last, x0 + 8, y0, 8, 20);
                                sheet(VolumeMode_Inside_Last, x0 + 24, y0, 8, 20);
                            }
                            if(Ls[li])
                                for(n = 0; n < 15; n++)
                                    sheet(VolumeMode_Inside_Last, x0 + 2 * n + 1, y0 + 20, 1, Ls[li]);
                        }
                        measure("spanq", Ps[pi], Ls[li], ps, 0);
                    }
        }
        shadow_bit = 0; shad_scale = 1;
        TM_REG_WR(FB_W_CTRL_addr, fbw);
        region_addr = ONE_TILE;
    }
#ifdef TM_SPAN
    TM_REG_WR(FB_R_CTRL_addr, fb_r);
    printf("T end\n");
    return;
#endif

    /* ---- ahead a N d: how many primitives can the TSP set up ahead of its pixels? First a block keeps the pixels
       busy: a 0: an untextured sprite over lines 0-23 (about 780 clocks of pixels); 1: the same in 565 with
       texels 8 apart (about 2500); 2: an untextured sprite over lines 16-23 only (about 260). Then on line 24 N
       untextured sprites of one pixel at x = 0 .. N - 1: N first runs at once, each needing its setup; the rest
       of the tile is the background. Setups done during the block cost nothing there; each beyond what the
       setup can do ahead costs a setup. d: DCalcCtrl of the N sprites (5 clocks more setup each): the time it
       adds is 5 for every sprite whose setup was not done ahead. */
    {
        int pass, nn;
        for(pass = 0; pass < 2; pass++)
            for(i = 0; i < 3; i++)
                for(nn = 0; nn <= 32; nn++)
                    for(p = 0; p < 2; p++) {
                        begin(ListType_Opaque);
                        dcalc_ctrl = 0;
                        if(i == 2)
                            rect(&formats[0], 1, DepthMode_Always, 0, 16, 32, 8, front, 0, 0);
                        else
                            rect(&formats[i ? 23 : 0], 1, DepthMode_Always, 0, 0, 32, 24, front, 0, 0);
                        dcalc_ctrl = p;
                        for(k = 0; k < nn; k++)
                            rect(&formats[0], 1, DepthMode_Always, k, 24, 1, 1, front, k + 1, 0);
                        dcalc_ctrl = 0;
                        measure("ahead", i, nn, p, pass);
                    }
    }
    /* ---- ahead2 a N d: the same in each of the first 64 tiles, 16 bit framebuffer, so that a difference of 5
       clocks a sprite becomes 320 for the render. The block is 565 with texels 8 apart (the TSP sets the pace):
       a 0: lines 0-23 of the tile (about 2500 clocks of pixels); a 1: lines 16-23 (about 840, the background
       above it); a 2: lines 20-23 (about 420). N sprites of one pixel on line 24, DCalcCtrl d. */
    {
        const uint32_t fbw = TM_REG_RD(FB_W_CTRL_addr);
        static const int top[3] = { 0, 16, 20 };
        int nn, t;
        TM_REG_WR(FB_W_CTRL_addr, (fbw & ~15u) | 1u);
        for(i = 0; i < 3; i++)
            for(nn = 0; nn <= 32; nn++)
                for(p = 0; p < 2; p++) {
                    tiles_region(64);
                    region_addr = MANY_TILES;
                    ta_list_begin(ListType_Opaque);
                    for(t = 0; t < 64; t++) {
                        const int x0 = (t / SETUP_TILES_Y) * 32, y0 = (t % SETUP_TILES_Y) * 32;
                        dcalc_ctrl = 0;
                        rect(&formats[23], 1, DepthMode_Always, x0, y0 + top[i], 32, 24 - top[i], front, 0, 0);
                        dcalc_ctrl = p;
                        for(k = 0; k < nn; k++)
                            rect(&formats[0], 1, DepthMode_Always, x0 + k, y0 + 24, 1, 1, front, k + 1, 0);
                    }
                    dcalc_ctrl = 0;
                    measure("ahead2", i, nn, p, 0);
                }
        TM_REG_WR(FB_W_CTRL_addr, fbw);
        region_addr = ONE_TILE;
    }
#ifdef TM_AHEAD
    TM_REG_WR(FB_R_CTRL_addr, fb_r);
    printf("T end\n");
    return;
#endif

    /* ---- dcalc f L d: DCalcCtrl d (0: the mipmap level's numerators are taken at the screen's origin, 1: at the
       first vertex) for format f in layout L, seen (dcalc) and its twin behind the background (dcalcH). The
       numerators are the polygon's: in theory the bit costs setup time only, if any. Formats: untextured and
       565 without mipmaps (the bit means nothing), 565 mipmapped point, bilinear and trilinear A. Layouts from
       one quad over the tile to 1024 quads of one pixel. Two passes, to see how well the times repeat. */
    {
        static const int df[5] = { 1, 3, 7, 8, 9 };
        static const int dl[5] = { 2, 9, 10, 11, 5 };
        int pass;
        for(pass = 0; pass < 2; pass++)
            for(i = 0; i < 5; i++)
                for(k = 0; k < 5; k++)
                    for(p = 0; p < 2; p++)
                        for(c = 0; c < 2; c++) {
                            dcalc_ctrl = p;
                            vis = c ? DepthMode_Greater : DepthMode_Always; bg_depth = c ? f32b_int(2) : 0;
                            cur = &formats[df[i]]; cur_own = 0;
                            begin(formats[df[i]].list);
                            layout(dl[k]);
                            measure(c ? "dcalcH" : "dcalc", df[i], dl[k], p, pass);
                        }
        dcalc_ctrl = 0; vis = DepthMode_Always; bg_depth = 0;
    }

    /* ---- dcalcs f (100 w + h) d: the same for sprites of w x h covering the tile, untextured (f 0) and 565 (f 2),
       whose times are known from the sprites table: setup-bound ones should pay the setup's extra in full,
       ones whose runs take a little longer than the setup only part of it, and the rest nothing. */
    {
        static const int sh[13][2] = { { 1, 1 }, { 2, 2 }, { 4, 4 }, { 8, 2 }, { 16, 1 }, { 16, 2 }, { 32, 1 }, { 8, 4 },
                                       { 2, 8 }, { 4, 8 }, { 1, 8 }, { 8, 8 }, { 32, 2 } };
        static const int sf[2] = { 0, 2 };
        int pass;
        for(pass = 0; pass < 2; pass++)
            for(i = 0; i < 2; i++)
                for(k = 0; k < 13; k++)
                    for(p = 0; p < 2; p++)
                        for(c = 0; c < 2; c++) {
                            dcalc_ctrl = p;
                            vis = c ? DepthMode_Greater : DepthMode_Always; bg_depth = c ? f32b_int(2) : 0;
                            cur = &formats[sf[i]]; cur_own = 0;
                            begin(ListType_Opaque);
                            tiles(1, sh[k][0], sh[k][1]);
                            measure(c ? "dcalcsH" : "dcalcs", sf[i], sh[k][0] * 100 + sh[k][1], p, pass);
                        }
        dcalc_ctrl = 0; vis = DepthMode_Always; bg_depth = 0;
    }

    /* ---- dcalct f (10 n + q) d: latency. The first n tiles of the screen (n 1 or 64), each covered by one
       primitive of its own: q 1 a sprite, q 2 a quad (two triangles), in format f, 16 bit framebuffer (RGB565)
       so that a tile is bound by the TSP, not by its write-out. Nothing in a tile is shaded before that
       primitive's first pixel: if the first pixel waits for the whole setup, DCalcCtrl 1 costs 5 a tile; if it
       starts as soon as the planes it needs are there, an untextured primitive does not wait for the bit's work. */
    {
        const uint32_t fbw = TM_REG_RD(FB_W_CTRL_addr);
        static const int tf[4] = { 0, 2, 7, 8 };
        static const int tn[2] = { 1, 64 };
        int pass, q, t;
        TM_REG_WR(FB_W_CTRL_addr, (fbw & ~15u) | 1u);
        for(pass = 0; pass < 2; pass++)
            for(i = 0; i < 4; i++)
                for(q = 1; q <= 2; q++)
                    for(k = 0; k < 2; k++)
                        for(p = 0; p < 2; p++) {
                            dcalc_ctrl = p;
                            tiles_region(tn[k]);
                            region_addr = MANY_TILES;
                            ta_list_begin(ListType_Opaque);
                            for(t = 0; t < tn[k]; t++)
                                rect(&formats[tf[i]], q == 1, DepthMode_Always, (t / SETUP_TILES_Y) * 32, (t % SETUP_TILES_Y) * 32, 32, 32, front, t, 0);
                            measure("dcalct", tf[i], 10 * tn[k] + q, p, pass);
                        }
        TM_REG_WR(FB_W_CTRL_addr, fbw);
        dcalc_ctrl = 0;
        region_addr = ONE_TILE;
    }
#ifdef TM_DCALC
    TM_REG_WR(FB_R_CTRL_addr, fb_r);
    printf("T end\n");
    return;
#endif

    /* ---- align2 c (1000 su + 100 sv + 10 ou + ov) d: where the bilinear footprint starts, in x and in y. The
       background polygon's texture stepped su texels a pixel along x and sv along y, offset by ou and ov texels,
       d entries in front that draw nothing. With a step of 2 every pixel's 2x2 footprint starts at an even
       texel for an offset of 0 and at an odd one for 1; with a step of 4 it is the other way round.
       c: 0 YUV422 bilinear, 1 565 bilinear, 2 YUV422 point, 3 palette 8 bpp bilinear with ARGB8888 entries,
       4 the same with RGB565 entries, 5 palette 8 bpp point with ARGB8888 entries, 6 with RGB565 entries. */
    {
        static const struct { int fmt, pal; } cf[7] = { { 20, 3 }, { 6, 3 }, { 13, 3 }, { 21, 3 }, { 21, 1 }, { 16, 3 }, { 16, 1 } };
        static const int st[13][4] = { { 1, 1, 0, 0 }, { 2, 2, 0, 0 }, { 2, 2, 1, 0 }, { 2, 2, 0, 1 }, { 2, 2, 1, 1 }, { 4, 4, 0, 0 }, { 4, 4, 1, 0 },
                                       { 4, 4, 0, 1 }, { 4, 4, 1, 1 }, { 2, 1, 0, 0 }, { 2, 1, 1, 0 }, { 4, 1, 0, 0 }, { 4, 1, 1, 0 } };
        for(i = 0; i < 7; i++)
            for(v = 0; v < 13; v++)
                for(k = 2; k <= 4; k += 2) {
                    bg_fmt = &formats[cf[i].fmt];
                    bg_ustep = st[v][0]; bg_vstep = st[v][1]; bg_uofs = st[v][2]; bg_vofs = st[v][3];
                    one_tile_region(k);
                    region_addr = ONE_VAR;
                    ta_list_begin(ListType_Opaque);
                    pvrio_reg(PAL_RAM_CTRL_addr, (uint32_t)cf[i].pal);
                    measure("align2", i, st[v][0] * 1000 + st[v][1] * 100 + st[v][2] * 10 + st[v][3], k, 0);
                    pvrio_reg(PAL_RAM_CTRL_addr, 3);
                }
        bg_fmt = NULL; bg_ustep = bg_vstep = 1; bg_uofs = bg_vofs = 0;
        region_addr = ONE_TILE;
    }
#ifdef TM_QUICK
    TM_REG_WR(FB_R_CTRL_addr, fb_r);
    printf("T end\n");
    return;
#endif

    /* ---- The background polygon. It is always there, and the TSP shades it wherever nothing covers it: 32 runs
       of 32 pixels in an empty tile. And an entry of the region array that draws nothing and is not written out
       (KallistiOS puts one first) is a tile like any other to the ISP and the TSP: its background is shaded too.
       bgonly f d: nothing in the lists, background of format f, d such entries in front of the tile's own.
       bgcover f d: the same with one untextured sprite over the tile (the background is not seen there). */
    {
        static const int dummies[4] = { 0, 1, 2, 4 };
        for(v = 0; v < 2; v++)
            for(i = 0; i < NUM_FORMATS; i++)
                for(k = 0; k < 4; k++) {
                    if(v && i != 0 && i != 2 && i != 16 && i != 23)
                        continue;
                    bg_fmt = &formats[i];
                    one_tile_region(dummies[k]);
                    region_addr = ONE_VAR;
                    ta_list_begin(ListType_Opaque);
                    if(v)
                        rect(&formats[0], 1, DepthMode_Always, 0, 0, 32, 32, front, 0, 0);
                    measure(v ? "bgcover" : "bgonly", i, dummies[k], 0, 0);
                }
        bg_fmt = NULL;
    }

    /* ---- The palette's entry format. PAL_RAM_CTRL: 0 ARGB1555, 1 RGB565, 2 ARGB4444, 3 ARGB8888 (what every
       other scene has). palfmt m f d: entry format m, the background polygon in format f, d entries in front
       of the tile's that draw nothing: the TSP's time per entry is (d 4 - d 2) / 2. */
    {
        static const int pf[7] = { 15, 16, 21, 44, 42, 46, 3 };
        int m;
        for(m = 0; m < 4; m++)
            for(i = 0; i < 7; i++)
                for(k = 2; k <= 4; k += 2) {
                    bg_fmt = &formats[pf[i]];
                    one_tile_region(k);
                    region_addr = ONE_VAR;
                    ta_list_begin(ListType_Opaque);
                    pvrio_reg(PAL_RAM_CTRL_addr, (uint32_t)m);
                    measure("palfmt", m, pf[i], k, 0);
                    pvrio_reg(PAL_RAM_CTRL_addr, 3);
                }
        bg_fmt = NULL;
        region_addr = ONE_TILE;
    }

    /* ---- Where the bilinear footprint starts. The background polygon's texture with s texels per pixel along x
       (1 along y) and o texels of offset: with s = 2 every pixel's 2x2 footprint starts at an even x for o = 0
       and at an odd x for o = 1 (s = 4: odd, even, odd, even for o = 0 .. 3). In a YUV422 texture the two
       texels of a row share their U and V when the footprint starts at an even x, and belong to two pairs
       when it starts at an odd one. align f (10 s + o) d: format f, d entries in front that draw nothing. */
    {
        static const int af[7] = { 20, 13, 6, 31, 32, 3, 40 };
        static const int so[7][2] = { { 1, 0 }, { 2, 0 }, { 2, 1 }, { 4, 0 }, { 4, 1 }, { 4, 2 }, { 4, 3 } };
        for(i = 0; i < 7; i++)
            for(v = 0; v < 7; v++)
                for(k = 2; k <= 4; k += 2) {
                    bg_fmt = &formats[af[i]];
                    bg_ustep = so[v][0]; bg_uofs = so[v][1];
                    one_tile_region(k);
                    region_addr = ONE_VAR;
                    ta_list_begin(ListType_Opaque);
                    measure("align", af[i], so[v][0] * 10 + so[v][1], k, 0);
                }
        bg_fmt = NULL; bg_ustep = 1; bg_uofs = 0;
        region_addr = ONE_TILE;
    }

    /* ---- The write-out. Background only.
       wout m n: framebuffer pack mode m (FB_W_CTRL; 8 + m: with dither), n = 1: the tile alone; n = 8: the first
                 eight tiles of the screen after an entry that draws nothing.
       clip k:   the tile alone, the framebuffer clip leaving 0: all of it; 1: 16 lines; 2: 16 columns; 3: 16 x 16;
                 4: nothing.
       lists n:  the tile alone, with pointers to the first n of its five lists (opaque, opaque modifier,
                 translucent, translucent modifier, punch through) and the others marked empty. */
    {
        const uint32_t fbw = (uint32_t)pvr_cfg.fb_packmode | (uint32_t)(pvr_cfg.fb_dither ? 8 : 0);
        static const uint32_t clips[5][2] = { { 0, 0 }, { 639u << 16, 15u << 16 }, { 15u << 16, 479u << 16 }, { 15u << 16, 15u << 16 },
                                              { 100u | 200u << 16, 479u << 16 } };
        for(i = 0; i < 16; i++) {
            if((i & 7) == 7)
                continue;
            for(k = 0; k < 2; k++) {
                ta_list_begin(ListType_Opaque);
                if(k) { tiles_region(8); region_addr = MANY_TILES; }
                else { one_tile_region(0); region_addr = ONE_VAR; }
                TM_REG_WR(FB_W_CTRL_addr, (fbw & ~15u) | (uint32_t)i);
                measure("wout", i, k ? 8 : 1, 0, 0);
                TM_REG_WR(FB_W_CTRL_addr, fbw);
            }
        }
        for(i = 0; i < 5; i++) {
            clip_x = clips[i][0]; clip_y = clips[i][1];
            one_tile_region(0); region_addr = ONE_VAR;
            ta_list_begin(ListType_Opaque);
            measure("clip", i, 0, 0, 0);
        }
        clip_x = clip_y = 0;
        for(i = 0; i <= 5; i++) {
            lists_present = i;
            one_tile_region(0); region_addr = ONE_VAR;
            ta_list_begin(ListType_Opaque);
            measure("lists", i, 0, 0, 0);
        }
        lists_present = 5;
        region_addr = ONE_TILE;
    }

    /* ---- Modifier volumes: the TSP's work without the ISP's. The polygons and the background have the shadow
       bit (cheap shadow), and one sheet of an opaque modifier volume lies in front of everything. Closed as
       INSIDE_LAST the pixels under it are in the volume and are shaded again; closed as OUTSIDE_LAST nothing
       is. The ISP's work is the same in both, so the difference is the TSP's for those pixels: making the
       runs, sorting them, shading.
         mv f L m       format f in layout L; m 0: no volume, 1: inside, 2: outside; the sheet covers the tile
         mvshape v w h m  the sheet covers w x h at the tile's corner. v 0: background only; 1: an untextured
                        sprite over the tile; 2: a 565 sprite; 3: 1024 untextured sprites of 1x1
         mvn v n m      n such volumes over the tile, one after the other. v 0: background only; 1: a sprite
         mvflags v m    v 0: a sprite over the tile WITHOUT the shadow bit; 1: the background without it
         mvtri v m      the volume is one triangle over the tile instead of two. v as mvn */
    {
        static const int mv_formats[6] = { 0, 2, 4, 3, 16, 23 };
        static const int mv_layouts[11] = { 0, 1, 2, 8, 5, 4, 3, 10, 12, 7, 16 };
        static const int shapes[16][2] = { { 32, 32 }, { 32, 16 }, { 32, 8 }, { 32, 4 }, { 32, 2 }, { 32, 1 }, { 16, 32 }, { 8, 32 },
                                           { 4, 32 }, { 2, 32 }, { 1, 32 }, { 16, 16 }, { 8, 8 }, { 4, 4 }, { 2, 2 }, { 1, 1 } };
        int m;
        shad_scale = 0x180; shadow_bit = 1; bg_shadow = 1;
        vis = DepthMode_Always; cur_own = 0;
        one_tile_region(0); region_addr = ONE_VAR;
        for(f = 0; f < 6; f++)
            for(i = 0; i < 11; i++) {
                L = mv_layouts[i];
                if(layout_has_sprites(L) && formats[mv_formats[f]].gouraud)
                    continue;
                for(m = 0; m < 3; m++) {
                    cur = &formats[mv_formats[f]];
                    ta_list_begin(ListType_Opaque);
                    layout(L);
                    if(m) {
                        ta_list_begin(ListType_Opaque_Modifier_Volume);
                        sheet(m == 1 ? VolumeMode_Inside_Last : VolumeMode_Outside_Last, 0, 0, 32, 32);
                    }
                    measure("mv", mv_formats[f], L, m, 0);
                }
            }
        for(v = 0; v < 4; v++)
            for(i = 0; i < 16; i++)
                for(m = 1; m <= 2; m++) {
                    cur = &formats[v == 2 ? 2 : 0];
                    ta_list_begin(ListType_Opaque);
                    if(v)
                        layout(v == 3 ? 8 : 1);
                    ta_list_begin(ListType_Opaque_Modifier_Volume);
                    sheet(m == 1 ? VolumeMode_Inside_Last : VolumeMode_Outside_Last, 0, 0, shapes[i][0], shapes[i][1]);
                    measure("mvshape", v, shapes[i][0], shapes[i][1], m);
                }
        cur = &formats[0];
        for(v = 0; v < 2; v++)
            for(i = 0; i < 4; i++)
                for(m = 1; m <= 2; m++) {
                    ta_list_begin(ListType_Opaque);
                    if(v)
                        layout(1);
                    ta_list_begin(ListType_Opaque_Modifier_Volume);
                    for(k = 0; k < (1 << i); k++)
                        sheet(m == 1 ? VolumeMode_Inside_Last : VolumeMode_Outside_Last, 0, 0, 32, 32);
                    measure("mvn", v, 1 << i, m, 0);
                }
        for(v = 0; v < 2; v++)
            for(m = 1; m <= 2; m++) {
                shadow_bit = v != 0; bg_shadow = v != 1;
                ta_list_begin(ListType_Opaque);
                if(v == 0)
                    layout(1);
                ta_list_begin(ListType_Opaque_Modifier_Volume);
                sheet(m == 1 ? VolumeMode_Inside_Last : VolumeMode_Outside_Last, 0, 0, 32, 32);
                measure("mvflags", v, m, 0, 0);
            }
        shadow_bit = 1; bg_shadow = 1;
        for(v = 0; v < 2; v++)
            for(m = 1; m <= 2; m++) {
                ta_list_begin(ListType_Opaque);
                if(v)
                    layout(1);
                ta_list_begin(ListType_Opaque_Modifier_Volume);
                sheet(m == 1 ? VolumeMode_Inside_Last : VolumeMode_Outside_Last, 0, 0, 0, 0);
                measure("mvtri", v, m, 0, 0);
            }
        /* the same with polygons "with two volumes" (intensity mode off): inside the volume they are shaded with
           their second set of parameters. mv2 f L m and mv2shape v w h m (v 0: an untextured quad over the
           tile; 1: a 565 Gouraud one). */
        {
            static const int f2[3] = { 0, 3, 4 };
            static const int l2[6] = { 2, 5, 4, 3, 10, 12 };
            shad_scale = 0x080; shadow_bit = 1; bg_shadow = 0; two_volumes = 1;
            for(f = 0; f < 3; f++)
                for(i = 0; i < 6; i++)
                    for(m = 0; m < 3; m++) {
                        cur = &formats[f2[f]];
                        ta_list_begin(ListType_Opaque);
                        layout(l2[i]);
                        if(m) {
                            ta_list_begin(ListType_Opaque_Modifier_Volume);
                            sheet(m == 1 ? VolumeMode_Inside_Last : VolumeMode_Outside_Last, 0, 0, 32, 32);
                        }
                        measure("mv2", f2[f], l2[i], m, 0);
                    }
            for(v = 0; v < 2; v++)
                for(i = 0; i < 16; i++)
                    for(m = 1; m <= 2; m++) {
                        cur = &formats[v ? 3 : 0];
                        ta_list_begin(ListType_Opaque);
                        layout(2);
                        ta_list_begin(ListType_Opaque_Modifier_Volume);
                        sheet(m == 1 ? VolumeMode_Inside_Last : VolumeMode_Outside_Last, 0, 0, shapes[i][0], shapes[i][1]);
                        measure("mv2shape", v, shapes[i][0], shapes[i][1], m);
                    }
            /* The second volume blends differently from the first. If the pixels in the volume are shaded
               twice (first volume, then the second on top), ONE + ONE gives 0x40 + 0x20 = 0x60 and the time
               grows; if the second volume's parameters only take the first's place, it adds to whatever was in
               the tile's buffer. mvb (10 l + b) t L m: l 0 opaque list, 1 punch through, 2 translucent (with the
               translucent modifier volume list); b the second volume's blend (vol1_blend); t 0 untextured, 1 565
               Gouraud; layout L; m as before. */
            {
                static const int lists3[3] = { ListType_Opaque, ListType_Punch_Through, ListType_Translucent };
                static const int lb[2] = { 2, 5 };
                int l, b, t;
                vol_flat = 1;
                for(l = 0; l < 3; l++)
                    for(b = 0; b < 4; b++)
                        for(t = 0; t < 2; t++)
                            for(i = 0; i < 2; i++)
                                for(m = 0; m < 3; m++) {
                                    format_t g = formats[t ? 3 : 0];
                                    g.list = lists3[l];
                                    vol1_blend = b;
                                    vol_m = m;
                                    vol_a = l == 2 ? 0x80000000u : 0xff000000u;
                                    sheet_list = l == 2 ? ListType_Translucent_Modifier_Volume : ListType_Opaque_Modifier_Volume;
                                    cur = &g;
                                    ta_list_begin(g.list);
                                    layout(lb[i]);
                                    if(m) {
                                        ta_list_begin(sheet_list);
                                        sheet(m == 1 ? VolumeMode_Inside_Last : VolumeMode_Outside_Last, 0, 0, 32, 32);
                                    }
                                    measure("mvb", l * 10 + b, t, lb[i], m);
                                    cur = &formats[0];
                                }
                vol_flat = 0; vol1_blend = 0; vol_m = 0; sheet_list = ListType_Opaque_Modifier_Volume;
            }
            /* Punch through polygons with two volumes ARE shaded twice inside an opaque modifier volume (first
               volume, then the second on top). So there "inside - outside" is the TSP's work for those pixels
               and nothing else: the ISP's work is the same.
                 mvp f L m       format f as punch through polygons with two volumes (the second like the first),
                                 layout L, sheet over the tile
                 mvpshape v w h m  one such quad over the tile (v 0 untextured, 1 565 Gouraud), sheet of w x h */
            {
                static const int fp[6] = { 0, 3, 4, 6, 16, 23 };
                static const int lp[6] = { 2, 12, 10, 3, 4, 5 };
                for(f = 0; f < 6; f++)
                    for(i = 0; i < 6; i++)
                        for(m = 0; m < 3; m++) {
                            format_t g = formats[fp[f]];
                            g.list = ListType_Punch_Through;
                            cur = &g;
                            ta_list_begin(g.list);
                            layout(lp[i]);
                            if(m) {
                                ta_list_begin(ListType_Opaque_Modifier_Volume);
                                sheet(m == 1 ? VolumeMode_Inside_Last : VolumeMode_Outside_Last, 0, 0, 32, 32);
                            }
                            measure("mvp", fp[f], lp[i], m, 0);
                            cur = &formats[0];
                        }
                for(v = 0; v < 2; v++)
                    for(i = 0; i < 16; i++)
                        for(m = 1; m <= 2; m++) {
                            format_t g = formats[v ? 3 : 0];
                            g.list = ListType_Punch_Through;
                            cur = &g;
                            ta_list_begin(g.list);
                            layout(2);
                            ta_list_begin(ListType_Opaque_Modifier_Volume);
                            sheet(m == 1 ? VolumeMode_Inside_Last : VolumeMode_Outside_Last, 0, 0, shapes[i][0], shapes[i][1]);
                            measure("mvpshape", v, shapes[i][0], shapes[i][1], m);
                            cur = &formats[0];
                        }
            }
            two_volumes = 0;
            /* mvtc t L m: translucent polygons with the shadow bit and cheap shadow, the sheet in the translucent
               modifier volume list. t 0 untextured Gouraud, 1 565 Gouraud. */
            {
                static const int lt[2] = { 2, 5 };
                int t;
                shad_scale = 0x180;
                sheet_list = ListType_Translucent_Modifier_Volume;
                for(t = 0; t < 2; t++)
                    for(i = 0; i < 2; i++)
                        for(m = 0; m < 3; m++) {
                            cur = &formats[t ? 28 : 29];
                            ta_list_begin(ListType_Translucent);
                            layout(lt[i]);
                            if(m) {
                                ta_list_begin(sheet_list);
                                sheet(m == 1 ? VolumeMode_Inside_Last : VolumeMode_Outside_Last, 0, 0, 32, 32);
                            }
                            measure("mvtc", t, lt[i], m, 0);
                            cur = &formats[0];
                        }
                sheet_list = ListType_Opaque_Modifier_Volume;
            }
            /* Translucent modifier volumes. A half transparent quad over the tile (its colour tells the scenes
               apart), a sheet in the translucent modifier volume list.
                 mvtr (10 k + o) p m: k 0 the quad has no shadow bit, 1 shadow bit and cheap shadow, 2 two volumes
                 (second volume 0x202020); o 1: an opaque quad under it (0 the background only);
                 p bit 0: the region array entry's pre-sort bit, bit 1: bit 0 of ISP_FEED_CFG;
                 m 0 no sheet, 1 inside, 2 outside, 3 inside with the sheet BEHIND the translucent quad */
            {
                int kk, o, pp;
                sheet_list = ListType_Translucent_Modifier_Volume;
                printf("T feedcfg %08lx" "\n", (unsigned long)TM_REG_RD(ISP_FEED_CFG_addr));
                /* mvtrs i p m o: a sequence, to see what the tile's behaviour depends on. A half transparent quad
                   with two volumes; p the entry's pre-sort bit; m 1: a sheet in front (inside); o 1: an opaque
                   quad under it. Until here every render of this program was pre-sorted. */
                {
                    static const int seq[10][3] = { { 1, 1, 1 }, { 1, 1, 0 }, { 0, 0, 0 }, { 1, 1, 0 }, { 0, 1, 0 }, { 1, 1, 0 },
                                                    { 1, 0, 0 }, { 1, 1, 0 }, { 1, 1, 1 }, { 0, 1, 1 } };
                    for(i = 0; i < 10; i++) {
                        format_t g = formats[0];
                        g.list = ListType_Translucent;
                        presort = seq[i][0];
                        one_tile_region(0);
                        if(seq[i][2]) {
                            shadow_bit = 0; two_volumes = 0; vol_flat = 0;
                            cur = &formats[0];
                            ta_list_begin(ListType_Opaque);
                            rect(cur, 0, DepthMode_Always, 0, 0, 32, 32, f32b_scaled(1, -1), 0, 0);
                        }
                        shadow_bit = 1; two_volumes = 1; shad_scale = 0x080;
                        vol_flat = 1; vol_m = seq[i][1]; vol_a = 0x80000000u; vol1_blend = 0;
                        cur = &g;
                        ta_list_begin(ListType_Translucent);
                        layout(2);
                        if(seq[i][1]) {
                            ta_list_begin(sheet_list);
                            sheet(VolumeMode_Inside_Last, 0, 0, 32, 32);
                        }
                        measure("mvtrs", i, seq[i][0], seq[i][1], seq[i][2]);
                        cur = &formats[0];
                    }
                    presort = -1; one_tile_region(0);
                }
                /* which of the two things mvtr does differently from the scenes before it matters: variant 0
                   neither, 1 the region array entry written again, 2 ISP_FEED_CFG written (the same value),
                   3 both, 4 the entry written with the pre-sort bit 0; then 5 with the bit 1 again, 6 as 0, and
                   7 with the bit 1 and the sheet behind the quad, 8 as 5 */
                for(o = 0; o < 9; o++)
                    for(m = 0; m < 3; m++) {
                        format_t g = formats[0];
                        g.list = ListType_Translucent;
                        if(o == 1 || o == 3 || o == 6) { presort = -1; one_tile_region(0); }
                        if(o == 4) { presort = 0; one_tile_region(0); }
                        if(o == 5 || o == 7 || o == 8) { presort = 1; one_tile_region(0); }
                        sheet_z = o == 7 ? f32b_scaled(3, -2) : 0;
                        shadow_bit = 1; two_volumes = 1; shad_scale = 0x080;
                        vol_flat = 1; vol_m = m; vol_a = 0x80000000u; vol1_blend = 0;
                        cur = &g;
                        ta_list_begin(ListType_Translucent);
                        layout(2);
                        if(m) {
                            ta_list_begin(sheet_list);
                            sheet(m == 2 ? VolumeMode_Outside_Last : VolumeMode_Inside_Last, 0, 0, 32, 32);
                        }
                        if(o == 2 || o == 3) TM_REG_WR(ISP_FEED_CFG_addr, 0x00800408u);
                        measure("mvtrv", o, m, 0, 0);
                        cur = &formats[0];
                    }
                for(kk = 0; kk < 3; kk++)
                    for(o = 0; o < 2; o++)
                        for(pp = 0; pp < 4; pp++)
                            for(m = 0; m < 4; m++) {
                                format_t g = formats[0];
                                g.list = ListType_Translucent;
                                presort = pp & 1;
                                one_tile_region(0);
                                if(o) {
                                    shadow_bit = 0; two_volumes = 0; vol_flat = 0;
                                    cur = &formats[0];
                                    ta_list_begin(ListType_Opaque);
                                    rect(cur, 0, DepthMode_Always, 0, 0, 32, 32, f32b_scaled(1, -1), 0, 0);
                                }
                                shadow_bit = kk != 0; two_volumes = kk == 2; shad_scale = kk == 2 ? 0x080 : 0x180;
                                vol_flat = 1; vol_m = m == 3 ? 1 : m; vol_a = 0x80000000u; vol1_blend = 0;
                                sheet_z = m == 3 ? f32b_scaled(3, -2) : 0;
                                cur = &g;
                                ta_list_begin(ListType_Translucent);
                                layout(2);
                                if(m) {
                                    ta_list_begin(sheet_list);
                                    sheet(m == 2 ? VolumeMode_Outside_Last : VolumeMode_Inside_Last, 0, 0, 32, 32);
                                }
                                TM_REG_WR(ISP_FEED_CFG_addr, 0x00800408u | (uint32_t)(pp >> 1));
                                measure("mvtr", kk * 10 + o, pp, m, 0);
                                TM_REG_WR(ISP_FEED_CFG_addr, 0x00800408u);
                                cur = &formats[0];
                            }
                presort = -1; one_tile_region(0);
                sheet_z = 0; vol_flat = 0; vol_m = 0; vol_a = 0xff000000u; shadow_bit = 1; two_volumes = 0;
                sheet_list = ListType_Opaque_Modifier_Volume;
            }
            /* mvpc t L m: punch through polygons with the shadow bit and cheap shadow (not two volumes).
               t 0 untextured flat, 1 565 Gouraud. */
            {
                static const int lc[3] = { 1, 2, 5 };
                int t;
                shad_scale = 0x180;
                for(t = 0; t < 2; t++)
                    for(i = t; i < 3; i++)
                        for(m = 0; m < 3; m++) {
                            format_t g = formats[t ? 3 : 0];
                            g.list = ListType_Punch_Through;
                            cur = &g;
                            ta_list_begin(g.list);
                            layout(lc[i]);
                            if(m) {
                                ta_list_begin(ListType_Opaque_Modifier_Volume);
                                sheet(m == 1 ? VolumeMode_Inside_Last : VolumeMode_Outside_Last, 0, 0, 32, 32);
                            }
                            measure("mvpc", t, lc[i], m, 0);
                            cur = &formats[0];
                        }
            }
        }
        shad_scale = 1; shadow_bit = 0; bg_shadow = 0;
        region_addr = ONE_TILE;
    }

    /* ---- The ISP's time without its end-of-render bit: the tile alone in the region array (no entry in front),
       background flat and untextured, and N objects that are not seen. The TSP's work is the background's
       32 runs whatever N is, so the TSP's bit moves by the ISP's time for the objects.
         behind  the background's depth is 1 and the objects are at 0.5 with compare GREATER: they fail against it
         never   the objects have compare NEVER
         pass    the objects pass (ALWAYS) and write depth, and one sprite over the tile is drawn after them
       b = 1: the same with one entry in front that draws nothing (the TSP is busy with that one's background
       while the ISP works on the tile). */
    {
        typedef struct { int fmt, sprite, w, h, strip; } object_t;
        static const object_t objects[13] = {
            { 0, 0, 8, 8, 1 },      /*  0 a triangle */
            { 0, 0, 8, 8, 0 },      /*  1 a quad: a strip of two */
            { 0, 1, 8, 8, 0 },      /*  2 a sprite */
            { 2, 0, 8, 8, 0 },      /*  3 a textured quad */
            { 4, 0, 8, 8, 0 },      /*  4 a textured quad with offset colour */
            { 0, 0, 1, 1, 0 },      /*  5 quads by size: 1x1 */
            { 0, 0, 32, 32, 0 },    /*  6 32x32 */
            { 0, 0, 32, 1, 0 },     /*  7 32x1 */
            { 0, 0, 1, 32, 0 },     /*  8 1x32 */
            { 0, 1, 32, 32, 0 },    /*  9 a sprite 32x32 */
            { 0, 1, 1, 1, 0 },      /* 10 a sprite 1x1 */
            { 0, 0, 4, 8, 6 },      /* 11 a strip of six triangles */
            { 0, 0, 1, 1, 1 },      /* 12 a triangle of half a pixel */
        };
        static const int ns[10] = { 0, 1, 2, 4, 8, 16, 32, 64, 128, 256 };
        static const char *modes[3] = { "behind", "never", "pass" };
        const f32b half = f32b_scaled(1, -1);
        int m, o, b;
        for(b = 0; b < 2; b++)
            for(m = 0; m < 3; m++)
                for(o = 0; o < 13; o++)
                    for(i = 0; i < 10; i++) {
                        const object_t *ob = &objects[o];
                        const int dm = m == 0 ? DepthMode_Greater : m == 1 ? DepthMode_Never : DepthMode_Always;
                        if((m || b) && i != 0 && i != 5 && i != 7 && i != 9)
                            continue;
                        bg_depth = m == 0 ? f32b_int(1) : 0;
                        one_tile_region(b);
                        region_addr = ONE_VAR;
                        ta_list_begin(ListType_Opaque);
                        for(n = 0; n < ns[i]; n++) {
                            if(ob->strip)
                                strip(dm, CullMode_None, ob->strip, 0, 0, ob->w, ob->h, half);
                            else
                                rect(&formats[ob->fmt], ob->sprite, dm, 0, 0, ob->w, ob->h, half, n, 0);
                        }
                        if(m == 2)
                            rect(&formats[0], 1, DepthMode_Always, 0, 0, 32, 32, front, 0, 0);
                        measure(modes[m], o, ns[i], b, 0);
                    }
        bg_depth = 0;
        region_addr = ONE_TILE;
    }

    /* When can the TSP start? Without the 48 quads in front: nothing but the background, one sprite, one quad. */
    for(i = 0; i < 3; i++) {
        cur = &formats[0]; cur_own = 0;
        ta_list_begin(ListType_Opaque);
        layout(i);
        measure("start", i, 0, 0, 0);
    }

    /* More tiles: the first n tiles of the screen, with nothing in them (v 0) or one untextured sprite over all
       of them (v 1). What a tile costs when it is one of many. */
    for(v = 0; v < 2; v++)
        for(i = 0; i < 7; i++) {
            tiles_region(1 << i);
            region_addr = MANY_TILES;
            ta_list_begin(ListType_Opaque);
            if(v)
                rect(&formats[0], 1, DepthMode_Always, 0, 0, 160, 480, front, 0, 0);
            measure("tiles", v, 1 << i, 0, 0);
            region_addr = ONE_TILE;
        }

    /* TSP: every format in a few layouts (sprites have one colour: not for the Gouraud formats) */
    for(f = 0; f < NUM_FORMATS; f++)
        for(i = 0; i < 10; i++) {
            L = tsp_layouts[i];
            if(layout_has_sprites(L) && formats[f].gouraud)
                continue;
            for(c = 0; c < 2; c++) {                /* seen, and the twin that is not */
                vis = c ? DepthMode_Greater : DepthMode_Always; bg_depth = c ? f32b_int(2) : 0;
                cur = &formats[f]; cur_own = 0;
                begin(formats[f].list);
                layout(L);
                measure(c ? "tspH" : "tsp", f, L, 0, 0);
            }
            vis = DepthMode_Always; bg_depth = 0;
        }

    /* The TSP's memory of triangles: a quad over the tile and K columns one pixel wide over it, so that every
       line has K + 1 runs, of the same triangles as the line before. v 0: untextured quads (a column is two
       triangles, one above the other); 1: untextured sprites; 2: 565 Gouraud quads; 3: 565 sprites; 4: 565 sprites
       with offset colour. pad: so many quads that are
       never seen between two columns in the list, which moves the columns' parameters apart in memory. */
    for(v = 0; v < 5; v++)
        for(i = 0; i < 14; i++)
            for(p = 0; p < 5; p++) {
                const format_t *fm = &formats[v == 2 ? 3 : v == 3 ? 2 : v == 4 ? 4 : 0];
                if(p > 0 && ks[i] != 8 && ks[i] != 16)
                    continue;
                for(c = 0; c < 2; c++) {
                    vis = c ? DepthMode_Greater : DepthMode_Always; bg_depth = c ? f32b_int(2) : 0;
                    begin(ListType_Opaque);
                    rect(fm, 0, vis, 0, 0, 32, 32, front, 0, 0);
                    for(k = 0; k < ks[i]; k++) {
                        rect(fm, v == 1 || v >= 3, vis, k, 0, 1, 32, front, k, 0);
                        for(n = 0; n < pads[p]; n++)
                            rect(&formats[0], 0, DepthMode_Never, 0, 0, 1, 1, front, n, 0);
                    }
                    measure(c ? "combH" : "comb", v, ks[i], pads[p], 0);
                }
                vis = DepthMode_Always; bg_depth = 0;
            }

    /* translucent layers: N quads of w x h on top of each other. v 0: untextured Gouraud; 1: 565 Gouraud */
    for(v = 0; v < 2; v++)
        for(s = 0; s < 6; s++)
            for(c = 0; c < 2; c++) {
                const int layers = c ? 12 : 4;
                begin(ListType_Translucent);
                for(n = 0; n < layers; n++)
                    rect(&formats[v ? 28 : 29], 0, DepthMode_Always, 0, 0, blend_sizes[s][0], blend_sizes[s][1], front, n, 0);
                measure("blend", v, blend_sizes[s][0], blend_sizes[s][1], layers);
            }

    /* grids: the tile covered by sprites or quads of w x h, for every w and h that is a power of two. v 0:
       untextured sprites; 1: untextured quads; 2: 565 Gouraud quads; 3: 565 sprites */
    for(v = 0; v < 4; v++)
        for(i = 0; i < 6; i++)
            for(k = 0; k < 6; k++) {
                for(c = 0; c < 2; c++) {
                    vis = c ? DepthMode_Greater : DepthMode_Always; bg_depth = c ? f32b_int(2) : 0;
                    cur = &formats[v == 2 ? 3 : v == 3 ? 2 : 0]; cur_own = 0;
                    begin(ListType_Opaque);
                    tiles(v == 0 || v == 3, 1 << i, 1 << k);
                    measure(c ? "gridH" : "grid", v, 1 << i, 1 << k, 0);
                }
                vis = DepthMode_Always; bg_depth = 0;
            }

    /* every opaque format as translucent layers over the whole tile: 4 and 12 quads on top of each other */
    for(f = 0; f < NUM_FORMATS; f++)
        for(c = 0; c < 2; c++) {
            format_t g = formats[f];
            const int layers = c ? 12 : 4;
            if(g.list != ListType_Opaque)
                continue;
            g.list = ListType_Translucent;
            begin(ListType_Translucent);
            for(n = 0; n < layers; n++)
                rect(&g, 0, DepthMode_Always, 0, 0, 32, 32, front, n, 0);
            measure("layerfmt", f, layers, 0, 0);
        }

    /* Cascades: rectangles drawn over each other, each narrower than the one before, so that a line shows a
       sliver of every one of them: many spans from few polygons, and (centred) two separate runs of each polygon
       on every line.
         kind 0, 1  centred, 32x32, 30x32 .. 2x32 and a 1x32 at column 16: 17 polygons, 32 runs a line (1024 spans);
                    untextured sprites, untextured quads
              2, 3  left edges together, 32x32, 31x32 .. 1x32: 32 polygons, 32 runs a line; sprites, quads
              4, 5  as 1 and 0 with 565 Gouraud quads, 565 sprites
              6     the other way: 32x32, 32x30 .. 32x2 centred: 16 sprites, one run a line (32 spans)
              7, 8  centred in steps of 4 and of 8: 8 sprites with 16 runs a line of 2 pixels; 4 with 8 of 4 pixels
              9 .. 12  the 17 polygons of kinds 0 and 1 turned by a quarter (32x32, 32x30 .. 32x2 and a 32x1 at row 16):
                    the same triangles and pixels, but every line is one polygon. Untextured quads, untextured
                    sprites, 565 Gouraud quads, 565 sprites
              13, 14   as 7 and 8 (steps of 4 and of 8) with 565 sprites
              15 .. 17 as 0, 7 and 8 with 565 sprites with offset colour */
    for(v = 0; v < 18; v++) {
        const format_t *fm = &formats[v == 4 || v == 11 ? 3 : v == 5 || v == 12 || v == 13 || v == 14 ? 2 : v >= 15 ? 4 : 0];
        const int sprite = v == 0 || v == 2 || (v >= 5 && v <= 8) || v == 10 || v >= 12;
        for(c = 0; c < 2; c++) {
        vis = c ? DepthMode_Greater : DepthMode_Always; bg_depth = c ? f32b_int(2) : 0;
        begin(ListType_Opaque);
        if(v == 2 || v == 3) {
            for(k = 0; k < 32; k++)
                rect(fm, sprite, vis, 0, 0, 32 - k, 32, front, k, 0);
        } else if(v == 6) {
            for(k = 0; k < 16; k++)
                rect(fm, sprite, vis, 0, k, 32, 32 - 2 * k, front, k, 0);
        } else if(v >= 9 && v <= 12) {              /* the 17 of kinds 0 and 1 turned by a quarter */
            for(k = 0; k < 16; k++)
                rect(fm, sprite, vis, 0, k, 32, 32 - 2 * k, front, k, 0);
            rect(fm, sprite, vis, 0, 16, 32, 1, front, 16, 0);
        } else {
            const int step = v == 7 || v == 13 || v == 16 ? 2 : v == 8 || v == 14 || v == 17 ? 4 : 1;
            for(k = 0; k < 16; k += step)
                rect(fm, sprite, vis, k, 0, 32 - 2 * k, 32, front, k, 0);
            if(step == 1)
                rect(fm, sprite, vis, 16, 0, 1, 32, front, 16, 0);
        }
        measure(c ? "cascadeH" : "cascade", v, 0, 0, 0);
        }
        vis = DepthMode_Always; bg_depth = 0;
    }

    /* ISP: N quads that never pass the depth test, w x h at (x, y) */
    for(c = 0; c < 2; c++) {
        for(v = 0; v < 2; v++)
            for(i = 0; i < 11; i++) {
                ta_list_begin(ListType_Opaque);
                for(n = 0; n < counts[c]; n++)
                    rect(&formats[0], 0, DepthMode_Never, 0, 0, v ? 32 : 1, heights[i], front, n, 0);
                measure("isp", v ? 32 : 1, heights[i], 0, counts[c]);
            }
        for(i = 0; i < 10; i++) {
            ta_list_begin(ListType_Opaque);
            for(n = 0; n < counts[c]; n++)
                rect(&formats[0], 0, DepthMode_Never, places[i][0], places[i][1], 8, 8, front, n, 0);
            measure("isp", 8, 8, places[i][0] * 64 + places[i][1], counts[c]);
        }
        /* strips of k triangles 4 wide and 8 tall; sprites; textured quads; culled triangles */
        for(k = 1; k <= 6; k++) {
            ta_list_begin(ListType_Opaque);
            for(n = 0; n < counts[c]; n++)
                strip(DepthMode_Never, CullMode_None, k, 0, 0, 4, 8, front);
            measure("strip", k, 0, 0, counts[c]);
        }
        for(k = 0; k < 7; k++) {
            ta_list_begin(ListType_Opaque);
            for(n = 0; n < counts[c]; n++)
                switch(k) {
                case 0: rect(&formats[0], 1, DepthMode_Never, 0, 0, 8, 8, front, n, 0); break;        /* untextured sprite */
                case 1: rect(&formats[2], 1, DepthMode_Never, 0, 0, 8, 8, front, n, 0); break;        /* textured sprite */
                case 2: rect(&formats[2], 0, DepthMode_Never, 0, 0, 8, 8, front, n, 0); break;        /* textured quad */
                case 3: rect(&formats[4], 0, DepthMode_Never, 0, 0, 8, 8, front, n, 0); break;        /* textured quad, offset colour */
                case 4: strip(DepthMode_Always, CullMode_Negative, 1, 0, 0, 8, 8, front); break;      /* one of 4 and 5 is culled, */
                case 5: strip(DepthMode_Always, CullMode_Positive, 1, 0, 0, 8, 8, front); break;      /* the other is drawn */
                default: strip(DepthMode_Always, CullMode_Small, 1, 0, 0, 1, 1, front); break;        /* area 0.5: culled as small */
                }
            measure("prim", k, 0, 0, counts[c]);
        }
    }
    {
        /* Is the background drawn when the tile has no opaque list? Its colour changes from scene to scene
           (0xc0c0c0, 0xc0ffc0, 0xffc0c0), so a tile that was not shaded shows the colour before.
             bgcol v c p: v 0 pointers to all five lists (empty lists); 1 no pointer at all; 2 none to the opaque
             list, the others present; 3 as 2 with a half transparent quad 0x406080 in the translucent list;
             4 as 0 with that quad. c the colour; p the entry's pre-sort bit. */
        {
            static const uint32_t xors[3] = { 0, 0x00003f00u, 0x003f0000u };
            int pp;
            for(pp = 0; pp < 2; pp++)
                for(v = 0; v < 5; v++)
                    for(i = 0; i < 3; i++) {
                        format_t g = formats[0];
                        g.list = ListType_Translucent;
                        lists_present = v == 1 ? 0 : 5;
                        no_opaque = v == 2 || v == 3;
                        presort = pp;
                        one_tile_region(0); region_addr = ONE_VAR;
                        bg_xor = xors[i];
                        ta_list_begin(ListType_Opaque);
                        if(v >= 3) {
                            vol_flat = 1; vol_m = 1; vol_a = 0x80000000u;
                            cur = &g;
                            ta_list_begin(ListType_Translucent);
                            layout(2);
                            vol_flat = 0; vol_m = 0; vol_a = 0xff000000u;
                            cur = &formats[0];
                        }
                        measure("bgcol", v, i, pp, 0);
                    }
            bg_xor = 0; no_opaque = 0; presort = -1; lists_present = 5;
        }
        region_addr = ONE_TILE;
    }
    /* ---- The region array entry's "keep Z" bit: the depth buffer is not cleared and the background polygon is
       not drawn. zk v c: scene v (below), background colour c (0xc0c0c0, 0xc0ffc0, 0xffc0c0).
       Contents: A nothing in the lists; B a white sprite over the tile in the opaque list (z 1, ALWAYS) and a
       quad 0x406080 over the tile among the translucent list's objects (compare GREATER, z 0.5, or 2 in v 8);
       C that quad 16x16 at the corner (ALWAYS, z 1) and nothing in the opaque list. */
    {
        static const struct { zk_entry_t e[5]; int n, content; } zk[15] = {
            { { { 0, 0, 1 } }, 1, 0 },                              /*  0 the tile as usual */
            { { { 1, 0, 1 } }, 1, 0 },                              /*  1 keep Z, five empty lists */
            { { { 1, 0, 0 } }, 1, 0 },                              /*  2 keep Z, no list pointer */
            { { { 0, 1, 0 }, { 0, 0, 1 } }, 2, 0 },                 /*  3 an entry in front that draws nothing */
            { { { 1, 1, 0 }, { 0, 0, 1 } }, 2, 0 },                 /*  4 that entry with keep Z */
            { { { 1, 1, 0 }, { 1, 1, 0 }, { 1, 1, 0 }, { 1, 1, 0 }, { 0, 0, 1 } }, 5, 0 },      /*  5 four of them */
            { { { 0, 0, 2 }, { 1, 0, 3 } }, 2, 1 },                 /*  6 B: sprite, then keep Z and the quad behind it */
            { { { 0, 0, 2 }, { 0, 0, 3 } }, 2, 1 },                 /*  7 B: the same without keep Z */
            { { { 0, 0, 2 }, { 1, 0, 3 } }, 2, 2 },                 /*  8 B: keep Z, the quad in front */
            { { { 0, 1, 2 }, { 1, 0, 3 } }, 2, 1 },                 /*  9 as 6, the first entry not written out */
            { { { 0, 1, 0 }, { 1, 0, 3 } }, 2, 3 },                 /* 10 C: background (not written out), then keep Z and the 16x16 */
            { { { 0, 0, 0 }, { 1, 0, 3 } }, 2, 3 },                 /* 11 C: the same, the first entry written out */
            { { { 1, 0, 3 } }, 1, 3 },                              /* 12 C: keep Z alone */
            { { { 1, 0, 2 } }, 1, 1 },                              /* 13 B: keep Z alone, the sprite */
            { { { 0, 0, 2 } }, 1, 1 },                              /* 14 B: the sprite, as usual */
        };
        static const uint32_t xors[3] = { 0, 0x00003f00u, 0x003f0000u };
        for(v = 0; v < 15; v++)
            for(i = 0; i < 3; i++) {
                const int ct = zk[v].content;
                zk_region(zk[v].e, zk[v].n);
                region_addr = ONE_VAR;
                bg_xor = xors[i];
                ta_list_begin(ListType_Opaque);
                if(ct == 1 || ct == 2)
                    rect(&formats[0], 1, DepthMode_Always, 0, 0, 32, 32, front, 0, 0);
                if(ct) {
                    format_t g = formats[0];
                    g.list = ListType_Translucent;
                    vol_flat = 1; vol_m = 1; vol_a = 0xff000000u;
                    ta_list_begin(ListType_Translucent);
                    if(ct == 3)
                        rect(&g, 0, DepthMode_Always, 0, 0, 16, 16, front, 0, 0);
                    else
                        rect(&g, 0, DepthMode_Greater, 0, 0, 32, 32, ct == 2 ? f32b_int(2) : f32b_scaled(1, -1), 0, 0);
                    vol_flat = 0; vol_m = 0;
                }
                measure("zk", v, i, 0, 0);
            }
        bg_xor = 0;
        one_tile_region(0);
        region_addr = ONE_TILE;
    }
    TM_REG_WR(FB_R_CTRL_addr, fb_r);
    printf("T end\n");
}
#ifndef _arch_dreamcast
#undef printf
#endif
#endif

static void test_page(int page) {
#ifdef _arch_dreamcast
    if(page == 0)
        run_all();
#elif defined(TM_EMIT)
    if(page == 0) {                 /* the timed scenes only: no pages */
        run_all();
        pvrio_close();
        fflush(stdout);
        _exit(0);
    }
#endif
    cur = &formats[0]; cur_own = 1;
    ta_list_begin(ListType_Opaque);
    layout(page);
}
