# The native port: the plan and the rules

`native/som` is the game as ordinary typed C on the [nativeshvc](../../../../nativeshvc) engine. The certified decompilation,
`src/som` and `asm/som`, is the reference and is never edited. The rules are Secret of Mana's, the American version's. Its texts and screens come in English and in Japanese, and `japanese`
(`src/system/language.h`) says which is shown now: it can turn between any two updates, so no static table and no value kept over an update may depend on it.

**Integrated with nativeshvc, no emulation, true native end to end.** The game calls the engine for the picture, the sound,
the controls and the saves, and nothing of the console stands between them: no processor, memory, video memory, sound
processor, bank or address is imitated, stored, or used as a key at run time, in the code or in the data file. What
is tied to the console's layout is turned into native form once, by `tools/convert.py`, never while the game runs.

The game's logic is the reference C's, exactly, on every path. What is allowed to differ is what the console's hardware
forced: time spent sending to video memory, waiting for the sound program, unpacking over several frames for want of time.

## Files

| | |
|---|---|
| `src/system/types.h`, `flow.h` | plain types; how a routine that waits is written (**read flow.h first**) |
| `src/system/state.h` | `g`, the shared state, and `struct Actor`, `Boss`, `Place`, `Missile` |
| `src/system/kept.h` | `KEEP`, the mark every variable has that an update changes (rule 13) |
| `src/data/data.h`, `tables.h` | the game's tables as fields of `data`; links inside the data |
| `src/save/quick_save.h`, `src/system/state_links.c` | the quick save ([PAUSE.md](PAUSE.md)); the pointers of `g` for it |
| `src/video/video.h` | the picture |
| `src/audio/sound.h`, `src/input/controls.h` | sound orders, the players' buttons |
| `src/input/touch.h` | the controls on a touch screen ([TOUCH.md](TOUCH.md)) |
| `src/plus/` | the "New Game +" ([PLUS.md](PLUS.md)); where other code asks `plus(...)`, the other branch is the original's |
| `src/pause/`, `src/input/bindings.h`, `src/system/settings.h` | the pause menu ([PAUSE.md](PAUSE.md)), what the buttons are bound to, what is kept of it |
| `docs/som/native/names.csv` | each work-RAM name of the reference, the native expression, a note, and the **owner** |
| `docs/som/native/areas.csv` | each reference file and the part of the work it belongs to |
| `config/som/ram/*.csv`, `src/som/include/{ram,rom,machine,routines}.h` | what the reference's names mean |

A native file has the reference file's path and name (`src/som/engine/map_run.c` -> `native/som/src/engine/map_run.c`),
unless joining several small ones reads better. Prototypes are in headers by subject in the same folder
(`engine/map_run.h`), only for what other files call; everything else is `static`. Native functions keep the reference's
names (`MapRunFrame`) when they do the same thing.

## What native means here (a closed list; each is a defect when broken)

1. No registers, flags or memory of the console under any name: no `rd8/wr8`, `cpu.`, `abi_`, `lo/hi` helper pairs, no
   work-RAM, ROM, VRAM or port address, bank or register name in code. Addresses may stand in comments only.
2. No carried registers. An `x`, `y` or `a` handed on, a 16-bit parameter of which "only the low byte means anything",
   a result "left in" something: all gone. A function takes and returns what it is about, typed.
3. An actor is an `Actor *`, not an offset; `rd8(object_x + self)` becomes `a->x`. A table entry is an index into a typed table.
4. One value, one variable. No high and low halves, no fraction kept beside its whole (16.16 or 8.8 in one), no carry
   passed between bytes, no packed decimal outside the save file. Signed values have signed types and are not tested by `& 0x80`.
   Sign-and-magnitude numbers of the data are turned into signed ones where they are read; change the field's type when you own it.
5. Scratch variables of the reference (`scratch_*`, `work_*`, `*_scratch`, multiply/divide registers) are locals, parameters
   and results. Shared state is what one part leaves for another over time, and only that is in `g`. A name several parts
   use for different things becomes one variable for each thing.
6. A record is a struct with typed fields, never bytes at offsets. When records of one shape have several uses, name a view struct for each.
7. A wait is a named state (`flow.h`). No coroutines, threads, `setjmp`, computed goto or macros that hide a `switch`.
8. A mask, a modulo or a `default:` never hides a value that is out of range. Keep a wrap only where the original really
   wraps and it matters, and say so in a comment.
9. No stubs, `TODO`, weak stand-ins, or code nothing calls. A routine the reference shows to be dead is not converted: list it in your
   area's report with the proof (who could call it, what was searched).
10. The original's mistakes that a player can see are kept, with a comment, but for those [DEPARTURES.md](DEPARTURES.md) lists as put right. A read of uninitialised or neighbouring memory
    is kept only by its real effect, stated.
11. Plain C: short functions, names in words, no `goto` following the assembly, comments that say what is not plain from the code and are true.
12. No attribution of any kind to a person, tool or AI: no "generated by", "written by", "ported by".
13. Every variable that can change is marked `KEEP`, inside functions too (`static KEEP Step step;`), and nothing an update runs allocates or
    frees memory: the engine runs the game ahead for the picture and puts it all back ([RUNAHEAD.md](RUNAHEAD.md)).
    A pointer among them has a `KEPT_LINK` line, for the quick save. `native/som/tools/check_kept.py` finds the ones forgotten.

Each native function that stands for one or more originals carries them:

```c
/*
 * @routine C0:C0A8 ScreenVerticalBlank
 * @routine C0:C170 ScreenSetScroll
 * WHAT IT DOES: ...
 */
```

With `HOW:` only where it helps. Drop `WAITS/Entry/Exit` lines: the signature says it. A routine that vanished because its only
work was the console's (a DMA, a register, a multiply) is recorded in `docs/som/native/coverage/<part>.csv`, as is **every**
routine of your files: `id,name,outcome,where,note` with `id` as `C0:C0A8` and outcome one of `converted`, `merged` (into `where`),
`engine` (what replaces it), `dead` (proof in the note).

## Conventions

- `Actor *` for a hero, enemy, person or thing; `NULL` for "none". `actor_number(a)`.
- A place in a script or text is `const u8 *` into a data set. The data keeps no original address: links are offsets
  into a named set (`data_at(SET_ENEMY_SCRIPTS, link)`), read `data.h`. Whoever owns a format (its reader is in
  your files) adds the set to `src/data/sets.inc` and writes its walker: `tools/convert/<part>.c`, which knows where the set
  lies in each version's ROM and rewrites every link, routine number and screen place in it to the native form. Table
  fields that hold links get a typed form in `tables.h` the same way. The addresses live in `tools/` alone.
- A routine kept in a record or named by the data is a function pointer. The data holds a routine's number;
  `data_routine_name()` and the table of `src/actor/routines.h` (`ActorRoutine actor_routine(const char *name)`; owner `actor-core`)
  give the function. Each owner of such routines lists them in `src/actor/routines_<part>.inc` as `ROUTINE(EnemyWalkOn)`, one a line.
- Pictures go to a named tile set or map. A place that comes out of the data is a `ScreenPlace`; no video-memory
  address is computed or decoded in the game.
- Multiplication, division, sine: `*`, `/`, and the tables. Keep the original's rounding and widths by arithmetic, and
  mind division by zero: the console's divider gives 0xFFFF and the dividend as remainder, and where the original divides by
  a routine of its own, the result is what that routine leaves (in the actors' code the previous one). Keep either only where it can happen.
- Random numbers: each generator of the original stays its own, with the same sequence and the same number of draws.
- Sending to the screen happens at once through `video.h`. Queues, transfer slots, "wait for the blank to send" and
  double buffers that exist only for that go away. A frame wait that the player sees as time stays a wait.
- The main loop: `src/system/main.c` calls the current part once an update; what the vertical blank did for the game's logic (frame counter,
  reading the pads) is done there in the original's order (owner `system`).
- `state.h`: change only fields whose owner in `names.csv` is you: retype, join, move to `static` (when no other
  part's files use the name: grep `src/som`), or group in a struct. Make the edit as one small exact replacement (the file is shared, others
  edit it at the same moment: never rewrite it whole, never reformat), and update the names' lines in `names.csv` the same way.
  Need a change to another's field: ask in the owner's header under `/* wanted */`, or work with what is there.
- A call into another's area whose prototype is missing or does not serve: add it to the owner's header under
  `/* wanted: <your part> */`; the owner provides it. Do not write another's function.

## Settled between areas

What holds across all parts of the code.

- **Links the code names itself.** Where the reference has a literal place in the data (`VER(0xE85C, 0xE880)`), the native code has an entry of a
  named table, with an enum for its entries: `data_at(SET_ENEMY_SCRIPTS, data.phantom_scripts[PHANTOM_DIVE])`. The table is `const u16le *` in `tables.h`; its
  entries are rows of `tools/links.csv`: `table,index,entry,set,us,jp`. The converter turns each into its offset in the set.
- **Three kinds of routine** can be named by the data: `ActorRoutine`, `ActorTest`, `ActorChoice` (`state.h`). In
  `routines_<part>.inc` they are `ROUTINE(name)`, `TEST(name)`, `CHOICE(name)`; `actor/routines.h` gives one finder for each. In `Boss`:
  `move_choice`, `attack_choice`, `struck_choice` are `ActorChoice` (NULL: none), `routine` and the entries of `end_routines` are `ActorTest`.
- An empty routine the data names has the number 0, which is no routine.
- `whole(n)` and `set_whole(&n, dots)` for the dots of a 16.16 number; `s32le` and `u32le` in `types.h`.
- `g.sprite_next` is an index into `g.sprites`, 0 to 128, not an offset in bytes.
- The pack is `g.pack[56]`, the names `g.names[HEROES][12]` (owner `ring-look`).
- Setup scripts write a boss's field by its number in a native enum of fields; the converter turns the record's offsets into it (owner `actor-scripts`).
  A field only a setup script writes (`leap_pull`) must be in that enum.
- The view structs of `boss.own` are the owner's; `boss.own` is all zero when a map starts and when `ActorMake` hands out a record only if the original clears it there.
- The Japanese address of a table is looked up, never taken as equal to the American one.
- **A song's fade holds the game.** Loading a song and the handshakes with the sound program take no time here, but where the
  original stands still until the old song has faded out, the game does too: `SoundPlaySong` works out the fade's length in frames and calls
  `flow_hold(frames)` (`flow.h`, owner `system`), which keeps the current part from running for that many updates. Callers do nothing.
- Orders for the sound that a script gives as raw bytes go through `sound_send` or `sound_send_short` (`audio/sound.h`): `object_obey.c` the
  short one, `object_orders.c` $F9 and `zoom_boss.c` `sound_send(0x02, ...)`. `g.sound_request_*` become its arguments.
- The save file's four words that seed the title's random numbers come from a function of `src/save/save.h`. L+R+Start+Select restarts the game in
  `src/system/main.c`; a part of the title starts after `flow_restart()`.
- The title program's tables lie in a block the cartridge holds packed; `tools/tables.csv` names such a table by `block+offset`, and the
  converter unpacks the block (form: `tools/convert/README.md`).
- Reading the ROM's bytes with a small read-only script, to learn a format or which commands the data uses, is
  enough for that; nothing of the game has to run.

- **Commands of the data's languages are all kept** (actor scripts, enemy and setup scripts, events, texts, songs, effect scripts), also those no script of either version
  reaches: the reader's table names them. Families become one function with parameters, so an unused line costs little. Dead is only what neither
  a caller nor a table names. A command that does not exist ends the run with a message that names the script; it is never passed over.
- **`walk_on_marks`** (`sprite/script_run.h`) is carried exactly. Of the big enemies' code only the places that are the last to write such a byte
  before a script can test it set it, each with a comment; `scripts-1` lists them, their owners write them.
- One routine, one name: where the versions have separate names for what is the same native function, `tools/routines.csv` has one line with that
  function's name and both addresses. A version's variant that only set what no longer exists is that function too.
- A sprite list an actor makes is `boss.pieces` (`PieceList`); a picture is a place in a set, so two pictures are compared as pointers.
- A slip of the original that reads or writes a wrong place is followed to what it does there, by reading, before the code is written; the comment says it.

- **One owner for each set and table of data**: the part whose file reads the format; when several do, the one named first in `sets.inc`'s or
  `tables.h`'s comment. Look there before adding one. The menus' records, texts, layouts and names are `text`'s, events `object-life`'s, actor scripts
  `scripts-1`'s, enemy and setup scripts `actor-scripts`'s, spell records `spells`', armour and item records `rings`', enemies, weapons and drops `rules`'.
- A ring menu left from deep inside hands `RING_LEFT` up; the rings' own state is the global `ring` (`menu/ring.h`).

- An event that waits is `g.event_state`, not a `Step`: it outlives a change of map. Only a command that has opened a screen uses a `Step`.
- Where a result of the original came from a sum of addresses (an overflow that makes everybody count as off the screen), the walker works it out for
  each place in the data and writes a flag; the game reads the flag.

- **Motion paced by the processor.** Where the original moves something on the screen only as fast as it could work the next picture out (the globe,
  long unpacking the player watches), the native game waits a named number of frames a step, worked out from the original's cycle counts and shown in a comment.
  Loading behind a dark screen takes no time.

## State of the testing

Compared with the original (US, in an emulator), by the same script on both sides:

- The title and the opening up to the first map that is played, the name screen.
- 392 maps, each entered through a door: 308 showed the same dots; the differences looked at in the others were moments of an animation, a text or
  a monster. Not every one was looked at.
- The beginning of 41 boss fights, with every kind of boss. On the port alone, each was then fought on for 12,000 frames by chance with three heroes, all magic and
  all items, without a stop.
- The rings, the item and magic use tried there, the full screen menus, shops, saving and loading, a flight, "The End".

Not done: the 2,045 events one by one, the ending with the staff roll, whole boss fights side by side, the sound, and in Japanese anything beyond
the title, the prologue and the menus.

A "New Game +" has nothing to be compared with but the hack, which was not run: it follows the hack's own texts and tables. On the port alone it was played by chance, in
hundreds of runs through random doors with random switches and in both languages, with the compiler's checks for memory and for undefined results on; and looked at in pictures.

## Still open

- Title: which of the intro's waits the scenery's second message ends on the console (it depends on how long the unpacking took). Until then
  the intro keeps its 270 frames whole.
- Title scenery: TitleColorNearest leaves the high byte of its limit to the stack in the original; the port takes 0, as the reference C does. Compare
  the scenery's colours, and the prologue's fading lines (151 to 158 and 199 to 206).
- Song 50 is written over the effects' data in the original. Whether an effect can sound during it, and so whether a player ever heard that. It is started by
  event $732, just before the staff roll, and the ending's event orders no effect behind it; the scripts of the actors shown there are not followed.
- Sound: song 16, track 3, may hold one note two ticks longer every fourth time round in the original (a jump into left over memory); fast forward is
  2 ms a step by estimate; a song's start leaves out the time the console spent on sending its data.
- The side a spark's hit is heard from (`MIDDLE` in sprite/effect_spark.c): the original reads a byte left over on the stack, $7E:0144. The middle is
  a choice until the byte is seen on the console.
- Spell $0C (sprite/effect_chaser.c): the palette of the extra chasers for a start outside lines 32 to 127, and the distance of a chaser that only
  swings when the caster is neither the girl nor the sprite child. The original reads both from places never set for them.
- US messages "'s unconscious!" and "'s transformed!" when they are not the first in an open window: the original compares $7F:AA23 and $7F:AA14, which
  nothing writes. The port tells them while the actor still has an ailment, as they were meant.
- Arms boss (actor/arms_states.c and its like), where the original reads scratch or the stack: which arm folds first when the body is after the boy (the
  left one here); waiting arm orders after a flying spell (none here); map rows from the wrong layer after a strike at full length (not carried).
- Rooted boss: the colours put back when its ball's burst ends early on the boy (the boss's own here), and the second arm's wrong place, which the
  original reads out of program bytes by the buttons held (places on or near a map are kept, the rest are one of two far away).
- `tile_at` (actor/actor_walls.c): only enemy kind 4 on map $F4 could come to the rows where the ground is not known. Not proven that it never does.
- The paces worked out from cycle counts, to be measured against the console: `GLOBE_STEP_FRAMES` (34; by the count 219 of the 512 rows of the world
  would take 35) and the flat map's drawing (about 570 frames in all; engine/map_flat.c).
- The globe's new picture appears whole in the third frame of sending; the original shows it in thirds over three frames.
- The light ring's circle and the slanted ground's last line read memory the original never set; the port has 0 there.
