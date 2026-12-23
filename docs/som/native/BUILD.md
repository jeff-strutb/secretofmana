# The native game: building

`native/som` is the game as C on [nativeshvc](https://github.com/jeff-strutb/nativeshvc), whose checkout is expected beside this one.
Run everything from the root of the repository. To play, use the [Builder](../../../builder/README.md) instead: it needs none of this.
**State: one build has both languages. The Builder makes it for macOS, Windows, Linux, iOS and Android; the first three play the same recorded keys with the same sound
and picture, the two for phones were built and not started since.
The game in English has been compared with the original in part; in Japanese its title, prologue and menus have.** What was compared and what is open is in [PLAN.md](PLAN.md),
"State of the testing".

## 1. The game's data, from your own cartridge

The data is copyrighted and never committed. `convert.py` compiles the converter (`native/som/tools/convert`, in C, the Builder's too), checks the ROM's SHA-1 and writes `native/som/assets/game.dat`, which the build puts
beside the program. It holds data only, turned into the form the game uses: no program code, no addresses of the console.

```bash
python3 native/som/tools/convert.py
```

The American cartridge is needed; the Japanese one adds the game's Japanese texts, letters and screens and the title's whole picture. Without it
the game is the same in English alone, and the pause menu offers no language.

| Version | File in `references/` | SHA-1 |
|---|---|---|
| Secret of Mana (USA) | `Secret of Mana (USA).sfc` | `8133041a363e3cc68cedef40b49b6d20d03c505d` |
| Seiken Densetsu 2 (Japan) | `Seiken Densetsu 2 (Japan).sfc` | `b78a9a844d165345631cea1b5246c8fcbcdbc162` |
| the patch of "Secret of Mana, Turbo", build 231108 | `SoM Turbo.231108.zps` | `1399e1250c0011c974fe546fc03fa3ce6d870326` |

The patch adds the hack's pictures for a "New Game +" ([PLUS.md](PLUS.md)) and its tidied maps, which are in both games. Without it those are
the cartridge's; everything else of a "New Game +" is there.

Files elsewhere are given as arguments, in this order. `game.dat` is the American cartridge's data with what the others add behind it.

What the Japanese data is used for says `src/data/languages.inc`; the rules, maps, events and enemies are the American version's in both languages. What is said in
an event is in `src/data/event_texts.inc`: which passage of the Japanese event stands for which of the American one. It is made by
`tools/event_texts.py US.dat JP.dat` from the two converted files, and needs that only when the converter gives the events another form.

## 2. The game

The engine's own tool configures and builds each platform (`headless`, `macos`, `ios`, `android`, `windows`, `windows-vulkan`, `linux`):

```bash
../nativeshvc/tools/nshvc-build macos native/som
```

The result is in `native/som/build/<platform>`.

`native/checks` holds the tools that play one script on the port and on the original and take the same pictures of both; the commands are
in `play.h`. They are no part of the game. `native/checks/music.c` is a program of its own, which checks that no effect changes the music; how to build it
is at its top.

The game needs nativeshvc 6.28 or later, for running ahead ([RUNAHEAD.md](RUNAHEAD.md)), 6.28.1 for short taps ([TOUCH.md](TOUCH.md)), 6.29 for names typed on a phone's keyboard, 6.31 for the network ([NETWORK.md](NETWORK.md)) and 6.32 for the voices of the effects ([DEPARTURES.md](DEPARTURES.md)); for the network the build also
needs Python and `dwarfdump` or `llvm-dwarfdump`. It has no code of its own for any platform but the
names linkers give a section's ends (`src/system/kept.c`); hosts and renderers are the engine's.
