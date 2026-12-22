/*
 * machine.h: what the game's C stands on. Types, memory, and the few
 * processor habits that show in the game's behaviour.
 *
 * Addresses are 24 bits, as the names in ram.h, rom.h and hw.h give them.
 * Work RAM is $7E0000 to $7FFFFF; its first 8 KB is also at $0000 to $1FFF of
 * the low banks, and rd8 and wr8 know that. Hardware registers are $2100 to
 * $43FF.
 */
#ifndef SOM_MACHINE_H
#define SOM_MACHINE_H

#ifndef SOM_TYPES_H
#define SOM_TYPES_H
#include <stdbool.h>
#include <stdint.h>
typedef uint8_t u8;
typedef uint16_t u16;
typedef uint32_t u32;
typedef int8_t s8;
typedef int16_t s16;
typedef int32_t s32;
#endif

/* JP 1 builds Seiken Densetsu 2 (Japan), 0 builds Secret of Mana (USA). */
#ifndef JP
#define JP 0
#endif
#if JP
#define VER(us, jp) (jp)
#else
#define VER(us, jp) (us)
#endif

/* Memory and hardware. A 16-bit access is the low byte, then the high one. */
u8 rd8(u32 a);
void wr8(u32 a, u8 v);
static inline u16 rd16(u32 a)
{
    u8 lo = rd8(a);
    return (u16)(lo | rd8(a + 1) << 8);
}
static inline u32 rd24(u32 a)
{
    u16 lo = rd16(a);
    return lo | (u32)rd8(a + 2) << 16;
}
static inline void wr16(u32 a, u16 v)
{
    wr8(a, (u8)v);
    wr8(a + 1, (u8)(v >> 8));
}

/* A direct page place plus an index: the sum wraps inside 64 KB, so an index
   of $FFFF is one byte back. */
#define DP(name, i) ((u32)(u16)((name) + (i)))
/* A 16-bit pointer or offset in a bank. */
#define AT(bank, ptr) ((u32)(u8)(bank) << 16 | (u16)(ptr))
#define LO(v) ((u8)(v))
#define HI(v) ((u8)((u16)(v) >> 8))
#define W(hi, lo) ((u16)((u8)(hi) << 8 | (u8)(lo)))
/* The low 16 bits of a named place, as the game stores pointers. */
#define PTR(name) ((u16)(name))
#define BANK(name) ((u8)((u32)(name) >> 16))

/* Read, change, write back: one read and one write. */
static inline u8 inc8(u32 a) { u8 v = (u8)(rd8(a) + 1); wr8(a, v); return v; }
static inline u8 dec8(u32 a) { u8 v = (u8)(rd8(a) - 1); wr8(a, v); return v; }
static inline u16 inc16(u32 a) { u16 v = (u16)(rd16(a) + 1); wr16(a, v); return v; }
static inline u16 dec16(u32 a) { u16 v = (u16)(rd16(a) - 1); wr16(a, v); return v; }
static inline void set8(u32 a, u8 bits) { wr8(a, rd8(a) | bits); }
static inline void clear8(u32 a, u8 bits) { wr8(a, (u8)(rd8(a) & ~bits)); }
static inline void set16(u32 a, u16 bits) { wr16(a, rd16(a) | bits); }
static inline void clear16(u32 a, u16 bits) { wr16(a, (u16)(rd16(a) & ~bits)); }

/* Sums whose carry goes on. Subtraction's carry is the 65816's: true when
   nothing was borrowed. */
static inline u8 add8(u8 a, u8 b, bool *c) { u32 r = (u32)a + b + *c; *c = r > 0xFF; return (u8)r; }
static inline u16 add16(u16 a, u16 b, bool *c) { u32 r = (u32)a + b + *c; *c = r > 0xFFFF; return (u16)r; }
static inline u8 sub8(u8 a, u8 b, bool *c) { return add8(a, (u8)~b, c); }
static inline u16 sub16(u16 a, u16 b, bool *c) { return add16(a, (u16)~b, c); }
/* The same in decimal mode (SED): two digits a byte. */
static inline u8 add_decimal(u8 a, u8 b, bool *c)
{
    u8 lo = (u8)((a & 15) + (b & 15) + *c), hi = (u8)((a >> 4) + (b >> 4) + (lo > 9));
    *c = hi > 9;
    return (u8)((hi > 9 ? hi + 6 : hi) << 4 | ((lo > 9 ? lo + 6 : lo) & 15));
}

/* Places in the stack. A routine's variables are C locals; only one that hands
   out a variable's address to code that reaches it as memory takes room for it
   here: `n` bytes in bank 0, given back before it returns. */
u16 frame_take(u16 n);
void frame_give(u16 n);

/* The title program runs in threads, each with a stack of its own.
   stack_switch goes on where that stack was left: in the C it returns there,
   as the original does by pulling what the other thread had pushed. A reset of
   the stack pointer at a fresh start is one too. stack_enter runs a new
   thread, whose routine's address is the first thing on its stack; it does not
   come back. stack_now is the stack pointer as it is kept in a variable. */
void stack_switch(u16 s);
void stack_enter(u16 s);
u16 stack_now(void);

/* WAI: until the next interrupt. */
static inline void wait_for_interrupt(void) { }

/* Block moves (MVN and MVP): `count` bytes, up from the first byte or down
   from the last. Addresses stay inside their banks. */
static inline void move_up(u32 dst, u32 src, u32 count)
{
    while (count--) {
        wr8(dst, rd8(src));
        dst = AT(BANK(dst), dst + 1);
        src = AT(BANK(src), src + 1);
    }
}
static inline void move_down(u32 dst_last, u32 src_last, u32 count)
{
    while (count--) {
        wr8(dst_last, rd8(src_last));
        dst_last = AT(BANK(dst_last), dst_last - 1);
        src_last = AT(BANK(src_last), src_last - 1);
    }
}

#endif
