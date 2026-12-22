"""Spells and items: their records, the scripts of their pictures (SPELL_SCRIPTS), and the pictures of the scripts' steps
(SPELL_FRAMES, CASTING_FRAMES). All of it lies at the same places in both versions."""

SPELL_SIZE, ITEM_SIZE, LOOK_SIZE = 64, 16, 8
SPELL_LOOKS = 6
SPELL_CHAIN, LAST_FLIGHT = 5, 4                 # kinds of flight: 1 to 4 have shots
SCRIPTS, SCRIPTS_END = 0xD185C6, 0xD19766
SPELL_FRAMES, SPELL_FRAMES_END = 0xD36680, 0xD3E906
CASTING_FRAMES, CASTING_FRAMES_END = 0xD0C0E6, 0xD0C800
ORDER, ELSEWHERE, SOUND, END = 0x80, 0xF1, 0xF9, 0xFF
NO_PICTURE = 0xFF


def walk(rom, out):
    scripts = out.set('SPELL_SCRIPTS', follow=script)
    scripts.stretch(SCRIPTS, SCRIPTS_END)

    spells = out.table('spells', entry=66)
    items = out.table('item_effects', entry=8)
    looks = out.table('casting_looks', entry=5)
    shown, chains, cast = Lists(rom), set(), Lists(rom)

    for number, at in enumerate(entries(spells, SPELL_SIZE)):
        spell(rom, spells, at)
        casting = looks.at(4 * spirit(number))
        cast.use(rom.near(casting, rom.u16(casting + 2)), rom.near(SCRIPTS, rom.u16(at)))
        for k in range(SPELL_LOOKS):
            look = at + 8 + LOOK_SIZE * k
            kind = rom.u8(look + 1)
            frames = rom.near(SPELL_FRAMES, rom.u16(look + 2))
            pictures = shown.use(frames, rom.near(SCRIPTS, rom.u16(look + 6)))
            if kind == SPELL_CHAIN:
                chains.update(pictures)
            if 1 <= kind <= LAST_FLIGHT:
                shown.use(frames, rom.near(SCRIPTS, rom.u16(look + 4)))
    for at in entries(items, ITEM_SIZE):
        item(rom, items, at)
        shown.use(rom.near(SPELL_FRAMES, rom.u16(at + 10)), rom.near(SCRIPTS, rom.u16(at + 12)))
    for at in entries(looks, 4):
        casting_look(rom, looks, at)

    frame_set(out, 'SPELL_FRAMES', SPELL_FRAMES, SPELL_FRAMES_END, shown, chains)
    frame_set(out, 'CASTING_FRAMES', CASTING_FRAMES, CASTING_FRAMES_END, cast, set())
    wall_orders(rom, out.table('wall_target_orders', entry=4))


def entries(table, size):
    """The place of each record; `count` counts bytes."""
    if table.count % size:
        raise ValueError('%06X: %d bytes are no whole number of records of %d' % (table.at(0), table.count, size))
    return range(table.at(0), table.at(0) + table.count, size)


def spirit(number):
    """Six spells for each spirit, but the last two have three each."""
    return number // 6 if number < 36 else 6 + (number - 36) // 3


# ---- the records ----

def picture(rom, table, at):
    """A word: the first tile in 11 bits, and one bit for the tiles that all gathering of power has."""
    word = rom.u16(at)
    if word & 0xF000:
        raise ValueError('%06X: picture %04X has more bits than are known' % (at, word))
    table.put(at, bytes((word & 0xFF, word >> 8 & 7, word >> 11 & 1)), 2)


def spell(rom, table, at):
    table.link(at, rom.near(SCRIPTS, rom.u16(at)), 'SPELL_SCRIPTS')
    for k in range(3):
        picture(rom, table, at + 2 + 2 * k)
    for k in range(SPELL_LOOKS):
        look = at + 8 + LOOK_SIZE * k
        flies = 1 <= rom.u8(look + 1) <= LAST_FLIGHT
        table.plain(look, 2)
        table.link(look + 2, rom.near(SPELL_FRAMES, rom.u16(look + 2)), 'SPELL_FRAMES')
        table.link(look + 4, rom.near(SCRIPTS, rom.u16(look + 4)) if flies else None, 'SPELL_SCRIPTS')
        table.link(look + 6, rom.near(SCRIPTS, rom.u16(look + 6)), 'SPELL_SCRIPTS')
    table.plain(at + 0x38, 1)
    table.drop(at + 0x39, 1)                    # 0 in all, and nothing reads it
    table.plain(at + 0x3A, 6)


def item(rom, table, at):
    """The first seven bytes belong to the menu: what the item does (item_points and others)."""
    table.drop(at, 7)
    table.plain(at + 7, 1)
    picture(rom, table, at + 8)
    table.link(at + 10, rom.near(SPELL_FRAMES, rom.u16(at + 10)), 'SPELL_FRAMES')
    table.link(at + 12, rom.near(SCRIPTS, rom.u16(at + 12)), 'SPELL_SCRIPTS')
    table.drop(at + 14, 2)


def casting_look(rom, table, at):
    """The first byte has two rows of colours, one in each digit, of the last sixteen rows."""
    rows = rom.u8(at)
    table.put(at, bytes((0xF0 | rows & 0x0F, 0xF0 | rows >> 4)), 1)
    table.plain(at + 1, 1)
    table.link(at + 2, rom.near(CASTING_FRAMES, rom.u16(at + 2)), 'CASTING_FRAMES')


def wall_orders(rom, table):
    """Offsets of records of 512 bytes become the numbers of the actors."""
    for at in range(table.at(0), table.end, 2):
        offset = rom.u16(at)
        if offset % 0x200 or offset > 0x400:
            raise ValueError('%06X: %04X is no record of three' % (at, offset))
        table.put(at, bytes((offset // 0x200,)), 2)


# ---- the scripts ----

def order_length(order):
    if order == END or order < 0xB0:
        return 1
    if order < 0xF0:
        return 2
    return 3 if order < 0xF8 or order == SOUND else 4


def script(rom, s, at):
    """Steps of two bytes and orders, up to 0xFF. Order 0xF1 goes through steps somewhere else and comes back."""
    while True:
        byte = rom.u8(at)
        if byte < ORDER:
            s.plain(at, 2)
            at += 2
            continue
        if byte == ELSEWHERE:
            s.plain(at, 1)
            s.any_link(at + 1, rom.near(at, rom.u16(at + 1)), was=2)
        else:
            s.plain(at, order_length(byte))
        if byte == END:
            return
        at += order_length(byte)


def steps(rom, at, away=False):
    """The numbers of the pictures that a script shows."""
    numbers = set()
    while True:
        byte = rom.u8(at)
        if byte < ORDER:
            if rom.u8(at + 1) != NO_PICTURE:
                numbers.add(rom.u8(at + 1))
            at += 2
            continue
        if byte == END:
            return numbers
        if byte == ELSEWHERE:
            if away:
                raise ValueError('%06X: steps somewhere else from steps somewhere else' % at)
            numbers |= steps(rom, rom.near(at, rom.u16(at + 1)), True)
        at += order_length(byte)


# ---- the pictures ----

class Lists:
    """The lists of links to pictures: which of their entries the scripts that go with them show. The lists partly lie over each
    other; an entry that no script shows only keeps its place and becomes an empty link."""

    def __init__(self, rom):
        self.rom = rom
        self.last = {}                          # list: its last entry
        self.shown = set()

    def use(self, at, script_at):
        """Notes the list at `at` as one for the script, and hands back the pictures this one shows."""
        numbers = steps(self.rom, script_at)
        places = [at + 2 * number for number in numbers]
        self.last[at] = max([self.last.get(at, at)] + places)
        self.shown.update(places)
        return {self.rom.near(place, self.rom.u16(place)) for place in places}


def frame_set(out, name, first, end, lists, chains):
    pictures = {lists.rom.near(place, lists.rom.u16(place)) for place in lists.shown}

    def follow(rom, s, at):
        if at in lists.last:
            for place in range(at, lists.last[at] + 1, 2):
                s.link(place, rom.near(place, rom.u16(place)) if place in lists.shown else None, name)
        elif at in pictures:
            frame(rom, s, at, at in chains)
        else:
            raise ValueError('%06X: neither a list nor a picture of a script' % at)

    out.set(name, follow=follow).stretch(first, end)


def frame(rom, s, at, chain):
    """The form, with the number of pieces; codes for four tiles a piece; two bytes a piece, down and across. A form with more
    than ten pieces is not shown, and nothing behind it is read. A chain has a longer list of places, with its own number."""
    MOST_PIECES, MOVES = 10, 0x20
    start = at
    form = rom.u8(at)
    pieces = form & 0x0F
    at += 1
    if pieces > MOST_PIECES or pieces == 0:
        s.plain(start, 1)
        return
    left = 4 * pieces
    while left > 0:
        code = rom.u8(at)
        if code < 0x80:
            at += 1
            left -= 1
        else:                                   # a run of tiles
            at += 2
            left -= (code & 0x3F) + 1
    if chain and form & MOVES:
        at += 1 + 2 * (rom.u8(at) & 0x3F)
    else:
        at += 2 * pieces
    s.plain(start, at - start)
