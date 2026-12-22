#!/bin/sh
# Puts the game in the desktop's menu, run from where this folder is now.
set -e
D=$(cd "$(dirname "$0")" && pwd)
A=${XDG_DATA_HOME:-$HOME/.local/share}/applications
mkdir -p "$A"
while IFS= read -r line; do
    case $line in
        Exec=*) printf 'Exec="%s/%s"\n' "$D" "@PROG@" ;;
        Icon=*) printf 'Icon=%s/icon.png\n' "$D" ;;
        *) printf '%s\n' "$line" ;;
    esac
done < "$D/@PROG@.desktop" > "$A/@PROG@.desktop"
echo "installed $A/@PROG@.desktop"
