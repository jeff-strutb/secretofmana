/*
 * host.c: runs each routine's original code and its C from the same state and
 * compares what they leave: work RAM, cartridge RAM, every write to a hardware
 * register in order, and the registers a caller reads.
 *
 * The original runs in a 65816 interpreter over the user's ROM. Its stack is
 * kept apart from work RAM, at $5000 to $5FFF of bank 0 where the machine has
 * nothing (a stack byte nothing reads is not game state). The compiler's parts
 * of the game keep their variables there, reach them through the direct page,
 * hand out pointers to them and even run code made there. The C has the same
 * ground for what others must reach by an address (frame_take). Setting the
 * stack to a place outside is one of the title program's threads giving way
 * to another, or a start afresh: both sides note where to, and go on. A
 * routine the C calls is, in the first pass, the original again, so each
 * routine stands or falls by itself; in the linked pass it is the C.
 *
 * Hardware reads give values made from the seed, the register and how many
 * times it has been read, the same for both sides; multiplication, division
 * and the work RAM port are worked out. A place read over and over with
 * nothing written changes by itself after a while, as an interrupt would
 * change it.
 *
 * States are first made at random. While some of the routine's instructions
 * have not run, more are bred from the ones that came furthest: for a branch
 * whose other way has not been seen, what the routine read last before it is
 * changed (see breed).
 *
 * What is still left then is behind a call that does not return in time (a main
 * loop, a whole battle). For that the routine is also run with stand-ins for
 * what it calls: on both sides a call only notes the routine, what it is given
 * and all of memory, then changes some places and hands back made-up results,
 * the same on both sides (see stand_in).
 */
#include "host.h"
#include "ops.h"
#include <setjmp.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/time.h>
#include <unistd.h>

enum { IMG = 0x220000, RAMCODE = 0x210000, TITLE = 0x208000, TITLE_LEN = 0x56D6, WRAM = 0x20000, SRAM = 0x2000, LOGN = 1 << 20 };
static u8 img[IMG];
static u8 wram[WRAM], sram[SRAM], wram0[WRAM], sram0[SRAM], wram1[WRAM], sram1[SRAM];
static u8 isins[IMG];
static u8 part[IMG];          /* code that only runs as a piece of the routine under test */
static u8 seen_ins[IMG];
static u32 seed;
bool linked;

enum { PUSHED_CALL = 0xC13B9F, PUSHED_CALL_2 = 0xC13AF4 };
enum { SENT_IN = 0xFFF0, SENT_OUT = 0xFFE0 };     /* where the frames return to */

/* ---- why a run ended ---- */
enum { DONE, WILD, BUDGET, ODD, TRAP, STOPPED };
static sigjmp_buf out_of_here;
static int reason;
static u32 where;
static void leave(int why, u32 at)
{
    reason = why;
    where = at;
    siglongjmp(out_of_here, 1);
}

/* ---- the bus ---- */
typedef struct {
    u16 hwcount[0x400];
    u8 last[0x400];
    u16 product, quotient;
    u32 m7, wmadd;
    u8 m7a_lo, m7b_lo;
    u16 m7a;
    u32 nlog, nall, quiet, ring[4], work;
} Bus;
static Bus bus;
static u32 logv[2][LOGN], allv[2][LOGN], allpc[2][LOGN];
static u32 at_ins;             /* the original's instruction being run, 0 in the C */
static int side;
static bool in_asm, longer;
static u32 last_asm;           /* how many writes the original made */
static u32 stop_after;          /* stop at this many writes (routines that never return) */

static u32 mix(u32 a, u32 b)
{
    u32 h = a * 0x9E3779B1u ^ b * 0x85EBCA77u;
    h ^= h >> 15; h *= 0x2C1B3C6Du; h ^= h >> 13; h *= 0x297A2D39u; h ^= h >> 16;
    return h;
}

static int hwslot(u32 off)
{
    if (off >= 0x2100 && off < 0x2200) return (int)(off - 0x2100);
    if (off >= 0x4000 && off < 0x4020) return (int)(off - 0x4000 + 0x100);
    if (off >= 0x4200 && off < 0x4220) return (int)(off - 0x4200 + 0x140);
    if (off >= 0x4300 && off < 0x4380) return (int)(off - 0x4300 + 0x180);
    return -1;
}

static void still(u32 a, u8 *p)
{
    /* a loop that only reads: let the place change, but not before a loop
       that counts a byte down has had the time to end */
    int i;
    for (i = 0; i < 4; i++) {
        if (bus.ring[i] == a) break;
    }
    if (i == 4) {
        bus.ring[bus.quiet & 3] = a;
        if (bus.quiet > 8) bus.quiet = 4;
        bus.quiet++;
        return;
    }
    if (++bus.quiet > 1500) {
        *p = (u8)mix(seed ^ a, bus.quiet);
    }
}

/* what the original looked at last: places (cartridge RAM from $20000) and numbers */
enum { NREAD = 12, NNUM = 6 };
static u32 reads[NREAD], numbers[NNUM], nreads, nnumbers;
static bool tracing;
static void looked(u32 a)
{
    if (tracing) reads[nreads++ % NREAD] = a;
}

/* ---- the stack's ground ---- */
static u8 stk[0x10000];
static bool pointed;            /* a pointer to a place in it has been made */
static bool touched[0x1000];    /* where the original went by a pointer */
static bool ground(u32 off) { return off >= 0x5000 && off < 0x6000; }
/* Reached by a pointer: only where one was made, else the pointer is no state
   the game has. */
static u8 *by_pointer(u32 a)
{
    u32 off = a & 0xFFFF;
    if (!pointed || !(off < 0x5400 ? side : off >= 0x5C00 && off < 0x5F40 && in_asm)) leave(WILD, a);
    if (!side) touched[off & 0xFFF] = true;
    return &stk[off];
}

static u32 budget_c;
u8 rd8(u32 a)
{
    u32 bank = a >> 16 & 0xFF, off = a & 0xFFFF;
    if (!in_asm && ++bus.work > budget_c) leave(BUDGET, a);
    if ((bank & 0xFE) == 0x7E) {
        u8 *p = &wram[a & 0x1FFFF];
        looked(a & 0x1FFFF);
        still(a & 0x1FFFF, p);
        return *p;
    }
    if (bank >= 0xC0) return img[a & 0x1FFFFF];
    if (off < 0x2000 && !(bank & 0x40)) {
        looked(off);
        still(off, &wram[off]);
        return wram[off];
    }
    if (bank & 0x40) return img[a & 0x1FFFFF];
    if (off >= 0x8000) return img[(bank & 0x1F) << 16 | off];
    if (!bank && ground(off)) return *by_pointer(a);
    if (off >= 0x6000) {
        if ((bank & 0x3F) < 0x30) return 0;
        looked(WRAM + off - 0x6000);
        return sram[off - 0x6000];
    }
    int s = hwslot(off);
    if (s < 0) return 0;
    switch (off) {
    case 0x4214: return (u8)bus.quotient;
    case 0x4215: return (u8)(bus.quotient >> 8);
    case 0x4216: return (u8)bus.product;
    case 0x4217: return (u8)(bus.product >> 8);
    case 0x2134: return (u8)bus.m7;
    case 0x2135: return (u8)(bus.m7 >> 8);
    case 0x2136: return (u8)(bus.m7 >> 16);
    case 0x2180: { u8 v = wram[bus.wmadd & 0x1FFFF]; bus.wmadd++; return v; }
    }
    if (off >= 0x4300) return bus.last[s];
    u32 h = mix(seed ^ off, ++bus.hwcount[s]);
    if (off >= 0x2140 && off < 0x2180 && h & 0x100) return bus.last[(off & 3) + 0x40];
    return (u8)h;
}

void wr8(u32 a, u8 v)
{
    u32 bank = a >> 16 & 0xFF, off = a & 0xFFFF;
    if (!in_asm && ++bus.work > budget_c) leave(BUDGET, a);
    bus.quiet = 0;
    bus.ring[0] = bus.ring[1] = bus.ring[2] = bus.ring[3] = ~0u;
    u32 where_to = a;
    int s = -1;
    if ((bank & 0xFE) == 0x7E) {
        wram[a & 0x1FFFF] = v;
        where_to = a & 0x1FFFF;
    } else if (!(bank & 0x40) && off < 0x2000) {
        wram[off] = v;
        where_to = off;
    } else if (!(bank & 0x40) && off >= 0x6000 && off < 0x8000 && (bank & 0x3F) >= 0x30) {
        sram[off - 0x6000] = v;
    } else if (!bank && ground(off)) {
        *by_pointer(a) = v;
        return;
    } else {
        if (!(bank & 0x40)) s = hwslot(off);
        if (s >= 0) {
            where_to = off;
            switch (off) {
            case 0x4203: bus.product = (u16)(bus.last[0x142] * v); break;
            case 0x4206: {
                u16 n = (u16)(bus.last[0x144] | bus.last[0x145] << 8);
                bus.quotient = v ? (u16)(n / v) : 0xFFFF;
                bus.product = v ? (u16)(n % v) : n;
                break;
            }
            case 0x211B: bus.m7a = (u16)(v << 8 | bus.m7a_lo); bus.m7a_lo = v; break;
            case 0x211C: bus.m7 = (u32)((s32)(s16)bus.m7a * (s8)v); break;
            case 0x2180: wram[bus.wmadd & 0x1FFFF] = v; bus.wmadd++; break;
            case 0x2181: bus.wmadd = (bus.wmadd & 0x1FF00) | v; break;
            case 0x2182: bus.wmadd = (bus.wmadd & 0x100FF) | (u32)v << 8; break;
            case 0x2183: bus.wmadd = (bus.wmadd & 0xFFFF) | (u32)(v & 1) << 16; break;
            }
            bus.last[s] = v;
        }
        logv[side][bus.nlog++ & (LOGN - 1)] = where_to << 8 ^ v;
    }
    allv[side][bus.nall & (LOGN - 1)] = where_to << 8 ^ v;
    allpc[side][bus.nall & (LOGN - 1)] = in_asm ? at_ins : 0;
    if (++bus.nall == stop_after) leave(STOPPED, a);
}

/* What is noted beside the writes, the same way on both sides. */
static void note(u32 h)
{
    logv[side][bus.nlog++ & (LOGN - 1)] = h;
    allv[side][bus.nall & (LOGN - 1)] = h;
    allpc[side][bus.nall & (LOGN - 1)] = in_asm ? at_ins : 0;
}
static bool ended;
enum { SAVED_S = 0x1DF0 };      /* what the stack pointer reads as when it is kept in a variable */
static u16 cframe;              /* how much of the ground the C has taken */
void stack_switch(u16 s)
{
    bus.quiet = 0;
    note(0xF1000000u | s);
    if (++bus.nall == stop_after) leave(STOPPED, s);
}
void stack_enter(u16 s)
{
    note(0xF2000000u | s);
    bus.nall++;
    ended = true;
    leave(STOPPED, s);
}
u16 stack_now(void) { return SAVED_S; }
u16 frame_take(u16 n)
{
    u16 at = (u16)(0x5000 + cframe);
    cframe += n;
    pointed = true;
    return at;
}
void frame_give(u16 n) { cframe -= n; }

/* ---- the 65816 ---- */
typedef struct { u16 a, x, y, s, d; u32 pc; u8 db; bool m, xf, c, z, n, v, i, dec; } Cpu;
static Cpu cpu;
static u32 steps, budget;
static const Routine *own;      /* the routine whose coverage counts, or null */
static int depth;

/* The one test that looks past the top of the stack (ActorScriptWalkOn). The
   real stack is known from where the main loop calls the routines below; a
   routine tested by itself further in gets one of the four places there are. */
extern u16 walk_test_place;
static const struct { u32 pc; u16 s; } REAL_S[] = {
    { 0xC0B08C, 0x01FD }, { 0xC0B0D3, 0x01FB }, { 0xC0F4AB, 0x01FB }, { 0xC0FC8C, 0x01F9 }, { 0xC0FCB5, 0x01FB }, { 0xC0FCDE, 0x01F9 },
};
static u16 above;               /* the ground's stack less the real one */
static bool above_known, deeper;
static u16 past_stack(u16 ea) { return above_known ? (u16)(ea - above) : (u16)(walk_test_place - (deeper ? 2 : 0)); }

static u16 real_s;              /* where the stack was last set to outside its ground */
static bool moved_s;            /* it was */
enum { COPIED = 0x9A60, COPY_AT = 0x0B00, COPY_LEN = 0x31 };    /* the loop C0:998A copies to work RAM */
enum { PIECE = 0x14C06, PIECE_LEN = 0x2A, PIECE_IN = 8 };       /* the loop C1:4C30 copies to its frame */

/* The place in the image of the code at an address: what is copied to run
   elsewhere counts where it came from. */
static u32 imgoff(u32 pc)
{
    u32 b = pc >> 16, off = pc & 0xFFFF;
    if (ground(off) && (!b || b == 0x7E)) {
        u32 k = off - (u16)(cpu.d + PIECE_IN);
        return k < PIECE_LEN && stk[(u16)(cpu.d + PIECE_IN + 0x1C)] == 0x22 ? PIECE + k : RAMCODE | off;
    }
    if (b == 0x7E) return off >= 0x8000 ? 0x200000 | off : IMG - 8;
    if (!b && off >= COPY_AT && off < COPY_AT + COPY_LEN) return COPIED + off - COPY_AT;
    if ((b & 0x7F) < 0x20) return off >= 0x8000 ? (b & 0x1F) << 16 | off : IMG - 8;
    return b >= 0xC0 && b < 0xE0 ? pc - 0xC00000 : IMG - 8;
}
static const u8 *code_at(u32 pc, u32 o)
{
    u32 off = pc & 0xFFFF;
    if (pc >> 16 == 0 && off < 0x2000) return &wram[off];
    if (ground(off) && (pc >> 16 == 0 || pc >> 16 == 0x7E)) return &stk[off];
    return &img[o];
}
static void push(u8 v) { stk[cpu.s--] = v; }
static u8 pull(void) { return stk[++cpu.s]; }
static void push2(u16 v) { push((u8)(v >> 8)); push((u8)v); }
static u16 pull2(void) { u8 l = pull(); return (u16)(l | pull() << 8); }
static u8 getp(void) { return (u8)(cpu.n << 7 | cpu.v << 6 | cpu.m << 5 | cpu.xf << 4 | cpu.dec << 3 | cpu.i << 2 | cpu.z << 1 | cpu.c); }
static void setp(u8 p)
{
    cpu.n = p >> 7; cpu.v = p >> 6 & 1; cpu.m = p >> 5 & 1; cpu.xf = p >> 4 & 1;
    cpu.dec = p >> 3 & 1; cpu.i = p >> 2 & 1; cpu.z = p >> 1 & 1; cpu.c = p & 1;
    if (cpu.xf) { cpu.x &= 0xFF; cpu.y &= 0xFF; }
}
static u16 nz(u16 v, bool b8)
{
    if (b8) { v &= 0xFF; cpu.n = v >> 7; } else cpu.n = v >> 15;
    cpu.z = !v;
    return v;
}
/* The high byte of A is the high byte of a stack address, which TSC or TDC has
   left there: where the stack lies here is nothing the game knows. */
static u16 stack_kept;          /* where it has been put away in the stack */
static u16 way_back, way_s;     /* a real return address that ends the run, with S as it is then */
static u8 unsaid;               /* what the routine under test does not hand back this time: 1 A, 2 carry */
static bool stack_in_a, a_is_junk;      /* that; and that at the last return */
enum { TITLE_STACK = 0x1D };    /* where it lies in the title program, which writes that byte down */
enum { GAME_STACK = 0x01 };     /* and in the game, whose stack starts at $01FF */
static void set_a(u16 v, bool b8) { cpu.a = b8 ? (u16)((cpu.a & 0xFF00) | (v & 0xFF)) : v; }
static void adc(u16 b, bool sub)
{
    bool b8 = cpu.m;
    u32 mask = b8 ? 0xFF : 0xFFFF, a = cpu.a & mask, top = b8 ? 0x80 : 0x8000, r;
    b &= mask;
    if (cpu.dec) {      /* the digits one by one */
        if (sub) leave(ODD, cpu.pc);
        bool c = cpu.c;
        r = 0;
        for (int i = 0; i < (b8 ? 8 : 16); i += 4) {
            u32 t = (a >> i & 15) + (b >> i & 15) + c;
            c = t > 9;
            r |= ((c ? t + 6 : t) & 15) << i;
        }
        cpu.c = c;
        set_a(nz((u16)r, b8), b8);
        return;
    }
    r = a + b + cpu.c;
    cpu.v = (~(a ^ b) & (a ^ r) & top) != 0;
    cpu.c = r > mask;
    set_a(nz((u16)r, b8), b8);
}
static void cmp(u16 a, u16 b, bool b8)
{
    if (b8) { a &= 0xFF; b &= 0xFF; }
    cpu.c = a >= b;
    nz((u16)(a - b), b8);
}

/* Which routine a jump table's index, or a pointer, stands for. One that
   is not in the table goes to one that is, the same for both sides. */
u32 pick(u32 t, u16 key)
{
    const Table *q = &tables[t];
    u32 i;
    if (q->pointer) {
        for (i = 0; i < q->n; i++) {
            if ((q->member[i] & 0xFFFF) == key) return i;
        }
        i = key % q->n;
    } else {
        i = (u32)(key >> 1) % q->n;
    }
    while (!q->member[i]) i = (i + 1) % q->n;
    return i;
}

static u32 rs;
static u32 rnd(void) { rs ^= rs << 13; rs ^= rs >> 17; rs ^= rs << 5; return rs; }
static u8 some_byte(const Routine *q);

/* ---- stand-ins ---- */
enum { NTURN = 24, NEVENT = 4096 };
static const Routine *standing;     /* the routine under test, when what it calls is stood in for */
static u32 turn[NTURN], ncalls;     /* changes the made-up results of the first calls */
static bool lost_here;
static struct { u32 at, mem; u16 id, a, x, y; } events[2][NEVENT];
static u32 nevents[2];
static u16 first_id[IMG];
static u8 *for_real;                /* callees that run for real although they could be stood in for */

static u32 memory_now(void)
{
    uint64_t h = 0x9E3779B97F4A7C15u;
    const uint64_t *w = (const uint64_t *)(const void *)wram;
    for (u32 i = 0; i < WRAM / 8; i++) h = (h ^ w[i]) * 0x100000001B3u, h ^= h >> 29;
    w = (const uint64_t *)(const void *)sram;
    for (u32 i = 0; i < SRAM / 8; i++) h = (h ^ w[i]) * 0x100000001B3u, h ^= h >> 29;
    return (u32)(h ^ h >> 32);
}

static u16 some_word(u32 r)
{
    switch (r & 7) {
    case 0: return 0;
    case 1: case 2: return (u16)(r >> 8 & 0x1E);
    case 3: case 4: return some_byte(standing);
    case 5: return (u16)(r >> 8 & 0x7FF);
    case 6: return (u16)(some_byte(standing) | some_byte(standing) << 8);
    default: return (u16)(r >> 8);
    }
}

static void stand_in(const Routine *q, Regs *r)
{
    u32 h = q->entry * 31, id = (u32)(q - routines);
    for (const char *p = q->in2; *p; p++) {
        u32 v = 0;
        switch (*p) {
        case 'A': v = r->a; break;
        case 'X': v = r->x; break;
        case 'Y': v = r->y; break;
        case 'a': v = r->a & 0xFF; break;
        case 'x': v = r->x & 0xFF; break;
        case 'y': v = r->y & 0xFF; break;
        case 'h': v = r->a >> 8; break;
        case 'i': v = r->x >> 8; break;
        case 'j': v = r->y >> 8; break;
        case 'c': v = r->c; break;
        case 'z': v = r->z; break;
        case 'n': v = r->n; break;
        case 'v': v = r->v; break;
        }
        h = mix(h ^ (u32)*p, v);
    }
    if (q->ndb) h = mix(h, r->db);
    u32 mem = memory_now();
    if (nevents[side] < NEVENT) {
        events[side][nevents[side]].at = bus.nall;
        events[side][nevents[side]].mem = mem;
        events[side][nevents[side]].id = (u16)id;
        events[side][nevents[side]].a = r->a;
        events[side][nevents[side]].x = r->x;
        events[side][nevents[side]++].y = r->y;
    }
    h = mix(h, mem);
    steps += 400;
    logv[side][bus.nlog++ & (LOGN - 1)] = h;
    allv[side][bus.nall & (LOGN - 1)] = h;
    allpc[side][bus.nall & (LOGN - 1)] = in_asm ? at_ins : 0;
    if (q->stand == 2) { bus.nall++; ended = true; leave(STOPPED, q->entry); }
    if (++bus.nall == stop_after) leave(STOPPED, q->entry);
    u32 was = rs, k = ncalls++;
    rs = mix(seed ^ (k < NTURN ? turn[k] : 0), k + 77) | 1;
    bool told = k < NTURN && turn[k] & 1;
    for (u32 i = rnd() >> 7 & 3; i && standing->naddrs; i--) {
        u32 a = standing->addrs[rnd() % standing->naddrs] & 0x1FFFF;
        u8 v = some_byte(standing);
        if (standing->entry >> 16 != 0x7E || a < (TITLE & 0xFFFF) || a >= (TITLE & 0xFFFF) + TITLE_LEN) wram[a] = v;
    }
    for (const char *p = q->out; *p; p++) {
        u32 n = rnd();
        if (told && strchr("AXYaxyh", *p)) {           /* the first result is a given number */
            u16 v = (u16)(turn[k] >> 8);
            told = false;
            if (*p == 'A') r->a = v;
            if (*p == 'X') r->x = v;
            if (*p == 'Y') r->y = v;
            if (*p == 'a') r->a = (u16)((r->a & 0xFF00) | (v & 0xFF));
            if (*p == 'h') r->a = (u16)((r->a & 0xFF) | v << 8);
            if (*p == 'x') r->x = v & 0xFF;
            if (*p == 'y') r->y = v & 0xFF;
            continue;
        }
        switch (*p) {
        case 'A': r->a = some_word(n); break;
        case 'X': r->x = some_word(n); break;
        case 'Y': r->y = some_word(n); break;
        case 'h': r->a = (u16)((r->a & 0xFF) | (some_word(n) & 0xFF00)); break;
        /* an index of which only the high byte is told of keeps its low one */
        case 'i': r->x &= 0xFF; break;
        case 'j': r->y &= 0xFF; break;
        case 'a': r->a = (u16)((r->a & 0xFF00) | some_byte(standing)); break;
        case 'x': r->x = some_byte(standing); break;
        case 'y': r->y = some_byte(standing); break;
        case 'c': r->c = n >> 9 & 1; break;
        case 'z': r->z = n >> 9 & 1; break;
        case 'n': r->n = n >> 9 & 1; break;
        case 'v': r->v = n >> 9 & 1; break;
        }
    }
    bus.quiet = 0;
    rs = was;
}

/* The original is about to run something else than its own: a stand-in for it,
   if it can have one. True if the routine under test has returned. */
static bool real_one, gone_on;      /* in a callee that runs for real; and that by a jump, so for good */
static bool stood_in(u32 pc, u32 o)
{
    u32 id = first_id[o];
    if (!id) return false;
    const Routine *q = &routines[id - 1];
    for (u32 i = id - 1; i < nroutines; i++) {      /* the form with these widths */
        if (imgoff(routines[i].entry) == o && routines[i].m == cpu.m && routines[i].x == cpu.xf) { q = &routines[i]; break; }
    }
    if (!q->stand || !routines[id - 1].stand || for_real[first_id[imgoff(q->entry)]]) return false;
    u8 back = q->back[cpu.m << 1 | cpu.xf];
    if (back > 3) leave(ODD, pc);
    Regs r;
    memset(&r, 0, sizeof r);
    r.a = cpu.a; r.x = cpu.x; r.y = cpu.y; r.c = cpu.c; r.z = cpu.z; r.n = cpu.n; r.v = cpu.v;
    r.db = cpu.db;
    stand_in(q, &r);
    cpu.a = r.a; cpu.x = r.x; cpu.y = r.y; cpu.c = r.c; cpu.z = r.z; cpu.n = r.n; cpu.v = r.v;
    cpu.m = back >> 1; cpu.xf = back & 1;
    if (cpu.xf) { cpu.x &= 0xFF; cpu.y &= 0xFF; }
    if (q->dbout >= 0) cpu.db = (u8)q->dbout;
    if (q->dout >= 0) cpu.d = (u16)q->dout;
    u16 to = (u16)(pull2() + 1);
    u32 pb = pc & 0xFF0000;
    if (q->inner == 3) pb = (u32)pull() << 16;
    if (depth > 1) depth--;
    cpu.pc = to == SENT_IN || to == SENT_OUT ? to : pb | to;
    return true;
}

/* Branches of the routine under test whose other way has not run yet, with
   what had been looked at before each. */
typedef struct { u32 reads[NREAD], numbers[NNUM], nreads, nnumbers, ncalls; } Fork;
enum { NFORK = 48 };
static Fork forks[NFORK];
static u32 nforks;
static u8 in_body[IMG];

static void note_fork(void)
{
    Fork *f = &forks[nforks < NFORK ? nforks : mix(steps, nforks) % NFORK];
    nforks++;
    f->nreads = nreads < NREAD ? nreads : NREAD;
    f->nnumbers = nnumbers < NNUM ? nnumbers : NNUM;
    for (u32 i = 0; i < f->nreads; i++) f->reads[i] = reads[(nreads - 1 - i) % NREAD];
    for (u32 i = 0; i < f->nnumbers; i++) f->numbers[i] = numbers[(nnumbers - 1 - i) % NNUM];
    f->ncalls = ncalls;
}

static void fork_at(u32 other)
{
    u32 o = imgoff(other);
    if (in_body[o] && !seen_ins[o]) note_fork();
}

/* pointers in the direct page, which may be the routine's frame */
static u16 dp16(u16 a) { return ground(a) ? (u16)(stk[a] | stk[a + 1] << 8) : rd16(a); }
static u32 dp24(u16 a) { return ground(a) ? stk[a] | (u32)stk[a + 1] << 8 | (u32)stk[a + 2] << 16 : rd24(a); }

static void set_s(u16 v)
{
    if (ground(v)) { cpu.s = v; return; }
    real_s = v;
    moved_s = true;
    stack_switch(v);
}

static void low(u32 base, u32 ea)
{
    /* past the 8 KB of work RAM that bank 0 shows: not a state the game has.
       With 0 for the array the index is an address of its own. */
    if (base > 3 && base < 0x2000 && ea >= 0x2000) { lost_here = own && depth == 1; leave(WILD, cpu.pc); }
}

static void run(void)
{
    u32 pc = 0;
    for (;;) {
        u32 ran_before = pc;
        pc = cpu.pc;
        u32 o = imgoff(pc);
        if (standing && own) {
            if (depth == 1 && in_body[o] && !gone_on) real_one = false;
            else if (!real_one) {
                if (stood_in(pc, o)) {
                    if (cpu.pc == SENT_IN || cpu.pc == SENT_OUT) return;
                    continue;
                }
                real_one = true;
                gone_on = depth == 1;
            }
        }
        if (!isins[o]) leave(WILD, pc);
        for (u32 i = 0; i < sizeof REAL_S / sizeof *REAL_S; i++) {
            if (o == REAL_S[i].pc - 0xC00000) { above = (u16)(cpu.s - REAL_S[i].s); above_known = true; }
        }
        if (o == 0xF4CB) deeper = false;
        if (o == 0xF8EE) deeper = true;
        if (linked) {       /* what limits() says of a routine holds for it when it is called, too */
            if (o == 0x00C2A && wram[0xA163] & 1) leave(WILD, pc);
            if (pc == 0x7E86F1) stk[(u16)(cpu.s - 11)] = 0;     /* a byte of its frame it never sets: the C takes 0 */
        }
        if (++steps > budget) leave(BUDGET, pc);
        at_ins = pc;
        if (own && (depth == 1 || part[o])) seen_ins[o] |= 2;
        const u8 *code = code_at(pc, o);
        u8 op = code[0];
        int mode = op_mode[op], mn = op_mn[op];
        bool idx8 = cpu.xf, mem8 = cpu.m;
        u32 ea = 0, n = op_len[op];
        if (mode == IMMM) n = cpu.m ? 2 : 3;
        if (mode == IMMX) n = cpu.xf ? 2 : 3;
        u32 arg = n == 1 ? 0 : n == 2 ? code[1] : n == 3 ? code[1] | (u32)code[2] << 8 : code[1] | (u32)code[2] << 8 | (u32)code[3] << 16;
        u32 pb = pc & 0xFF0000, next = pb | ((pc + n) & 0xFFFF), db = (u32)cpu.db << 16;
        cpu.pc = next;
        bool isstk = false;
#define DPA(k) ((u16)(cpu.d + (k)))
        switch (mode) {
        case DP: ea = DPA(arg); break;
        case DPX: ea = DPA(arg + cpu.x); low(DPA(arg), ea); break;
        case DPY: ea = DPA(arg + cpu.y); low(DPA(arg), ea); break;
        case DPI: ea = db | dp16(DPA(arg)); break;
        case DPXI: ea = db | dp16(DPA(arg + cpu.x)); break;
        case DPIY: ea = (db | dp16(DPA(arg))) + cpu.y; break;
        case DPIL: ea = dp24(DPA(arg)); break;
        case DPILY: ea = dp24(DPA(arg)) + cpu.y; break;
        case SR: ea = (u16)(cpu.s + arg); isstk = true; break;
        case SRIY: { u16 q = (u16)(cpu.s + arg); ea = (db | (u32)(stk[q] | stk[(u16)(q + 1)] << 8)) + cpu.y; break; }
        case ABS: ea = db | arg; break;
        case ABSX: ea = (db | arg) + cpu.x; if (!(db & 0x400000)) low(arg, arg + cpu.x); break;
        case ABSY: ea = (db | arg) + cpu.y; if (!(db & 0x400000)) low(arg, arg + cpu.y); break;
        case LONG: ea = arg; break;
        case LONGX: ea = arg + cpu.x; if (!(arg >> 16)) low(arg, ea); break;
        case REL: ea = pb | ((next + (u32)(s32)(s8)arg) & 0xFFFF); break;
        case RELL: ea = pb | ((next + arg) & 0xFFFF); break;
        default: break;
        }
        ea &= 0xFFFFFF;
        /* a run of data over the end of work RAM: no pointer of the game's does that */
        if (db == 0x7F0000 && ea >> 16 == 0x80) leave(WILD, pc);
        if ((mode == DP || mode == DPX || mode == DPY) && ground(ea)) {
            if (!ground(cpu.d)) leave(WILD, pc);        /* nothing lies there in the machine */
            isstk = true;
        }
        if (tracing && (mode == IMMM || mode == IMMX)) numbers[nnumbers++ % NNUM] = arg;
#define IMMED (mode == IMMM || mode == IMMX || mode == IMM)
#define RD(b8) (IMMED ? (u16)arg : isstk ? (u16)((b8) ? stk[ea] : stk[ea] | stk[(u16)(ea + 1)] << 8) : (u16)((b8) ? rd8(ea) : rd16(ea)))
#define WR(v, b8) do { if (isstk) { stk[ea] = (u8)(v); if (!(b8)) stk[(u16)(ea + 1)] = (u8)((v) >> 8); } else if (b8) wr8(ea, (u8)(v)); else wr16(ea, (u16)(v)); } while (0)
#define BR(t) do { bool go = (t); if (tracing && own && depth == 1) fork_at(go ? next : ea); if (go) cpu.pc = ea; } while (0)
        switch (mn) {
        case LDA: stack_in_a &= mem8; set_a(nz(RD(mem8), mem8), mem8); break;
        case LDX: cpu.x = nz(RD(idx8), idx8); break;
        case LDY: cpu.y = nz(RD(idx8), idx8); break;
        case STA: {
            u16 v = cpu.a;
            if (stack_in_a && !mem8 && !isstk) v = (u16)((pc >> 16 == 0x7E ? TITLE_STACK : GAME_STACK) << 8 | (v & 0xFF));
            if (isstk && !mem8 && mode == SR) stack_kept = stack_in_a ? (u16)ea : stack_kept == ea ? 0 : stack_kept;
            WR(v, mem8);
            break;
        }
        case STX: WR(cpu.x, idx8); break;
        case STY: WR(cpu.y, idx8); break;
        case STZ: WR(0, mem8); break;
        case ADC: adc(RD(mem8), false); break;
        case SBC: adc((u16)~RD(mem8), true); break;
        case AND: { u16 v = RD(mem8); if (!mem8 && !(v >> 8)) stack_in_a = false; set_a(nz(cpu.a & v, mem8), mem8); break; }
        case ORA: set_a(nz(cpu.a | RD(mem8), mem8), mem8); break;
        case EOR: set_a(nz(cpu.a ^ RD(mem8), mem8), mem8); break;
        case CMP: {
            u16 v = RD(mem8);
            if (tracing && !IMMED) { numbers[nnumbers++ % NNUM] = v; numbers[nnumbers++ % NNUM] = mem8 ? cpu.a & 0xFF : cpu.a; }
            cmp(cpu.a, v, mem8);
            break;
        }
        case CPX: cmp(cpu.x, RD(idx8), idx8); break;
        case CPY: cmp(cpu.y, RD(idx8), idx8); break;
        case BIT: {
            bool past = o == 0x11C34 || o == 0x11C47;
            u16 v = past ? rd8(past_stack((u16)ea)) : RD(mem8);
            if (mode != IMMM) { cpu.n = v >> (mem8 ? 7 : 15) & 1; cpu.v = v >> (mem8 ? 6 : 14) & 1; }
            cpu.z = !((mem8 ? v & 0xFF : v) & cpu.a);
            break;
        }
        case TSB: case TRB: {
            u16 v = RD(mem8), a = mem8 ? cpu.a & 0xFF : cpu.a;
            cpu.z = !(v & a);
            v = mn == TSB ? v | a : v & (u16)~a;
            WR(v, mem8);
            break;
        }
        case ASL: case LSR: case ROL: case ROR: case INC: case DEC: {
            u32 v = mode == ACC ? (mem8 ? cpu.a & 0xFF : cpu.a) : RD(mem8), top = mem8 ? 0x80 : 0x8000;
            bool c = cpu.c;
            if (mn == ASL) { cpu.c = (v & top) != 0; v <<= 1; }
            if (mn == ROL) { cpu.c = (v & top) != 0; v = v << 1 | c; }
            if (mn == LSR) { cpu.c = v & 1; v >>= 1; }
            if (mn == ROR) { cpu.c = v & 1; v = v >> 1 | (c ? top : 0); }
            if (mn == INC) v++;
            if (mn == DEC) v--;
            v = nz((u16)v, mem8);
            if (mode == ACC) set_a((u16)v, mem8); else WR(v, mem8);
            break;
        }
        case INX: cpu.x = nz((u16)(cpu.x + 1), idx8); break;
        case INY: cpu.y = nz((u16)(cpu.y + 1), idx8); break;
        case DEX: cpu.x = nz((u16)(cpu.x - 1), idx8); break;
        case DEY: cpu.y = nz((u16)(cpu.y - 1), idx8); break;
        case TAX: cpu.x = nz(cpu.a, idx8); break;
        case TAY: cpu.y = nz(cpu.a, idx8); break;
        case TXA: stack_in_a &= mem8; set_a(nz(cpu.x, mem8), mem8); break;
        case TYA: stack_in_a &= mem8; set_a(nz(cpu.y, mem8), mem8); break;
        case TXY: cpu.y = nz(cpu.x, idx8); break;
        case TYX: cpu.x = nz(cpu.y, idx8); break;
        case TDC: cpu.a = nz(cpu.d, false); pointed |= stack_in_a = ground(cpu.d); break;
        case TCD: cpu.d = nz(cpu.a, false); break;
        case TSC: {      /* kept in a variable, or the thread's new stack, or the frame's start */
            u8 then = code[1];
            bool kept = then == 0x8D || then == 0x8F || then == 0x9D || then == 0x99 || then == 0x85;
            stack_in_a = !kept;
            cpu.a = nz(kept ? SAVED_S : then == 0x29 && moved_s ? real_s : then == 0x29 ? SAVED_S : cpu.s, false);
            break;
        }
        case TCS:
            if (ground(cpu.a) && code_at(ran_before, imgoff(ran_before))[0] == 0xBD) leave(WILD, pc);     /* a thread's kept stack is never here */
            set_s(cpu.a);
            break;
        case TSX: cpu.x = nz(SAVED_S, idx8); break;
        case TXS: set_s(cpu.x); break;
        case WAI: break;
        case XBA: stack_in_a = false; cpu.a = (u16)(cpu.a >> 8 | cpu.a << 8); nz(cpu.a, true); break;
        case PHA: if (!mem8) push((u8)(cpu.a >> 8)); push((u8)cpu.a); break;
        case PHX: if (!idx8) push((u8)(cpu.x >> 8)); push((u8)cpu.x); break;
        case PHY: if (!idx8) push((u8)(cpu.y >> 8)); push((u8)cpu.y); break;
        case PLA: stack_in_a = mem8 ? stack_in_a : stack_kept == (u16)(cpu.s + 1); set_a(nz(mem8 ? pull() : pull2(), mem8), mem8); break;
        case PLX: cpu.x = nz(idx8 ? pull() : pull2(), idx8); break;
        case PLY: cpu.y = nz(idx8 ? pull() : pull2(), idx8); break;
        case PHP: push(getp()); break;
        case PLP: setp(pull()); break;
        case PHB: push(cpu.db); break;
        case PLB: cpu.db = (u8)nz(pull(), true); break;
        case PHK: push((u8)(pc >> 16)); break;
        case PHD: push2(cpu.d); break;
        case PLD: cpu.d = nz(pull2(), false); break;
        case PEA: push2((u16)arg); break;
        case PEI: push2(dp16(DPA(arg))); break;
        case PER: push2((u16)ea); break;
        case CLC: cpu.c = false; break;
        case SEC: cpu.c = true; break;
        case CLV: cpu.v = false; break;
        case CLI: cpu.i = false; break;
        case SEI: cpu.i = true; break;
        case XCE: if (cpu.c) leave(ODD, pc); cpu.c = true; break;    /* only ever to native mode */
        case CLD: cpu.dec = false; break;
        case SED: cpu.dec = true; break;
        case REP: setp((u8)(getp() & ~arg)); break;
        case SEP: setp((u8)(getp() | arg)); break;
        case NOP: break;
        case BPL: BR(!cpu.n); break;
        case BMI: BR(cpu.n); break;
        case BVC: BR(!cpu.v); break;
        case BVS: BR(cpu.v); break;
        case BCC: BR(!cpu.c); break;
        case BCS: BR(cpu.c); break;
        case BNE:
            /* the unpacker's branch into its shifts, by the kind of packing: 0 to 5 */
            if (o == PIECE + 0x21 && imgoff(ea) - PIECE > 5) leave(WILD, pc);
            BR(!cpu.z);
            break;
        case BEQ: BR(cpu.z); break;
        case BRA: case BRL: cpu.pc = ea; break;
        case MVN: case MVP: {
            u32 dst = (arg & 0xFF) << 16, src = (arg >> 8) << 16;
            int step = mn == MVN ? 1 : -1;
            do {
                wr8(dst | cpu.y, rd8(src | cpu.x));
                cpu.x = (u16)(cpu.x + step); cpu.y = (u16)(cpu.y + step);
                if (idx8) { cpu.x &= 0xFF; cpu.y &= 0xFF; }
                if (++steps > budget) leave(BUDGET, pc);
            } while (cpu.a-- != 0);
            cpu.db = (u8)(dst >> 16);
            break;
        }
        case JMP: case JML: case JSR: case JSL: {
            u32 to;
            int t = -1;
            if (mode == ABS) to = pb | arg;
            else if (mode == LONG) to = arg;
            else {
                for (u32 i = 0; i < ntables; i++) {
                    if (imgoff(tables[i].at) == imgoff(mode == ABSXI ? (pb | arg) : pc)) { t = (int)i; break; }
                }
                if (t < 0) leave(ODD, pc);
                u32 i = pick((u32)t, mode == ABSXI ? cpu.x : rd16(arg));
                to = tables[t].member[i];
                if (tables[t].mute && tables[t].mute[i] && ran_before == pc - 2) {     /* a call for what only some of them hand back */
                    u16 from = (u16)(stk[(u16)(cpu.s + 1)] | stk[(u16)(cpu.s + 2)] << 8);
                    for (u32 k = 0; k < tables[t].nwish; k++) {
                        if (tables[t].wish[k].from == from && tables[t].wish[k].wants & tables[t].mute[i]) leave(WILD, pc);
                    }
                    if (from == (u16)(SENT_IN - 1) && own) unsaid = tables[t].mute[i];
                }
            }
            if (stack_in_a && pc >> 16 == 0x7E && (mn == JSL || mn == JSR)) {
                stack_in_a = false;
                cpu.a = (u16)(TITLE_STACK << 8 | (cpu.a & 0xFF));
            }
            if ((mn == JSL || mn == JSR) && cpu.s >= way_s) way_back = 0;      /* the way back has been pulled: the same address again is another call's */
            if (mn == JSL) { push((u8)(pc >> 16)); push2((u16)(next - 1)); }
            if (mn == JSR) push2((u16)(next - 1));
            if (mn == JSR || mn == JSL) depth++;
            cpu.pc = to;
            break;
        }
        case RTS: case RTL: case RTI: {
            if (pc == 0x7EA9A3 || pc == 0x7EA9C6) stack_enter(real_s);      /* a thread's first run: its routine lies on its stack */
            if (mn == RTI) setp(pull());
            u16 q = pull2();
            if (mn != RTI) q++;
            if (mn != RTS) pb = (u32)pull() << 16;
            if (pc == PUSHED_CALL || pc == PUSHED_CALL_2) {    /* RTS as a call: the pointer, and the way back, were pushed */
                for (u32 i = 0; i < ntables; i++) {
                    if (tables[i].at == pc) q = (u16)tables[i].member[pick(i, q)];
                }
                depth++;
                cpu.pc = pb | q;
                break;
            }
            if (depth > 1 && !(ground(q) && (!(pb >> 16) || pb >> 16 == 0x7E))) depth--;
            if (way_back && q == (u16)(way_back + 1) && cpu.s == way_s) q = SENT_IN;
            if (q == SENT_IN || q == SENT_OUT) { cpu.pc = q; return; }
            cpu.pc = pb | q;
            break;
        }
        default: leave(ODD, pc);
        }
    }
}

void poison(Regs *r)
{
    memset(r, 0, sizeof *r);
    r->a = 0x5A5A; r->x = 0x00A5; r->y = 0x003C;
}

static void frame(u8 size, u16 sentinel, u32 bank, u8 p)
{
    /* RTI takes the address as it is, RTS and RTL one less */
    if (size >= 3) push((u8)(bank >> 16));
    push2((u16)(size == 4 ? sentinel : sentinel - 1));
    if (size == 4) push(p);
}

static bool is(const Routine *q, const char *name) { return !strcmp(q->name, name); }

/* Runs the original's routine with these registers, on the bus as it is. */
static void run_asm(const Routine *q, Regs *r)
{
    Cpu keep = cpu;
    bool was = in_asm;
    in_asm = true;
    u16 top = cpu.s;
    u16 lie[NUNDER];                    /* where the caller's bytes lie */
    int base = q->inner + (q->can_drop ? q->outer : 0);
    if (!q->can_drop) frame(q->outer, SENT_OUT, q->entry & 0xFF0000, 0x30);
    for (int i = base + q->nunder; i > base; i--) { lie[i] = cpu.s; push(r->under[i]); }
    frame(q->can_drop ? q->outer : q->inner, q->can_drop ? SENT_OUT : SENT_IN, q->entry & 0xFF0000, q->can_drop ? 0x30 : (u8)(q->m << 5 | q->x << 4));
    for (int i = q->npulls - 1; i >= 0; i--) {
        const Pull *u = &q->pulls[i];
        u16 v = u->value;
        if (u->kind == PULL_PARAM) v = r->s[u->value];
        if (u->kind == PULL_P) v |= (u16)(r->a & 0xC3);
        if (u->size == 2) push2(v); else push((u8)v);
    }
    u16 was_back = way_back, was_s = way_s;
    way_back = 0;
    if (q->can_drop) {
        way_s = cpu.s;
        way_back = q->back_at;
        frame(q->inner, way_back ? (u16)(way_back + 1) : SENT_IN, q->entry & 0xFF0000, 0);
    }
    cpu.a = r->a; cpu.x = r->x; cpu.y = r->y;
    cpu.c = r->c; cpu.z = r->z; cpu.n = r->n; cpu.v = r->v;
    cpu.m = q->m; cpu.xf = q->x; cpu.dec = false;
    /* from the title program's interrupt: IRQ off */
    cpu.i = is(q, "fn_E0A4E9") || is(q, "fn_E0A6FF") || is(q, "fn_E0A266");
    if (is(q, "fn_E0A4E9")) { cpu.c = true; cpu.z = cpu.n = cpu.v = cpu.m = false; }    /* it keeps the flags it comes with */
    if (cpu.xf) { cpu.x &= 0xFF; cpu.y &= 0xFF; }
    cpu.d = q->ndp ? r->dp : q->d >= 0x100000 ? (u16)(cpu.s + q->d - 0x108000) : (u16)q->d;
    cpu.db = q->ndb ? r->db : q->db; cpu.pc = q->entry;
    int kd = depth;
    const Routine *ko = own;
    stack_in_a = false;
    run();
    a_is_junk = stack_in_a;
    way_back = was_back; way_s = was_s;
    depth = kd; own = ko;
    r->a = cpu.a; r->x = cpu.x; r->y = cpu.y;
    r->c = cpu.c; r->z = cpu.z; r->n = cpu.n; r->v = cpu.v;
    for (int i = base + 1; i <= base + q->nunder; i++) r->under[i] = stk[lie[i]];
    r->drop = cpu.pc == SENT_OUT;
    if (r->drop && !q->can_drop) leave(WILD, q->entry);
    cpu = keep;
    cpu.s = top;
    in_asm = was;
}

void call_asm(u32 id, Regs *r)
{
    const Routine *ko = own;
    if (standing && !in_asm && routines[id].stand && !for_real[first_id[imgoff(routines[id].entry)]]) { stand_in(&routines[id], r); return; }
    own = NULL;
    run_asm(&routines[id], r);
    own = ko;
}

/* ---- states ---- */
static u8 some_byte(const Routine *q)
{
    u32 r = rnd();
    switch (r & 7) {
    case 0: return 0;
    case 1: return (u8)(r >> 8 & 3);
    case 2: return (u8)(1u << (r >> 8 & 7));
    case 3: return 0xFF;
    case 4: case 5:
        if (q->nimms) return (u8)(q->imms[(r >> 8) % q->nimms] + ((r >> 24) % 5 == 0 ? 1 : (r >> 24) % 5 == 1 ? -1 : 0));
        return (u8)(r >> 8);
    default: return (u8)(r >> 8);
    }
}

static void make_state(const Routine *q, u32 n, Regs *r)
{
    u32 kind = n % 6;
    rs = mix(q->entry, n) | 1;
    seed = mix(n, q->entry);
    u32 *w = (u32 *)(void *)wram0;
    if (kind == 0) {
        memset(wram0, 0, WRAM);
    } else if (kind == 1) {
        for (u32 i = 0; i < WRAM / 4; i++) w[i] = rnd();
    } else if (kind == 2) {
        for (u32 i = 0; i < WRAM / 4; i++) { u32 v = rnd(); w[i] = v & 0x0F0F0F0F & (v >> 7 & 0x01010101) * 0xFF; }
    } else if (kind == 3) {
        for (u32 i = 0; i < WRAM / 4; i++) w[i] = rnd() & 0x03030303;
    } else {
        u8 d[64];
        for (int i = 0; i < 64; i++) d[i] = some_byte(q);
        for (u32 i = 0; i < WRAM; i += 4) {
            u32 v = rnd();
            wram0[i] = d[v & 63]; wram0[i + 1] = d[v >> 8 & 63]; wram0[i + 2] = d[v >> 16 & 63]; wram0[i + 3] = d[v >> 24 & 63];
        }
    }
    for (u32 i = 0; i < SRAM / 4; i++) ((u32 *)(void *)sram0)[i] = kind ? rnd() : 0;
    if (kind) {
        for (u32 i = 0; i < q->naddrs; i++) {
            if (rnd() & 3) wram0[q->addrs[i] & 0x1FFFF] = some_byte(q);
        }
    }
    /* programs that lie in work RAM */
    if (q->entry >> 16 == 0x7E) memcpy(wram0 + (TITLE & 0xFFFF), img + TITLE, TITLE_LEN);
    if (q->entry >> 8 == COPY_AT >> 8 || q->unpacks) memcpy(wram0 + COPY_AT, img + COPIED, COPY_LEN);
    memset(r, 0, sizeof *r);
    u16 *g[3] = { &r->a, &r->x, &r->y };
    for (int i = 0; i < 3; i++) {
        u32 v = rnd();
        switch (v & 7) {
        case 0: *g[i] = 0; break;
        case 1: *g[i] = (u16)(v >> 8 & 0xF); break;
        case 2: *g[i] = (u16)(v >> 8 & 0x1E); break;
        case 3: case 4: *g[i] = some_byte(q); break;
        case 5: *g[i] = (u16)(v >> 8 & 0x7FF); break;
        case 6: *g[i] = (u16)(v >> 8 & 0xFF); break;
        default: *g[i] = (u16)(v >> 8); break;
        }
    }
    for (int i = 0; i < 8; i++) r->s[i] = (u16)(rnd() & (rnd() & 1 ? 0xFFFF : 0x3F));
    for (int i = 0; i < NUNDER; i++) r->under[i] = (u8)(rnd() & (rnd() & 1 ? 0xFF : 0x1E));
    if (q->ndp) r->dp = q->dps[rnd() % q->ndp];
    if (q->ndb) r->db = q->dbs[rnd() % q->ndb];
    u32 v = rnd();
    if (q->x) { r->x &= 0xFF; r->y &= 0xFF; }
    r->c = v & 1; r->z = v >> 1 & 1; r->n = v >> 2 & 1; r->v = v >> 3 & 1;
}

static void lay_down(int which)
{
    memcpy(wram, wram0, WRAM);
    memcpy(sram, sram0, SRAM);
    memset(&bus, 0, sizeof bus);
    memset(bus.ring, 0xFF, sizeof bus.ring);
    side = which;
    cpu.s = 0x5F00;
    real_s = cframe = 0;
    moved_s = above_known = deeper = false;
    walk_test_place = (u16)(0x0255 + 2 * (seed >> 5 & 3));
    pointed = stack_in_a = false;
    stack_kept = way_back = 0;
    memset(stk + 0x5000, 0, 0x1000);
    steps = 0;
    depth = 1;
}

static void on_trap(int s)
{
    reason = s == SIGALRM || s == SIGVTALRM ? BUDGET : TRAP;
    where = 0;
    siglongjmp(out_of_here, 1);
}

/* Linked, a leftover the C does not have (config/som/leftover.csv) also shows
   in what the routine's callers do: in the register, and in the words of work
   RAM it is put into, which nothing reads. */
static bool loose_place(const Routine *q, u32 a) { return linked && q->loose & 4 && (a == 0x381 || a == 0x385 || a == 0x386); }
static bool loose_write(const Routine *q, u32 one, u32 two) { return one >> 8 == two >> 8 && loose_place(q, one >> 8); }

static bool junk_a;             /* the original has left that in A for the routine under test */
static bool same_regs(const Routine *q, const Regs *a, const Regs *b, char *msg)
{
    if (q->can_drop && a->drop != b->drop) { sprintf(msg, "drop is %d, the C gives %d", a->drop, b->drop); return false; }
    for (const char *p = a->drop ? q->out_past : q->out; *p; p++) {
        u32 u = 0, v = 0;
        if (linked && (q->loose & 1 && strchr("Yyj", *p) || q->loose & 2 && *p == 'j' || q->loose & 4 && strchr("Xxi", *p))) continue;
        if (linked && q->loose & 2 && *p == 'Y') { u = a->y & 0xFF; v = b->y & 0xFF; if (u == v) continue; }
        if (unsaid & 1 && strchr("Aah", *p) || unsaid & 2 && *p == 'c') continue;
        switch (*p) {
        case 'A': u = a->a; v = b->a; break;
        case 'X': u = a->x; v = b->x; break;
        case 'Y': u = a->y; v = b->y; break;
        case 'a': u = a->a & 0xFF; v = b->a & 0xFF; break;
        case 'x': u = a->x & 0xFF; v = b->x & 0xFF; break;
        case 'h': u = a->a >> 8; v = b->a >> 8; break;
        case 'i': u = a->x >> 8; v = b->x >> 8; break;
        case 'j': u = a->y >> 8; v = b->y >> 8; break;
        case 'y': u = a->y & 0xFF; v = b->y & 0xFF; break;
        case 'c': u = a->c; v = b->c; break;
        case 'z': u = a->z; v = b->z; break;
        case 'n': u = a->n; v = b->n; break;
        case 'v': u = a->v; v = b->v; break;
        case '3': case '4': case '5': case '6': case '7': case '8': case '9': u = a->under[*p - '0']; v = b->under[*p - '0']; break;
        }
        if (*p >= 'E' && *p <= 'U') { u = a->under[*p - 'E' + 10]; v = b->under[*p - 'E' + 10]; }
        if (junk_a && *p == 'A') { u &= 0xFF; v &= 0xFF; }
        if (junk_a && *p == 'h') continue;
        if (u != v) { sprintf(msg, "%c is %04X, the C gives %04X", *p, u, v); return false; }
    }
    return true;
}

/* A state bred from another: the numbered random one with some bytes changed. */
typedef struct {
    u32 n, npatch, seed, nforks, turn[NTURN];
    struct { u32 at; u8 v; } patch[96];
    Regs in;
    Fork forks[NFORK];
} State;
enum { NSTATE = 48 };
static State kept[NSTATE], bred, now;
static State lost[8];                           /* went wild on the way to something new */
static u32 nlost;
static u32 nkept, fresh;                        /* fresh: instructions the last state ran first */

static void set_byte(const Routine *q, State *t, u32 a, u8 v)
{
    /* the programs themselves; of the copied loop the source address may change */
    if (q->entry >> 16 == 0x7E && a >= (TITLE & 0xFFFF) && a < (TITLE & 0xFFFF) + TITLE_LEN) return;
    if ((q->entry >> 8 == COPY_AT >> 8 || q->unpacks) && a >= COPY_AT && a < COPY_AT + COPY_LEN && a != COPY_AT + 1 && a != COPY_AT + 2 && a != COPY_AT + 0x17 && a != COPY_AT + 0x18) return;
    for (u32 i = 0; i < t->npatch; i++) {
        if (t->patch[i].at == a) { t->patch[i].v = v; return; }
    }
    u32 i = t->npatch < 96 ? t->npatch++ : rnd() % 96;
    t->patch[i].at = a;
    t->patch[i].v = v;
}

static u16 some_number(const Routine *q, const Fork *f)
{
    u32 r = rnd(), k = r & 15;
    if (k < 8 && f->nnumbers) {
        u16 v = (u16)f->numbers[(r >> 8) % (k < 5 ? 1 : f->nnumbers)];
        return (u16)(v + ((r >> 16) % 3 == 0 ? 0 : (r >> 16) % 3 == 1 ? 1 : -1));
    }
    if (k < 10) return 0;
    if (k == 10) return (u16)(1u << (r >> 8 & 15));
    if (k == 11) return 0xFFFF;
    if (k == 12) return (u16)(r >> 8 & 0x1F);
    if (k == 13) return (u16)(some_byte(q) | some_byte(q) << 8);
    return (u16)(r >> 8);
}

/* Makes `bred` from a kept state. */
static void breed(const Routine *q)
{
    const State *t = nlost && (!nkept || rnd() % 4 == 0) ? &lost[rnd() % (nlost < 8 ? nlost : 8)] : &kept[rnd() & 1 ? nkept - 1 - rnd() % (nkept < 6 ? nkept : 6) : rnd() % nkept];
    bred = *t;
    rs = mix(rs, bred.n) | 1;
    const Fork none = { 0 }, *f = t->nforks ? &t->forks[rnd() % (t->nforks < NFORK ? t->nforks : NFORK)] : &none;
    u32 times = 1 + (rnd() & 1) + (rnd() % 5 == 0 ? 3 : 0);
    while (times--) {
        u32 r = rnd();
        if (standing && f->ncalls && r >> 28 < 5) {        /* another result of one of the last calls */
            u32 k = f->ncalls - 1 - (r >> 8) % (f->ncalls < 4 ? f->ncalls : 4);
            if (k < NTURN) { bred.turn[k] = r & 0x10000 ? rnd() & ~1u : (u32)some_number(q, f) << 8 | 1; continue; }
        }
        if (f->nreads && r % 8 < 6) {
            u32 k = (r >> 8) % (r >> 16 & 1 ? (f->nreads < 3 ? f->nreads : 3) : f->nreads), a = f->reads[k];
            u16 v = some_number(q, f);
            bool pair = (r >> 17 & 1) && k + 1 < f->nreads && f->reads[k + 1] == a - 1;    /* perhaps a word: low byte read first */
            if (pair) { set_byte(q, &bred, a - 1, (u8)v); set_byte(q, &bred, a, (u8)(v >> 8)); }
            else set_byte(q, &bred, a, (u8)v);
        } else if (r % 8 == 6) {
            u16 *g[3] = { &bred.in.a, &bred.in.x, &bred.in.y };
            u32 k = (r >> 8) % 6;
            if (k < 3) { *g[k] = some_number(q, f); if (k && q->x) *g[k] &= 0xFF; }
            else if (k == 3) { bred.in.c = !bred.in.c; }
            else if (k == 4) { bred.in.s[r >> 12 & 7] = some_number(q, f); }
            else bred.in.under[(r >> 12) % NUNDER] = (u8)some_number(q, f);
        } else {
            if (r >> 8 & 1) bred.seed = r;
            if (q->naddrs) set_byte(q, &bred, q->addrs[(r >> 9) % q->naddrs] & 0x1FFFF, (u8)some_number(q, f));
        }
    }
}

/* What the game always has at some routines, where another state sends the
   original out of its data or its stack. */
static void limits(const Routine *q, Regs *r)
{
    if (is(q, "fn_C14C30")) {                   /* packed data lies in these banks and is unpacked into work RAM */
        static const u8 from[] = { 0xC7, 0xD8, 0xDA, 0xDB, 0xDC };
        r->a = (u16)(from[(r->a & 0xFF) % 5] | (0x7E | (r->a >> 8 & 1)) << 8);
    } else if (is(q, "fn_C00C2A") || is(q, "fn_C00229")) {
        wram0[0xA163] &= 0xFE;                  /* the window's rows left: the sizes are even, two go at a time */
    } else if (is(q, "fn_C09A60")) {            /* one caller: the port in bank 7F, X $01FF, no offset yet */
        r->x &= 0x01FF;
        wram0[0x0B3B] = 0;
    } else if (is(q, "fn_CC091D")) {            /* texts lie in ROM */
        wram0[0x1D03] = (u8)(0xC0 | (wram0[0x1D03] & 0x1F));
    } else if (is(q, "fn_E0A2EB")) {            /* cleared when the title starts; the other value is the debug message's */
        wram0[0x10097] = 0;
    } else if (is(q, "fn_C2362D")) {            /* the caller has just loaded X from there */
        wram0[0x0287] = (u8)r->x;
        wram0[0x0288] = (u8)(r->x >> 8);
    }
}

/* One state through both. 1 the same, 0 different, -1 not a state to test. */
/* mode: FULL, to its return; CUT, its writes in order up to a number, for what
   never returns; EITHER, whichever it does. */
enum { FULL, CUT, EITHER };
static int compare(const Routine *q, const State *t, u32 n, int mode, char *msg)
{
    bool prefix = mode == CUT;
    static Regs in, ra, rc;
    static u32 nlog, nall, nsteps;
    static Bus busa;
    make_state(q, t ? t->n : n, &in);
    if (t) {
        in = t->in;
        seed = t->seed;
        for (u32 i = 0; i < t->npatch; i++) {
            u32 a = t->patch[i].at;
            *(a < WRAM ? &wram0[a] : &sram0[a - WRAM]) = t->patch[i].v;
        }
    }
    limits(q, &in);
    now.n = t ? t->n : n;
    now.npatch = t ? t->npatch : 0;
    if (t) memcpy(now.patch, t->patch, sizeof now.patch);
    now.seed = seed;
    now.in = in;
    if (t) memcpy(turn, t->turn, sizeof turn); else memset(turn, 0, sizeof turn);
    memcpy(now.turn, turn, sizeof turn);
    nforks = nreads = nnumbers = ncalls = nevents[0] = nevents[1] = 0;
    ended = lost_here = real_one = gone_on = false;
    tracing = true;
    memset(touched, 0, sizeof touched);
    ra = rc = in;
    stop_after = mode == EITHER ? 1000 : prefix ? 3000 : 0;
    unsaid = 0;
    lay_down(0);
    budget = mode == EITHER ? 100000 : prefix ? 400000 : longer ? 6000000 : 150000;
    own = q;
    if (sigsetjmp(out_of_here, 1)) {
        own = NULL; in_asm = tracing = false;
        if (mode == FULL || (reason != STOPPED && reason != BUDGET)) {
            if (reason == WILD && lost_here) {
                bool new = false;
                for (u32 i = 0; i < q->nbody; i++) new |= seen_ins[q->body[i]] == 2;
                if (new) {
                    nforks = 0;
                    note_fork();
                    now.nforks = 1;
                    now.forks[0] = forks[0];
                    lost[nlost++ % 8] = now;
                }
            }
            return -1 - reason;
        }
        prefix = true;
    } else {
        run_asm(q, &ra);
        junk_a = a_is_junk;
        if (prefix) return -1;
    }
    own = NULL; in_asm = tracing = false;
    fresh = 0;
    for (u32 i = 0; i < q->nbody; i++) {        /* what this state ran, kept only now that it counts */
        u8 *p = &seen_ins[q->body[i]];
        if (*p == 2) fresh++;
        if (*p & 2) *p = 1;
    }
    last_asm = bus.nall;
    nlog = bus.nlog; nall = bus.nall; nsteps = steps; busa = bus;
    if (prefix && !ended && (standing ? !nall : nall < 20 && busa.nlog < 4)) return -1;
    memcpy(wram1, wram, WRAM);
    memcpy(sram1, sram, SRAM);
    lay_down(1);
    ncalls = 0;
    ended = false;
    budget = 400000 + nsteps;
    budget_c = longer ? 40000000 : 900000;
    if (prefix) stop_after = nall;
    struct itimerval lim = { { 0, 0 }, { 1, 0 } }, z = { { 0, 0 }, { 0, 0 } };
    if (sigsetjmp(out_of_here, 1)) {
        setitimer(ITIMER_VIRTUAL, &z, NULL);
        in_asm = false;
        if (reason == WILD && ground(where) && touched[where & 0xFFF]) return -1 - WILD;     /* a pointer to the original's own stack: no state the game has */
        if (!(prefix && reason == STOPPED)) {
            static const char *why[] = { "", "goes where the original does not (a wrong argument?)", "does not end", "runs something odd", "crashes", "stops" };
            sprintf(msg, "the C %s at %06X", why[reason], where);
            return 0;
        }
    } else {
        setitimer(ITIMER_VIRTUAL, &lim, NULL);
        q->c(&rc);
        setitimer(ITIMER_VIRTUAL, &z, NULL);
        if (prefix) { sprintf(msg, "the C returns, the original goes on"); return 0; }
    }
    if (prefix) {
        for (u32 i = 0; i < nall && i < LOGN; i++) {
            if (allv[0][i] != allv[1][i] && !loose_write(q, allv[0][i], allv[1][i])) {
                sprintf(msg, "write %u is %06X=%02X, the C's %06X=%02X", i, allv[0][i] >> 8, allv[0][i] & 0xFF, allv[1][i] >> 8, allv[1][i] & 0xFF);
                return 0;
            }
        }
        return 1;
    }
    for (u32 i = 0; i < nlog && i < bus.nlog && i < LOGN; i++) {
        if (logv[0][i] != logv[1][i]) {
            sprintf(msg, "hardware write %u is %06X=%02X, the C's %06X=%02X", i, logv[0][i] >> 8, logv[0][i] & 0xFF, logv[1][i] >> 8, logv[1][i] & 0xFF);
            return 0;
        }
    }
    for (u32 i = 0; i < nall && i < bus.nall && i < LOGN; i++) {
        if (allv[0][i] != allv[1][i] && !loose_write(q, allv[0][i], allv[1][i])) {
            sprintf(msg, "write %u is %06X=%02X, the C's %06X=%02X", i, allv[0][i] >> 8, allv[0][i] & 0xFF, allv[1][i] >> 8, allv[1][i] & 0xFF);
            return 0;
        }
    }
    if (nall != bus.nall) { sprintf(msg, "%u writes, the C makes %u", nall, bus.nall); return 0; }
    if (nlog != bus.nlog) { sprintf(msg, "%u hardware writes, the C makes %u", nlog, bus.nlog); return 0; }
    if (memcmp(wram, wram1, WRAM)) {
        u32 i = 0, k = 0, f = 0;
        for (; i < WRAM; i++) {
            if (wram[i] != wram1[i] && !loose_place(q, i)) { if (!k++) f = i; }
        }
        if (k) {
            sprintf(msg, "7%c:%04X is %02X, the C leaves %02X (was %02X; %u bytes differ)", f >> 16 ? 'F' : 'E', f & 0xFFFF, wram1[f], wram[f], wram0[f], k);
            return 0;
        }
    }
    if (memcmp(sram, sram1, SRAM)) { sprintf(msg, "cartridge RAM differs"); return 0; }
    return same_regs(q, &ra, &rc, msg);
}

/* Keeps the state just compared if it ran something new, or while few are kept. */
static u32 tick;
static void keep(void)
{
    rs = mix(++tick, 5) | 1;        /* laying the state down has set it by the state's number */
    if (fresh) nlost = 0;
    if (!nforks && !fresh) return;
    if (!fresh && nkept >= 12 && rnd() % 24) return;
    u32 i = nkept < NSTATE ? nkept++ : rnd() % (NSTATE - 8);
    kept[i] = now;
    kept[i].nforks = nforks;
    memcpy(kept[i].forks, forks, sizeof forks);
}

/* The two sides differ with stand-ins. Two things can make that no fault of
   the C, and a stand-in cannot tell. The routine called may not use what the
   two hand it differently (the C gives 0 for what does not matter). Or the
   made-up result is one the routine never gives, such as a high byte that is
   always 0. So the last routine called before the difference runs for real from
   now on. True if there is one, and the state is to be looked at again: what
   still differs with all of them real is a fault. */
static u32 nreal;
static bool ask_the_real_one(void)
{
    u32 i = 0;
    while (i < last_asm && i < bus.nall && i < LOGN && allv[0][i] == allv[1][i]) i++;
    for (u32 k = nevents[0] < NEVENT ? nevents[0] : NEVENT; k-- > 0;) {
        u8 *p = &for_real[first_id[imgoff(routines[events[0][k].id].entry)]];
        if (events[0][k].at > i || *p) continue;
        nreal++;
        return *p = 1;
    }
    return false;
}

/* A state through both with stand-ins, again as long as another callee can run
   for real. What a run that differed went through does not count as tested. */
static int compare_standing(const Routine *q, const State *t, u32 n, int mode, char *msg)
{
    static u8 seen[IMG];
    for (u32 i = 0; i < q->nbody; i++) seen[i] = seen_ins[q->body[i]];
    int r = compare(q, t, n, mode, msg);
    while (r == 0 && ask_the_real_one()) {
        for (u32 i = 0; i < q->nbody; i++) seen_ins[q->body[i]] = seen[i];
        r = compare(q, t, n, mode, msg);
    }
    return r;
}

/* The first write the two sides do not share, for the message. */
static void first_write(char *msg, u32 na, u32 nb)
{
    u32 i = 0, n = na > nb ? na : nb;
    if (n > LOGN) { return; }
    while (i < na && i < nb && allv[0][i] == allv[1][i]) i++;
    if (i == n) return;
    msg += strlen(msg);
    msg += sprintf(msg, "; first write not shared, number %u:", i);
    for (int s = 0; s < 2; s++) {
        for (u32 k = 0; k < nevents[s] && k < NEVENT; k++) {
            if (events[s][k].at != i) continue;
            msg += sprintf(msg, " [%s calls %s A=%04X X=%04X Y=%04X memory %08X]", s ? "the C" : "the original", routines[events[s][k].id].name,
                           events[s][k].a, events[s][k].x, events[s][k].y, events[s][k].mem);
        }
    }
    if (i < na) msg += sprintf(msg, " %06X=%02X by %06X", allv[0][i] >> 8, allv[0][i] & 0xFF, allpc[0][i]);
    else msg += sprintf(msg, " none");
    if (i < nb) msg += sprintf(msg, ", the C %06X=%02X%s", allv[1][i] >> 8, allv[1][i] & 0xFF, allpc[1][i] ? " in a callee" : "");
    else sprintf(msg, ", the C none");
}

int main(int argc, char **argv)
{
    /* host IMAGE CODEMAP MODE(alone|linked) CASES FIRST STEP [NAME ...] */
    FILE *f = fopen(argv[1], "rb");
    if (!f || fread(img, 1, IMG, f) < 0x200000) return 2;
    fclose(f);
    f = fopen(argv[2], "rb");
    if (!f || !fread(isins, 1, IMG, f)) return 2;
    fclose(f);
    memset(isins + (RAMCODE | 0x5000), 1, 0x1000);
    linked = !strcmp(argv[3], "linked");
    u32 cases = (u32)atoi(argv[4]), first = (u32)atoi(argv[5]), step = (u32)atoi(argv[6]);
    u32 breeds = cases * 8;
    static u8 altstack[1 << 16];
    stack_t ss = { .ss_sp = altstack, .ss_size = sizeof altstack, .ss_flags = 0 };
    sigaltstack(&ss, NULL);
    struct sigaction sa;
    memset(&sa, 0, sizeof sa);
    sa.sa_handler = on_trap;
    sa.sa_flags = SA_ONSTACK | SA_NODEFER;
    int sigs[] = { SIGSEGV, SIGBUS, SIGFPE, SIGILL, SIGTRAP, SIGABRT, SIGVTALRM };
    for (unsigned i = 0; i < sizeof sigs / sizeof *sigs; i++) sigaction(sigs[i], &sa, NULL);
    for_real = calloc(nroutines + 1, 1);
    if (!for_real) return 2;
    for (u32 i = nroutines; i-- > 0;) first_id[imgoff(routines[i].entry)] = (u16)(i + 1);
    for (u32 id = first; id < nroutines; id += step) {
        const Routine *q = &routines[id];
        if (argc > 7) {
            bool want = false;
            for (int i = 7; i < argc; i++) want |= !strcmp(argv[i], q->name);
            if (!want) continue;
        }
        if (!q->c) { printf("%s none\n", q->name); continue; }
        for (u32 i = 0; i < q->nbody; i++) { seen_ins[q->body[i]] = 0; in_body[q->body[i]] = 1; part[q->body[i]] = i >= q->nown; }
        nkept = nlost = tick = 0;
        memset(for_real, 0, nroutines + 1);
        nreal = 0;
        standing = NULL;
        char msg[600] = "", bad[600] = "";
        u32 good = 0, wrong = 0, not[8] = { 0 }, covered = 0, badcase = 0, n;
        for (n = 0; n < cases; n++) {
            for (u32 i = 0; i < q->nbody; i++) seen_ins[q->body[i]] &= 1;
            int r = compare(q, NULL, n, false, msg);
            if (r == 1) { good++; keep(); }
            else if (r == 0) { if (!wrong++) { first_write(msg, last_asm, bus.nall); strcpy(bad, msg); badcase = n; } if (wrong > 3) break; }
            else {
                if (getenv("EQUIV_WHERE") && !n) printf("# first state of %06X: %d at %06X\n", q->entry, reason, where);
                not[-1 - r & 7]++;
            }
            if (n >= 47 && !(n & 15)) {         /* enough once every instruction has run */
                covered = 0;
                for (u32 i = 0; i < q->nbody; i++) covered += seen_ins[q->body[i]] & 1;
                if (covered == q->nbody && good >= 300) break;
                if (!good && !wrong && n >= 190) break;
            }
        }
        bool prefix = false, slow = false;
        if (!good && !wrong && not[BUDGET]) {   /* long ones: few states, more time */
            longer = true;
            for (n = 0; n < 12; n++) {
                int r = compare(q, NULL, n, false, msg);
                if (r == 1) { good++; keep(); }
                else if (r == 0) { if (!wrong++) { first_write(msg, last_asm, bus.nall); strcpy(bad, msg); badcase = n; } if (wrong > 1) break; }
                if (n == 5 && !good && !wrong) break;
            }
            slow = good != 0;
            longer = false;
        }
        if (!good && !wrong) {          /* never returns: its writes, in order */
            for (n = 0; n < 24; n++) {
                int r = compare(q, NULL, n, true, msg);
                if (r == 1) { good++; prefix = true; keep(); }
                else if (r == 0) { prefix = true; if (!wrong++) { first_write(msg, last_asm, bus.nall); strcpy(bad, msg); badcase = n; } if (wrong > 3) break; }
            }
        }
        /* states bred from the ones that came furthest; then, where some never
           return, the same with those compared up to a number of writes */
        u32 last = 0, bredn = 0, lost = 0;
        for (int round = 0; round < 3; round++) {
            int cut = round == 2 ? EITHER : prefix || round ? CUT : FULL;
            if (round == 2) {
                for (n = 0; n < q->nbody && seen_ins[q->body[n]] & 1; n++) {}
                if (n == q->nbody || wrong) break;
                standing = q;
                slow = false;
                nlost = 0;
                for (n = 0; n < 96 && !wrong; n++) {
                    for (u32 i = 0; i < q->nbody; i++) seen_ins[q->body[i]] &= 1;
                    int r = compare_standing(q, NULL, n, EITHER, msg);
                    if (r == 1) { good++; keep(); }
                    else if (r == 0) { wrong++; first_write(msg, last_asm, bus.nall); strcpy(bad, msg); badcase = n; }
                }
                last = bredn;
            }
            if (round == 1) {
                if (prefix || !(not[BUDGET] || not[STOPPED]) || wrong) continue;
                for (n = 0; n < 24 && !wrong; n++) {
                    for (u32 i = 0; i < q->nbody; i++) seen_ins[q->body[i]] &= 1;
                    int r = compare(q, NULL, n, true, msg);
                    if (r == 1) { good++; keep(); }
                    else if (r == 0) { wrong++; first_write(msg, last_asm, bus.nall); strcpy(bad, msg); badcase = n; }
                }
                last = bredn;
            }
            for (u32 end = bredn + breeds, left; nkept + nlost && !wrong && bredn < end; bredn++) {
                if (!(bredn & 63)) {
                    left = 0;
                    for (u32 i = 0; i < q->nbody; i++) left += !(seen_ins[q->body[i]] & 1);
                    if (!left && (round || bredn >= 256)) break;    /* some more: values next to what is compared with */
                }
                if (bredn - last > (slow ? 300 : cut == CUT ? 800 : 3000)) break;
                for (u32 i = 0; i < q->nbody; i++) seen_ins[q->body[i]] &= 1;
                rs = mix(q->entry, 0x10000 + bredn) | 1;
                breed(q);
                longer = slow;
                int r = standing ? compare_standing(q, &bred, 0, cut, msg) : compare(q, &bred, 0, cut, msg);
                longer = false;
                if (r == 1) { good++; if (fresh) last = bredn; keep(); }
                else if (r == 0) { wrong++; first_write(msg, last_asm, bus.nall); strcpy(bad, msg); badcase = 1000000 + bredn; }
                else if (getenv("EQUIV_WHERE") && reason != BUDGET && !lost++) printf("# lost %06X: %d at %06X\n", q->entry, reason, where);
            }
        }
        char stood[64] = "";
        if (standing) sprintf(stood, " with stand-ins, %u real", nreal);
        standing = NULL;
        if (getenv("EQUIV_WHERE")) {
            printf("# where %06X kept %u bred %u last %u:", q->entry, nkept, bredn, last);
            for (u32 i = 0; i < q->nbody; i++) if (!(seen_ins[q->body[i]] & 1)) { printf(" first unseen %06X", q->body[i]); break; }
            for (u32 k = nkept > 6 ? nkept - 6 : 0; k < nkept; k++) {
                printf("\n   state n %u patches %u forks %u", kept[k].n, kept[k].npatch, kept[k].nforks);
                for (u32 j = 0; j < kept[k].nforks && j < 3; j++) {
                    Fork *f = &kept[k].forks[j];
                    printf(" [");
                    for (u32 i = 0; i < f->nreads && i < 5; i++) printf(" %05X", f->reads[i]);
                    printf(" #");
                    for (u32 i = 0; i < f->nnumbers && i < 3; i++) printf(" %X", f->numbers[i]);
                    printf(" ]");
                }
            }
            puts("");
        }
        covered = 0;
        for (u32 i = 0; i < q->nbody; i++) { covered += seen_ins[q->body[i]] & 1; in_body[q->body[i]] = part[q->body[i]] = 0; }
        printf("%s %s good %u wrong %u wild %u long %u odd %u covered %u of %u%s%s%s", q->name, wrong ? "FAIL" : good ? "ok" : "untested", good, wrong,
               not[WILD], not[BUDGET], not[ODD], covered, q->nbody, prefix ? " prefix" : "", stood, wrong ? " : " : "");
        if (wrong) printf("state %u: %s\n", badcase, bad);
        else {
            if (covered < q->nbody) printf(" ; not run:");
            for (u32 i = 0; i < q->nbody; i++) {
                if (!(seen_ins[q->body[i]] & 1)) printf(" %06X", q->body[i] >= 0x200000 ? q->body[i] + 0x5E0000 : q->body[i] + 0xC00000);
            }
            puts("");
        }
        fflush(stdout);
    }
    return 0;
}
