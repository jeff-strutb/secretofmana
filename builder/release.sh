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
Secret of Mana Builder makes a native build of the game from your own copy of it, in either version:

- **Secret of Mana** (Super NES, 1993, USA, in English)
- **Seiken Densetsu 2** (Super Famicom, 1993, Japan, in Japanese)

The game fills a window or a screen of any shape, is played with keys, controllers or by touch, by up to three, and has a pause menu with a quick save, where every player's keys and buttons can be changed.

### New since 0.9
- **Touch controls made for touch.** The console's buttons are gone from the screen. On a map there are a stick, your weapon, a dash and your companions' faces; you tap the people you talk to. Rings, files, letters, gauges and answers are tapped or dragged themselves.
- **Quick save**, in the pause menu: one save you can make anywhere but on the title, even in a fight or in the middle of a talk. Only the version of the game that made it can load it, so save in the game itself before you change to a newer version.
- **Names can be typed**, on the computer's keyboard or the phone's.
- **Flights are smooth on a phone.** The opening flight could fall to 2 pictures a second on an iPhone.
- The numbers on the Japanese status screen are where they belong.

To change over from 0.9, build again into the same place. Your saved games stay; on Android, for as long as the Builder still has the key it made.

| The Builder on | builds for |
|---|---|
| macOS | the Mac, the iPhone and iPad, Android |
| Windows | Windows, Android |
| Linux | Linux, Android |

The game's data is copyrighted, so the Builder does not include it: you provide a ROM of your cartridge, the Builder checks it by MD5, converts the data the game needs from it, and makes a game that runs on its own. The ROM is not needed once the build is done. The game is written in C from the decompilation and compiled natively, with no emulation: [what is better than on the console, and what is not done yet](${REPO}#the-native-game-secret-of-mana-remastered).

### Download
- **macOS** (12 or later, Apple silicon and Intel): \`SecretOfManaBuilder-$VERSION-macOS.zip\`. Unzip and open Secret of Mana Builder. It is not notarized: if macOS refuses to open it, allow it in System Settings, Privacy & Security.
- **Windows** (10 or later, 64-bit): \`SecretOfManaBuilder-$VERSION-Windows.zip\`. Unzip all of it and run \`SecretOfManaBuilder.exe\` from the unzipped folder (the \`games\` folder beside it holds the game's code). It is not signed: if SmartScreen stops it, choose More info, then Run anyway.
- **Linux** (x86-64, glibc 2.31 or later, GTK 3; the game needs a Vulkan driver): \`SecretOfManaBuilder-$VERSION-Linux-x86_64.AppImage\`. Make it executable (\`chmod +x\`) and run it. On a Steam Deck, do this in Desktop Mode. If your system has no FUSE, run it with \`--appimage-extract-and-run\`.

### What it needs
| Game | Your ROM | MD5 |
|---|---|---|
| Secret of Mana | Secret of Mana (USA), 2 MB | \`10a894199a9adc50ff88815fd9853e19\` |
| Seiken Densetsu 2 | Seiken Densetsu 2 (Japan), 2 MB | \`0836745a2275bad48e0f98a7925fe4a2\` |

A ROM with a copier's header (512 bytes more) is taken as well.

### Your saved games
On a computer they are beside the game: on a Mac in the folder \`secret-of-mana-save\` or \`seiken-densetsu-2-save\` next to the app, on Windows and Linux in \`save\` in the game's folder. Building again into the same place keeps them.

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
