#!/bin/sh
# Check the ROMs, stage the assembler inside the repo and generate what the
# build needs. Nothing is installed on the host.
#
#   ./setup.sh                 everything, in order
#   ./setup.sh roms            one step (roms, asar, hooks, generate)
#
# The assembler's source lands in build/toolchains/src/asar at a pinned
# commit; the binary is build/som/asar. Bumping the pin means rebuilding both
# images byte exact, so it changes deliberately and nowhere else.
set -eu
top="$(cd "$(dirname "$0")" && pwd)"
jobs="$(sysctl -n hw.ncpu 2>/dev/null || nproc)"
asar="$top/build/som/asar"
src="$top/build/toolchains/src/asar"

ASAR_URL=https://github.com/RPGHacker/asar
ASAR_PIN=6a6dbdaed8cb773e583052ce4f66375bd896c3a1      # v1.91
ASAR_VERSION="Asar 1.91"

US_ROM="Secret of Mana (USA).sfc"
US_SHA1=8133041a363e3cc68cedef40b49b6d20d03c505d
JP_ROM="Seiken Densetsu 2 (Japan).sfc"
JP_SHA1=b78a9a844d165345631cea1b5246c8fcbcdbc162

sha1() {
    if command -v shasum >/dev/null 2>&1; then shasum "$1"; else sha1sum "$1"; fi | cut -c1-40
}

check_rom() { # name sha1
    f="$top/references/$1"
    if [ ! -f "$f" ]; then
        echo "missing: references/$1 (SHA-1 $2)" >&2
        return 1
    fi
    got="$(sha1 "$f")"
    if [ "$got" != "$2" ]; then
        echo "wrong dump: references/$1" >&2
        echo "  SHA-1 $got, expected $2" >&2
        return 1
    fi
    echo "ok: $1"
}

roms() {
    bad=0
    check_rom "$US_ROM" "$US_SHA1" || bad=1
    check_rom "$JP_ROM" "$JP_SHA1" || bad=1
    return $bad
}

asar_ok() {
    [ -x "$asar" ] && "$asar" --version 2>/dev/null | head -1 | grep -q "^$ASAR_VERSION,"
}

build_asar() {
    if asar_ok; then
        echo "ok: $ASAR_VERSION (already built)"
        return 0
    fi
    mkdir -p "$src" "$top/build/som"
    [ -d "$src/.git" ] || git init -q "$src"
    if [ "$(git -C "$src" rev-parse -q --verify HEAD 2>/dev/null || true)" != "$ASAR_PIN" ]; then
        git -C "$src" fetch -q --depth 1 "$ASAR_URL" "$ASAR_PIN"
        git -C "$src" checkout -q --force "$ASAR_PIN"
    fi
    a="$src/src/asar"
    if command -v cmake >/dev/null 2>&1; then
        b="$top/build/toolchains/asar"
        cmake -S "$a" -B "$b" -DCMAKE_BUILD_TYPE=Release -DASAR_GEN_LIB=OFF -DASAR_GEN_DLL=OFF >/dev/null
        cmake --build "$b" -j "$jobs" >/dev/null
        cp "$(find "$b" -type f -name asar -perm -u+x | head -1)" "$asar.new"
    else
        # No cmake on the host: the standalone target's sources and definitions
        # from asar's CMakeLists (UNIX: "linux", stricmp=strcasecmp; its own
        # directory on the include path), compiled directly.
        c++ -O2 -std=c++11 -Dlinux -Dstricmp=strcasecmp -I "$a" -w -o "$asar.new" \
            "$a/interface-cli.cpp" "$a/addr2line.cpp" "$a/arch-65816.cpp" "$a/arch-spc700.cpp" \
            "$a/arch-superfx.cpp" "$a/assembleblock.cpp" "$a/crc32.cpp" "$a/libcon.cpp" \
            "$a/libsmw.cpp" "$a/libstr.cpp" "$a/macro.cpp" "$a/main.cpp" "$a/asar_math.cpp" \
            "$a/virtualfile.cpp" "$a/warnings.cpp" "$a/errors.cpp" "$a/platform/file-helpers.cpp" \
            "$a/platform/linux/file-helpers-linux.cpp"
    fi
    mv "$asar.new" "$asar"
    asar_ok || { echo "asar: the build is not $ASAR_VERSION" >&2; return 1; }
    echo "ok: $ASAR_VERSION"
}

hooks() {
    python3 "$top/tools/common/install_hooks.py"
}

generate() {
    mkdir -p "$top/build/som"
    for t in versions analysis gen; do      # each reads what the one before wrote
        echo "== tools/som/$t.py"
        python3 "$top/tools/som/$t.py"
    done
}

[ $# -gt 0 ] || set -- roms asar hooks generate
for c in "$@"; do
    case "$c" in
        roms) roms ;;
        asar) build_asar ;;
        hooks) hooks ;;
        generate) generate ;;
        *) echo "unknown step: $c" >&2; exit 2 ;;
    esac
done
