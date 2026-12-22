# Writing a routine's C

Every routine is written from a listing of the original and an understanding
of it. `python3 tools/som/gen.py lots` writes the listings to
`build/som/lots/NN.txt`: neighbouring routines, both versions merged, about
2,000 instructions a lot. This is how to read them, and the rules the C keeps
when a routine is changed.

## The listing

    u16 fn_C199C0(void);   US C1:99C0 JP C1:9971   204 bytes
      entry A8 X16 D=0000 DB=7E, ends rts
      called by fn_C19144
      in tbl_C19193 index 26
            tdc
            lda.8 ram_61AE,x
      L4:   ldx.16 #VER($E73F,$E70F)
    us      stx.16 ram_7E22
    jp      stx.16 ram_7DF2
            jsr fn_C1198D    ; (a16,x16,y16) -> a16

- `.8` and `.16` are the width the instruction works at. `us` and `jp` mark
  lines one version alone has; `VER(us,jp)` a number that differs.
- Routines are named by address, places by their names in `config/som`. A place
  without a name is `ram_61AE` for $7E:61AE, `ram_7F1234` for $7F:1234,
  `sram_6000` for $30:6000 and `rom_C199BE` in the ROM; it needs one. Registers
  have their standard names. Direct page and data bank are already worked in.
  `; dp` marks a direct page place with an index: use `DP(ram_0012, x)`, which
  wraps.
  `; bank 7E` is the data bank a `(pointer)` form uses:
  `rd8(AT(0x7E, rd16(ram_0010)) + y)`. A `[pointer]` form is a 24-bit pointer:
  `rd8(rd24(ram_0012) + y)`.
- After a call: what the callee reads, and what it hands back that somebody
  uses. `(a16,x16) -> a16_c` is `struct r_a16_c fn(u16 a, u16 x)`.
- `runs on into fn_X`: the routine has no return of its own; it ends in
  `return fn_X(...)`. The same for a jump out of the routine.
- `tbl_XXXXXX(index, ...)` is a jump table: one function, whose index is the
  byte offset the original has in X. `jmp_XXXXXX(ptr, ...)` is a jump through
  a pointer in work RAM. `at_fn_XXXXXX` is a routine's own 16-bit address,
  for the pointers the game stores.
- `drop = true` in a result: the routine pulled its caller's return address,
  so its caller returns at once too (after whatever the original pulls).
- `parameter s1`: a register the jumping routine had pushed and this one pulls.
- `parameter stack5`: a byte (or word) the calling routine left on the stack,
  read by the original with `LDA $05,S`. The caller passes what it had pushed
  there. The same name in a result (`struct r_a16_stack3`, or the plain return
  value) is what the routine wrote over it; the caller goes on with that value.

- `fp+N`: a place in the stack, through the direct page. The routine has set
  D to its stack (`tsc`, `sbc`, `tcd`, `tcs`), and `fp+N` is one of its own
  variables: a C local. With `; stackN` it is what the caller pushed: the
  parameter `stackN`. `$NN,s` is the same through the stack pointer; the note
  says what lies there. After such a routine's `tsc`, `adc`, `tcs`, A holds the
  stack pointer: junk nobody wants.
- `dp+N` in a routine with a parameter `dp`: the direct page is given, one of
  several: `DP(dp, N)`.
- `jsl $C7D000` is a call into data, behind a flag nothing sets: leave it out and
  say so in the header.
- `; the copy of fn_X` after `jsr $0B00`: code copied to work RAM; call `fn_X`.

### Indexes that are addresses

`lda.8 $00,x` with the direct page at 0, or `lda.8 $0000,x` with bank 0, has no
array: the index is a whole address in bank 0. In the C that is `AT(0x00, x)`,
not a place with an index. `DP(name, i)` is for a place in the direct page and an
index into it; it wraps at 64 KB as the hardware does.

### Code a compiler made

Banks C1 (below $8000), CF, D3, DC and the title program came out of a
compiler. The start and the end of each such routine (`phd`, `php`, `pha`,
`tsc` ... `tcs`, `plp`, `pld`) are its frame and do not appear in the C.
Arguments come in A, X and Y and, where there are more, pushed: a 16-bit
argument `stack3`, a bank beside it `stack5`. Values kept in `fp+N` are
locals with a name for what they mean.

Where the address of a local is made (`tdc`, `clc`, `adc.16 #n`) and given to a
routine that reads or writes through it, the C takes room for the frame:

    u16 frame = frame_take(16);         /* bytes in bank 0 */
    fn_E0C44E((u16)(frame + 4), 0, src, bank, 10);
    u16 kind = rd16(frame + 7u);
    frame_give(16);

Take exactly as much as needed, use `rd8(frame + n)` for what lies in it, and
give it back on every way out. Keep other locals as C locals.

Block moves made in the frame (bytes $54 or $44, two banks, a return) and gone
to with `rtl` or `rts` are a plain `move_up` or `move_down`; one move cut
into pieces of up to 256 bytes is one move.

### Threads

`tcs` or `txs` with a value that is not the routine's own frame goes to another
stack: `stack_switch(value)`, or `stack_enter(value)` where a new thread's
routine is started by the return that follows. `tsc` stored in a variable is
`stack_now()`. `wai` is `wait_for_interrupt()`.

### Actor routines

Bank C2 keeps addresses of routines in each actor's record and jumps through
them. `jmp_C20F8E(ptr, a, x, y)` and its like are those jumps; a routine
reached that way may start with registers it does not use. A new address is
stored as `at_fn_XXXXXX`.

### Entered at two widths

Some routines are entered with an 8-bit register by one caller and a 16-bit one
by another: the same bytes do two things. The listing gives them twice, the
second time under `ALSO ENTERED WITH A16 X8, as ...fn_C2464C_a16(...)`, and each
caller names the one it reaches. The C has both functions, the second right
under the first in the same file. There is one header, over the first; its HOW
says what the other width does. Share a static helper where the two are alike.
The width form is behaviour, not a detail: a 16-bit store writes two places.

## The C

    /* Boot: the screen, the sound program and the first fade. */
    #include "som.h"

    /*
     * @routine C1:99C0 BattleGfxTurnPartyRound
     * WHAT IT DOES: What it is for in the game, in plain words.
     * HOW: The steps that matter, tables used, tricks, original bugs.
     * WAITS: no.
     * Entry: what it is given. Exit: what it hands back.
     */
    u16 fn_C199C0(void)
    {
        ...
    }

1. **One function per routine**, with the prototype the listing gives (types,
   order and return struct exactly). Name the parameters for what they are.
   The function's name is the one in its header; where the listing says
   `fn_XXXXXX`, look for `@routine` with that address.
2. **Header above every routine**, all five parts, first line
   `@routine BB:AAAA Name` with the US address. `Name` is CamelCase, unique,
   and starts with the part of the game (`Boot`, `Screen`, `Map`, `Event`,
   `Object`, `Actor`, `Enemy`, `Weapon`, `Magic`, `Status`, `Menu`, `Ring`,
   `Window`, `Text`, `Shop`, `Save`, `Sprite`, `Effect`, `Flight`, `Title`,
   `Sound`). A routine that only the Japanese version has
   (`fj_XXXXXX`) is tagged `@routine_jp` with its Japanese address, and header
   and function stand inside `#if JP`. One that only the US version has stands
   inside `#if !JP`. If you cannot tell what something is for, say what
   it does; never guess a purpose as fact.
3. **It reads like C a person wrote.** Locals named for their meaning, `for`
   and `while` loops, `if`/`else`, `switch`, small `static` helpers where a
   thought repeats, `enum` names for numbers that mean something. No register
   file, no step for step copying of instructions, no locals called a, x and y
   for a whole routine, no `goto` where a loop or an early return says it.
4. **It does exactly what the original does.** Same memory at the end, same
   writes to hardware in the same order, same values handed back.
   - Reads and writes keep the original's order and number: one read per
     compare; a place the original reads twice is read twice; a value the
     original keeps in a register is kept in a local.
   - Two reads never share one expression (C does not fix their order). Read
     into locals first.
   - Widths matter. An 8-bit `txa`, `tya` or `lda` leaves A's high byte alone;
     `tax` and `tay` with 16-bit indexes copy all 16 bits of A, high byte
     too (usually zero after `tdc`); an 8-bit `inc` wraps at 256; `inx.8` wraps at
     256. Cast: `(u8)(i + 1)`.
   - Carry crosses instructions: `adc` without `clc` takes the carry of the
     last thing that set it (compare, shift, call). Work out what it is; where it
     is always 0 or 1, say so with the number. `add8`, `add16`, `sub8` and `sub16`
     carry it along, `add_decimal` between `sed` and `cld`.
   - Compares are unsigned with `bcc`/`bcs`; `bmi`/`bpl` test the top bit of the
     result at that width.
   - A 16-bit access is `rd16`/`wr16`. An 8-bit register written with a 16-bit
     store is a `wr16` to it.
   - A return struct field that a path leaves alone gets the value the register
     has there. Unused parameters: `(void)x;`.
5. **The stack is not carried.** Pushes that save are locals; return addresses
   and saved flags vanish. `pha` then `rts`, or `pea`, that jump somewhere are
   calls. A bug that would wreck the machine is described in the header, not
   reproduced.
6. **Versions:** `VER(us, jp)` for a number, `#if JP` / `#else` / `#endif` for
   code. Both must compile and be right.
7. **Waiting** (`WAITS:`): `no`, or what the loop waits for (the vertical
   blank, the sound program, a button). A wait loop is `while (rd8(...) == ...) { }`,
   one read each time round.
8. A brace on every body. Lines up to 110 columns. No em or en dashes.

## Filing

Files go by what the routines do: `src/som/<part>/<subject>.c`, the parts
being `engine`, `actor`, `menu`, `sprite`, `mode7`, `title`, `sound`. A
subject is a word or three (`map_scroll.c`, `event_party.c`), never an address
or a number. The listing and `routines.h` are the last word on a signature.

## Names for places

`config/som/ram` and `config/som/rom` hold a table for each part and
`common.csv` for what the parts share, one line a place:

    us,type,count,name,meaning
    7E1234,u16,16,party_hp_now,"hit points of each character"
    C01234,u8,256,random_table,"256 random bytes"

`type` is u8, u16, u24, s8, s16 or u32, `count` how many of them. `name` is
lower case with underscores, unique, and says what the place is for. A place
only the Japanese version has is written `JP:` and its Japanese address. Work
RAM means different things in different parts, so each part has its own names.
Jump tables are named in `config/som/dispatch.csv`. After a change,
`python3 tools/som/gen.py` writes the headers and the assembly again.

## Checking

`python3 tools/som/ccheck.py all` compiles the C for both versions and compares
each routine's calls and places with the listing's. It proves nothing about
behaviour; that is `python3 tools/som/equiv.py us jp`, which also takes the
identifiers of single routines (`fn_C199C0`).
