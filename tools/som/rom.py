"""rom.py: the two reference ROMs, pinned by SHA-1, and HiROM addressing."""
import hashlib, os

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
BUILD = os.path.join(ROOT, 'build', 'som')
VERSIONS = {
    'us': ('Secret of Mana (USA).sfc', '8133041a363e3cc68cedef40b49b6d20d03c505d'),
    'jp': ('Seiken Densetsu 2 (Japan).sfc', 'b78a9a844d165345631cea1b5246c8fcbcdbc162'),
}
SIZE = 0x200000


def path(ver):
    return os.path.join(ROOT, 'references', VERSIONS[ver][0])


def load(ver):
    d = open(path(ver), 'rb').read()
    if hashlib.sha1(d).hexdigest() != VERSIONS[ver][1]:
        raise SystemExit('rom.py: %s is not the pinned dump' % path(ver))
    return d


# The title program: packed at C7:7C00, unpacked to $7E:8000 and run there. Its
# code is mapped as if it were ROM, in a bank of its own after the cartridge's
# last: $E0:8000 on.
TITLE_ROM, TITLE_BANK = 0x077C00, 0x200000


def image(ver):
    """The ROM with the unpacked title program laid after it."""
    import lz
    d = load(ver)
    c = lz.unpack(d, TITLE_ROM)
    return d + bytes(0x8000) + c + bytes(0x8000 - len(c))


def off(addr):
    """Offset in image() of a CPU address (HiROM, 2 MB), or None."""
    b, a = addr >> 16, addr & 0xFFFF
    if b in (0x7E, 0xE0) and 0x8000 <= a < 0xD6E0:
        return TITLE_BANK | a
    if 0xC0 <= b <= 0xDF:
        return ((b - 0xC0) << 16) | a
    if (b < 0x20 or 0x80 <= b < 0xA0) and a >= 0x8000:
        return ((b & 0x3F) << 16) | a
    return None


def addr(o):
    return 0xC00000 + o


def run(o):
    """The CPU address code at o runs at: the upper halves of banks $C0 to $C2
    are only ever called through their mirrors in banks $00 to $02, but for the
    bosses' code up to $C2A000, which goes on from the lower half. The title
    program runs in bank $7E."""
    b, a = o >> 16, o & 0xFFFF
    mirror = b < 3 and a >= 0x8000 and not (b == 2 and a < 0xA000)
    return (0x7E if b == 0x20 else b if mirror else 0xC0 + b) << 16 | a


def bank(o):
    return run(o) >> 16
