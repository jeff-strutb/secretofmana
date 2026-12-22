/* host.h: what the checker's parts share: registers, routine facts, the bus. */
#ifndef HOST_H
#define HOST_H
#include "machine.h"

enum { NUNDER = 28 };
typedef struct {
    u16 a, x, y;
    bool c, z, n, v;
    u16 s[8];           /* what a jumper pushed for this routine to pull */
    u8 under[NUNDER];   /* the caller's stack bytes, by their distance at the entry */
    u16 dp;             /* the direct page it is given, where that is one of several */
    u8 db;              /* the data bank, likewise */
    bool drop;          /* it returned past its caller */
} Regs;

enum { PULL_JUNK, PULL_PARAM, PULL_P, PULL_DB, PULL_D };
typedef struct { u8 kind, size; u16 value; } Pull;

typedef struct {
    const char *name;
    u32 entry;          /* CPU address */
    u32 bytes;
    u8 m, x;
    u32 d;              /* from 0x100000 on: a place in its caller's frame, 0x108000 + its distance from S */
    u8 db;
    u8 inner, outer;    /* bytes of the two return frames */
    u8 can_drop, nunder, npulls;    /* nunder: caller's stack bytes to lay under the frame */
    Pull pulls[8];
    void (*c)(Regs *);  /* the C, or null */
    const char *in, *out;       /* registers: AXY 16 bits, axy 8, czvn flags, D drop, 3 to 9 and E on (10) stack bytes */
    const u32 *body;    /* offsets of its own instructions */
    u32 nbody, nown;    /* those from nown on are pieces that run copied into its frame */
    const u32 *addrs;   /* places it reads by a fixed address */
    u32 naddrs;
    const u8 *imms;     /* numbers it compares and masks with */
    u32 nimms;
    u8 stand;           /* 1: a stand-in can take its place, 2: likewise, and it never returns */
    u8 back[4];         /* the widths it returns with, m << 1 | x, by those it is entered with; 9: not known */
    s32 dbout, dout;    /* the banks it leaves, -1: as they were */
    const char *in2;    /* in, with hij for registers of which only the high byte counts */
    const u16 *dps;     /* the direct pages it is called with, where the C is told */
    u32 ndp;
    const u8 *dbs;      /* the data banks, likewise */
    u32 ndb;
    u16 back_at;        /* one that can go past its only caller: the return address it finds */
    const char *out_past;   /* what it hands back when it does */
    u8 loose;               /* leftovers it passes on when linked: 1 Y, 2 the high byte of Y, 4 X and the pair's second record */
    bool unpacks;           /* it comes to the loop that is copied to work RAM */
} Routine;

typedef struct { u16 from; u8 wants; } Wish;       /* a call of the routine that jumps, and what it reads afterwards */
/* member: CPU address or 0; mute: what each does not hand back though others do (1 A, 2 carry) */
typedef struct { u32 at; const u32 *member; u32 n; bool pointer; const u8 *mute; const Wish *wish; u32 nwish; } Table;

extern const Routine routines[];
extern const u32 nroutines;
extern const Table tables[];
extern const u32 ntables;
extern bool linked;

void call_asm(u32 id, Regs *r);
void poison(Regs *r);
u32 pick(u32 table, u16 key);           /* which member an index or pointer stands for */
#endif
