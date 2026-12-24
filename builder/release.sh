#!/bin/sh
# builder/release.sh: build Secret of Mana Builder for macOS, Windows and Linux and publish the
# three on the repository's GitHub Releases page as vVERSION (builder/VERSION).
#
# The release is tagged at HEAD as it is when this starts, which must already be on GitHub.
# Run again at the same version it replaces the files of that release.
#
# Usage: builder/release.sh [--dry-run]     (the files and the notes, nothing published)
set -eu
cd "$(dirname "$0")/.."
DRY=0
[ "${1:-}" != --dry-run ] || DRY=1
VERSION=$(cat builder/VERSION)
TAG=v$VERSION
D=build/builder/dist/SecretOfManaBuilder-$VERSION
REPO=https://github.com/jeff-strutb/secretofmana

if [ -n "$(git status --porcelain -- builder)" ]; then
    echo "release: builder/ has uncommitted changes; commit them first" >&2
    exit 1
fi
git fetch -q origin
REV=$(git rev-parse HEAD)               # the commit checked here is the one built and tagged, whatever lands meanwhile
if [ $DRY = 0 ] && ! git merge-base --is-ancestor "$REV" origin/main; then
    echo "release: HEAD is not on origin/main; push it first" >&2
    exit 1
fi
REV=$REV VERSION=$VERSION builder/build.sh

NOTES=build/builder/notes.md
cat > $NOTES <<EOF
Secret of Mana Builder makes a native build of Secret of Mana (Super NES, 1993) from your own copy of it.

The game fills a window or a screen of 8:7 or wider, is played with keys, controllers or by touch, by up to three, and has a pause menu with a quick save, where every player's keys and buttons can be changed.

### New since 1.0
- **Blocking by touch in New Game +**: a shield over the weapon is held to block. The thumb can slide to it from the weapon, so that you charge while you block.
- **The title in high resolution**: a painting of its scene fills the window. The Japanese ROM is no longer needed for the whole title; it adds Japanese.
- **The first menu has more room**: its choices stand two by two in wide windows, and a line below says what each is.
- **8:7 is the narrowest picture**: a narrower window shows it between bars, and phones and tablets are held on their side.

### What the game has
- **Native, with no emulation**: menus at their full width, no loading, no sprite limit, and the picture fills a window or screen of 8:7 or wider. Phones and tablets are held on their side.
- **English and Japanese in one game.** Give the Builder the Japanese ROM as well, and the pause menu switches the language at any time.
- **New Game +**, beside the game as it was: one curated game with changes to combat, magic, items, balance, comforts, pictures and flight, many of them inspired by the hack [Secret of Mana, Turbo](${REPO}/blob/$REV/README.md#credits), by keys, controller or touch.
- **Play together over the local network**, two or three machines, each with its own picture: Host in the pause menu, once the party has a second member, and Join Game on the first menu. All need the same version of the game; the systems can differ ([how it works](${REPO}/blob/$REV/docs/som/native/NETWORK.md)).
- **Maps go on past their edges** in wide windows, made of their own ground, woods and rivers.
- **Sound effects do not cut into the music**: every effect has voices of its own.
- **Bugs of the original put right**, in both games ([the list](${REPO}/blob/$REV/docs/som/native/DEPARTURES.md)).
- **Touch controls made for touch**, on a phone or tablet. On a map there are a stick, your weapon, a dash and your companions' faces; you tap the people you talk to. Rings, files, letters, gauges and answers are tapped or dragged themselves.
- **A quick save**, in the pause menu: one save you can make anywhere but on the title, even in a fight or in the middle of a talk. Only the version of the game that made it can load it, so save in the game itself before you change to a newer version.
- **Names can be typed**, on the computer's keyboard or the phone's.

If you have a build from an earlier Builder, build again into the same place. Your saved games stay; on Android, for as long as the Builder still has the key it made. The Japanese game of an earlier Builder was a game of its own: this one does not replace it, and does not read its saves.

| The Builder on | builds for |
|---|---|
| macOS | the Mac, the iPhone and iPad, Android |
| Windows | Windows, Android |
| Linux | Linux, Android |

The game's data is copyrighted, so the Builder does not include it: you provide a ROM of your cartridge, the Builder checks it by MD5, converts the data the game needs from it, and makes a game that runs on its own. Nothing you provide is needed once the build is done. The game is written in C from the decompilation and compiled natively, with no emulation: [what is better than on the console, and what is not done yet](${REPO}#the-native-game-secret-of-mana-remastered).

### Download
- **macOS** (12 or later, Apple silicon and Intel): \`SecretOfManaBuilder-$VERSION-macOS.zip\`. Unzip and open Secret of Mana Builder. It is not notarized: if macOS refuses to open it, allow it in System Settings, Privacy & Security.
- **Windows** (10 or later, 64-bit): \`SecretOfManaBuilder-$VERSION-Windows.zip\`. Unzip all of it and run \`SecretOfManaBuilder.exe\` from the unzipped folder (the \`game\` folder beside it holds the game's code). It is not signed: if SmartScreen stops it, choose More info, then Run anyway.
- **Linux** (x86-64, glibc 2.31 or later, GTK 3; the game needs a Vulkan driver): \`SecretOfManaBuilder-$VERSION-Linux-x86_64.AppImage\`. Make it executable (\`chmod +x\`) and run it. On a Steam Deck, do this in Desktop Mode. If your system has no FUSE, run it with \`--appimage-extract-and-run\`.

### What it needs
| File | | MD5 |
|---|---|---|
| Secret of Mana (USA), ROM of 2 MB | needed | \`10a894199a9adc50ff88815fd9853e19\` |
| Seiken Densetsu 2 (Japan), ROM of 2 MB | adds Japanese | \`0836745a2275bad48e0f98a7925fe4a2\` |

A ROM with a copier's header (512 bytes more) is taken as well.

### Your saved games
On a computer they are beside the game: on a Mac in the folder \`secret-of-mana-save\` next to the app, on Windows and Linux in \`save\` in the game's folder. Building again into the same place keeps them.

### Installing on a phone or tablet
- **iPhone and iPad** (iOS 15 or later): where your Mac has Xcode signing, the .ipa is signed with it, ready to install from Xcode (Devices and Simulators) or Apple Configurator. Otherwise it is unsigned, for you to sign and install with a tool such as AltStore or Sideloadly.
- **Android** (8 or later, 64-bit ARM and Vulkan): copy the .apk to the phone or tablet and open it there. It is signed with a key of your own that the Builder makes and keeps; the last page says where. Keep that file: a newer build installs over this one, and your saves stay, only with the same key.

Source: [builder/](${REPO}/tree/$REV/builder), [native/som/](${REPO}/tree/$REV/native/som).
EOF
if [ $DRY = 1 ]; then
    cat $NOTES
    ls -l "$D"-*
    exit 0
fi
set -- "$D-macOS.zip" "$D-Windows.zip" "$D-Linux-x86_64.AppImage"
if gh release view "$TAG" >/dev/null 2>&1; then
    # the same version again: its tag moves to the source these files are from
    git tag -f "$TAG" "$REV" >/dev/null
    git push -q -f origin "refs/tags/$TAG"
    gh release upload "$TAG" "$@" --clobber
    gh release edit "$TAG" --notes-file $NOTES
else
    gh release create "$TAG" "$@" --target "$REV" --title "Secret of Mana Builder $VERSION" --notes-file $NOTES
fi
gh release view "$TAG" --json url -q .url
