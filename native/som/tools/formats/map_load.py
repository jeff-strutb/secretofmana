"""What the maps are made of: their headers, the pieces they are put together from, their tiles, the lists of their events, and the
logo. All of it lies at the same places in both versions."""
import struct

HEADERS, HEADER = 0xC80000, 8   # the bank of the headers; the list of a map's objects follows its header
MAPS = 511                      # the numbers a map can have; the entry behind them is only where the last one ends
NO_SUCH_MAP = 0xFF

# The events' lists lie in two stretches, before and behind the lists of pieces.
EVENTS, EVENTS_END = 0xC84400, 0xC85000
EVENTS_REST, EVENTS_REST_END = 0xC88A00, 0xC89000

PIECE_ENTRY = 5
FIRST_LAYER, SECOND_LAYER = 0xFE, 0xFF          # the byte before an entry that begins a layer
GOES_ON, BEGINS_FIRST, BEGINS_SECOND = 0, 1, 2
LIST_END = 0xFF
LAYER_FIELDS = 128              # a layer's store is so many fields wide and high

# The pieces go through three banks without a gap, two of them over the end of one; the last ones have a bank of their own, with
# the colours of the maps between them.
PIECE_BANKS = 0xCD0000          # the first numbers in the second, the third and the last bank
PIECES, PIECES_END = 0xCD0804, 0xCFFCFE
PIECES_LAST, PIECES_LAST_END = 0xCC0C00, 0xCC92F1
PIECES_MORE, PIECES_MORE_END = 0xCCF000, 0xCCFBA2

TILE_WORDS = ((0xCB4080, 0xCC08E3), (0xC8F000, 0xC8FED6))

RUN = 3
TWO, THREE, WHOLE = range(3)    # TILES_TWO_PLANES and so on
STORE_TWO, STORE_THREE, STORE_WHOLE = 0xDFE7E0, 0xDF6000, 0xDC0000
WHOLE_LAST = 8192               # behind these the last bank ends
SET_TILES, MAP_TILES = 864, 896
PICTURE_TILES, FRAMES, PICTURES = 4, 4, 8
PICTURE_FIRST, PICTURES_END, REAL_PICTURES = 1024, 2048, 48

MOVING_LISTS = 0xC80000
KIND_ENDLESS = 11               # its frames run over those of the tiles behind it (engine/map_tile_frames.c)
MOST_MOVING = 16

LOGO, LOGO_BYTES = 0xC66C00, 128 * 16
LINE, LINE_BYTES = 0xD27F00, 48 * 16

# Lists that are written anew are longer than they were. For the links to them each gets an address no cartridge has.
MADE, MADE_STEP = 0x1000000, 0x1000


def walk(rom, out):
    maps = read_headers(rom)
    headers(out.table('map_headers', entry=HEADER), maps)
    map_events(rom, out)
    pieces = map_pieces(rom, out)
    piece_lists(rom, out, maps, pieces)
    tile_words(rom, out, {header[2] & 0x3F for header in maps.values()})
    map_tiles(rom, out, maps)
    moving_tiles(rom, out)
    out.set('LOGO_TILES').stretch(LOGO, LOGO + LOGO_BYTES)
    out.set('LINE_TILES').stretch(LINE, LINE + LINE_BYTES)


def read_headers(rom):
    """The header of each map there is: a number whose place has less room than a header has none."""
    table = 0xC87000
    maps = {}
    for number in range(MAPS):
        at = rom.u16(table + 2 * number)
        if rom.u16(table + 2 * number + 2) - at >= HEADER:
            maps[number] = rom.bytes(HEADERS + at, HEADER)
            if maps[number][0] == NO_SUCH_MAP:
                raise ValueError('%06X: the header of map %d begins like none' % (HEADERS + at, number))
    return maps


def headers(table, maps):
    """The table itself holds the headers here, in the place of the links to them. What a door that leads to no map would find is
    a header that says so; nothing in the events or the maps goes through such a door."""
    for number in range(table.count - 1):
        table.put(table.at(number), maps.get(number, bytes([NO_SUCH_MAP]) + bytes(HEADER - 1)), was=2)
    table.drop(table.at(table.count - 1), 2)


def map_events(rom, out):
    events = out.set('MAP_EVENTS')
    events.stretch(EVENTS, EVENTS_END)
    events.stretch(EVENTS_REST, EVENTS_REST_END)
    table = out.table('map_event_lists')
    for number in range(table.count):
        table.link(table.at(number), rom.near(HEADERS, rom.u16(table.at(number))), 'MAP_EVENTS')


# ---- the pieces ----

def map_pieces(rom, out):
    """Hands back the size of every piece there is, by its number."""
    store = out.set('MAP_PIECES')
    store.stretch(PIECES, PIECES_END)
    store.stretch(PIECES_LAST, PIECES_LAST_END)
    store.stretch(PIECES_MORE, PIECES_MORE_END)
    table = out.table('map_piece_places')
    second, third, last = (rom.u16(PIECE_BANKS + 2 * i) for i in range(3))
    places = []
    for number in range(table.count):
        bank = 0xCD if number < second else 0xCE if number < third else 0xCF if number < last else 0xCC
        places.append(bank << 16 | rom.u16(table.at(number)))
    pieces = {}
    for number, at in enumerate(places):
        # Numbers without a piece have the place of the next one, or one where no pieces lie.
        there = store.known(at) and places[number + 1:number + 2] != [at]
        table.wide_link(table.at(number), at if there else None, 'MAP_PIECES', was=2)
        if there:
            pieces[number] = piece_size(rom, number, at)
    return pieces


def piece_size(rom, number, at):
    """Reads a piece over, so that one that is none is found here and not in the game."""
    width, height = (rom.u8(at) >> 1) + 1, (rom.u8(at + 1) >> 1) + 1
    more = (rom.u8(at) | rom.u8(at + 1)) & 1
    if width > LAYER_FIELDS or height > LAYER_FIELDS:
        raise ValueError('%06X: piece %d is %d by %d fields' % (at, number, width, height))
    at += 2
    parts = []
    while more:
        size = rom.u8(at)
        end = read_codes(rom, at + 1, (size & 0x0F) + 1, (size >> 4) + 1)
        parts.append(end)
        at += 1
        while rom.u8(at) < 0xF8:
            at += 1
        more = rom.u8(at) != 0xFF
        at += 1
    named = read_codes(rom, at, width, height)
    for part in parts:
        named |= part
    if len(parts) > 8 or named and max(named) >= len(parts):
        raise ValueError('%06X: piece %d has %d small parts and names others' % (at, number, len(parts)))
    return width, height


def read_codes(rom, at, width, height):
    """The small parts that the codes of width * height fields name."""
    named = set()
    left = width * height
    while left > 0:
        code = rom.u8(at)
        at += 1
        if code >= 0xF8:
            named.add(code & 7)
            left -= 1
        elif code < 0xC0:
            left -= 1
        elif code == 0xE0 or 0xE8 <= code <= 0xF0:
            left -= (rom.u8(at) & 0x7F) + 1
            at += 1
        else:
            left -= (code & 7) + 1
    return named


def piece_lists(rom, out, maps, pieces):
    """An entry is a flag, its limits in the two halves of a byte, then the piece's number in the first of three bytes and the low
    bits of the others, which are column and row above that. It becomes a MapPieceEntry."""
    lists = out.set('MAP_PIECE_LISTS')
    table = out.table('map_piece_lists')
    for number in range(table.count):
        if number not in maps:
            table.link(table.at(number), None, 'MAP_PIECE_LISTS')
            continue
        at = rom.near(HEADERS, rom.u16(table.at(number)))
        end = rom.near(HEADERS, rom.u16(table.at(number + 1)))
        entries = bytearray()
        while at < end:
            begins = GOES_ON
            if rom.u8(at) >= FIRST_LAYER:
                begins = BEGINS_FIRST if rom.u8(at) == FIRST_LAYER else BEGINS_SECOND
                at += 1
            flag, limits, piece, column, row = rom.bytes(at, PIECE_ENTRY)
            piece |= (column & 1) << 8 | (row & 1) << 9
            column, row = column >> 1, row >> 1
            if piece not in pieces:
                raise ValueError('%06X: map %d has the piece %d, which is none' % (at, number, piece))
            width, height = pieces[piece]
            if column + width > LAYER_FIELDS or row + height > LAYER_FIELDS:
                raise ValueError('%06X: piece %d of map %d goes over the edge' % (at, piece, number))
            entries += struct.pack('<4BH2B', begins, flag, limits >> 4, limits & 0x0F, piece, column, row)
            at += PIECE_ENTRY
        if at != end or not entries:
            raise ValueError('%06X: the pieces of map %d do not end there' % (end, number))
        entries += struct.pack('<4BH2B', LIST_END, 0, 0, 0, 0, 0, 0)
        made = MADE + number * MADE_STEP
        lists.add(entries, at=made)
        table.link(table.at(number), made, 'MAP_PIECE_LISTS')


# ---- the tiles ----

def tile_words(rom, out, used):
    """The packed words stay as they are. Sets that no map has are left out: the numbers behind the last one, and those of a set of
    which only a beginning is there."""
    words = out.set('MAP_TILE_WORDS')
    for first, end in TILE_WORDS:
        words.stretch(first, end)
    table = out.table('tile_word_sets')
    for number in range(table.count):
        at = 0xC00000 | table.u24(table.at(number))
        table.link(table.at(number), at if number in used else None, 'MAP_TILE_WORDS', was=3)


def map_tiles(rom, out, maps):
    """The runs each set of tiles is put together from become TileRuns, and the three stores keep the tiles that these or the turning
    pictures use, at their numbers. Between them, and where a run goes on behind the end of the last bank, the tiles are empty: of
    those no map shows one."""
    used = [set(), set(), set()]
    lists = out.set('TILE_RUNS')
    table = out.table('tile_sets')
    sets = {header[0] & 0x3F for header in maps.values()}
    for number in range(table.count - 1):
        if number not in sets:
            table.link(table.at(number), None, 'TILE_RUNS')
            continue
        at = rom.near(table.at(0), rom.u16(table.at(number)))
        end = rom.near(table.at(0), rom.u16(table.at(number + 1)))
        runs, tiles = bytearray(), 0
        while at < end:
            word, count = rom.u16(at), rom.u8(at + 2) + 1
            kind, third, fourth = run_kind(at, word >> 13)
            first = word & 0x1FFF
            used[kind].update(range(first, first + count))
            runs += struct.pack('<3B2H', kind, third, fourth, first, count)
            tiles += count
            at += RUN
        if at != end or tiles != SET_TILES:
            raise ValueError('%06X: the set of tiles %d has %d of them' % (end, number, tiles))
        runs += bytes(struct.calcsize('<3B2H'))
        made = MADE + number * MADE_STEP
        lists.add(runs, at=made)
        table.link(table.at(number), made, 'TILE_RUNS')
    table.drop(table.at(table.count - 1), 2)

    used[WHOLE].update(turning_pictures(rom, maps))
    # Some bytes are read both as whole tiles and as tiles of three planes, and those of the number that is no picture belong to
    # others too: these are copies.
    behind_pictures = PICTURE_FIRST + REAL_PICTURES * FRAMES * PICTURE_TILES
    past_end = set(range(WHOLE_LAST, max(used[WHOLE]) + 1))
    store(rom, out.set('MAP_TILES_TWO'), STORE_TWO, 16, used[TWO], set(), set())
    store(rom, out.set('MAP_TILES_THREE'), STORE_THREE, 24, used[THREE], used[THREE], set())
    store(rom, out.set('MAP_TILES_WHOLE'), STORE_WHOLE, 32, used[WHOLE], set(range(behind_pictures, PICTURES_END)), past_end)


def run_kind(at, bits):
    """The top three bits of a run: the kind of its tiles, and what fills the planes that are not kept."""
    if bits < 4:
        return TWO, 0xFF if bits & 2 else 0, 0xFF if bits & 1 else 0
    if bits < 6:
        return THREE, 0, 0xFF if bits & 1 else 0
    if bits == 6:
        return WHOLE, 0, 0
    raise ValueError('%06X: a run of tiles in pairs, which no set has' % at)


def turning_pictures(rom, maps):
    """The tiles of the turning pictures: four frames of each there is. A map is first loaded with those the list has at the number of
    its whole byte, and for one with turning pictures that is another place of the list. It names a number there that is no picture;
    what the original shows of it, one frame until the picture has its first turn while the screen is still getting light, is kept."""
    sets, pictures = 0xC80400, 0xC80441
    tiles = set(range(PICTURE_FIRST, PICTURE_FIRST + REAL_PICTURES * FRAMES * PICTURE_TILES))
    for header in maps.values():
        listed = pictures + 2 * rom.u8(sets + header[0])
        for picture in rom.bytes(listed, PICTURES):
            first = PICTURE_FIRST + (picture & 0x3F) * FRAMES * PICTURE_TILES
            tiles.update(range(first, first + PICTURE_TILES))
        if header[0] & 0x80:
            of_set = sets + (header[0] & 0x3F)
            count = 2 * (rom.u8(of_set + 1) - rom.u8(of_set)) or 2
            for picture in rom.bytes(pictures + 2 * rom.u8(of_set), count):
                if picture & 0x3F >= REAL_PICTURES:
                    raise ValueError('%06X: a turning picture %d' % (of_set, picture & 0x3F))
    return tiles


def store(rom, s, first, size, used, copied, past_end):
    """The tiles in use, each at its number, the others empty."""
    def form(tile):
        if tile not in used or tile in past_end:
            return 'empty'
        return 'copy' if tile in copied else 'own'

    tile, end = 0, max(used) + 1
    while tile < end:
        begin, now = tile, form(tile)
        while tile < end and form(tile) == now:
            tile += 1
        at, count = first + begin * size, (tile - begin) * size
        if now == 'empty':
            s.add(bytes(count))
        elif now == 'copy':
            s.add(rom.bytes(at, count))
        else:
            s.stretch(at, at + count)


def moving_tiles(rom, out):
    """A word for each moving tile, up to where the next list begins: the tile, the pace and the kind. It becomes a MovingTileEntry."""
    lists = out.set('MOVING_TILE_LISTS')
    table = out.table('moving_tile_sets')
    for number in range(table.count - 1):
        at = rom.near(MOVING_LISTS, rom.u16(table.at(number)))
        end = rom.near(MOVING_LISTS, rom.u16(table.at(number + 1)))
        words = [rom.u16(place) for place in range(at, end, 2)]
        if len(words) > MOST_MOVING:
            raise ValueError('%06X: %d moving tiles' % (at, len(words)))
        entries = bytearray()
        for i, word in enumerate(words):
            tile, pace, kind = word & 0x03FF, word >> 10 & 3, word >> 12
            if tile + 1 >= MAP_TILES:
                raise ValueError('%06X: tile %d moves, which no map has' % (at + 2 * i, tile))
            if kind == KIND_ENDLESS and i + 1 < len(words):
                raise ValueError('%06X: a tile of kind %d moves before others' % (at + 2 * i, kind))
            entries += struct.pack('<H2B', tile, pace, kind)
        entries += struct.pack('<H2B', 0, 0, LIST_END)
        made = MADE + number * MADE_STEP
        lists.add(entries, at=made)
        table.link(table.at(number), made, 'MOVING_TILE_LISTS')
    table.drop(table.at(table.count - 1), 2)
