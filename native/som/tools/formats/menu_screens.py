"""The letters of the staff roll: SET_STAFF_ROLL_LETTERS."""

LETTERS = 0xC7C1C0              # packed, at the same place in both versions
LETTERS_BYTES = 64 * 16         # tiles of 4 colours


def walk(rom, out):
    letters = rom.unpack(LETTERS)
    if len(letters) != LETTERS_BYTES:
        raise ValueError('%06X: the letters of the staff roll have %X bytes' % (LETTERS, len(letters)))
    out.set('STAFF_ROLL_LETTERS').add(letters)
