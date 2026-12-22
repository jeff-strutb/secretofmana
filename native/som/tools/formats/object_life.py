"""The events, orders with texts among them, and the lists of the objects on the maps."""

import struct

# ---- the events ----

EVENTS_FIRST = (0xC90800, 0xC9F2D6), (0xC90800, 0xC9FD7B)
EVENTS_SECOND = (0xCA0C02, 0xCA98E0), (0xCA0C02, 0xCA57AB)
STARTS = (('event_starts_low', 'EVENTS_FIRST'), ('event_starts_high', 'EVENTS_SECOND'))

FIRST_TEXT = 0x50               # from here on a byte of an event begins a text
END, RETURN, PLACE_AND_END, SPECIAL, TWO_FLAGS = 0x00, 0x02, 0x1C, 0x1F, 0x48
JUMPS = range(0x10, 0x18)
EFFECT, EFFECTS_WITH_COLOUR = 0x2D, (5, 6, *range(0x80, 0x90))
JOIN, LEAVE = 0x2B, 0x2C
NOTHING = (0x3D, 0x3E, 0x3F, 0x44, 0x45, 0x46, 0x47, 0x4F)      # not passed: an event stands still there for ever
# Without the test's end: when it does not hold two bytes more are passed.
TESTS = (0x38, 0x3B, 0x3C, 0x42, *range(0x49, 0x4F))
VALUES = (0x39, *range(0x49, 0x4F))                             # who, which value, and a number
WITH_ACTOR = (0x31, 0x32, 0x34, 0x3A, *VALUES)
SPECIAL_GOES_ON = (0, 1, 2, 5, 6, 8, 9, 0x0A, 0x0B, 0x0C, 0x10)

LENGTHS = {
    **dict.fromkeys(range(0x00, 0x10), 1), **dict.fromkeys(range(0x10, 0x30), 2), **dict.fromkeys(range(0x30, 0x35), 3), 0x35: 1,
    0x36: 3, 0x37: 3, 0x38: 2, 0x39: 4, 0x3A: 4, 0x3B: 2, 0x3C: 2, 0x40: 5, 0x41: 5, 0x42: 3, 0x43: 3, TWO_FLAGS: 4,
    **dict.fromkeys(range(0x49, 0x4F), 4)
}

ACTORS, HEROES, THE_EVENTS_OWN = 12, 3, 0x80

# The places in the second half of an actor's record that the events speak of, in the order of enum EventValue
# (src/engine/event_orders.h); the last eight are the spells, one byte a spirit.
RECORD_VALUES = (0x80, 0x81, 0x82, 0x83, 0x90, 0x91, 0x9B, 0xAC, 0xE3, 0xE4, *range(0xC8, 0xD0))

# ---- the texts in them ----

WITH_NUMBER = (0x54, 0x55, 0x56, 0x57, 0x59, 0x5A, 0x5C)        # names and columns
ANSWERS, ANSWER, ANSWERS_END = 0x58, 0x5A, 0x5B
STAFF_ROLL, ROLL_END = 0x7D, 0x7E
FIRST_RUN, FIRST_LATER_PAGE, LAST_RUN = 0x5F, 0x68, 0x7E        # Japanese: letters of other pages of the font follow

# ---- the maps ----

MAP_HEADERS = 0xC87000          # for each map the place of its header, in the same bank, and one more for the end of the last
MAPS, HEADER, OBJECT, MOST_OBJECTS = 512, 8, 8, 48
NO_SUCH_MAP = 0xFF              # begins the header of the last number, which is none
FACINGS = 0x00, 0x01, 0x82, 0x02        # up, down, left, right as src/engine/objects.h has them
LAST_WAY_TO_START = 6           # of enum EventBy (src/system/state.h)


def walk(rom, out):
    for name, stretch in (('EVENTS_FIRST', EVENTS_FIRST), ('EVENTS_SECOND', EVENTS_SECOND)):
        out.set(name, follow=event).stretch(*rom.ver(*stretch))
    for name, events in STARTS:
        table = out.table(name)
        for i in range(table.count):
            at = table.at(i)
            table.link(at, rom.near(at, table.u16(at)), events)
    map_objects(rom, out.set('MAP_OBJECTS'))


def event(rom, s, at):
    """Reads an event from `at` to where it ends or goes over to another one."""
    while at is not None:
        at = text(rom, s, at) if rom.u8(at) >= FIRST_TEXT else order(rom, s, at)


def order(rom, s, at):
    """One order; gives the place of the next one, None when none follows."""
    number = rom.u8(at)
    if number in NOTHING:
        s.plain(at, 1)
        return None
    length = LENGTHS[number]
    what = rom.u8(at + 1)
    if number == EFFECT and what in EFFECTS_WITH_COLOUR:
        length = 4
    if number in WITH_ACTOR and what > ACTORS and (what < THE_EVENTS_OWN or number == 0x3A):
        raise ValueError(f'{at:06X}: the order speaks of actor {what}')
    if number in (JOIN, LEAVE) and what & 0x0F >= HEROES:
        raise ValueError(f'{at:06X}: there is no hero {what & 0x0F}')

    if number in VALUES:
        s.plain(at, 2)
        s.put(at + 2, bytes([value_number(rom, at + 2)]), 1)
        s.plain(at + 3, 1)
    else:
        s.plain(at, length)

    behind = at + length
    if number in (END, RETURN, PLACE_AND_END) or number in JUMPS:
        return None
    if number == SPECIAL and what not in SPECIAL_GOES_ON:
        return None
    if number in TESTS:
        s.start(behind + 2)
    if number == TWO_FLAGS:
        s.start(at + 1)                 # there it goes on when the result is 0
    return behind


def value_number(rom, at):
    place = rom.u8(at)
    if place not in RECORD_VALUES:
        raise ValueError(f'{at:06X}: the events have no name for the value at 1{place:02X} of a record')
    return RECORD_VALUES.index(place)


def text(rom, s, at):
    """A text; gives the place of the order that ends it, None when it ends with answers."""
    answers = 0
    while True:
        code = rom.u8(at)
        if code < FIRST_TEXT:
            return at
        if code == ANSWERS_END:
            answer_orders(rom, s, at + 1, answers)
            s.plain(at, 1)
            return None
        length = 1
        if code == ANSWERS:
            answers = 0
        elif code in WITH_NUMBER:
            answers += code == ANSWER
            length = 2
        elif code == STAFF_ROLL:
            while rom.u8(at + length - 1) != ROLL_END:
                length += 1
        elif rom.jp and FIRST_RUN <= code <= LAST_RUN:
            length = 2 + (code & (7 if code < FIRST_LATER_PAGE else 3))
        s.plain(at, length)
        at += length


def answer_orders(rom, s, at, answers):
    """Two bytes for going back without an answer, 0 when that is not allowed, and two for each answer: an order, at which the
    event goes on."""
    s.plain(at, 2)
    if rom.u16(at) != 0:
        s.start(at)
    for i in range(1, answers + 1):
        s.start(at + 2 * i)


def map_objects(rom, s):
    """512 MapObjects, first and count, then all the MapObject records (src/engine/object_appear.h)."""
    maps, objects, count = [], [], 0
    for number in range(MAPS):
        header, next_header = (rom.near(MAP_HEADERS, rom.u16(MAP_HEADERS + 2 * i)) for i in (number, number + 1))
        first = header + HEADER
        length = next_header - first
        if next_header == header or rom.u8(header) == NO_SUCH_MAP:
            length = 0                                  # no map has this number, and no door leads there
        if length < 0 or length % OBJECT or length // OBJECT > MOST_OBJECTS:
            raise ValueError(f'{first:06X}: the list of the objects of map {number} has {length} bytes')
        here = length // OBJECT
        maps.append(struct.pack('<HH', count, here))
        objects += (map_object(rom, first + i * OBJECT) for i in range(here))
        count += here
    s.add(b''.join(maps))
    s.add(b''.join(objects))


def map_object(rom, at):
    """An object as a struct MapObject. The original's: +0 flag   +1 its least and most value, a digit each   +2 across, and in
    bit 7 whether it stays   +3 down, and in bit 7 whether its script is left out   +4 its cover in three bits, the second plane,
    the palette in two, the way it faces in two   +5 kind   +6 the event in twelve bits, in three what starts it, and whether it
    can be pushed"""
    flag, span, across, down, looks, kind, event_word = struct.unpack('<6BH', rom.bytes(at, OBJECT))
    event_by = event_word >> 12 & 7
    if event_by > LAST_WAY_TO_START:
        raise ValueError(f'{at + 6:06X}: an event that is started in the unknown way {event_by}')
    return struct.pack(
        '<14BH', flag, span >> 4, span & 15, across & 0x7F, down & 0x7F, looks >> 3 & 1, FACINGS[looks >> 6], looks >> 4 & 3,
        looks & 7, kind, event_by, event_word >> 15, down >> 7, across >> 7, event_word & 0x0FFF)
