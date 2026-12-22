"""The objects of the map: their kinds, their animations (SET_OBJECT_ANIMATIONS), the pictures of their bodies (SET_PERSON_FRAMES,
SET_ENEMY_FRAMES) and of what they hold (SET_HELD_FRAMES), and the tiles of the bodies (SET_BODY_TILES). All of it lies at the same
places in both versions."""

import struct

KIND_SIZE = 16
GREAT_ENEMIES = range(0x57, 0x80)       # their pictures are their own code's, and all links of their kinds are 0xFFFF
SCRIPTS = 0xD04F15                      # what the scripts of the kinds are counted from

ANIMATIONS = 0xD10000
LINK_LISTS = (0xD13040, 0xD13EB6), (0xD149B6, 0xD15C00)      # the last ones are 0xFFFF: no such animation
FRAME_LISTS = (0xD10640, 0xD11040), (0xD12040, 0xD13040), (0xD13EB6, 0xD149B6)
NO_ANIMATION, NO_ANIMATION_BYTES = 0xD1FFFF, 0x63F
STEPS = (0xD15C00, 0xD185C6), (0xD19800, 0xD1EFF7)      # other data lies between them

PERSON_LISTS, PERSON_FRAMES = (0xD20000, 0xD20A7A), (0xD20A7A, 0xD27D0C)
ENEMY_LISTS, ENEMY_FRAMES = (0xD30000, 0xD306A6), (0xD306A6, 0xD36668)
HELD = 0xD40000
HELD_LISTS, HELD_FRAMES = (0xD43000, 0xD44B92), (0xD4C124, 0xD4FDB3)

# The tiles of the bodies lie in two runs. The holes in the first hold other things, and no body has a tile there: the last tile
# of 32 KB, an empty one, belongs to the tiles again.
TILES = 0xD50000
TILE_RUNS = (0xD50000, 0xDA1000), (0xDC0000, 0xDCD240)
TILE_HOLES = (0xD8FB80, 0xD8FFE0), (0xD97DC0, 0xD97FE0), (0xD9FBA0, 0xD9FFE0)
TILE_UNIT = 64

MOST_BODY_PIECES, MOST_HELD_PIECES = 12, 10


def walk(rom, out):
    animations = out.set('OBJECT_ANIMATIONS', follow=animation)
    animations.stretch(*FRAME_LISTS[0])
    animations.stretch(FRAME_LISTS[1][0], LINK_LISTS[1][1])     # the lists of both sorts lie one behind the other
    for part in STEPS:
        animations.stretch(*part)

    # An event makes a man of map 368 pose in a way his kind has none for. The original then reads on from the bank's last byte at its
    # beginning, where a table of other things gives him steps enough to outlast the event.
    animations.add(rom.bytes(NO_ANIMATION, 1) + rom.bytes(ANIMATIONS, NO_ANIMATION_BYTES) + b'\xFF', at=NO_ANIMATION)

    persons = out.set('PERSON_FRAMES', follow=person_frame)
    persons.stretch(PERSON_LISTS[0], PERSON_FRAMES[1])
    enemies = out.set('ENEMY_FRAMES', follow=enemy_frame)
    enemies.stretch(ENEMY_LISTS[0], ENEMY_FRAMES[1])
    held = out.set('HELD_FRAMES', follow=held_frame)
    held.stretch(*HELD_LISTS)
    held.stretch(*HELD_FRAMES)

    body_tiles(rom, out.set('BODY_TILES'))
    kinds(out.table('object_kinds', entry=20))

    lists = out.table('shape_frame_lists')
    for i in range(lists.count):
        lists.link(lists.at(i), ANIMATIONS + lists.u16(lists.at(i)), 'OBJECT_ANIMATIONS')
    shapes = out.table('shape_held_table')          # two words for each shape: its tiles, its list
    for i in range(1, shapes.count, 2):
        shapes.link(shapes.at(i), HELD + shapes.u16(shapes.at(i)), 'HELD_FRAMES')


# The kinds

def kinds(table):
    """16 bytes: the place of the tiles with the traits, the list of body pictures, the height with the shadow, the lists of the
    animations and of the deeds, the script, two frame lists, the sound of the blows."""
    for kind in range(table.count // KIND_SIZE):
        at = table.at(kind * KIND_SIZE)
        great = kind in GREAT_ENEMIES
        links = [table.u16(at + place) for place in (0, 2, 5, 7, 0x0B, 0x0D)]
        if [link == 0xFFFF for link in links] != [great] * len(links):
            raise ValueError(f'{at:06X}: kind {kind:02X} has only a part of the links')

        place = links[0]
        unit = 0 if great else tile_unit(at, TILES + ((place >> 10 & 7) << 16) + (place & 0x3FF) * TILE_UNIT)
        table.put(at, struct.pack('<HB', unit, place >> 8 & 0xE0), 2)

        # One list of body pictures, which can mean either set. Each half of the link becomes the one for its set.
        table.link(at + 2, list_in(at, links[1], PERSON_LISTS), 'PERSON_FRAMES', was=1)
        table.link(at + 3, list_in(at, links[1], ENEMY_LISTS), 'ENEMY_FRAMES', was=1)

        height = table.u8(at + 4)
        table.put(at + 4, bytes([height & 0x7F, height >> 7]), 1)
        for field, link in ((5, links[2]), (7, links[3]), (0x0B, links[4]), (0x0D, links[5])):
            table.link(at + field, None if great else ANIMATIONS + link, 'OBJECT_ANIMATIONS')
        table.link(at + 9, SCRIPTS + table.u16(at + 9), 'ACTOR_SCRIPTS')
        table.plain(at + 0x0F, 1)


def list_in(at, link, lists):
    """Where a list lies in a set; None if the link is none, or leads behind the lists of that set."""
    first, end = lists
    if link == 0xFFFF or first + link >= end:
        return None
    if link & 1:
        raise ValueError(f'{at + 2:06X}: the list at {link:04X} begins between two links')
    return first + link


# The tiles

def body_tiles(rom, s):
    """The two runs. The holes are filled with zeros, so that every tile keeps its distance to the first one of its body. The second run
    is added as bytes, for the map's tiles and turning pictures use parts of it too (map_load.py)."""
    for first, end in TILE_RUNS[:1]:
        for hole, hole_end in TILE_HOLES:
            if first <= hole < end:
                s.stretch(first, hole)
                s.add(bytes(hole_end - hole))
                first = hole_end
        s.stretch(first, end)
    first, end = TILE_RUNS[1]
    s.add(rom.bytes(first, end - first))


def tile_unit(at, tiles):
    """Where in the set the tiles of a body begin, in units of 64 bytes."""
    before = 0
    for first, end in TILE_RUNS:
        if first <= tiles < end:
            return (before + tiles - first) // TILE_UNIT
        before += end - first
    raise ValueError(f'{at:06X}: the tiles at {tiles:06X} are not among those of the bodies')


# The animations

def animation(rom, s, at):
    """A list, which is taken whole with all of its sort beside it, or the steps of one animation. A step has two bytes. An order
    is a byte from 0x80 on, with 0 to 3 more behind it. 0xF1 goes to steps somewhere else, and another order can come back
    behind it. 0xFF starts the animation over, and with 0x89 the object is gone."""
    if inside(at, FRAME_LISTS):
        first, end = inside(at, FRAME_LISTS)
        s.plain(first, end - first)
        return
    if inside(at, LINK_LISTS):
        for link in range(*inside(at, LINK_LISTS), 2):
            s.link(link, ANIMATIONS + rom.u16(link), 'OBJECT_ANIMATIONS')
        return
    while True:
        order = rom.u8(at)
        if order == 0xF1:
            s.plain(at, 1)
            s.any_link(at + 1, ANIMATIONS + rom.u16(at + 1), was=2)
            at += 3
            continue
        size = 2 if order < 0x80 else order_size(order)
        s.plain(at, size)
        if order in (0x89, 0xFF):
            return
        at += size


def order_size(order):
    if order < 0xB0 or order >= 0xFB:
        return 1
    if order < 0xF0:
        return 2
    return 4 if order in (0xF8, 0xFA) else 3


def inside(at, stretches):
    """The one of the stretches in which a place lies."""
    for first, end in stretches:
        if first <= at < end:
            return first, end
    return None


# The pictures of the bodies

def person_frame(rom, s, at):
    body_frame(rom, s, at, PERSON_LISTS, 'PERSON_FRAMES')


def enemy_frame(rom, s, at):
    body_frame(rom, s, at, ENEMY_LISTS, 'ENEMY_FRAMES')


def body_frame(rom, s, at, lists, name):
    """All lists, or one picture: a byte with the number of pieces (0 counts as 1), bit 4 the long form of the boxes, bits 6 and 5
    a box each; words for four tiles a piece, one or with bit 15 up to 16 at a time; two bytes a piece; the boxes."""
    if inside(at, (lists,)):
        link_all(rom, s, lists, name)
        return
    form = rom.u8(at)
    pieces = form & 0x0F or 1
    if pieces > MOST_BODY_PIECES:
        raise ValueError(f'{at:06X}: a body of {pieces} pieces')
    end = at + 1
    tiles = pieces * 4
    while tiles > 0:
        word = rom.u16(end)
        tiles -= (word & 0x0F) + 1 if word & 0x8000 else 1
        end += 2
    end += pieces * 2 + ((form >> 6 & 1) + (form >> 5 & 1)) * (3 if form & 0x10 else 2)
    s.plain(at, end - at)


def held_frame(rom, s, at):
    """All lists, or one picture: a byte with the number of pieces, bit 4 the long form of the box, bit 6 the box; bytes for four
    tiles a piece, one tile, or with bit 7 up to 64 and a second byte; two bytes a piece; the box."""
    if inside(at, (HELD_LISTS,)):
        link_all(rom, s, HELD_LISTS, 'HELD_FRAMES')
        return
    form = rom.u8(at)
    pieces = form & 0x0F
    if pieces > MOST_HELD_PIECES:
        raise ValueError(f'{at:06X}: something held of {pieces} pieces')
    end = at + 1
    tiles = pieces * 4
    while tiles > 0:
        code = rom.u8(end)
        tiles -= (code & 0x3F) + 1 if code & 0x80 else 1
        end += 2 if code & 0x80 else 1
    end += pieces * 2 + (form >> 6 & 1) * (3 if form & 0x10 else 2)
    s.plain(at, end - at)


def link_all(rom, s, lists, name):
    for link in range(*lists, 2):
        to = rom.u16(link)
        s.link(link, None if to == 0xFFFF else rom.near(link, to), name)
