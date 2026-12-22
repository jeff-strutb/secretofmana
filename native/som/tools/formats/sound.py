"""The sound: SET_SONGS, SET_EFFECTS, SET_SAMPLES and the tables of the songs, the effects and the instruments.

A song lies in the cartridge as it is sent to the sound processor: eight addresses of tracks and one that stands for no track,
all counted from the address it was written for, then the sequences. Its instruments are numbers from 32 up, places in a
list of its own; here they become numbers in the table of all instruments, and the addresses offsets in the song. Six songs
have the same sequences with other lists, so each song gets a block of its own, under an address made up for it.
"""

SONGS, SONG_SAMPLES, FIXED, SAMPLES = 64, 16, 11, 33
FIRST_SONG_INSTRUMENT = 32
LOOPS = 4

# the cartridge, the same in both versions
SONG_SOURCES = 0xC33D39             # u24 for each song: a length word, then the block
SONG_LISTS = 0xC33F22               # sixteen words for each: samples, counted from 1; 0 ends
SAMPLE_SOURCES = 0xC33DF9           # u24 for each sample: a length word, then its blocks of nine bytes
SAMPLE_LOOPS = 0xC33E5C             # a word for each, from its start
SAMPLE_TUNINGS = 0xC33E9E           # two bytes for each, the upper first
SAMPLE_ENVELOPES = 0xC33EE0         # two bytes for each
FIXED_DATA = 0xC31AE4               # the samples that are always there, which begin at $4800 for the sound processor
FIXED_END = 0xC320D5
FIXED_AT = 0x4800
FIXED_DIRECTORY = 0xC320D7          # start and loop for each, as the sound processor's addresses
FIXED_ENVELOPES = 0xC32105
FIXED_TUNINGS = 0xC3211F
EFFECTS_BLOCK = 0xC32139            # begins at $2C00 for the sound processor: two addresses for each effect, the sequences
EFFECTS_AT = 0x2C00
EFFECT_SEQUENCES = 0xC32539
EFFECTS_END = 0xC33D39
SYSTEM_SOUNDS = (0xC31AA5, 0xC31AB4, 0xC31AC4)
SYSTEM_SOUNDS_END = 0xC31AD6

COMMAND = 0xD2                      # the first command; below it notes, ties and rests
INSTRUMENT, START_LOOP, END_LOOP, END, FIRST_OF_SONGS = 0xEA, 0xF0, 0xF1, 0xF2, 0xF3
JUMP_ON_PASS, JUMP, JUMP_IF_ARMED, CLEAR_PASSES, FULL_VOLUME = 0xF9, 0xFA, 0xFB, 0xFC, 0xFD
ENDS = (0xF2, 0xFE, 0xFF)
TIE = 0xB4

# the bytes behind each command
LENGTHS = (1, 2, 1, 2, 2, 3, 0, 3, 0, 2, 0, 1, 0, 0,
           0, 0, 0, 0, 1, 0, 0, 1, 1, 1, 1, 1, 1, 1,
           1, 0, 1, 0, 0, 1, 2, 1, 2, 2, 1, 3, 2, 2,
           0, 1, 0, 0)


def walk(rom, out):
    songs(rom, out)
    effects(rom, out)
    instruments(rom, out)


# ---- songs ----

def songs(rom, out):
    blocks = out.set('SONGS')
    table = out.table('songs', entry=16)
    places = out.table('song_places', entry=4)
    for number in range(SONGS):
        source = rom.u24(SONG_SOURCES + 3 * number)
        block = rom.bytes(source + 2, rom.u16(source))
        try:
            data, tracks = song(block, song_list(rom, number))
        except ValueError as error:
            raise ValueError('song %d at %06X: %s' % (number, source, error)) from None
        at = 0x1000000 | number << 16
        blocks.add(data, at=at)
        for track in tracks:
            table.add(word(0xFFFF if track is None else track))
        places.add_wide_link(at, 'SONGS')


def song_list(rom, number):
    """The song's instruments, as numbers in the table of all."""
    entries = [rom.u16(SONG_LISTS + 2 * (number * SONG_SAMPLES + i)) for i in range(SONG_SAMPLES)]
    count = entries.index(0) if 0 in entries else SONG_SAMPLES
    if any(entry > SAMPLES for entry in entries[:count]):
        raise ValueError('song %d lists a sample that is not there' % number)
    return [FIXED + entry - 1 for entry in entries[:count]]


def song(block, samples):
    """The block with its links and instruments in the native form, and where its tracks begin."""
    base, nothing = pair(block, 0), pair(block, 18)
    place = lambda address: 20 + (address - base & 0xFFFF)
    changes = {}
    tracks = []
    for number in range(8):
        address = pair(block, 2 + 2 * number)
        if address == nothing:
            tracks.append(None)
            continue
        tracks.append(place(address))
        play(block, place(address), place, samples, changes)
    data = bytearray(block)
    for at, value in changes.items():
        data[at] = value
    return bytes(data), tracks


def play(block, start, place, samples, changes):
    """Goes through a track as the driver does, until it ends or comes round to where it was with the same loops."""
    seen = set()
    todo = [(start, 0, (None,) * LOOPS, None, False)]
    while todo:
        at, depth, loops, passes, ready = todo.pop()
        while True:
            if at >= len(block):
                raise ValueError('a track runs out of the song')
            code = block[at]
            if code < COMMAND:
                if code < TIE and not ready:
                    raise ValueError('a note before an instrument at %04X' % at)
                at += 1
                continue
            if code in ENDS:
                break
            first = at + 1
            after = first + LENGTHS[code - COMMAND]
            if after > len(block):
                raise ValueError('a command runs out of the song at %04X' % at)
            if code in (END_LOOP, JUMP_ON_PASS, JUMP, JUMP_IF_ARMED):
                state = (at, depth, loops, passes, ready)
                if state in seen:
                    break
                seen.add(state)
            if code in (INSTRUMENT, FULL_VOLUME):
                change(changes, first, instrument(block[first], samples, code == FULL_VOLUME, at))
                ready = ready or code == INSTRUMENT
            elif code == START_LOOP:
                count = (block[first] + 1) & 0xFF if block[first] else 0
                depth = (depth + 1) % LOOPS
                loops = replaced(loops, depth, (after, count))
            elif code == END_LOOP:
                if loops[depth] is None:
                    raise ValueError('a loop ends that was not begun at %04X' % at)
                begin, left = loops[depth]
                if left == 1:
                    depth = (depth - 1) % LOOPS
                else:
                    loops = replaced(loops, depth, (begin, left - 1 if left else 0))
                    after = begin
            elif code == CLEAR_PASSES:
                passes = 0
            elif code in (JUMP_ON_PASS, JUMP, JUMP_IF_ARMED):
                link = after - 2
                to = place(pair(block, link))
                if to >= len(block):
                    raise ValueError('a jump out of the song at %04X' % at)
                change(changes, link, to & 0xFF)
                change(changes, link + 1, to >> 8)
                if code == JUMP:
                    after = to
                elif code == JUMP_IF_ARMED:
                    todo.append((to, depth, loops, passes, ready))
                else:
                    if passes is None:
                        raise ValueError('a jump on a pass before they are counted at %04X' % at)
                    passes = (passes + 1) & 0xFF
                    if passes == block[first]:
                        after = to
            at = after


def instrument(number, samples, alone, at):
    place = number - FIRST_SONG_INSTRUMENT
    if not 0 <= place < len(samples):
        raise ValueError('an instrument the song does not have at %04X' % at)
    # two entries of a list can be the same sample; the one kept at full volume may not be, as both would be meant then
    if alone and samples.count(samples[place]) != 1:
        raise ValueError('an instrument at full volume that is there twice at %04X' % at)
    return samples[place]


def change(changes, at, value):
    if changes.setdefault(at, value) != value:
        raise ValueError('a byte read in two ways at %04X' % at)


def replaced(loops, depth, loop):
    return loops[:depth] + (loop,) + loops[depth + 1:]


# ---- effects ----

def effects(rom, out):
    sequences = out.set('EFFECTS', follow=effect)
    sequences.stretch(EFFECT_SEQUENCES, EFFECTS_END)
    sequences.stretch(SYSTEM_SOUNDS[0], SYSTEM_SOUNDS_END)
    table = out.table('sound_effects', entry=4)
    for number in range(table.count):
        for part in range(2):
            address = rom.u16(EFFECTS_BLOCK + 4 * number + 2 * part)
            # the driver looks at the upper byte alone
            table.add_link(EFFECTS_BLOCK + address - EFFECTS_AT if address >> 8 else None, 'EFFECTS')
    own = out.table('system_sounds', entry=2)
    for at in SYSTEM_SOUNDS:
        own.add_link(at, 'EFFECTS')


def effect(rom, s, at):
    """One sequence, to its end. An effect has loops, but no jumps and nothing that is a song's."""
    loops = 0
    while True:
        code = rom.u8(at)
        if code < COMMAND:
            s.plain(at, 1)
            at += 1
            continue
        length = 1 + LENGTHS[code - COMMAND]
        s.plain(at, length)
        if code in ENDS:
            return
        if code >= FIRST_OF_SONGS:
            raise ValueError('a song\'s command in an effect at %06X' % at)
        if code == INSTRUMENT and rom.u8(at + 1) >= FIXED:
            raise ValueError('an effect with an instrument of the songs at %06X' % at)
        loops += (code == START_LOOP) - (code == END_LOOP)
        if not 0 <= loops <= LOOPS:
            raise ValueError('loops that do not fit at %06X' % at)
        at += length


# ---- instruments ----

def instruments(rom, out):
    samples = out.set('SAMPLES')
    table = out.table('instruments', entry=10)
    places = out.table('sample_places', entry=4)

    samples.stretch(FIXED_DATA, FIXED_END)
    starts = [rom.u16(FIXED_DIRECTORY + 4 * i) for i in range(FIXED)] + [FIXED_AT + FIXED_END - FIXED_DATA]
    for i in range(FIXED):
        add_instrument(rom, table, starts[i + 1] - starts[i], rom.u16(FIXED_DIRECTORY + 4 * i + 2) - starts[i],
                       FIXED_TUNINGS + 2 * i, FIXED_ENVELOPES + 2 * i)
        places.add_wide_link(FIXED_DATA + starts[i] - FIXED_AT, 'SAMPLES')

    for i in range(SAMPLES):
        source = rom.u24(SAMPLE_SOURCES + 3 * i)
        size = rom.u16(source)
        samples.stretch(source + 2, source + 2 + size)
        add_instrument(rom, table, size, rom.u16(SAMPLE_LOOPS + 2 * i), SAMPLE_TUNINGS + 2 * i, SAMPLE_ENVELOPES + 2 * i)
        places.add_wide_link(source + 2, 'SAMPLES')


def add_instrument(rom, table, size, loop, tuning, envelope):
    first, second = rom.u8(envelope), rom.u8(envelope + 1)
    if size <= 0 or size % 9 or loop < 0 or loop % 9:
        raise ValueError('a sample of %d bytes with its loop at %d' % (size, loop))
    if not first & 0x80:
        raise ValueError('an envelope that is off at %06X' % envelope)
    table.add(word(size) + word(loop) + bytes((rom.u8(tuning + 1), rom.u8(tuning),
                                              first & 15, first >> 4 & 7, second >> 5, second & 31)))


def pair(data, at):
    return data[at] | data[at + 1] << 8


def word(value):
    return bytes((value & 0xFF, value >> 8))
