# Secret of Mana Builder

A native app for macOS, Windows and Linux that builds the native game (`native/som`) from the
player's own copy of it. It is for people who want to play, not to compile: nothing else has to be
installed. Nothing in it is game data.

1. What to build for:

   | The Builder on | builds for |
   |---|---|
   | macOS | the Mac (`.app`), the iPhone and iPad (`.ipa`), Android (`.apk`) |
   | Windows | Windows (a folder with the game in it), Android (`.apk`) |
   | Linux | Linux (a folder with the game in it), Android (`.apk`) |

2. The player's files, and the folder to build into. The Builder shows the MD5 it expects of each and
   the file's own, and builds only from files that match. A copier's header, 512 bytes before a
   ROM, is left out; a file in another's place and a zip are named as what they are. One that only
   adds to the game and does not match is left out of the build, and its line says so.
3. The build: the code ships inside the Builder, the data comes from the files.
4. The result, with what to do with it, or the reason the build stopped. A build that failed
   or was cancelled leaves nothing in the folder, and the earlier build as it was. An earlier build
   is replaced after a question, and only one this Builder made: anything else of that name is
   left alone.

| File | What it is for | MD5 |
|---|---|---|
| Secret of Mana (USA), ROM of 2 MB | needed: the game | `10a894199a9adc50ff88815fd9853e19` |
| Seiken Densetsu 2 (Japan), ROM of 2 MB | adds Japanese, which the pause menu switches to while playing, and the title's whole picture | `0836745a2275bad48e0f98a7925fe4a2` |
| `SoM Turbo.231108.zps`, from the hack "Secret of Mana, Turbo" | adds the hack's pictures to New Game +, and its tidied maps to both games | `8d3dad29e4c01e04132e403af203bc4a` |

The finished game needs none of them, nor the Builder. There is one game with both languages, no build for each.

## Saved games

| The game on | keeps them, and its settings, in |
|---|---|
| macOS | `secret-of-mana-save`, beside the app |
| Windows, Linux | `save`, in the game's own folder |
| a phone or tablet | the app's own storage |

On Windows and Linux that is inside what a rebuild replaces, so the Builder moves `save` from the
earlier build into the new one. The earlier build is set aside whole until the new one is in its
place, and comes back with its saved games if that fails; what an interrupted build left set aside is
put back by the next one.

Builders before 1.1 made a game of its own from the Japanese ROM. Its saved games are its own too, in
`seiken-densetsu-2-save` on a Mac, and the one game does not read them.

The pause menu's quick save (`quick.sav`) moves with them, but only the version of the game that made it can load it
([PAUSE.md](../docs/som/native/PAUSE.md)).

## What each needs

| | |
|---|---|
| The Builder, and the game it builds for the computer it runs on | macOS 12 or later, Apple silicon or Intel; 64-bit Windows 10 or later, Direct3D 12; x86-64 Linux with glibc 2.31 or later, a Vulkan driver, and GTK 3 for the Builder |
| iPhone and iPad | iOS and iPadOS 15 or later |
| Android | 8 or later, 64-bit ARM and Vulkan |

### iPhone and iPad: signing

Where the Mac has a code-signing certificate and an unexpired provisioning profile made for
it, either for any app or for this one, the `.ipa` is signed with them, ready to install from
Xcode's Devices and Simulators or with Apple Configurator (`src/mac/ios_sign.sh`). Where it has not, the
Builder says so in red, and the `.ipa` is unsigned, for a tool such as AltStore or Sideloadly to
sign.

### Android: signing

Android installs only what is signed, and a newer build over an older one only when both have
the same key. So the first Android build makes a key of the player's own and every later one uses it:

| | |
|---|---|
| macOS | `~/Library/Application Support/Secret of Mana Builder/android-signing-key.pem` |
| Windows | `%APPDATA%\Secret of Mana Builder\android-signing-key.pem` |
| Linux | `~/.local/share/secret-of-mana-builder/android-signing-key.pem` |

The result page names the file and asks the player to keep it: with another key the game has to be
removed from the phone before a newer build goes on, and its saves go with it. A key that
cannot be read is an error, never replaced. `RB_ANDROID_KEY=FILE` names another place for it.

No Android tools are needed. The Builder ships the game's package without a signature, puts the
data into it and signs it itself (`src/core/apk.c`: APK Signature Scheme v2, ECDSA over P-256
with SHA-256, `src/core/sign.c`).

## How the data gets in

The game reads its data from one file, `game.dat`: in a Mac or iPhone app's resources, beside the program
on Windows and Linux, in an Android package's assets. It is the same file for every system. The converter that makes it
(`../native/som/tools/convert`) is C and part of the Builder, so nothing is run and nothing but the
result is written. It has a part for each file the player provided, one behind the other. `build.sh`
converts all three files itself and gives the Builder the MD5 of each part: the Builder uses no data
that differs.

## Layout

| Path | What |
|---|---|
| `src/core/` | portable C: the checks and the build (`build.c`), the Android package and its signature (`apk.c`, `sign.c`), MD5, files and programs on each system (`util.c`), the build without a window (`cli.c`), what the pages say (`text.c`) |
| `src/mac/` | the AppKit front end, `ios_sign.sh`, and the Info.plist of the Builder, of the Mac game and of the iPhone's |
| `src/win/` | the Win32 front end, its manifest and resources |
| `src/linux/` | the GTK 3 front end |
| `android/`, `linux/` | what the game's package has on each: manifest and icon; menu entry, its installer, and the toolchain the game is cross-built with |
| `README.game.txt` | the README in the Windows and the Linux game's folder |
| `build.sh` | builds the three Builders into `build/builder/dist/` |
| `release.sh` | builds and publishes them as a GitHub release |
| `check_payload.py` | proves that what is shipped has none of the cartridges' data |
| `VERSION` | the version, MAJOR.MINOR: the game's too. It never goes down, or Android refuses the newer build |

The icon is the game's, `../native/som/icon/icon.png`.

## Building it

```sh
builder/build.sh                 # SecretOfManaBuilder-VERSION-{macOS,Windows}.zip and -Linux-x86_64.AppImage
builder/build.sh linux           # one of them (macos, windows, linux)
builder/release.sh --dry-run     # the files and the release's notes, nothing published
builder/release.sh               # tag vVERSION at HEAD, which is pushed already, and publish
```

It runs on a Mac and builds the rest from there; `build.sh` lists what it needs, both ROMs and the
patch in `references/` among it. Everything is built from the last commit of this repository and of nativeshvc,
laid out in `build/builder`: changes that are not committed are not in it. `REV=` and `NSHVC_REV=`
name other commits.

## Without a window

```sh
"Secret of Mana Builder.app/Contents/MacOS/SecretOfManaBuilder" --cli --target android --rom FILE [--rom FILE...] --dest DIR
```

The same on every system. `--rom` names each of the player's files, in any order: the Builder tells
which is which. `--target` is one of
`mac`, `ios`, `windows`, `linux` and `android` that the system builds for, itself when none is
named. Without `--cli` the same arguments fill in the pages, and on Windows and Linux `--build`
starts the build. `RB_SNAPSHOT=DIR` walks through the pages and writes a picture of each to DIR: on the
Mac and Linux nothing is shown on the screen.
