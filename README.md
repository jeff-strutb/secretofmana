# Secret of Mana: bit-exact decompilation

## Bring your classic game to a new generation

**Jeffrey Wilbur, Strut B, LLC** ·
[retro@strutb.com](mailto:retro@strutb.com)

If you hold the rights to a classic game, I would love to help it live
again. This repository shows the ground such a return is built on: I take
a shipped cartridge back to readable, commented source that rebuilds the
original ROM byte for byte, and check every routine's C against the
original's own code. From there that source can run natively on today's
hardware, with no emulation of any processor, as my Aladdin and Stunt Race
FX remasters do and this game now does too, all without losing the game
your players remember.

- **Preserve** it: source you own and can read, maintain and build on,
  recovered from the code that shipped, checked against the original at
  every step.
- **Remaster** it: modern frame rates, screens and controls, on the
  platforms your audience plays on today, with the feel of the original
  intact.
- **Reach new players**, and give your longtime fans the version they
  always pictured.

If you have a game you would like to see again, write to me at
[retro@strutb.com](mailto:retro@strutb.com).

## Secret of Mana

**Started and completed December 21, 2026:** every routine the code map finds
in *Secret of Mana* (US), in *Seiken Densetsu 2* (Japan) and in the sound
driver they share is filed as assembly and typed C. M1 and M2 stand at 100%.
One C and one assembly tree build both versions. The native game, **Secret of
Mana Remastered**, is written from that C on nativeshvc and has both languages
in one game; in English it is compared with the original in part
([below](#the-native-game-secret-of-mana-remastered)). The game is
decompiled twice, to one standard:

| | Decompilation | Exact when |
|---|---|---|
| **ASM** | symbolic, commented 65816 and SPC700 assembly | it reassembles to the original: both ROMs rebuilt with 0 differing bytes |
| **C** | readable C per routine, documented, over named RAM and typed records | it does exactly what the assembly does |

It is done when every routine of the original's code is decompiled to
both, code nothing reaches included ([the standard](docs/som/STANDARD.md)).

## License, and no claim to the game

**I claim no ownership whatsoever of the decompiled source code.**
*Secret of Mana*, its code and its assets belong to its rights holders.
The assembly and C in this repository are a reconstruction of their work,
recovered so that they rebuild the original bytes. It is not mine to own,
license or give away, and nothing here says otherwise. No game data ships
in this repository: every build starts from your own copies of the ROMs.

This project exists for preservation and for love of this game, so that
the game Square made for the Super NES in 1993 can still be read, studied,
built and played long after the cartridges and hardware it shipped on are
gone.

The work that is my own (the tools) is dedicated to the public domain under
[CC0 1.0 Universal](LICENSE).
Anyone may use it for any purpose, with no permission or credit needed.

**Why CC0.** A preservation project should claim as little as possible.
CC0 asserts nothing over the reconstructed game, and it gives everything
that is mine to the public domain, with a fallback licence for countries
where copyright cannot be waived outright. That fallback is why CC0 was
chosen over the Unlicense, which has the same intent but no fallback.

## The native game: Secret of Mana Remastered

`native/som` is the whole game on
[nativeshvc](https://github.com/jeff-strutb/nativeshvc), a native engine that
provides what the Super NES provided with zero emulation. Each `update` is one
60 Hz frame of the original's work; `draw` hands the picture to the engine from
the game's state. The game is ordinary typed C written from the certified
decompilation, routine by routine, and reaches the engine only through its
calls (`nshvc_*`): no processor instructions run, and there is no imitated
PPU, DMA, sound chip or bus. The decompilation stays as it is, the record the
native game was written from. The plan, its rules and the state of the testing
are in [docs/som/native/PLAN.md](docs/som/native/PLAN.md).

The game's logic is the original's, so a crash, a wrong value or a misplaced
object is a bug. What is left out or replaced on purpose is listed in
[DEPARTURES.md](docs/som/native/DEPARTURES.md).

| ![The title](docs/som/native/shots/title.png)<br>The title | ![The flight](docs/som/native/shots/flight.png)<br>The flight over the world |
|---|---|
| ![The item ring](docs/som/native/shots/ring.png)<br>The item ring, with the whole party | ![Window edit](docs/som/native/shots/window.png)<br>The menus, drawn as true 512-dot pictures |

The picture takes the shape of the window, from 8:7 to the widest, and follows
it while you play; phones and tablets are held on their side. Here is the flight at 21:9, and below it one moment at three shapes:

![The flight at 21:9](docs/som/native/shots/flight_21x9.png)

| <img src="docs/som/native/shots/pool_4x3.png" height="210" alt="The pool at 4:3"><br>4:3, the original's picture | <img src="docs/som/native/shots/pool_16x9.png" height="210" alt="The pool at 16:9"><br>16:9 | <img src="docs/som/native/shots/pool_8x7.png" height="210" alt="The pool at 8:7"><br>8:7, the narrowest |
|---|---|---|

### Progress

| Phase | State |
|---|---|
| Converted | The whole game, title to staff roll, both versions from one source: 348 C files, about 71,000 lines with headers. [docs/som/native/coverage](docs/som/native/coverage) says what became of each routine of the original |
| Built | macOS, iOS, Windows, Linux and Android, both versions, December 22, 2026. Started on Windows, Linux and an Android emulator, and on an iPhone; not yet on a real Android phone |
| Compared with the original | US, in part: see [Checks](#checks). Japan: played by the same scripts, not compared |
| Enhanced | Two or three machines on one network play together, each with its own picture ([NETWORK.md](docs/som/native/NETWORK.md)) |
| Enhanced | The picture takes the window's shape, from 8:7 to the widest ([VIEW.md](docs/som/native/VIEW.md)); compiled for both versions, the US version looked at in about two dozen places, not played through yet |

### What is already better than the console

- **Menus at their true width.** The menus are 512 dots wide. The console wove
  two half-wide pictures together to get there; here letters, frames and
  background are drawn whole at that fineness.
- **English and Japanese in one game.** The pause menu changes the language at
  any time, in the middle of a talk too.
- **New Game +.** Beside the game as it was there is a second one with changes
  to combat, magic, items, balance, comforts, pictures and flight, many of them
  inspired by [Secret of Mana, Turbo](#credits): one curated game, with
  nothing to set ([PLUS.md](docs/som/native/PLUS.md)).
- **The original's bugs put right,** in both games: what is fixed is listed in
  [DEPARTURES.md](docs/som/native/DEPARTURES.md).
- **Uncensored,** in both games: what the US version removed or softened is back
  in English, among it Death Machine's chainsaw, the
  six-pointed star and the Holy Sword's name
  ([DEPARTURES.md](docs/som/native/DEPARTURES.md)). The pictures need the
  Japanese ROM.
- **The title in high resolution.** A painting of its scene fills the window, in
  place of the cartridge's picture of 256 dots.
- **No loading.** Pictures, maps and songs are there at once, where the console
  unpacked and sent them over many frames.
- **No sprite limit.** The original drops what is past its limit on a line;
  here everything is drawn.
- **Wide windows.** The map, the flight and the menus' background fill a window
  of 8:7 or wider with the game's own pictures. A
  4:3 window shows the original's picture: 98 pictures taken there were compared
  with those from before the view was added, and none differs by a dot.

### Credits

Many features of our New Game + were inspired by
[**Secret of Mana, Turbo**](https://www.romhacking.net/forum/index.php?topic=27890.0),
a hack of the Super NES game. Our thanks to everyone who made it: have a look
at their page, and play it on the original too.

### Not done

- **The comparison with the original:** the staff roll, the story's events one by
  one, whole boss fights side by side and the sound have not been compared.
- **In Japanese** only the title, the prologue and the menus have been compared
  with the original.
- **New Game +** has been tried in single scenes, not played through.
- **Playing it through** from the title to the end by hand.
- **Where the original reads memory that holds something else,** a few results
  are chosen, not known ([PLAN.md](docs/som/native/PLAN.md), "Still open").
- **Real phones and tablets:** the US version has been started on one iPhone and
  has not been played through there. Nothing has run on an iPad or a real
  Android device.
- **Playing in a larger view:** the US version was looked at in about two dozen
  places at 4:3, 16:9 and 21:9, in fewer at 8:7, and has not been played through.
- **More than 60 pictures a second:** the game steps 60 times a second, as the
  original does, and nothing is drawn between two steps yet.

### Playing it: the Builder

[Secret of Mana Builder](builder/README.md) makes the game from your own ROM of
Secret of Mana (USA), with nothing else to install. If you also have Seiken
Densetsu 2 (Japan), the game has Japanese as well. You pick what to build for:

| The Builder on | builds for |
|---|---|
| macOS | the Mac, the iPhone and iPad, Android |
| Windows | Windows, Android |
| Linux | Linux, Android |

It holds none of the cartridges' data: that is converted from your files, which
are checked by MD5. `builder/build.sh` builds it for all three systems.

### Building it from source

The build expects nativeshvc's checkout beside this one (`../nativeshvc`) and
the ROM in `references/` ([below](#reference-roms-you-supply-not-tracked-in-git)):

```sh
python3 native/som/tools/convert.py       # writes native/som/assets/game.dat; the ROMs are checked by SHA-1
../nativeshvc/tools/nshvc-build macos native/som
open native/som/build/macos/som.app
```

`game.dat` holds data only, turned into the forms the game uses, and is never
committed. It has Japanese when that ROM is there too
([BUILD.md](docs/som/native/BUILD.md)).

### Checks

`native/checks` holds the tools: one script of buttons is played on the port
and on the original in the bsnes core, with pictures and the game's state taken
on both sides. By December 21, 2026, for the US version:

- **The opening:** the title, the name screen and the way to the first map that
  is played.
- **Maps:** 392 entered through a door on both sides, 308 of them the same dot
  for dot. The differences looked at in the others were moments of an
  animation, a text or a monster; not every one was looked at.
- **Bosses:** the beginning of 41 fights, with every kind of boss. On the port
  alone each was then fought on for 12,000 frames of chance buttons, with the
  whole party, its magic and its items, without a stop.
- **Menus:** the rings, the full screen menus, the shops, saving and loading.

## The Decompilation Standard

The purpose of a decompilation, as opposed to a recompilation, is
preservation: recovering the game itself, as written, in a form that
outlives the original hardware and media. Playability and portability are
welcome side effects, not the direct goal. With a bit-exact decompilation,
every function, built with the original compiler, must reproduce the
original machine code byte for byte. Most of this game was written by hand in
assembly, and the compiler that seems to have made the rest is not known, so
there is no original compiler to match, and the standard has two proofs
instead: the symbolic assembly must rebuild both ROMs byte for
byte, and every routine's C must do what its assembly does. A bit-exact
match is 100% reliability that the source is accurate to the original,
ensuring preservation for future generations.

## Project Purpose

A decompilation of *Seiken Densetsu 2* (Super Famicom, 1993) and of its
American version, *Secret of Mana*, in two forms. In assembly, every
routine symbolic and commented, and both ROMs rebuilt from it byte for
byte. In C, every routine rewritten as proper C, documented with what it
does and how, filed by what it is for, and doing what the assembly does.
Playability is a consequence, never a reason to reorder the work.

## Game background

Square released *Seiken Densetsu 2* in Japan in August 1993 and *Secret of
Mana* in North America that October. It is an action game that up to three
people can play at once.

Both cartridges are 2 MB HiROM with battery backed RAM for the saved games
and no coprocessor. Two processors run the game: the SNES CPU (a 65816) runs
everything but the sound, and the SPC700 sound CPU runs a driver the main CPU
uploads ([docs/som/SOUND_DRIVER.md](docs/som/SOUND_DRIVER.md)). Two hands
show in the code. Most was written in assembly. The effects in bank `C1`, a
few pieces elsewhere and the title program have the marks of a compiler:
locals in a stack frame, arguments pushed, 32-bit helpers. The title program
is packed in the ROM, is unpacked into work RAM and runs there, on threads of
its own.

### Bank map

Addresses are the US version's; the tools work out the Japanese ones. The upper
halves of `C0`, `C1` and `C2` run as banks `$00`, `$01` and `$02`, all but
`C2:8000` to `C2:9FFF`, where the bosses' code goes on from the lower half.

| Where | What |
|---|---|
| `C0:0000` | Menus, windows, text |
| `C0:8000`, `C1:8000`, `C2:A000` | The engine: boot, screen, maps, events, objects |
| `C1:0000`, `D3`, `DC` | Sprite parts and effects |
| `C2:0000` | Actors and enemies |
| `C3:0000` | Sound: the S-CPU's side, and the SPC700 driver |
| `C6:4000` | The Mode 7 flight |
| `C7:5000`, `D0:C800` | More of the menus and text |
| `C7:7C00` | The title program, packed; it runs at `$7E:8000` |
| `C8:E000` | More of the engine (`CA:7000` in the Japanese version) |
| `CC`, `CF`, `D9`, `DB` | Small pieces |

Everything else is data. It stays in your ROM: the assembly includes it
from there.

## Two decompilations, one game

When a game was compiled from C, the right C fed to the original compiler
gives back the original bytes, so one source carries both proofs. Here that is
not to be had, so each routine has two decompilations, as in the Aladdin,
Stunt Race FX, Rondo of Blood and Final Fantasy VI decomps:

- **ASM, byte exact.** Symbolic, commented assembly that reassembles to both
  ROMs byte for byte: every address a name, every routine with the same
  header as its C. Where the two disagree, the assembly and the original
  ROM are right.
- **C, behaviour exact.** Readable, documented, typed C per routine that does
  what its assembly does: every write to memory and to the hardware in its
  order and number, and the registers and flags a caller really reads. It
  runs no original code and is not written instruction by instruction. An
  original bug that would wreck the machine is documented rather than
  reproduced.

**Two versions, one source.** Most routines are the same in both. Where the
versions differ, both readings stand side by side under a version condition,
in the C and in the assembly, so the source shows what changed between Japan
and America.

## Timing: behaviour exact

**The C is behaviour exact, not cycle exact.** It states no instruction time
on either processor: how long the original's instructions took is an
emulator's bookkeeping, never part of the original source, so a preservation
decompilation does not carry it. What the original does wait for on purpose
(the vertical blank, the sound program, a button) is part of its behaviour:
the C waits for it too, and the `WAITS:` line of each routine's header says
for what. The assembly rebuilds the original's own bytes, so its timing is
the original's.

## Current Status

**M1** is the code in routines whose C is written and certified by the
equivalence check. **M2** is the part of it whose assembly is also byte
exact and symbolic. Both are measured in bytes, never in routines, over
every code byte of the game. The numbers and pictures below are a snapshot
of December 21, 2026; regenerate them in one step with
`python3 tools/som/progress.py`: do not hand-edit them.

<!-- progress:start -->
**M1 100.0%, M2 100.0%** of 430,446 B of code: both versions, the sound driver they share counted once, and code nothing reaches included.

```
M1  C written and certified by the equivalence check
    US  ████████████████████████████████████████  100.0%   217,036 / 217,036 B
    JP  ████████████████████████████████████████  100.0%   218,042 / 218,042 B
M2  assembly byte exact and symbolic as well
    US  ████████████████████████████████████████  100.0%   217,036 / 217,036 B
    JP  ████████████████████████████████████████  100.0%   218,042 / 218,042 B
```

![Progress of each version by part of the game](docs/som/progress.svg)

![Every routine by part of the game, coloured by status](docs/som/progress-map.svg)

Every box is one routine, sized by its code bytes (the US version's where it has the routine) and grouped by part of the game: blue M2, light blue M1 only, amber C written but not certified, grey to do. A routine both versions have is drawn once, with the lower status of the two. Hover a box for its name and place.

| | US | Japan |
|---|---|---|
| ROM image rebuilt from source | 0 differing bytes | 0 differing bytes |
| Routines certified | 3,846 of 3,846, and 93 of 93 in the sound driver | 3,851 of 3,851, and 93 of 93 in the sound driver |
| Instructions the check ran, sound driver aside | 101,450 of 101,874; 47 routines have some that never ran | 101,965 of 102,364; 44 routines have some that never ran |

A routine counts in M1 with all its bytes once every state tried agrees, those of instructions no state reached included. Four pieces of the unpacker that only run as copies in its stack frame count with it. Six bytes of the sound driver, which no state of the game reaches, are certified with the value they test set to 0 on both sides. Percentages are rounded down. Written C counts in neither M1 nor M2 until it is certified. Generated by `tools/som/progress.py`.
<!-- progress:end -->

Query the tree; do not trust a number in this file.

## More

- [docs/som/STANDARD.md](docs/som/STANDARD.md): the standard: what each
  decompilation must do, and how the C is certified.
- [docs/som/WRITING.md](docs/som/WRITING.md): how a routine is read, written,
  named, filed and checked.
- [docs/som/SOUND_DRIVER.md](docs/som/SOUND_DRIVER.md): the SPC700 sound
  driver: its memory, its commands and how its C is proven.
- [docs/som/native/BUILD.md](docs/som/native/BUILD.md): building the native
  game; [PLAN.md](docs/som/native/PLAN.md) and
  [DEPARTURES.md](docs/som/native/DEPARTURES.md): its rules, its state and
  where it differs on purpose.

## Secret of Mana decompilation

**What the bars measure.** Bytes of code, not routines. The denominator is
every code byte of the game the code map finds by following calls, jumps,
tables and handler pointers, with the code nothing is known to reach. The
numerator is the bytes of the routines whose C is certified, for M1, and of
those whose assembly is byte exact and symbolic too, for M2.

<!-- progress-detail:start -->
**Secret of Mana (US)**

| Part | Code | Written, not certified | M1 | M2 |
|---|--:|--:|---|---|
| Engine: maps, events, screen | 78,376 B | 0.0%: 0 B | `████████████` 100.0%: 78,376 B | `████████████` 100.0%: 78,376 B |
| Actors and enemies | 39,387 B | 0.0%: 0 B | `████████████` 100.0%: 39,387 B | `████████████` 100.0%: 39,387 B |
| Menus, windows, text | 44,162 B | 0.0%: 0 B | `████████████` 100.0%: 44,162 B | `████████████` 100.0%: 44,162 B |
| Sprites and effects | 24,850 B | 0.0%: 0 B | `████████████` 100.0%: 24,850 B | `████████████` 100.0%: 24,850 B |
| Mode 7 flight | 1,770 B | 0.0%: 0 B | `████████████` 100.0%: 1,770 B | `████████████` 100.0%: 1,770 B |
| Title program | 22,162 B | 0.0%: 0 B | `████████████` 100.0%: 22,162 B | `████████████` 100.0%: 22,162 B |
| Sound, S-CPU side | 1,697 B | 0.0%: 0 B | `████████████` 100.0%: 1,697 B | `████████████` 100.0%: 1,697 B |
| Sound driver (SPC700) | 4,632 B | 0.0%: 0 B | `████████████` 100.0%: 4,632 B | `████████████` 100.0%: 4,632 B |
| **All** | 217,036 B | 0.0%: 0 B | `████████████` 100.0%: 217,036 B | `████████████` 100.0%: 217,036 B |

**Seiken Densetsu 2 (Japan)**

| Part | Code | Written, not certified | M1 | M2 |
|---|--:|--:|---|---|
| Engine: maps, events, screen | 77,879 B | 0.0%: 0 B | `████████████` 100.0%: 77,879 B | `████████████` 100.0%: 77,879 B |
| Actors and enemies | 39,372 B | 0.0%: 0 B | `████████████` 100.0%: 39,372 B | `████████████` 100.0%: 39,372 B |
| Menus, windows, text | 45,677 B | 0.0%: 0 B | `████████████` 100.0%: 45,677 B | `████████████` 100.0%: 45,677 B |
| Sprites and effects | 24,850 B | 0.0%: 0 B | `████████████` 100.0%: 24,850 B | `████████████` 100.0%: 24,850 B |
| Mode 7 flight | 1,770 B | 0.0%: 0 B | `████████████` 100.0%: 1,770 B | `████████████` 100.0%: 1,770 B |
| Title program | 22,165 B | 0.0%: 0 B | `████████████` 100.0%: 22,165 B | `████████████` 100.0%: 22,165 B |
| Sound, S-CPU side | 1,697 B | 0.0%: 0 B | `████████████` 100.0%: 1,697 B | `████████████` 100.0%: 1,697 B |
| Sound driver (SPC700) | 4,632 B | 0.0%: 0 B | `████████████` 100.0%: 4,632 B | `████████████` 100.0%: 4,632 B |
| **All** | 218,042 B | 0.0%: 0 B | `████████████` 100.0%: 218,042 B | `████████████` 100.0%: 218,042 B |
<!-- progress-detail:end -->

### Commands

```bash
python3 tools/som/build.py          # both images assembled from source and compared with the ROMs
python3 tools/som/equiv.py          # the C certified against the assembly, each routine alone
python3 tools/som/equiv.py --linked # the same with the C calling C
python3 tools/som/equiv.py --plant 200  # break 200 routines on purpose; the check must notice
python3 tools/som/ccheck.py all     # every C file compiles for both versions and is filed
python3 tools/som/spcbuild.py       # the sound driver assembled and compared
python3 tools/som/spcequiv.py       # the sound driver's C certified
python3 tools/som/progress.py       # the blocks and pictures here, from what the runs measured
```

### How the C is verified

"Behaviour exact" means same input, same output, against the original's own
code. For each routine and each version, `equiv.py` runs the original's
bytes in a 65816 interpreter and the C from the same made-up state, many
states each, and compares:

- every write to memory and to the hardware, in its order;
- all of memory at the end;
- the registers and flags a caller reads.

Any difference fails the routine. It does so twice: with each routine
**alone**, calling the original's code, and **linked**, C calling C. The
sound driver has a check of its own on the same plan (`spcequiv.py`). Six of
its bytes lie behind tests for a fade step of 0, which no fade in the game
gives: to run them, the check sets the step to 0 there, on both sides.

It is a test over many states, not a proof over all of them. Reads are not
compared one by one, some instructions are never reached by any state (the
table above counts them), and of the faults planted by `--plant` about 7% go
unnoticed. The states are made up, not recorded from play.
[The standard](docs/som/STANDARD.md), section 6, has the whole of it.

### Keeping it that way

A routine is not done until it says what it does and how, and lives in the
file for what it is for. The pre-commit hook refuses an `@routine` without
its full header, a file named for an address, a raw address in the assembly
and any ROM data. Every commit and commit message also passes the
provenance check.

### Architecture

    src/som/                the C decompilation, behaviour exact, by area: engine, actor, menu,
                            sprite, mode7, title, sound, and the headers in include/
    asm/som/                the ASM decompilation, byte exact, same areas
    native/som/             Secret of Mana Remastered, the native game on nativeshvc (src/, tools/)
    builder/                Secret of Mana Builder, which makes the game from a player's own ROM
    native/checks/          the tools that compare it with the original
    config/som/             names of RAM and ROM tables, jump tables, entries, places that are not code
    tools/som/              ROM reader, code map, version match, generators, build, checks, progress
    tools/common/           the commit checks
    .githooks/              the hooks that run them
    docs/som/               the standard, how to write and check a routine, the sound driver, the pictures
    references/             your ROMs (not tracked)
    build/                  everything generated (not tracked)

### Building & Setup

- **`./setup.sh`**: checks both ROMs, fetches asar 1.91 at its pinned commit
  and builds it into `build/som/asar`, installs the git hooks and generates
  the C headers and assembly includes. Nothing is installed on the host.
  `./setup.sh roms`, `asar`, `hooks` or `generate` runs one part. It needs
  Python 3, a C++ compiler and git; the checks of the C need clang.
- **`python3 tools/som/build.py`**: assembles both images. Data is included
  from your ROMs at build time, so the tree carries none of it.

### Reference ROMs (you supply; not tracked in git)

```
references/Secret of Mana (USA).sfc
    SHA-1  8133041a363e3cc68cedef40b49b6d20d03c505d     2,097,152 bytes
    MD5    10a894199a9adc50ff88815fd9853e19
references/Seiken Densetsu 2 (Japan).sfc
    SHA-1  b78a9a844d165345631cea1b5246c8fcbcdbc162     2,097,152 bytes
    MD5    0836745a2275bad48e0f98a7925fe4a2
```

Neither has a copier header. Every tool checks the SHA-1 and refuses any
other dump.
