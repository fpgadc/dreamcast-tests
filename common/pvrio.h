/* Everything a test does to the PVR goes through the six calls below, and they have two implementations:

     on a PC         they print commands for nulldc3's refsw2-offline (the refsw2 renderer and the tile
                     accelerator without the rest of the emulator):   ./test <folder> | refsw2-offline -
     on a Dreamcast  they do the thing on the hardware, directly: registers, video memory, store queues.
                     KallistiOS's PVR driver is not used (and its functions are poisoned below, so that a
                     test cannot use them by accident); its video driver sets the display mode. The same
                     program runs in an emulator.

   So one test source gives the same register writes, the same video memory and the same tile accelerator
   input to the offline renderer, to a console and to an emulator. To show that it did, every call is also
   fed to a checksum, which pvrio_dump32() prints before it dumps: the lines "PVRIO crc ..." of two runs
   are the same when the two runs sent the same things in the same order. */
#ifndef PVRIO_H
#define PVRIO_H

#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "pvr_params.h"

/* events: bits of the normal interrupt status (SB_ISTNRM) */
#define PVRIO_RENDER_DONE       (1u << 2)
#define PVRIO_LIST_DONE(list)   ((list) == ListType_Punch_Through ? 1u << 21 : 1u << (7 + (list)))

static void pvrio_open(void);
static void pvrio_video(int fb_packmode, uint32_t fb);      /* display mode 640x480 showing the framebuffer at fb */
static void pvrio_reg(uint32_t addr, uint32_t value);       /* write a register (offset from 0x005f8000) */
static void pvrio_w32(uint32_t addr, const uint32_t *words, int count);    /* video memory, 32 bit area */
static void pvrio_w64(uint32_t addr, const uint32_t *words, int count);    /* video memory, 64 bit area (textures) */
static void pvrio_fill32(uint32_t addr, int count, uint32_t value);         /* one word count times, 32 bit area */
static void pvrio_ta(const void *params, int words);        /* to the tile accelerator; a multiple of 8 words */
static void pvrio_wait(uint32_t events);                    /* until all of these have happened */
static void pvrio_vblank(void);                             /* until the next vertical blank (nothing on a PC) */
/* 32 bit area to a file: <folder>/<name>.off<suffix> on a PC, DUMP_DIR/<name>.hw<suffix> on a console (there
   with .rle added and as pairs of (count, word) when that is shorter) */
static void pvrio_dump32(uint32_t addr, int words, const char *name, const char *suffix);
/* the tile accelerator's state to a file, four words (ta-tests): TA_ISP_CURRENT, TA_NEXT_OPB, the list-done
   interrupts (SB_ISTNRM bits 7-10 and 21) and the error interrupts (SB_ISTERR bits) seen since the last call */
static void pvrio_dump_ta_state(const char *name, const char *suffix);
static uint32_t pvrio_ta_events(void);                      /* list-done bits seen so far (on a PC: all of them) */
/* instead of the two dumps: one line "PVRIO hash <name> <crc>", CRC-32 of the area and then of the four state words */
static void pvrio_ta_hash(uint32_t addr, int words, const char *name);
/* registers (offsets from 0x005f8000) to a file, as words: <name>.hw<suffix> / <name>.off<suffix> (ta-probe:
   TA_OL_POINTERS, the palette) */
static void pvrio_dump_regs(uint32_t addr, int words, const char *name, const char *suffix);
/* every word of the 32 bit area in addr .. addr + 4 words that is not value: lines "PVRIO scan <name> <address>
   <word>" (at most 64), then "PVRIO scan <name> count <n>" (ta-probe: writes outside the area dumped) */
static void pvrio_scan32(uint32_t addr, int words, uint32_t value, const char *name);
/* video memory back into the program (32 bit area): on a console read directly, on a PC written by refsw3-offline to
   <folder>/readback.bin, which the program waits for (zexfil.h: the depth buffer by depth compare probes) */
static void pvrio_read32(uint32_t addr, int words, uint32_t *out);
static void pvrio_close(void);
#define PVRIO_TA_EVENTS         ((0xfu << 7) | (1u << 21))

/* ---- the checksum ---- */
static uint32_t pvrio_crc = 0;
/* set: what is sent is not added (what depends on a readback, which differs where the console and the offline
   renderer differ: zexfil.h's probes); the lines then show that the two got the same input apart from that */
static int pvrio_unhashed;
static char pvrio_tag[24] __attribute__((unused));                /* the test's name for what it is doing (ta-tests: c<case>), for "PVRIO stall" */

static void pvrio_hash(uint32_t kind, uint32_t addr, const uint32_t *words, int count) {
    static uint32_t table[256];
    uint32_t head[3] = { kind, addr, (uint32_t)count }, c = ~pvrio_crc, v;
    int i, k, part;

    if(pvrio_unhashed)
        return;
    if(!table[1])
        for(i = 0; i < 256; i++) {
            v = (uint32_t)i;
            for(k = 0; k < 8; k++)
                v = (v & 1) ? 0xedb88320u ^ (v >> 1) : v >> 1;
            table[i] = v;
        }
    for(part = 0; part < 2; part++) {
        const uint32_t *w = part ? words : head;
        int n = part ? count : 3;
        for(i = 0; i < n; i++)
            for(k = 0; k < 32; k += 8)
                c = table[(c ^ (w[i] >> k)) & 255] ^ (c >> 8);
    }
    pvrio_crc = ~c;
}

static void pvrio_hw_reg(uint32_t addr, uint32_t value);
static void pvrio_hw_mem(int area64, uint32_t addr, const uint32_t *words, int count);
static void pvrio_hw_fill32(uint32_t addr, int count, uint32_t value);
static void pvrio_hw_ta(const uint32_t *words, int count);
static void pvrio_hw_wait(uint32_t events);
static void pvrio_hw_dump32(uint32_t addr, int words, const char *name, const char *suffix);
static void pvrio_hw_dump_ta_state(const char *name, const char *suffix);
static void pvrio_hw_ta_hash(uint32_t addr, int words, const char *name);
static void pvrio_hw_dump_regs(uint32_t addr, int words, const char *name, const char *suffix);
static void pvrio_hw_scan32(uint32_t addr, int words, uint32_t value, const char *name);
static void pvrio_hw_say(const char *text);

/* REG_OVERRIDE={addr,value},...: every write of such a register gets that value instead, setup's and the test's own
   (run2.sh <test>+<reg>=<value>: a whole test rerun with one register changed) */
#ifdef REG_OVERRIDE
static const struct { uint32_t addr, value; } pvrio_override[] = { REG_OVERRIDE };
#endif
#ifndef _arch_dreamcast
/* on a PC: the last value written to each register (offset from 0x005f8000), so that a test can read one back as it
   would on a console (pvrio_reg_last; timemeas's PC emission, TM_EMIT) */
static uint32_t pvrio_reg_shadow[0x2000 / 4];
static uint32_t pvrio_reg_last(uint32_t addr) { return pvrio_reg_shadow[(addr & 0x1fffu) >> 2]; }
#endif
static void pvrio_reg(uint32_t addr, uint32_t value) {
#ifdef REG_OVERRIDE
    unsigned o;
    for(o = 0; o < sizeof(pvrio_override) / sizeof(pvrio_override[0]); o++)
        if(pvrio_override[o].addr == addr)
            value = pvrio_override[o].value;
#endif
    pvrio_hash('R', addr, &value, 1);
#ifndef _arch_dreamcast
    pvrio_reg_shadow[(addr & 0x1fffu) >> 2] = value;
#endif
    pvrio_hw_reg(addr, value);
}
static void pvrio_w32(uint32_t addr, const uint32_t *words, int count) {
    pvrio_hash('M', addr, words, count);
    pvrio_hw_mem(0, addr, words, count);
}
static void pvrio_w64(uint32_t addr, const uint32_t *words, int count) {
    pvrio_hash('T', addr, words, count);
    pvrio_hw_mem(1, addr, words, count);
}
static void pvrio_fill32(uint32_t addr, int count, uint32_t value) {
    const uint32_t w[2] = { (uint32_t)count, value };
    pvrio_hash('F', addr, w, 2);
    pvrio_hw_fill32(addr, count, value);
}
static void pvrio_ta(const void *params, int words) {
    pvrio_hash('A', 0, (const uint32_t *)params, words);
    pvrio_hw_ta((const uint32_t *)params, words);
}
static void pvrio_wait(uint32_t events) {
    pvrio_hash('W', events, 0, 0);
    pvrio_hw_wait(events);
}
static void pvrio_dump32(uint32_t addr, int words, const char *name, const char *suffix) {
    char line[160];
    snprintf(line, sizeof(line), "PVRIO crc %08x before %s", (unsigned)pvrio_crc, name);
    pvrio_hw_say(line);
    pvrio_hw_dump32(addr, words, name, suffix);
}
static void pvrio_ta_hash(uint32_t addr, int words, const char *name) {
    pvrio_hw_ta_hash(addr, words, name);
}
static void pvrio_dump_regs(uint32_t addr, int words, const char *name, const char *suffix) {
    pvrio_hw_dump_regs(addr, words, name, suffix);
}
static void pvrio_scan32(uint32_t addr, int words, uint32_t value, const char *name) {
    pvrio_hw_scan32(addr, words, value, name);
}
static uint32_t pvrio_crc32_words(uint32_t crc, const uint32_t *w, int n) {     /* CRC-32 steps, crc starts at ~0 */
    static uint32_t table[256];
    int i, k;
    if(!table[1])
        for(i = 0; i < 256; i++) {
            uint32_t v = (uint32_t)i;
            for(k = 0; k < 8; k++)
                v = (v & 1) ? 0xedb88320u ^ (v >> 1) : v >> 1;
            table[i] = v;
        }
    for(i = 0; i < n; i++)
        for(k = 0; k < 32; k += 8)
            crc = table[(crc ^ (w[i] >> k)) & 255] ^ (crc >> 8);
    return crc;
}
static void pvrio_dump_ta_state(const char *name, const char *suffix) {
    char line[160];
    snprintf(line, sizeof(line), "PVRIO crc %08x before %s", (unsigned)pvrio_crc, name);
    pvrio_hw_say(line);
    pvrio_hw_dump_ta_state(name, suffix);
}

#ifndef _arch_dreamcast
/* ======== on a PC: commands for refsw2-offline on standard output ======== */

#include <unistd.h>                         /* not stdlib.h: its quad_t (sys/types.h) is a test's type name (mipmeas) */

static const char *pvrio_folder = ".";
static int pvrio_mute;                      /* print nothing (the test is only asked for its labels) */
#define printf(...) (pvrio_mute ? 0 : printf(__VA_ARGS__))

static const char *pvrio_reg_name(uint32_t addr) {
    switch(addr) {
#define PVR_REGISTER_CASE(name, offset) case offset: return #name;
        PVR_REGISTERS(PVR_REGISTER_CASE)
#undef PVR_REGISTER_CASE
    }
    return 0;
}

static void pvrio_open(void) {
    printf("reset\n");
}

static void pvrio_video(int fb_packmode, uint32_t fb) {
    /* what KallistiOS's video driver sets with a VGA cable; only refsw2-offline's "png" reads these */
    int words = fb_packmode == fb_packmode_0888 ? 640 : 320;        /* 32 bit words per line */
    int depth = fb_packmode == fb_packmode_0888 ? 3 : fb_packmode == fb_packmode_565 ? 1 : 0;
    printf("# display\n");
    printf("reg FB_R_CTRL %08x\n", (unsigned)(0x00800001 | depth << 2));
    pvrio_reg_shadow[0x044 >> 2] = 0x00800001u | (uint32_t)depth << 2;
    printf("reg FB_R_SIZE %08x\n", (unsigned)(1 << 20 | 479 << 10 | (words - 1)));
    printf("reg FB_R_SOF1 %08x\nreg FB_R_SOF2 %08x\nreg SPG_CONTROL 00000100\n", (unsigned)fb, (unsigned)fb);
}

static void pvrio_hw_reg(uint32_t addr, uint32_t value) {
    const char *name = pvrio_reg_name(addr);
    if(name)
        printf("reg %s %08x\n", name, (unsigned)value);
    else
        printf("reg %04x %08x\n", (unsigned)addr, (unsigned)value);
}

static void pvrio_hw_mem(int area64, uint32_t addr, const uint32_t *words, int count) {
    int i;
    for(i = 0; i < count; i++) {
        if(i % 8 == 0)
            printf("%s%s %06x", i ? "\n" : "", area64 ? "w64" : "w32", (unsigned)(addr + i * 4));
        printf(" %08x", (unsigned)words[i]);
    }
    if(count)
        printf("\n");
}

static void pvrio_hw_fill32(uint32_t addr, int count, uint32_t value) {
    printf("fill32 %06x %x %08x\n", (unsigned)addr, (unsigned)count, (unsigned)value);
}

static void pvrio_hw_ta(const uint32_t *words, int count) {
    int i;
    for(i = 0; i < count; i++)
        printf("%s%08x%s", i % 8 ? " " : "ta ", (unsigned)words[i], i % 8 == 7 ? "\n" : "");
}

static void pvrio_hw_wait(uint32_t events) {
    printf("wait %08x\n", (unsigned)events);
}

static void pvrio_hw_dump32(uint32_t addr, int words, const char *name, const char *suffix) {
    printf("dump32 %x %x %s/%s.off%s\n", (unsigned)addr, (unsigned)words, pvrio_folder, name, suffix);
}

static void pvrio_hw_dump_ta_state(const char *name, const char *suffix) {
    printf("tastate %s/%s.off%s\n", pvrio_folder, name, suffix);
}

static uint32_t pvrio_ta_events(void) {
    return PVRIO_TA_EVENTS;
}

static void pvrio_hw_ta_hash(uint32_t addr, int words, const char *name) {
    printf("tahash %06x %x %s\n", (unsigned)addr, (unsigned)words, name);
}

static void pvrio_hw_dump_regs(uint32_t addr, int words, const char *name, const char *suffix) {
    printf("regdump %x %x %s/%s.off%s\n", (unsigned)addr, (unsigned)words, pvrio_folder, name, suffix);
}

static void pvrio_hw_scan32(uint32_t addr, int words, uint32_t value, const char *name) {
    printf("scan32 %06x %x %08x %s\n", (unsigned)addr, (unsigned)words, (unsigned)value, name);
}

static void pvrio_read32(uint32_t addr, int words, uint32_t *out) {
    /* refsw3-offline takes the commands in order: once the second file is there the first is complete */
    char data[256], done[256];
    FILE *f;
    int waited;

    const uint32_t count = (uint32_t)words;
    pvrio_hash('B', addr, &count, 1);         /* where and how much; what comes back is not in the checksum */
    memset(out, 0, (size_t)words * 4);
    if(pvrio_mute)
        return;
    snprintf(data, sizeof(data), "%s/readback.bin", pvrio_folder);
    snprintf(done, sizeof(done), "%s/readback.done", pvrio_folder);
    remove(data);
    remove(done);
    printf("dump32 %x %x %s\ndump32 %x 1 %s\n", (unsigned)addr, (unsigned)words, data, (unsigned)addr, done);
    fflush(stdout);
    for(waited = 0; !(f = fopen(done, "rb")); waited++) {
        if(waited == 20000) {               /* 20 s: no refsw3-offline reading the commands */
            fprintf(stderr, "pvrio: no %s after 20 s (is the output piped into refsw3-offline?)\n", done);
            _exit(1);
        }
        usleep(1000);
    }
    fclose(f);
    f = fopen(data, "rb");
    if(!f || fread(out, 4, (size_t)words, f) != (size_t)words) {
        fprintf(stderr, "pvrio: %s is short\n", data);
        _exit(1);
    }
    fclose(f);
}

static void pvrio_hw_say(const char *text) {
    printf("echo %s\n", text);
}

static void pvrio_vblank(void) {
}

static void pvrio_close(void) {
    fflush(stdout);
}
#undef printf

#else
/* ======== on a Dreamcast: the hardware ======== */
#include <kos.h>

/* not to be used with this interface */
#pragma GCC poison pvr_init pvr_init_defaults pvr_shutdown pvr_scene_begin pvr_scene_finish pvr_list_begin
#pragma GCC poison pvr_list_finish pvr_prim pvr_wait_ready pvr_poly_compile pvr_poly_cxt_col pvr_poly_cxt_txr
#pragma GCC poison pvr_sprite_compile pvr_sprite_cxt_col pvr_sprite_cxt_txr pvr_mod_compile pvr_mem_malloc
#pragma GCC poison pvr_txr_load pvr_txr_load_ex pvr_set_bg_color pvr_set_pal_entry pvr_set_pal_format

#ifndef DUMP_DIR
#define DUMP_DIR "/pc/tmp/pvr_tests/out"
#endif

static volatile uint32_t pvrio_events, pvrio_errors;
static volatile uint32_t pvrio_seen_events, pvrio_seen_errors;     /* not cleared by pvrio_wait (ta-tests) */
static int pvrio_ta_stalled;                /* the guard (below) reset a TA that took no more input */
static void pvrio_guard_read(void);

/* called by KallistiOS's interrupt handler, which acknowledges every pending event itself: so the events
   have to be collected here and cannot be polled from the status register */
static void pvrio_event(uint32_t code, void *data) {
    (void)data;
    if((code >> 8) == 2) {
        pvrio_errors |= 1u << (code & 31);
        pvrio_seen_errors |= 1u << (code & 31);
    } else {
        pvrio_events |= 1u << (code & 31);
        pvrio_seen_events |= 1u << (code & 31);
    }
}

static void pvrio_open(void) {
    static const uint16_t codes[] = {
        ASIC_EVT_PVR_RENDERDONE_TSP, ASIC_EVT_PVR_OPAQUEDONE, ASIC_EVT_PVR_OPAQUEMODDONE, ASIC_EVT_PVR_TRANSDONE,
        ASIC_EVT_PVR_TRANSMODDONE, ASIC_EVT_PVR_PTDONE, ASIC_EVT_PVR_ISP_OUTOFMEM, ASIC_EVT_PVR_STRIP_HALT,
        ASIC_EVT_PVR_PARAM_OUTOFMEM, ASIC_EVT_PVR_OPB_OUTOFMEM, ASIC_EVT_PVR_TA_INPUT_ERR, ASIC_EVT_PVR_TA_INPUT_OVERFLOW
    };
    unsigned i;
    for(i = 0; i < sizeof(codes) / sizeof(codes[0]); i++) {
        asic_evt_set_handler(codes[i], pvrio_event, NULL);
        asic_evt_enable(codes[i], ASIC_IRQ_DEFAULT);
    }
}

static void pvrio_video(int fb_packmode, uint32_t fb) {
    vid_set_mode(DM_640x480, fb_packmode == fb_packmode_0888 ? PM_RGB0888 : fb_packmode == fb_packmode_565 ? PM_RGB565 : PM_RGB555);
    vid_set_start(fb);
}

static void pvrio_hw_reg(uint32_t addr, uint32_t value) {
    volatile uint32_t *reg = (volatile uint32_t *)(0xa05f8000 + addr);
    if(addr == 0x008 && (value & 1))
        pvrio_ta_stalled = 0;               /* the test resets the TA: its data goes again */
    else if(addr == TA_LIST_INIT_addr || addr == TA_LIST_CONT_addr)
        pvrio_guard_read();                 /* (these are read back, and take effect after what is queued) */
    *reg = value;
    if(addr == TA_LIST_INIT_addr)
        (void)*reg;                         /* as KallistiOS does: read it back before sending anything */
}

static void pvrio_hw_mem(int area64, uint32_t addr, const uint32_t *words, int count) {
    volatile uint32_t *dst = (volatile uint32_t *)((area64 ? 0xa4000000 : 0xa5000000) + addr);
    int i;
    for(i = 0; i < count; i++)
        dst[i] = words[i];
}

static void pvrio_hw_fill32(uint32_t addr, int count, uint32_t value) {
    volatile uint32_t *dst = (volatile uint32_t *)(0xa5000000 + addr);
    int i;
    for(i = 0; i < count; i++)
        dst[i] = value;
}

/* The guard on the TA's input FIFO (SB_TFREM: its free space in 32 byte units, 8 = empty; SB_FFST bit 5: the
   SH4 interface FIFO is not empty). A TA that stops taking input stalls the CPU on the store queue write once its
   FIFO is full, and on any later access that queues behind the data still in it: the console is then lost until
   it is restarted (ta-probe, 2026-11-17). So data goes one 32 byte block at a time, only while the FIFO has room
   for two, and nothing is read from the PVR before the FIFOs are empty. If that does not come within 20 ms the TA
   is reset (SOFTRESET bit 0), "PVRIO stall <tag> ..." is printed, and TA data is dropped until the test resets
   the TA itself. */
#define PVRIO_SB_TFREM (*(volatile uint32_t *)0xa05f6880)
#define PVRIO_SB_FFST  (*(volatile uint32_t *)0xa05f688c)
static void pvrio_stall(const char *where) {
    uint32_t tfrem = PVRIO_SB_TFREM & 15, ffst = PVRIO_SB_FFST & 63;
    pvrio_ta_stalled = 1;
    *(volatile uint32_t *)0xa05f8008 = 1;
    *(volatile uint32_t *)0xa05f8008 = 0;
    printf("PVRIO stall %s %s tfrem %lx ffst %lx, after the reset tfrem %lx\n", pvrio_tag, where, (unsigned long)tfrem,
           (unsigned long)ffst, (unsigned long)(PVRIO_SB_TFREM & 15));
}
static int pvrio_guard(int blocks, int empty) {    /* room for blocks 32 byte blocks; empty: and both FIFOs empty */
    uint64_t t0 = timer_us_gettime64();
    for(;;) {
        uint32_t room = PVRIO_SB_TFREM & 15;
        if(room >= (uint32_t)blocks && (!empty || !(PVRIO_SB_FFST & 0x20)))
            return 1;
        if(timer_us_gettime64() - t0 > 20000)
            return 0;
    }
}
static void pvrio_guard_read(void) {        /* before reading from the PVR */
    if(!pvrio_ta_stalled && !pvrio_guard(8, 1))
        pvrio_stall("before a read");
}

static void pvrio_hw_ta(const uint32_t *words, int count) {
    int i;
    for(i = 0; i < count && !pvrio_ta_stalled; i += 8) {
        if(!pvrio_guard(2, 0)) {
            pvrio_stall("sending");
            break;
        }
        sq_cpy((void *)0x10000000, words + i, 32);
    }
}

static void pvrio_hw_wait(uint32_t events) {
    uint64_t start = timer_ms_gettime64();
    int old;
    while((pvrio_events & events) != events)
        if(timer_ms_gettime64() - start > 2000) {
            printf("pvrio: still waiting for events %08x after 2 s (have %08x, errors %08x); going on\n",
                   (unsigned)(events & ~pvrio_events), (unsigned)pvrio_events, (unsigned)pvrio_errors);
            if(events & ~pvrio_events & PVRIO_RENDER_DONE) {
                /* a render that does not end leaves the core unable to render again: reset the core (and only
                   the core: SOFTRESET bit 1), so that the pages after this one are drawn */
                printf("pvrio: the render did not end; resetting the core\n");
                pvrio_hw_reg(0x008, 2);
                pvrio_hw_reg(0x008, 0);
            }
            break;
        }
    if(pvrio_errors)
        printf("pvrio: the PVR reports errors %08x\n", (unsigned)pvrio_errors);
    old = irq_disable();
    pvrio_events &= ~events;
    pvrio_errors = 0;
    irq_restore(old);
}

static void pvrio_hw_dump32(uint32_t addr, int words, const char *name, const char *suffix) {
    static uint32_t copy[640 * 480], pairs[8192];
    static int complained;
    const volatile uint32_t *src = (const volatile uint32_t *)(0xa5000000 + addr);
    char path[200];
    FILE *f;
    int i, j, n, runs = 1, rle;

    if(words > 640 * 480)
        words = 640 * 480;
    pvrio_guard_read();
    for(i = 0; i < words; i++)
        copy[i] = src[i];
    for(i = 1; i < words; i++)
        runs += copy[i] != copy[i - 1];
    rle = runs * 2 < words;
    snprintf(path, sizeof(path), DUMP_DIR "/%s.hw%s%s", name, suffix, rle ? ".rle" : "");
    f = fopen(path, "wb");
    if(!f) {
        if(!complained++)
            printf("pvrio: cannot write %s (no host file system: an emulator?)\n", path);
        return;
    }
    if(!rle) {
        fwrite(copy, 4, words, f);
    } else {
        for(i = 0, n = 0; i < words; i = j) {
            for(j = i + 1; j < words && copy[j] == copy[i]; j++)
                ;
            pairs[n++] = (uint32_t)(j - i);
            pairs[n++] = copy[i];
            if(n == 8192) {
                fwrite(pairs, 4, n, f);
                n = 0;
            }
        }
        fwrite(pairs, 4, n, f);
    }
    fclose(f);
}

static void pvrio_hw_dump_ta_state(const char *name, const char *suffix) {
    uint32_t w[4];
    char path[200];
    FILE *f;
    int old;

    pvrio_guard_read();
    w[0] = *(volatile uint32_t *)(0xa05f8000 + TA_ISP_CURRENT_addr);
    w[1] = *(volatile uint32_t *)(0xa05f8000 + TA_NEXT_OPB_addr);
    old = irq_disable();
    w[2] = pvrio_seen_events & PVRIO_TA_EVENTS;
    w[3] = pvrio_seen_errors;
    pvrio_seen_events = pvrio_seen_errors = 0;
    irq_restore(old);
    snprintf(path, sizeof(path), DUMP_DIR "/%s.hw%s", name, suffix);
    f = fopen(path, "wb");
    if(!f)
        return;
    fwrite(w, 4, 4, f);
    fclose(f);
}

static uint32_t pvrio_ta_events(void) {
    return pvrio_seen_events & PVRIO_TA_EVENTS;
}

static void pvrio_hw_ta_hash(uint32_t addr, int words, const char *name) {
    static uint32_t copy[4096];
    const volatile uint32_t *src = (const volatile uint32_t *)(0xa5000000 + addr);
    uint32_t crc = 0xffffffffu, w[4];
    int i, n, old;
    pvrio_guard_read();
    for(i = 0; i < words; i += n) {
        n = words - i < 4096 ? words - i : 4096;
        { int k; for(k = 0; k < n; k++) copy[k] = src[i + k]; }
        crc = pvrio_crc32_words(crc, copy, n);
    }
    w[0] = *(volatile uint32_t *)(0xa05f8000 + TA_ISP_CURRENT_addr);
    w[1] = *(volatile uint32_t *)(0xa05f8000 + TA_NEXT_OPB_addr);
    old = irq_disable();
    w[2] = pvrio_seen_events & PVRIO_TA_EVENTS;
    w[3] = pvrio_seen_errors;
    pvrio_seen_events = pvrio_seen_errors = 0;
    irq_restore(old);
    crc = pvrio_crc32_words(crc, w, 4);
    printf("PVRIO hash %s %08lx\n", name, (unsigned long)~crc);
}

static void pvrio_hw_dump_regs(uint32_t addr, int words, const char *name, const char *suffix) {
    static uint32_t copy[1024];
    char path[200];
    FILE *f;
    int i;
    if(words > 1024)
        words = 1024;
    pvrio_guard_read();
    for(i = 0; i < words; i++)
        copy[i] = *(volatile uint32_t *)(0xa05f8000 + addr + 4u * (uint32_t)i);
    snprintf(path, sizeof(path), DUMP_DIR "/%s.hw%s", name, suffix);
    f = fopen(path, "wb");
    if(!f)
        return;
    fwrite(copy, 4, words, f);
    fclose(f);
}

static void pvrio_hw_scan32(uint32_t addr, int words, uint32_t value, const char *name) {
    const volatile uint32_t *src = (const volatile uint32_t *)(0xa5000000 + addr);
    int i, n = 0;
    pvrio_guard_read();
    for(i = 0; i < words; i++) {
        uint32_t w = src[i];
        if(w != value && n++ < 64)
            printf("PVRIO scan %s %06lx %08lx\n", name, (unsigned long)(addr + 4u * (uint32_t)i), (unsigned long)w);
    }
    printf("PVRIO scan %s count %d\n", name, n);
}

static void pvrio_read32(uint32_t addr, int words, uint32_t *out) {
    const volatile uint32_t *src = (const volatile uint32_t *)(0xa5000000 + addr);
    int i;
    const uint32_t count = (uint32_t)words;
    pvrio_hash('B', addr, &count, 1);         /* where and how much; what comes back is not in the checksum */
    pvrio_guard_read();
    for(i = 0; i < words; i++)
        out[i] = src[i];
}

static void pvrio_hw_say(const char *text) {
    printf("%s\n", text);
}

static void pvrio_vblank(void) {
    vid_waitvbl();
}

static void pvrio_close(void) {
}
#endif

#endif
