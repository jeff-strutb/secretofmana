#!/usr/bin/env python3
"""check_payload.py: prove that what the Builder ships carries none of the cartridges' data.

The game is built without its data: the code is ours, and the data is converted from the player's files when
a game is built. This takes both ROMs and what the converter makes of them (game.dat) in windows of 32 bytes,
keeps those with enough different bytes to mean something, and fails if one is found in any file of
the payload. A window that is all text is passed over.

    check_payload.py --data FILE... --in DIR...
                every file below each DIR; those inside an .apk are read as well
"""
import os
import sys
import zipfile

WIN = 32
STEP = 64


def is_text(w):
    return all(32 <= b < 127 or b in (0, 9, 10, 13) for b in w)


def files(top):
    for d, _, names in os.walk(top):
        for n in names:
            p = os.path.join(d, n)
            if os.path.islink(p):
                continue
            with open(p, "rb") as f:
                yield os.path.relpath(p, top), f.read()
            if n.endswith(".apk"):
                with zipfile.ZipFile(p) as z:
                    for i in z.namelist():
                        yield os.path.relpath(p, top) + "!" + i, z.read(i)


def main():
    a = sys.argv[1:]
    if a[:1] != ["--data"] or "--in" not in a:
        sys.exit(__doc__)
    data, tops = a[1:a.index("--in")], a[a.index("--in") + 1:]
    if not data or not tops:
        sys.exit(__doc__)
    look = {}
    for path in data:
        with open(path, "rb") as f:
            d = f.read()
        for o in range(0, len(d) - WIN + 1, STEP):
            w = d[o:o + WIN]
            if len(set(w)) >= 12 and not is_text(w):
                look.setdefault(w, "%s+0x%X" % (os.path.basename(path), o))
    heads = {w[:8] for w in look}               # (most places are done with after 8 bytes)
    bad = n = size = 0
    seen = {}
    for top in tops:
        for name, body in files(top):
            n += 1
            size += len(body)
            if os.path.basename(name) == "game.dat":
                print("%s is a game's data" % name)
                bad += 1
                continue
            hits = seen.get(body)               # (the same file goes into several builders)
            if hits is None:
                hits = 0
                for o in range(len(body) - WIN + 1):
                    if body[o:o + 8] in heads and body[o:o + WIN] in look:
                        hits += 1
                        if hits <= 5:
                            print("%s+0x%X: %s" % (name, o, look[body[o:o + WIN]]))
                seen[body] = hits
            bad += hits
    if not n:
        sys.exit("check_payload: no files in %s" % " ".join(tops))
    if bad:
        sys.exit("check_payload: the cartridges' data is in the payload")
    print("check_payload: clean (%d files, %.1f MB, against %d windows of the ROMs and their data)" % (n, size / 1e6, len(look)))


if __name__ == "__main__":
    main()
