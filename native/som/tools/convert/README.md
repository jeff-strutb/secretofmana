# The converter

It turns the player's own ROM into `game.dat`. That file holds the typed tables of `src/data/tables.h` and the named sets of
`src/data/sets.inc` and nothing else: no banks, no addresses, no program. So every link inside the data has to become a native
one, and only the owner of a format knows where its links are. That is written down here, one file for each part: the walkers.

The Builder (`builder/`) has it inside and calls `som_convert()` (`som_convert.h`); `tools/convert.py` compiles the same
files into a command.

| File | What it is |
|---|---|
| `convert.c`, `convert.h` | what the walkers are written with; the layout of the file; the checks |
| `lists.h`, `../lists.py` | what the sources say the data is. `lists.py` reads `tables.h`, `sets.inc`, `video.h`, the `routines_*.inc` and `tables.csv`, `links.csv`, `routines.csv`, and writes `lists.c`, which is made for every build and never committed |
| `main.c` | the command; not part of the Builder |
| `art.c` | the third part of `game.dat`, for a "New Game +" and the tidied maps: reads the sections it needs of a patch, the text of the hack "Secret of Mana, Turbo", lays them over a copy of the American cartridge in memory, and writes down what they change of the converted data, in packs that the game puts in one by one |
| the others | the walkers |

The addresses of the cartridge live in `tools/` alone: in the three CSV files and the walkers.

## What a walker is

```c
/* enemies.c: the scripts of the enemies: SET_ENEMY_SCRIPTS and the tables that point into it. */
#include "convert.h"

/* Reads one script from `at` to its end. */
static void script(const Source *rom, Part *s, Place at) { ... }

void walk_enemies(const Source *rom)
{
    set_stretch(out_set("ENEMY_SCRIPTS", script), VER(0xC2D000, 0xC2D024), VER(0xC2FA00, 0xC2FA24));    /* invented numbers */
    link_table("kind_script", 0xC20000, "ENEMY_SCRIPTS", NO_GAPS);
}
```

It is declared in `convert.h`, stands in the list in `run_walkers()`, and runs once for a conversion. It does not depend on
other walkers having run: links are worked out after all of them. Anything that does not fit ends the conversion with
`stop()` and the place in it, never passed over. Memory comes from `keep()` and is let go at the end.

A `Place` is an address in the reference's form, `0xC84000`: bank and offset, `C0` to `FF`. The title program, which the
cartridge holds packed, is read at the addresses the reference gives it, `E08000` on. `NOWHERE` is a link that leads nowhere.

## Reading

| Call | Result |
|---|---|
| `converting_jp`, `VER(us, jp)` | the version, and the one of two values that is for it |
| `u8_at(rom, at)`, `u16_at`, `s16_at`, `u24_at` | a value, low byte first |
| `bytes_at(rom, at, count)` | bytes |
| `near_to(at, link)` | the address a 16-bit link means: `link` in the bank of `at` |
| `unpack(at)` | what the block packed at `at` unpacks to; a `Source` of its own reads it by its own places |

## `out_set(name, follow)`: a set

`name` is a line of `sets.inc`; one walker declares a set, and every set must be declared. What it holds:

| Call | Meaning |
|---|---|
| `set_stretch(s, first, end)` | the cartridge's bytes from `first` up to, not including, `end`. Several are put one behind the other |
| `set_add(s, data, count, at)` | bytes that do not lie in the cartridge like this: unpacked, joined, made. `at` gives them addresses, for links to them; `NOWHERE`: none |
| `set_item(s, number)` | from here on begins entry `number`, for sets that are read by number: the converter checks that all have one size |
| `add_link(s, to, "SET")`, `add_wide_link`, `add_routine` | the native forms of the next chapter without a place in the cartridge, for what is made |
| `set_known(s, at)` | whether `at` lies in the set |
| `set_start(s, at)` | someone starts reading at `at`, though no link says so |

**With `follow`** the set is made of what is really read. The converter calls `follow(rom, s, at)` once for each place in
the set that a link, a row of `links.csv` or `set_start` names, until there are no new ones. `follow` reads from `at` to
where the game would stop, and reports every byte on its way: as a link or another thing below, or with
`plain(s, at, count)`. Bytes no one reports are not written to `game.dat`, and the converter lists them; if the original does
read one, the walker is wrong. The same byte reported twice in the same way is harmless, in two ways an error.

**With `NULL`** all of the stretches is kept, and only what is reported is changed: pictures, texts without links,
tables in tables whose place the walker knows.

## What can be reported

`p` is a set or a table. `at` is the address of the bytes in the cartridge, `was` how many bytes they are there. The native form
may be longer or shorter; the places in the set are given out after everything is known, so never work out an offset yourself.

| Call | Native form | Read in the game with |
|---|---|---|
| `link_to(p, at, to, "SET", was)` | `u16le`, the offset of `to` in that set; `NOWHERE`: 0xFFFF | `data_at(SET_SET, link)` |
| `any_link(p, at, to, was)` | `DataLink`, 3 bytes: the converter finds the set | `data_linked(link)` |
| `wide_link(p, at, to, "SET", was)` | `DataWideLink`, 4 bytes, for sets over 64 KB | `data_wide(link)` |
| `routine_at(p, at, to, was)` | `u16le`, the number of the routine at `to`; `NOWHERE`: 0 | `data_routine_name(number)`, then the finder of `actor/routines.h` |
| `tile_place(p, at, "TILES_X", tile, was)` | `ScreenPlace` of a tile in a tile set of `video.h` | `video_send(place, ...)` |
| `put(p, at, data, count, was)` | bytes you have made: a boss's field as its number, a time in frames, a flag | as you define it |
| `drop(p, at, count)` | nothing: bytes the native game has no use for | |
| `plain(p, at, count)` | the bytes as they are | |

`to` is the address in the cartridge, whole: `near_to(at, u16_at(rom, at))` for a 16-bit link, `near_to(first, ...)` when the bank is
the program's and not the data's. A link may lead to any stretch of the set, also into the middle of an entry, but not
into the inside of something that was rewritten or left out; that is an error.

The game turns one form into one type, so a field has the same form in every entry: write `NOWHERE` for an empty one, not the
cartridge's 0. If 0 is a real place in the cartridge, that is your decision, by reading the routine that uses it.

**Routines.** `to` is the routine's address as the data has it (for a return address less one, add the one). The converter finds the
name in `tools/routines.csv` (`name,us,jp,us_bytes,jp_bytes,empty`: every routine of the reference with its place and size; two places
can have one name, where the native game has one function for both). It must stand in one of the `src/actor/routines_<part>.inc`, as `ROUTINE(name)`,
`TEST(name)` or `CHOICE(name)`; the numbers run through all three kinds, and the reader uses the finder of the kind its
field has. A routine that is empty in the reference gets 0, like none; `routines.csv` marks those. A routine that was merged
into another still has its line in the `.inc`, with the name the data means and a function of that name; or the owner gives its row of
`routines.csv` the name of the one that is left; or the walker writes what the difference was as plain data and names the one that is left.

**Tile sets** have the names of the enum of `src/video/video.h`, from which `lists.py` takes their numbers.

## `out_table(name, entry)`: a table

The tables of `tools/tables.csv` go in as they are, `count` entries of `type`, without any walker. Only for one that holds
links, routines or places, or is made, does its owner call `out_table(name, entry)`; one walker for each table. It has `table_count(t)`,
`table_at(t, i)` (the address of entry `i`), `table_end(t)`, and all the calls of the list above; only a made one has `table_add`;
what is not reported stays as it is.

- `us` and `jp` in `tables.csv` say where the table lies:

  | Form | Meaning |
  |---|---|
  | `C2CE21` | at this address in the cartridge |
  | `C7B480+0FCA` | in a packed block: the block begins at `C7B480`, the converter unpacks it, and the table is at byte `0FCA` (hexadecimal) of what comes out |
  | empty, with `made` as the type | nowhere as it is: its walker makes it |

  A work-RAM address never stands here: what the original unpacks to `7E5000` and reads at `7E5FCA` is byte `0FCA` of the block.
  The title program is a block too, but is read under the addresses the reference gives it, from `E08000` on.
- `table_at(t, i)` is right for every form, and `table_source(t)` is what the table's own bytes are read from, packed or not.
- A `made` table begins empty. Its walker calls `table_add(t, data, count)`, and `add_link(t, to, "SET")` and so on for
  fields that are links, one entry after the other. `count` is the number of entries the game sees; with the size of an entry
  from `out_table(name, 6)` the converter checks that all have come.
- `tables.csv` keeps the form in the cartridge: `u8,200` for a hundred structs of two bytes. `tables.h` has the native type:
  `const u16le *kind_script` with the set in the comment, `const DataLink *`, `const ScreenPlace *`, or your own struct. Give the size
  of a native entry when it is not that of the cartridge, else 0; the converter checks that the
  table comes out as a whole number of them. All structs of the data are made of `u8`, `s8`, `u16le`, `s16le`, `u24le` and
  the like, so they have no gaps and no alignment.
- A table that is a column of records (`enemy_level`, one entry, read with a step of 29 bytes) becomes one table of structs:
  the owner replaces its lines in `tables.csv` by one, with the true number of records, and its fields in `tables.h` by one,
  in the same place. **Every field of `DataTables` has a line in `tables.csv` or rows in `links.csv`, not both, and the other way
  round.** `lists.py` compares the names, whatever their order, and stops if one is missing.
- A table that nothing in the cartridge stands for (`battle_texts`, `shop_kinds`, the typed tables of the sound) has the line
  `name,made,count,,`, and its walker makes it.
- The address for JP is looked up, not taken over from US.

## `tools/links.csv`: places the code names by itself

Where a routine of the reference has a literal place in the data, `VER(0xE85C, 0xE880)`, the native code has an entry of a
table of links, and an enum for its entries:

```
table,index,entry,set,us,jp
phantom_scripts,0,PHANTOM_DIVE,ENEMY_SCRIPTS,C2E85C,C2E880
```

```c
enum { PHANTOM_DIVE, PHANTOM_RISE };                          /* your header */
const u16le *phantom_scripts;       /* [2] by PHANTOM_..., in SET_ENEMY_SCRIPTS */       /* tables.h */
data_at(SET_ENEMY_SCRIPTS, data.phantom_scripts[PHANTOM_DIVE])
```

- No walker and no line in `tables.csv` is needed. The field goes at the end of `DataTables`.
- `index` counts from 0 without gaps, in the order of the enum; `entry` is the enum's name, for the reader and for messages.
  All rows of a table have the same set.
- `us` and `jp` are six digits, the address in the cartridge. `-` for a version that does not have the entry: it becomes 0xFFFF.
- A place named here counts as a link: a set with `follow` is read from it on.
- Rows of one table stand together. Add yours at the end of the file, with one small edit.

## What the converter checks

It stops with the walker's name and the place in the cartridge when: a link leads to no set, or to a byte that was dropped or
is the inside of something rewritten; a 16-bit link goes into a set over 64 KB; a set or a table contains part of a routine of the
reference (`routines.csv`), so that no program gets into `game.dat`; two sets share bytes that neither has with `set_add`; a set of
`sets.inc` is not declared, or one is declared that is not there; a routine is in no `.inc`; the names of `tables.csv` and
`links.csv` are not those of `tables.h`; two reports contradict each other.

It lists, and goes on: bytes of a stretch that no `follow` has read, with their place and number, so that the owner can
say of each why the game does not read it.
