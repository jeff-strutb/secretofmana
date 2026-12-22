"""spccore.py: the C half of the sound driver's equivalence check (spcequiv.py).

SOURCE is a C program with four parts: an SPC700 interpreter that runs the
driver's own bytes; the memory both sides run on, with the DSP, the timers
and an S-CPU that sends commands and transfers through the ports; the maker
of random but sane states; and the runner. The runner starts the interpreter
at a routine's entry and logs every access to memory it makes for data, in
order. Then it calls the routine's C on a copy of the same state, and each
rd8 and wr8 must be the log's next entry with the same address and the same
value. At the end the two memories, the DSP, the registers a caller may
rely on and the way the routine ended must agree as well.

A test that never holds in the game is made to hold in one state of eight:
just before it the value it looks at is set to 0 in both memories, at the
same access (SET in spcequiv.py), so the code behind it runs on both sides
and is compared like the rest.

Not compared: opcode and operand fetches, the processor's idle reads (the
one a store makes of its own target included), and the stack, $0180 to
$01FF, which C keeps elsewhere.
"""

SOURCE = r'''
#include "driver.h"
#include <setjmp.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef uint32_t u32;

enum { IMAGE = 0x0200, IMAGE_END = 0x1598, CODE_END = TransferModes };
enum { STACK_LOW = 0x0180, RETURN_1 = 0xFFD0, RETURN_2 = 0xFFE0 };
enum { END_NONE, END_RETURN, END_OUTER, END_MAIN, END_BLOCK, END_CAP, END_LOST };
@ENTRIES@
static const char *const end_name[] = { "none", "return", "return to the caller's caller", "MainLoop",
                                        "next block", "cap", "lost" };

/* ---------------------------------------------------------------- random */
static u32 seed;
static u32 rnd(void) { seed ^= seed << 13; seed ^= seed >> 17; seed ^= seed << 5; return seed; }
static u32 below(u32 n) { return (rnd() >> 8) % n; }
static bool chance(u32 percent) { return below(100) < percent; }
static u8 odd_byte(void)
{
    static const u8 edge[] = { 0xFF, 0x80, 0x7F, 0x01, 0xC0, 0x40, 0xFE, 0x81 };
    u32 r = below(100);
    return r < 30 ? 0 : r < 45 ? (u8)below(4) : r < 57 ? edge[below(8)] : (u8)rnd();
}

/* --------------------------------------------------------------- machine */
typedef struct { u8 port[4]; } Word;
typedef struct {
    u8 ram[0x10000];
    u8 dsp[128];
    u8 dsp_address;
    Word script[640];           /* what the S-CPU holds in the ports, one after the other */
    int words, at, reads, patience;
    int pending;                /* reads until the S-CPU acts on an answer */
    u32 noise;                  /* the timers' and the answers' own random numbers */
} Machine;

static Machine start, original, compiled;

static u32 device_random(Machine *m)
{
    m->noise ^= m->noise << 13; m->noise ^= m->noise >> 17; m->noise ^= m->noise << 5;
    return m->noise >> 8;
}

static void next_word(Machine *m)
{
    if (m->at + 1 < m->words)
        m->at++;
    m->reads = 0;
}

static u8 device_read(Machine *m, u16 a)
{
    switch (a) {
    case DSP_ADDRESS: return m->dsp_address;
    case DSP_DATA: return m->dsp[m->dsp_address & 0x7F];
    case PORT0:
        if (m->pending > 0 ? --m->pending == 0 : ++m->reads > m->patience)
            next_word(m);
        return m->script[m->at].port[0];
    case PORT1: case PORT2: case PORT3: return m->script[m->at].port[a - PORT0];
    case COUNTER0: case COUNTER1: {
        u32 r = device_random(m) % 16;
        return r < 8 ? 0 : r < 14 ? 1 : (u8)(r - 12);
    }
    case 0xFF: return 0;
    case 0xF8: case 0xF9: return m->ram[a];
    default: return 0;
    }
}

static void device_write(Machine *m, u16 a, u8 v)
{
    m->ram[a] = v;
    if (a == DSP_ADDRESS)
        m->dsp_address = v;
    else if (a == DSP_DATA && m->dsp_address < 0x80)
        m->dsp[m->dsp_address] = v;
    else if (a == PORT0 && v == m->script[m->at].port[0] && m->pending == 0)
        m->pending = 1 + (int)(device_random(m) % 3);
}

static u8 machine_read(Machine *m, u16 a) { return a >= 0xF0 && a < 0x100 ? device_read(m, a) : m->ram[a]; }
static void machine_write(Machine *m, u16 a, u8 v)
{
    if (a >= 0xF0 && a < 0x100) device_write(m, a, v); else m->ram[a] = v;
}

/* ------------------------------------------------------------- the log */
enum { LOG_SIZE = 200000 };
static u32 log_of[LOG_SIZE];
static int logged, log_cap;
static bool insane;             /* the state led somewhere a real one cannot */
#define ENTRY(w, a, v) ((u32)(w) << 24 | (u32)(a) << 8 | (v))

/* ------------------------------------------------------- the interpreter */
typedef struct { u8 a, x, y, sp, n, v, p, b, h, i, z, c; u16 pc; } Cpu;
static Cpu cpu;
static u8 covered[0x10000], branch_seen[0x10000];

static u8 rd(u16 a)
{
    u8 v = machine_read(&original, a);
    if (a >= STACK_LOW && a < IMAGE) insane = true;
    if (logged < LOG_SIZE) log_of[logged] = ENTRY(0, a, v);
    logged++;
    return v;
}
static void wr(u16 a, u8 v)
{
    if (a >= STACK_LOW && a < IMAGE_END) { insane = true; return; }
    if (logged < LOG_SIZE) log_of[logged] = ENTRY(1, a, v);
    logged++;
    machine_write(&original, a, v);
}
static u8 fetch(void)
{
    if (cpu.pc < IMAGE || cpu.pc >= CODE_END) insane = true;
    covered[cpu.pc] = 1;
    return original.ram[cpu.pc++];
}
static u16 fetch16(void) { u8 l = fetch(); return (u16)(l | fetch() << 8); }
static u16 dp(u8 d) { return (u16)(cpu.p ? 0x100 | d : d); }
static void push(u8 v) { original.ram[0x100 | cpu.sp--] = v; }
static u8 pull(void) { return original.ram[0x100 | ++cpu.sp]; }
static u8 nz(u8 v) { cpu.n = v >> 7; cpu.z = v == 0; return v; }
static u16 pointer(u8 d) { u8 l = rd(dp(d)); return (u16)(l | rd(dp((u8)(d + 1))) << 8); }
static void branch(bool take)
{
    u16 at = (u16)(cpu.pc - 1);
    int8_t r = (int8_t)fetch();
    branch_seen[at] |= take ? 2 : 1;
    if (take) cpu.pc = (u16)(cpu.pc + r);
}

static u8 add(u8 a, u8 b, u8 c)
{
    unsigned r = a + b + c;
    cpu.c = r > 0xFF;
    cpu.h = ((a & 15) + (b & 15) + c) > 15;
    cpu.v = (~(a ^ b) & (a ^ r) & 0x80) != 0;
    return nz((u8)r);
}
/* the eight operations on two bytes: or and eor cmp adc sbc */
static u8 alu(int k, u8 a, u8 b)
{
    int r;
    switch (k) {
    case 0: return nz(a | b);
    case 1: return nz(a & b);
    case 2: return nz(a ^ b);
    case 3: r = a - b; cpu.c = r >= 0; nz((u8)r); return a;
    case 4: return add(a, b, cpu.c);
    default: return add(a, (u8)~b, cpu.c);
    }
}
/* the shifts: asl rol lsr ror, then dec inc */
static u8 shift(int k, u8 v)
{
    u8 c = cpu.c;
    switch (k) {
    case 0: cpu.c = v >> 7; return nz((u8)(v << 1));
    case 1: cpu.c = v >> 7; return nz((u8)(v << 1 | c));
    case 2: cpu.c = v & 1; return nz(v >> 1);
    case 3: cpu.c = v & 1; return nz((u8)(v >> 1 | c << 7));
    case 4: return nz((u8)(v - 1));
    default: return nz((u8)(v + 1));
    }
}
static void compare(u8 a, u8 b) { int r = a - b; cpu.c = r >= 0; nz((u8)r); }
static u16 ya(void) { return (u16)(cpu.y << 8 | cpu.a); }
static void set_ya(u16 v) { cpu.a = (u8)v; cpu.y = (u8)(v >> 8); }
static u8 psw(void)
{
    return (u8)(cpu.n << 7 | cpu.v << 6 | cpu.p << 5 | cpu.b << 4 | cpu.h << 3 | cpu.i << 2 | cpu.z << 1 | cpu.c);
}
static void set_psw(u8 v)
{
    cpu.n = v >> 7; cpu.v = v >> 6 & 1; cpu.p = v >> 5 & 1; cpu.b = v >> 4 & 1;
    cpu.h = v >> 3 & 1; cpu.i = v >> 2 & 1; cpu.z = v >> 1 & 1; cpu.c = v & 1;
}

static void step(void)
{
    u8 op = fetch(), d, v;
    u16 a, w;
    unsigned r;

    if ((op & 0x1F) == 0x02 || (op & 0x1F) == 0x12) {           /* set1, clr1 */
        a = dp(fetch()); v = rd(a); d = (u8)(1 << (op >> 5));
        wr(a, op & 0x10 ? v & (u8)~d : v | d);
        return;
    }
    if ((op & 0x0F) == 0x03) {                                  /* bbs, bbc */
        v = rd(dp(fetch())) >> (op >> 5) & 1;
        branch(v == !(op & 0x10));
        return;
    }
    if (op < 0xC0 && (op & 0x0F) >= 4 && (op & 0x0F) <= 9) {    /* the two-byte operations */
        int k = op >> 5;
        switch (op & 0x1F) {
        case 0x04: cpu.a = alu(k, cpu.a, rd(dp(fetch()))); return;
        case 0x05: cpu.a = alu(k, cpu.a, rd(fetch16())); return;
        case 0x06: cpu.a = alu(k, cpu.a, rd(dp(cpu.x))); return;
        case 0x07: cpu.a = alu(k, cpu.a, rd(pointer((u8)(fetch() + cpu.x)))); return;
        case 0x08: cpu.a = alu(k, cpu.a, fetch()); return;
        case 0x09: v = rd(dp(fetch())); a = dp(fetch()); v = alu(k, rd(a), v); if (k != 3) wr(a, v); return;
        case 0x14: cpu.a = alu(k, cpu.a, rd(dp((u8)(fetch() + cpu.x)))); return;
        case 0x15: cpu.a = alu(k, cpu.a, rd((u16)(fetch16() + cpu.x))); return;
        case 0x16: cpu.a = alu(k, cpu.a, rd((u16)(fetch16() + cpu.y))); return;
        case 0x17: w = pointer(fetch()); cpu.a = alu(k, cpu.a, rd((u16)(w + cpu.y))); return;
        case 0x18: v = fetch(); a = dp(fetch()); v = alu(k, rd(a), v); if (k != 3) wr(a, v); return;
        case 0x19: v = rd(dp(cpu.y)); a = dp(cpu.x); v = alu(k, rd(a), v); if (k != 3) wr(a, v); return;
        }
    }
    if ((op & 0x0F) == 0x0B || ((op & 0x1F) == 0x0C)) {         /* shifts of memory */
        static const u8 kind[8] = { 0, 1, 2, 3, 4, 5, 9, 9 };
        int k = kind[op >> 5];
        if (k != 9) {
            a = (op & 0x0F) == 0x0C ? fetch16() : dp((u8)(fetch() + (op & 0x10 ? cpu.x : 0)));
            v = rd(a);
            wr(a, shift(k, v));
            return;
        }
    }
    switch (op) {
    case 0x00: return;
    case 0x1C: cpu.a = shift(0, cpu.a); return;
    case 0x3C: cpu.a = shift(1, cpu.a); return;
    case 0x5C: cpu.a = shift(2, cpu.a); return;
    case 0x7C: cpu.a = shift(3, cpu.a); return;
    case 0x9C: cpu.a = nz((u8)(cpu.a - 1)); return;
    case 0xBC: cpu.a = nz((u8)(cpu.a + 1)); return;
    case 0x1D: cpu.x = nz((u8)(cpu.x - 1)); return;
    case 0x3D: cpu.x = nz((u8)(cpu.x + 1)); return;
    case 0xDC: cpu.y = nz((u8)(cpu.y - 1)); return;
    case 0xFC: cpu.y = nz((u8)(cpu.y + 1)); return;
    case 0x10: branch(!cpu.n); return;
    case 0x30: branch(cpu.n); return;
    case 0x90: branch(!cpu.c); return;
    case 0xB0: branch(cpu.c); return;
    case 0xD0: branch(!cpu.z); return;
    case 0xF0: branch(cpu.z); return;
    case 0x2F: { int8_t rel = (int8_t)fetch(); cpu.pc = (u16)(cpu.pc + rel); return; }
    case 0x2E: v = rd(dp(fetch())); branch(cpu.a != v); return;
    case 0xDE: v = rd(dp((u8)(fetch() + cpu.x))); branch(cpu.a != v); return;
    case 0xFE: cpu.y--; branch(cpu.y != 0); return;
    case 0x6E: a = dp(fetch()); v = (u8)(rd(a) - 1); wr(a, v); branch(v != 0); return;
    case 0x0D: push(psw()); return;
    case 0x2D: push(cpu.a); return;
    case 0x4D: push(cpu.x); return;
    case 0x6D: push(cpu.y); return;
    case 0x8E: set_psw(pull()); return;
    case 0xAE: cpu.a = pull(); return;
    case 0xCE: cpu.x = pull(); return;
    case 0xEE: cpu.y = pull(); return;
    case 0x0E: a = fetch16(); v = rd(a); nz((u8)(cpu.a - v)); wr(a, v | cpu.a); return;
    case 0x4E: a = fetch16(); v = rd(a); nz((u8)(cpu.a - v)); wr(a, v & (u8)~cpu.a); return;
    case 0x1A: case 0x3A:
        a = fetch(); w = op == 0x1A ? 0xFFFF : 1;
        r = rd(dp((u8)a)); r += w & 0xFF; wr(dp((u8)a), (u8)r);
        v = rd(dp((u8)(a + 1))); d = (u8)(v + (w >> 8) + (r >> 8)); wr(dp((u8)(a + 1)), d);
        cpu.n = d >> 7; cpu.z = d == 0 && (u8)r == 0;
        return;
    case 0x5A: w = pointer(fetch()); r = ya() - w; cpu.c = ya() >= w; cpu.n = r >> 15 & 1; cpu.z = (u16)r == 0; return;
    case 0x7A: case 0x9A: {
        w = pointer(fetch());
        cpu.c = op == 0x9A;
        if (op == 0x9A) w = (u16)~w;
        cpu.a = add(cpu.a, (u8)w, cpu.c);
        cpu.y = add(cpu.y, (u8)(w >> 8), cpu.c);
        cpu.z = ya() == 0;
        return;
    }
    case 0xBA: w = pointer(fetch()); set_ya(w); cpu.n = w >> 15; cpu.z = w == 0; return;
    case 0xDA: d = fetch(); wr(dp(d), cpu.a); wr(dp((u8)(d + 1)), cpu.y); return;
    case 0xCF: set_ya((u16)(cpu.y * cpu.a)); nz(cpu.y); return;
    case 0x9E: {
        unsigned all = ya(), x = cpu.x;
        cpu.v = cpu.y >= cpu.x;
        cpu.h = (cpu.y & 15) >= (cpu.x & 15);
        /* the nine-step division the hardware does */
        for (int k = 0; k < 9; k++) {
            all <<= 1;
            if (all & 0x20000) all = (all & 0x1FFFF) | 1;
            if (all >= x << 9) all ^= 1;
            if (all & 1) all = (all - (x << 9)) & 0x1FFFF;
        }
        cpu.y = (u8)(all >> 9);
        cpu.a = nz((u8)all);
        return;
    }
    case 0x9F: cpu.a = nz((u8)(cpu.a << 4 | cpu.a >> 4)); return;
    case 0x3F: a = fetch16(); push((u8)(cpu.pc >> 8)); push((u8)cpu.pc); cpu.pc = a; return;
    case 0x6F: v = pull(); cpu.pc = (u16)(v | pull() << 8); return;
    case 0x5F: cpu.pc = fetch16(); return;
    case 0x20: cpu.p = 0; return;
    case 0x40: cpu.p = 1; return;
    case 0x60: cpu.c = 0; return;
    case 0x80: cpu.c = 1; return;
    case 0xC0: cpu.i = 0; return;
    case 0xAA: w = fetch16(); cpu.c = rd(w & 0x1FFF) >> (w >> 13) & 1; return;
    case 0xCA: w = fetch16(); a = w & 0x1FFF; d = (u8)(1 << (w >> 13)); v = rd(a); wr(a, cpu.c ? v | d : v & (u8)~d); return;
    case 0xEA: w = fetch16(); a = w & 0x1FFF; v = rd(a); wr(a, v ^ (u8)(1 << (w >> 13))); return;
    case 0x1E: compare(cpu.x, rd(fetch16())); return;
    case 0x3E: compare(cpu.x, rd(dp(fetch()))); return;
    case 0x5E: compare(cpu.y, rd(fetch16())); return;
    case 0x7E: compare(cpu.y, rd(dp(fetch()))); return;
    case 0xAD: compare(cpu.y, fetch()); return;
    case 0xC8: compare(cpu.x, fetch()); return;
    case 0xE8: cpu.a = nz(fetch()); return;
    case 0xCD: cpu.x = nz(fetch()); return;
    case 0x8D: cpu.y = nz(fetch()); return;
    case 0x8F: v = fetch(); wr(dp(fetch()), v); return;
    case 0xFA: v = rd(dp(fetch())); wr(dp(fetch()), v); return;
    case 0xE4: cpu.a = nz(rd(dp(fetch()))); return;
    case 0xE5: cpu.a = nz(rd(fetch16())); return;
    case 0xE6: cpu.a = nz(rd(dp(cpu.x))); return;
    case 0xE7: cpu.a = nz(rd(pointer((u8)(fetch() + cpu.x)))); return;
    case 0xF4: cpu.a = nz(rd(dp((u8)(fetch() + cpu.x)))); return;
    case 0xF5: cpu.a = nz(rd((u16)(fetch16() + cpu.x))); return;
    case 0xF6: cpu.a = nz(rd((u16)(fetch16() + cpu.y))); return;
    case 0xF7: w = pointer(fetch()); cpu.a = nz(rd((u16)(w + cpu.y))); return;
    case 0xF8: cpu.x = nz(rd(dp(fetch()))); return;
    case 0xF9: cpu.x = nz(rd(dp((u8)(fetch() + cpu.y)))); return;
    case 0xE9: cpu.x = nz(rd(fetch16())); return;
    case 0xEB: cpu.y = nz(rd(dp(fetch()))); return;
    case 0xEC: cpu.y = nz(rd(fetch16())); return;
    case 0xFB: cpu.y = nz(rd(dp((u8)(fetch() + cpu.x)))); return;
    case 0xBF: cpu.a = nz(rd(dp(cpu.x++))); return;
    case 0xAF: wr(dp(cpu.x++), cpu.a); return;
    case 0xC4: wr(dp(fetch()), cpu.a); return;
    case 0xC5: wr(fetch16(), cpu.a); return;
    case 0xC6: wr(dp(cpu.x), cpu.a); return;
    case 0xC7: wr(pointer((u8)(fetch() + cpu.x)), cpu.a); return;
    case 0xD4: wr(dp((u8)(fetch() + cpu.x)), cpu.a); return;
    case 0xD5: wr((u16)(fetch16() + cpu.x), cpu.a); return;
    case 0xD6: wr((u16)(fetch16() + cpu.y), cpu.a); return;
    case 0xD7: w = pointer(fetch()); wr((u16)(w + cpu.y), cpu.a); return;
    case 0xD8: wr(dp(fetch()), cpu.x); return;
    case 0xD9: wr(dp((u8)(fetch() + cpu.y)), cpu.x); return;
    case 0xC9: wr(fetch16(), cpu.x); return;
    case 0xCB: wr(dp(fetch()), cpu.y); return;
    case 0xCC: wr(fetch16(), cpu.y); return;
    case 0xDB: wr(dp((u8)(fetch() + cpu.x)), cpu.y); return;
    case 0x5D: cpu.x = nz(cpu.a); return;
    case 0x7D: cpu.a = nz(cpu.x); return;
    case 0xDD: cpu.a = nz(cpu.y); return;
    case 0xFD: cpu.y = nz(cpu.a); return;
    case 0x9D: cpu.x = nz(cpu.sp); return;
    case 0xBD: cpu.sp = cpu.x; return;
    default:
        fprintf(stderr, "the interpreter has no opcode %02X (at %04X)\n", op, cpu.pc - 1);
        exit(2);
    }
}

/* ------------------------------------------------------------ the states */
/* Where a sequence may lie; jumps in it stay inside. */
enum { SEQUENCES = 0x1B00, SEQUENCES_END = 0x4700, UPLOAD_LOW = 0x4800, WORDS = vVolume, WORDS_SIZE = 0x389 };
enum { NO_TRACK = 0x1D11 };             /* the address the header gives for no track */

static void put16(u8 *ram, u16 a, u16 v) { ram[a] = (u8)v; ram[(u16)(a + 1)] = (u8)(v >> 8); }
static u16 sequence_address(void) { return (u16)(SEQUENCES + below(SEQUENCES_END - SEQUENCES)); }

static void make_sequences(u8 *ram, int from, int to)
{
    int at = from;

    while (at < to) {
        u8 b, n;

        if (chance(45)) {
            b = chance(60) ? (u8)below(NOTE_TIE) : (u8)(NOTE_TIE + below(TRACK_COMMAND - NOTE_TIE));
            ram[at++] = b;
            continue;
        }
        b = (u8)(TRACK_COMMAND + below(0x100 - TRACK_COMMAND));
        if ((b == 0xF2 || b >= 0xFE) && !chance(30)) b = COMMAND_END_LOOP;
        ram[at++] = b;
        n = ram[TrackCommandLengths + b - TRACK_COMMAND];
        for (int k = 0; k < n && at < to; k++) ram[at++] = odd_byte();
        if (at + 1 >= to) break;
        if (b == COMMAND_JUMP || b == COMMAND_JUMP_IF_ARMED) put16(ram, (u16)(at - 2), sequence_address());
        if (b == COMMAND_JUMP_ON_PASS) { put16(ram, (u16)(at - 2), sequence_address()); ram[at - 3] = (u8)(1 + below(3)); }
        if (b == 0xF0) ram[at - 1] = (u8)below(4);
    }
}

/* Everything between the driver's image and the per-track words. */
static void make_data(u8 *ram)
{
    for (int a = IMAGE_END; a < SongHeader; a++) ram[a] = (u8)rnd();
    make_sequences(ram, SongHeader, UPLOAD_LOW);
    put16(ram, SongHeader, (u16)(SongData - below(0x100)));
    put16(ram, SongEnd, NO_TRACK);
    for (int k = 0; k < 8; k++)
        put16(ram, (u16)(SongTracks + 2 * k), chance(35) ? NO_TRACK : sequence_address());
    for (int k = 0; k < 512; k++)
        put16(ram, (u16)(EffectTracks + 2 * k), chance(35) ? (u16)(k & 0xFF) : (u16)(0x3000 + below(0x1700)));
    for (int a = UPLOAD_LOW; a < WORDS; a += 4) { u32 r = rnd(); memcpy(ram + a, &r, 4); }
}

static u8 pick(const char *hex)        /* one of the bytes of a hex string */
{
    unsigned v;
    sscanf(hex + 2 * below((u32)strlen(hex) / 2), "%2x", &v);
    return (u8)v;
}

/* The zero page, page one and the per-track words. */
static void make_work(u8 *ram)
{
    for (int a = 0; a < 0xF0; a++) ram[a] = odd_byte();
    for (int a = 0x100; a < STACK_LOW; a++) ram[a] = odd_byte();
    for (int a = WORDS; a < WORDS + WORDS_SIZE; a++) ram[a] = odd_byte();
    put16(ram, zZero, 0);
    put16(ram, zSongOffset, (u16)below(0x100));
    for (int t = 0; t < 32; t += 2) {
        put16(ram, (u16)(zTrackPos + t), sequence_address());
        ram[zTrackWait + t] = (u8)(chance(85) ? 1 + below(3) : odd_byte());
        ram[zLoopDepth + t] = (u8)(2 * t + (int)below(4));
        ram[zOctave + t] = (u8)(chance(90) ? below(9) : rnd());
        ram[zInstrument + t] = (u8)below(64);
        if (chance(50)) ram[vVolumeFadeTime + t] = (u8)below(3);
        if (chance(50)) ram[vPanFadeTime + t] = (u8)below(3);
        if (chance(50)) ram[vVibratoDelayLeft + t] = ram[vTremoloDelayLeft + t] = 0;
        if (chance(50)) ram[vVibratoTimer + t] = ram[vTremoloTimer + t] = 1;
        ram[vVibratoGrowth + t] &= LFO_GROWTH;
        ram[vTremoloGrowth + t] &= LFO_GROWTH;
        ram[vLoopPass + t] = (u8)below(4);
    }
    for (int k = 0; k < 64; k++) {
        ram[vLoopsLeft + k] = (u8)below(4);
        put16(ram, (u16)(vLoopStart + 2 * k), sequence_address());
    }
    for (int v = 0; v < 8; v++) ram[vVoiceEffect + v] = pick("000102FEFFFF");
    ram[vFullVolumeInstrument] = chance(50) ? NONE : (u8)below(64);
    if (chance(40)) ram[zMusicVoices] = 0;
    if (chance(20)) ram[zEffectVoices] = 0;
    if (chance(25)) ram[zEffectVoices] = pick("FFFEFD7FFCEFBFDFDB");
}

static void say(Machine *m, u8 p0, u8 p1, u8 p2, u8 p3)
{
    if (m->words < 640) {
        Word w = { { p0, p1, p2, p3 } };
        m->script[m->words++] = w;
    }
}

static u8 step_count;
static u8 new_count(void) { step_count = (u8)((step_count + 1) & 0x7F); if (step_count == 0) step_count = 3; return step_count; }
static u16 upload_address(void)
{
    return (u16)(chance(10) ? InstrumentTuning + below(0x2F00) : UPLOAD_LOW + below(0xA000));
}

/* The steps of a block of this kind. */
static void say_steps(Machine *m, int kind)
{
    int steps = kind == 7 ? 2 + 3 * (int)below(4) : 1 + (int)below(10);

    for (int k = 0; k < steps; k++) {
        u16 v = (u16)rnd();
        if (kind == 7) v = k % 3 == 1 ? (u16)(1 + below(600)) : (u16)(UPLOAD_LOW + below(0xA000));
        say(m, new_count(), (u8)rnd(), (u8)v, (u8)(v >> 8));
    }
}

/* Blocks up to the end of a transfer; the first says how it opens. */
static void say_transfer(Machine *m, bool opened, int kind)
{
    int blocks = (int)below(3);
    u16 to;

    if (!opened) {
        kind = chance(8) ? 0 : 1 + (int)below(7);
        to = upload_address();
        say(m, new_count(), (u8)(kind | (below(32) << 3)), (u8)to, (u8)(to >> 8));
        if (kind == 0) { say(m, 0, 0, 0, 0); return; }
    }
    say_steps(m, kind);
    for (; blocks > 0; blocks--) {
        kind = 1 + (int)below(7);
        to = upload_address();
        say(m, 0, (u8)(kind | (below(32) << 3)), (u8)to, (u8)(to >> 8));
        say_steps(m, kind);
    }
    say(m, 0, chance(25) ? 0x08 : (u8)(below(16) << 4), (u8)rnd(), (u8)rnd());
    say(m, 0, 0, 0, 0);
}

/* What follows command 1: the echo's four bytes, then the song. */
static void say_song(Machine *m)
{
    say(m, new_count(), 0, (u8)(chance(90) ? below(3) : rnd()), odd_byte());
    say(m, new_count(), 0, odd_byte(), odd_byte());
    say_transfer(m, false, 0);
}

static const char COMMANDS[] = "01010202021011121314181F80838689" "8A9FF0F1F2F3F4F5F6F7F8F9FAFBFCFF" "FEFE80838689F6F70325FD";

static void say_command(Machine *m)
{
    u8 c = chance(5) ? (u8)rnd() : pick(COMMANDS);
    u8 p1 = odd_byte(), p2 = odd_byte(), p3 = odd_byte();

    if (c == 0) c = 0x02;
    if (c == 0x02 && chance(50)) p1 = (u8)below(3);
    if (c == 0xFF && chance(60)) { p1 = 0xFE; p2 = 0xFD; p3 = 0xFC; }
    say(m, c, p1, p2, p3);
    if (c == 0xFE) say_transfer(m, false, 0);
    else if (c == 0x01) say_song(m);
    else say(m, 0, 0, 0, 0);
}

typedef struct {
    u16 address, size;
    const char *name;
    int (*call)(Cpu *in, Cpu *out);
    const char *args;           /* register.kind ... */
    const char *out;            /* registers that must agree: a y c x */
    const char *keeps;          /* registers the original must leave alone */
    int ends;                   /* the way out besides a return */
    int infinite;
} Routine;

static u8 argument(const char *kind)
{
    if (!strcmp(kind, "track")) return (u8)(2 * below(16));
    if (!strcmp(kind, "note")) return (u8)(chance(90) ? below(120) : rnd());
    if (!strcmp(kind, "trackcommand")) return (u8)(TRACK_COMMAND + below(0x100 - TRACK_COMMAND));
    if (!strcmp(kind, "command")) return (u8)(0x10 + below(chance(70) ? 3 : 16));
    if (!strcmp(kind, "control")) return chance(85) ? (u8)(below(2) ? 0x80 + below(16) : 0xF0 + below(16)) : (u8)(0x80 + below(128));
    if (!strcmp(kind, "instrument")) return (u8)below(64);
    if (!strcmp(kind, "search")) return chance(50) ? LAST_TRACK : LAST_TRACK - 2;
    if (!strcmp(kind, "depth")) return (u8)rnd();
    if (!strcmp(kind, "pass")) return (u8)(1 + below(3));
    if (!strcmp(kind, "0")) return 0;
    return odd_byte();
}

static Cpu entry;

static void make_state(const Routine *r, int k)
{
    u8 *ram = start.ram;
    char args[64], *w, *next;
    u8 x;

    if (k % 64 == 0) make_data(ram);
    make_work(ram);

    memset(&entry, 0, sizeof entry);
    entry.a = (u8)rnd(); entry.x = (u8)rnd(); entry.y = (u8)rnd();
    entry.v = below(2); entry.h = below(2); entry.c = 1;
    entry.sp = 0xFF;
    entry.x = (u8)(2 * below(16));
    strcpy(args, r->args);
    for (w = args; *w; w = next) {
        char reg = *w == '&' ? *++w : *w;
        char *kind = w + 1;
        u8 v;
        next = strchr(w, ' ');
        if (next) *next++ = 0; else next = w + strlen(w);
        if (*kind == '.') kind++;
        v = argument(kind);
        if (reg == 'a') entry.a = v; else if (reg == 'x') entry.x = v; else if (reg == 'y') entry.y = v; else entry.c = v;
    }
    entry.n = entry.a >> 7; entry.z = entry.a == 0;
    entry.pc = r->address;

    x = entry.x & 0x1E;
    ram[zTrack] = x;
    ram[zVoiceBit] = (u8)(1 << (x >> 1 & 7));
    if (chance(80)) ram[zParam] = entry.a;
    if (r->address == StartLoopAt) ram[zParam] = (u8)below(4);
    if (r->address == TurnLfoAt) {
        if (chance(25)) entry.y &= LFO_BOTH;            /* the shallowest depth */
        ram[zTemp] = (u8)below(8);
        ram[zTemp + 1] = entry.y;
        if (chance(50)) ram[zTemp + 2] = pick("0080");
    }
    ram[zPeekDepth] = (u8)(2 * x + (int)below(4));
    put16(ram, zPointer, sequence_address());
    put16(ram, zSoundStart, sequence_address());
    if (chance(8)) {                                    /* a jump on a pass, judged as FindNextNote does */
        u8 slot = ram[zLoopDepth + x];
        u16 at = (u16)(ram[zTrackPos + x] | ram[zTrackPos + 1 + x] << 8);

        ram[at] = COMMAND_JUMP_ON_PASS;
        ram[at + 1 + slot] = (u8)(ram[vLoopPass + slot] + 1);
        put16(ram, (u16)(at + 2 + slot), sequence_address());
    }
    if (chance(70)) put16(ram, zPausedMusic, 0);
    ram[zCommand] = pick("010281838689F0F1F2F3F4F5F6F7F8F9FAFBFCFF");
    if (chance(60)) ram[zParam1] = (u8)rnd();
    if (chance(60)) ram[zParam2] = (u8)rnd();
    if (chance(60)) ram[zParam3] = (u8)rnd();
    if (chance(20)) { put16(ram, zCommand, 0xFEFF); if (chance(70)) put16(ram, zParam2, 0xFCFD); }
    if (r->address == PlayEffectAt && chance(70)) ram[zParam1] = (u8)below(3);
    if (chance(15)) {                                   /* already where a fade would go */
        ram[zMusicVolume + 1] = (u8)((ram[zParam1] & 0x0F) * 0x11);
        ram[zTempoScale + 1] = ram[zPitchScale + 1] = MIDDLE;
        ram[zParam1] &= chance(50) ? 0xF8 : 0xFF;
        if (!(ram[zParam1] & 7)) ram[zMusicVolume + 1] = (u8)((ram[zParam1] & 0x0F) * 0x11);
    }
    if (chance(15)) ram[zTempo + 1] = ram[vVolume + 1 + x] = ram[vPan + 1 + x] = ram[(u16)(ram[zTrackPos + x] | ram[zTrackPos + 1 + x] << 8)];
    ram[zEchoDelay] = (u8)(chance(90) ? below(3) : below(16));
    ram[zEchoDelayOld] &= 0x0F;
    put16(ram, zEchoPointer, (u16)(0xFA00 - 0x800 * (ram[zEchoDelay] ? ram[zEchoDelay] : 1)));
    ram[zFadeDivider] = (u8)(1 + below(7));

    for (int a = 0; a < 128; a++) start.dsp[a] = odd_byte();
    if (chance(80)) start.dsp[DSP_ECHO_DELAY] &= 0x13;
    start.dsp_address = (u8)rnd() & 0x7F;
    start.noise = rnd() | 1;
    start.words = start.at = start.reads = 0;
    start.patience = 3 + (int)below(20);
    start.pending = 0;

    if (r->ends == END_BLOCK) {
        int kind = r->address == MoveBlocksAt ? 7 : 1 + (int)below(6);
        put16(ram, zPointer, upload_address());
        say_transfer(&start, true, kind);
        entry.x = start.script[0].port[0];
    } else if (r->address == ReceiveTransferAt) {
        say_transfer(&start, false, 0);
    } else if (r->address == PlaySongAt) {
        say_song(&start);
    } else {
        if (r->infinite || chance(10)) for (int i = (int)below(3); i > 0; i--) say(&start, 0, 0, 0, 0);
        for (int i = r->infinite ? 1 + (int)below(8) : 1; i > 0; i--) say_command(&start);
    }
}

/* ------------------------------------------------------------ the runner */
/* The tests made to hold: before the one at pc, the word at this address becomes 0. */
static const struct { u16 pc, word; } SETS[] = { @SETS@ };
static bool setting;            /* in this state */
static int set_at;              /* the access before which it was done, or -1 */
static u16 set_word;

static void set_original(void)
{
    for (unsigned i = 0; i < sizeof SETS / sizeof *SETS; i++)
        if (cpu.pc == SETS[i].pc) {
            set_word = SETS[i].word;
            put16(original.ram, set_word, 0);
            set_at = logged;
        }
}
static int compared;
static void set_compiled(void) { if (compared == set_at) put16(compiled.ram, set_word, 0); }

static jmp_buf out_of_c;
static bool differs;
static char why[256];

static void unlike(bool write, u16 a, u8 v)
{
    if (!differs) {
        u32 e = compared < logged && compared < LOG_SIZE ? log_of[compared] : 0;
        differs = true;
        if (compared >= logged)
            snprintf(why, sizeof why, "access %d: C %s $%04X=%02X where the original has ended", compared, write ? "writes" : "reads", a, v);
        else
            snprintf(why, sizeof why, "access %d: C %s $%04X=%02X, the original %s $%04X=%02X", compared, write ? "writes" : "reads", a, v,
                     e >> 24 ? "writes" : "reads", e >> 8 & 0xFFFF, e & 0xFF);
    }
    longjmp(out_of_c, END_LOST);
}

static void account(bool write, u16 a, u8 v)
{
    if (compared >= log_cap) longjmp(out_of_c, END_CAP);
    if (compared >= logged || log_of[compared] != ENTRY(write, a, v)) unlike(write, a, v);
    compared++;
}
u8 rd8(u16 a) { set_compiled(); u8 v = machine_read(&compiled, a); account(false, a, v); return v; }
void wr8(u16 a, u8 v) { set_compiled(); account(true, a, v); machine_write(&compiled, a, v); }

static int run_original(const Routine *r)
{
    long steps = 0;

    cpu = entry;
    logged = 0;
    insane = false;
    set_at = -1;
    if (!r->infinite) {
        push(RETURN_2 >> 8); push(RETURN_2 & 0xFF);
        push(RETURN_1 >> 8); push(RETURN_1 & 0xFF);
    }
    for (;;) {
        if (insane) return END_LOST;
        if (logged >= log_cap) return END_CAP;
        if (!r->infinite) {
            if (cpu.pc == RETURN_1) return cpu.sp == 0xFD ? END_RETURN : END_LOST;
            if (cpu.pc == RETURN_2) return cpu.sp == 0xFF ? END_OUTER : END_LOST;
            if (cpu.pc == MainLoopAt) return END_MAIN;
            if (cpu.pc == ReceiveTransferAt && r->ends == END_BLOCK) return END_BLOCK;
        }
        if (++steps > 4000000) return END_LOST;
        if (setting && set_at < 0) set_original();       /* once in a run */
        step();
    }
}

static u8 reg(const Cpu *c, char which)
{
    return which == 'a' ? c->a : which == 'x' ? c->x : which == 'y' ? c->y : c->c;
}

@ROUTINES@
static u8 proven[0x10000], branches_proven[0x10000];

int main(int argc, char **argv)
{
    int states = argc > 2 ? atoi(argv[2]) : 1000;
    int shares = argc > 4 ? atoi(argv[3]) : 1, share = argc > 4 ? atoi(argv[4]) : 0;
    int failures = 0;
    FILE *f = fopen(argv[1], "rb");
    static u8 image[IMAGE_END - IMAGE];

    if (!f || fread(image, 1, sizeof image, f) != sizeof image) { fprintf(stderr, "no driver image\n"); return 2; }
    fclose(f);
    for (const Routine *r = routines; r < routines + sizeof routines / sizeof *routines; r++) {
        int tried = 0, used = 0, ends[8] = { 0 }, bytes = 0;
        int want = r->infinite ? states / 5 : states;
        bool failed = false;

        if ((r - routines) % shares != share) continue;
        memcpy(start.ram + IMAGE, image, sizeof image);
        memset(covered, 0, sizeof covered);
        memset(branch_seen, 0, sizeof branch_seen);
        seed = 0x9E3779B9u ^ (u32)r->address * 2654435761u;
        if (!seed) seed = 1;
        log_cap = r->infinite ? 40000 : LOG_SIZE - 10;
        for (int k = 0; k < want * 3 && used < want && !failed; k++) {
            Cpu out;
            int end, c_end;
            static u8 kept_cover[0x10000], kept_branch[0x10000];

            make_state(r, k);
            setting = k % 8 == 7;
            tried++;
            memcpy(kept_cover + IMAGE, covered + IMAGE, CODE_END - IMAGE);
            memcpy(kept_branch + IMAGE, branch_seen + IMAGE, CODE_END - IMAGE);
            original = start;
            end = run_original(r);
            if (end == END_LOST || (end == END_CAP && !r->infinite)) {
                memcpy(covered + IMAGE, kept_cover + IMAGE, CODE_END - IMAGE);
                memcpy(branch_seen + IMAGE, kept_branch + IMAGE, CODE_END - IMAGE);
                continue;
            }
            used++;
            ends[end]++;
            compiled = start;
            compared = 0;
            differs = false;
            out = entry;
            c_end = setjmp(out_of_c);
            if (c_end == 0) c_end = r->call(&entry, &out);
            if (!differs && c_end != end) { differs = true; snprintf(why, sizeof why, "C ends with: %s, the original with: %s (after %d of %d accesses)", end_name[c_end], end_name[end], compared, logged); }
            if (!differs && compared != logged && end != END_CAP) { differs = true; snprintf(why, sizeof why, "C ends after %d accesses, the original after %d", compared, logged); }
            if (!differs && end != END_CAP && (memcmp(compiled.ram, original.ram, STACK_LOW) || memcmp(compiled.ram + IMAGE, original.ram + IMAGE, 0x10000 - IMAGE)
                             || memcmp(compiled.dsp, original.dsp, 128))) { differs = true; strcpy(why, "memory"); }
            if (!differs && (end == END_RETURN || end == END_OUTER || end == END_BLOCK)) {
                for (const char *o = r->out; *o; o++)
                    if (end != END_OUTER && reg(&out, *o) != reg(&cpu, *o)) {
                        differs = true;
                        snprintf(why, sizeof why, "%c is %02X in C, %02X in the original", *o, reg(&out, *o), reg(&cpu, *o));
                    }
                for (const char *o = r->keeps; *o; o++)
                    if (reg(&entry, *o) != reg(&cpu, *o)) {
                        differs = true;
                        snprintf(why, sizeof why, "the original does not keep %c", *o);
                    }
                if (cpu.p != 0) { differs = true; strcpy(why, "the direct page is left moved"); }
            }
            if (differs) {
                failed = true;
                printf("FAIL %04X %s state %d: %s\n", r->address, r->name, k, why);
            }
        }
        if (used < want / 10) { printf("FAIL %04X %s: only %d of %d states were usable\n", r->address, r->name, used, tried); failed = true; }
        if (!failed)
            for (int a = 0; a < 0x10000; a++) {
                if (a >= r->address && a < r->address + r->size && covered[a]) { proven[a] = 1; bytes++; }
                branches_proven[a] |= branch_seen[a];
            }
        failures += failed;
        printf("ROUTINE %04X %d %d %d %d\n", r->address, !failed, used, bytes, r->size);
    }
    printf("RAN");
    for (int a = IMAGE; a < CODE_END; a++) if (proven[a]) printf(" %04X", a);
    printf("\nWAYS");
    for (int a = IMAGE; a < CODE_END; a++) if (branches_proven[a]) printf(" %04X:%d", a, branches_proven[a]);
    printf("\n");
    return failures ? 1 : 0;
}
'''
