# The native game: building

`native/som` is the game as C on [nativeshvc](https://github.com/jeff-strutb/nativeshvc), whose checkout is expected beside this one.
Run everything from the root of the repository. To play, use the [Builder](../../../builder/README.md) instead: it needs none of this.
**State: both versions convert, and build and start on macOS, Windows, Linux, iOS (Simulator) and Android (emulator). The US version has been
compared with the original in part; the Japanese one plays the same scripts and has not been compared.** What was compared and what is open is in [PLAN.md](PLAN.md),
"State of the testing".

## 1. The game's data, from your own cartridge

The data is copyrighted and never committed. `convert.py` compiles the converter (`native/som/tools/convert`, in C, the Builder's too), checks the ROM's SHA-1 and writes `native/som/assets/game.dat`, which the build puts
beside the program. It holds data only, turned into the form the game uses: no program code, no addresses of the console.

```bash
python3 native/som/tools/convert.py us
```

or, for the Japanese version:

```bash
python3 native/som/tools/convert.py jp
```

| Version | File in `references/` | SHA-1 |
|---|---|---|
| Secret of Mana (USA) | `Secret of Mana (USA).sfc` | `8133041a363e3cc68cedef40b49b6d20d03c505d` |
| Seiken Densetsu 2 (Japan) | `Seiken Densetsu 2 (Japan).sfc` | `b78a9a844d165345631cea1b5246c8fcbcdbc162` |

A ROM elsewhere is given as a second argument. The two versions write the same file, so convert again when you change over. The game
refuses data of the other version.

## 2. The game

The engine's own tool configures and builds each platform (`headless`, `macos`, `ios`, `android`, `windows`, `windows-vulkan`, `linux`):

```bash
../nativeshvc/tools/nshvc-build macos native/som
```

The result is in `native/som/build/<platform>`. The Japanese version needs its own folder and one option more:

```bash
cmake -S native/som -B native/som/build/macos-jp -G Ninja -DCMAKE_BUILD_TYPE=Release -DNSHVC_ROOT="$PWD/../nativeshvc" -DNSHVC_HOST=macos -DNSHVC_RENDER=metal -DSOM_JP=ON && cmake --build native/som/build/macos-jp
```

`native/checks` holds the tools that play one script on the port and on the original and take the same pictures of both; the commands are
in `play.h`. They are no part of the game. `native/checks/music.c` is a program of its own, which checks that no effect changes the music; how to build it
is at its top.

The game needs nativeshvc 6.28 or later, for running ahead ([RUNAHEAD.md](RUNAHEAD.md)), 6.28.1 for short taps ([TOUCH.md](TOUCH.md)), 6.29 for names typed on a phone's keyboard, 6.31 for the network ([NETWORK.md](NETWORK.md)) and 6.32 for the voices of the effects ([DEPARTURES.md](DEPARTURES.md)); for the network the build also
needs Python and `dwarfdump` or `llvm-dwarfdump`. It has no code of its own for any platform but the
names linkers give a section's ends (`src/system/kept.c`); hosts and renderers are the engine's.
