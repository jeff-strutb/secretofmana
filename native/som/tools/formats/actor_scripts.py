"""The great enemies: what each kind is made from, their scripts with the steps, what is set up for their fights, and their
colours: ENEMY_KINDS, ENEMY_SCRIPTS, SETUP_SCRIPTS, ENEMY_COLOUR_SETS and COLOUR_LISTS, and the tables that lead there."""

PROGRAM_BANK = 0xC20000     # scripts, steps, colours and the routines the data names
SETUP_BANK = 0xC10000       # setup scripts and sets of colours
END = 0xFF
WORD = 2

# ---- a kind: 13 words in the cartridge, a struct EnemyKind (src/actor/enemy_script.h) in the game ----
KIND_WORDS = 13
KIND_ROUTINES = (2, 3, 4, 5, 10)
FIRST_SCRIPT, STRUCK_SCRIPT, STEP_TABLE, ENDS = 6, 7, 8, 12
END_ROUTINES = 6
END_LISTS = {5: 4, 7: 4, 10: 6}         # the kinds with routines of their own for the end, and how many; right behind the 13 words

# ---- a step: enum EnemyCommand ----
STEP_OPERANDS = (2, 12, 2, 2, 2, 2, 0, 0, 0, 0, 0, 0, 2, 2, 2, 3, 2, 4, 2, 2, 2, 2)
STEP_ROUTINES = (2, 3, 4, 16)
STEP_SPELL, STEP_SET_FIELD, STEP_GO_ON_AT = 14, 17, 21
SPELL_WHOM = 4

# Where in a boss's record the values of enum BossField lie, in its order (src/actor/boss_fields.inc).
FIELDS = (0x000, 0x02B, 0x032, 0x03C, 0x066, 0x070, 0x07A, 0x07C, 0x07E, 0x082, 0x09E, 0x0A5, 0x0A7, 0x0A9, 0x0B4, 0x192)

# ---- a setup script: enum SetupCommand ----
SETUP_WORDS = (2, 2, 0, 0, 2, 0, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 2, 1, 1, 2, 0, 0, 1, 1, 0, 1, 1, 1)
SETUP_VALUE, SETUP_FIGHT_PICTURE = 19, 28
SETUP_ACTORS = (4, 22)
SETUP_VALUES = (0x0304, 0x02CB, 0x0FC0, 0x0FC2)         # the variables of enum SetupValue, in its order
VALUE_TILE_SLOTS = 1

SCRIPT_TABLES = (
    'recolour_moves_near', 'recolour_moves_near_rare', 'recolour_moves_far', 'recolour_mode_scripts',
    'recolour_attacks_close', 'recolour_attacks_near_a', 'recolour_attacks_near_b',
)
SCRIPT_TABLE_WITH_GAPS = 'recolour_attacks_in_line'     # a 0 there: no attack from this direction

COLOURS = 32                # bytes of a list of colours
COLOUR_SETS = 16


def walk(rom, out):
    descriptions = out.table('enemy_descriptions')
    kinds = [Kind(rom, i, rom.near(PROGRAM_BANK, rom.u16(descriptions.at(i)))) for i in range(descriptions.count)]
    for i, kind in enumerate(kinds):
        descriptions.link(descriptions.at(i), kind.at, 'ENEMY_KINDS')
    write_kinds(rom, out.set('ENEMY_KINDS'), kinds)
    enemy_scripts(rom, out, kinds)
    setup_scripts(rom, out)
    colour_sets(rom, out)
    colour_lists(rom, out)
    routines = out.table('spell_actor_routines')
    for i in range(routines.count):
        at = routines.at(i)
        routines.routine(at, rom.near(PROGRAM_BANK, rom.u16(at)))


class Kind:
    """Where the parts of a kind lie: its 13 words, its end routines if it has some, its scripts, the table of its steps and the
    rows of the steps, all one behind the other. The first row ends the table."""

    def __init__(self, rom, number, at):
        self.at = at
        self.words = [rom.u16(at + WORD * i) for i in range(KIND_WORDS)]
        behind = at + WORD * KIND_WORDS
        ends = END_LISTS.get(number, 0)
        if self.words[ENDS] != (behind & 0xFFFF if ends else 0):
            raise ValueError('%06X: kind %d has other end routines than expected' % (at, number))
        self.ends = [rom.u16(behind + WORD * i) for i in range(ends)]
        self.scripts = behind + WORD * ends
        self.steps = rom.near(PROGRAM_BANK, self.words[STEP_TABLE])
        self.rows = 0x1000000
        self.count = 0
        while self.steps + WORD * self.count < self.rows:
            row = rom.near(PROGRAM_BANK, rom.u16(self.steps + WORD * self.count))
            if row <= self.steps:
                raise ValueError('%06X: step %d lies before its table' % (self.steps, self.count))
            self.rows = min(self.rows, row)
            self.count += 1
        if self.steps + WORD * self.count != self.rows or self.steps <= self.scripts:
            raise ValueError('%06X: the table of steps does not end where the first step begins' % self.steps)
        self.end = max(row_end(rom, rom.near(PROGRAM_BANK, rom.u16(self.steps + WORD * i))) for i in range(self.count))


def write_kinds(rom, s, kinds):
    for kind in kinds:
        s.stretch(kind.at, kind.at + WORD * KIND_WORDS)
        for i in KIND_ROUTINES:
            s.routine(kind.at + WORD * i, routine(rom, kind.words[i]))
        for i in (FIRST_SCRIPT, STRUCK_SCRIPT, STEP_TABLE):
            link = kind.words[i]
            if link == 0 and i != STRUCK_SCRIPT:
                raise ValueError('%06X: a kind without a script or steps' % kind.at)
            s.link(kind.at + WORD * i, rom.near(PROGRAM_BANK, link) if link else None, 'ENEMY_SCRIPTS')
        s.drop(kind.at + WORD * ENDS, WORD)
        for i in range(END_ROUTINES):
            s.add_routine(routine(rom, kind.ends[i]) if i < len(kind.ends) else None)


def routine(rom, word):
    return rom.near(PROGRAM_BANK, word) if word else None


# ---- scripts and steps ----

def enemy_scripts(rom, out, kinds):
    def follow(rom, s, at):
        for kind in kinds:
            if kind.scripts <= at < kind.steps:
                script(rom, s, at, kind)
                return
            if at == kind.steps:
                for i in range(kind.count):
                    s.link(at + WORD * i, rom.near(PROGRAM_BANK, rom.u16(at + WORD * i)), 'ENEMY_SCRIPTS')
                return
            if kind.rows <= at < kind.end:
                step(rom, s, at)
                return
        raise ValueError('%06X: neither a script nor a step' % at)

    s = out.set('ENEMY_SCRIPTS', follow=follow)
    for kind in kinds:
        s.stretch(kind.scripts, kind.end)
    for name in SCRIPT_TABLES + (SCRIPT_TABLE_WITH_GAPS,):
        table = out.table(name)
        for i in range(table.count):
            at = table.at(i)
            link = rom.u16(at)
            if link == 0 and name != SCRIPT_TABLE_WITH_GAPS:
                raise ValueError('%s: no script in entry %d at %06X' % (name, i, at))
            table.link(at, rom.near(PROGRAM_BANK, link) if link else None, 'ENEMY_SCRIPTS')


def script(rom, s, at, kind):
    """The numbers of steps up to the end."""
    first = at
    while rom.u8(at) != END:
        if rom.u8(at) >= kind.count:
            raise ValueError('%06X: step %d of %d' % (at, rom.u8(at), kind.count))
        at += 1
        if at >= kind.steps:
            raise ValueError('%06X: a script without an end' % first)
    s.plain(first, at + 1 - first)


def row_end(rom, at):
    """Behind a row of commands."""
    while rom.u8(at) != END:
        command = step_command(rom, at)
        at += 1 + STEP_OPERANDS[command]
        if command == STEP_GO_ON_AT:
            return at
    return at + 1


def step_command(rom, at):
    command = rom.u8(at)
    if command >= len(STEP_OPERANDS):
        raise ValueError('%06X: command %02X of a step' % (at, command))
    return command


def step(rom, s, at):
    """A row of commands, up to its end or to where it goes on elsewhere."""
    while rom.u8(at) != END:
        command = step_command(rom, at)
        operand = at + 1
        s.plain(at, 1)
        if command == STEP_GO_ON_AT:
            s.link(operand, rom.near(PROGRAM_BANK, rom.u16(operand)), 'ENEMY_SCRIPTS')
            return
        if command in STEP_ROUTINES:
            s.routine(operand, routine(rom, rom.u16(operand)))
        elif command == STEP_SET_FIELD:
            s.put(operand, field(rom, operand).to_bytes(2, 'little'), was=2)
            s.plain(operand + 2, 2)
        elif STEP_OPERANDS[command]:
            if command == STEP_SPELL and rom.u8(operand + 1) >= SPELL_WHOM:
                raise ValueError('%06X: a spell for nobody known, %02X' % (at, rom.u8(operand + 1)))
            s.plain(operand, STEP_OPERANDS[command])
        at = operand + STEP_OPERANDS[command]
    s.plain(at, 1)


def field(rom, at):
    place = rom.u16(at)
    if place not in FIELDS:
        raise ValueError('%06X: a step sets the unknown place %03X of the record' % (at, place))
    return FIELDS.index(place)


# ---- what is set up for a fight ----

def setup_scripts(rom, out):
    s = out.set('SETUP_SCRIPTS', follow=setup_script)
    firsts = [rom.ver(0xC161BA, 0xC1643A)]              # what every map begins with, named by links.csv
    for name in ('big_enemy_setup_scripts', 'big_enemy_reload_scripts'):
        table = out.table(name)
        for i in range(table.count):
            at = table.at(i)
            to = rom.near(SETUP_BANK, rom.u16(at))
            table.link(at, to, 'SETUP_SCRIPTS')
            firsts.append(to)
    put_spans(s, [(first, setup_end(rom, first)) for first in firsts])


def put_spans(s, spans):
    """Puts in what the spans cover, each byte once."""
    joined = []
    for first, end in sorted(spans):
        if joined and first <= joined[-1][1]:
            joined[-1][1] = max(end, joined[-1][1])
        else:
            joined.append([first, end])
    for first, end in joined:
        s.stretch(first, end)


def setup_command(rom, at):
    command = rom.u8(at)
    if command >= len(SETUP_WORDS):
        raise ValueError('%06X: command %02X of a setup script' % (at, command))
    return command


def setup_end(rom, at):
    while rom.u8(at) != END:
        at += 1 + WORD * SETUP_WORDS[setup_command(rom, at)]
    return at + 1


def setup_script(rom, s, at):
    while rom.u8(at) != END:
        command = setup_command(rom, at)
        operand = at + 1
        s.plain(at, 1)
        if command in SETUP_ACTORS:                     # how it is drawn, its routine
            s.plain(operand, WORD)
            s.routine(operand + WORD, routine(rom, rom.u16(operand + WORD)))
        elif command == SETUP_VALUE:
            setup_value(rom, s, operand)
        elif command == SETUP_FIGHT_PICTURE:
            picture = rom.ver(0xC28F20, 0xC28F16)       # ActorSetupFightPicture, the only one there is
            if rom.near(PROGRAM_BANK, rom.u16(operand)) != picture:
                raise ValueError('%06X: another routine than that for the flying boss\'s picture' % at)
            s.drop(operand, WORD)
        elif SETUP_WORDS[command]:
            s.plain(operand, WORD * SETUP_WORDS[command])
        at = operand + WORD * SETUP_WORDS[command]
    s.plain(at, 1)


def setup_value(rom, s, at):
    variable = rom.u16(at)
    if variable not in SETUP_VALUES:
        raise ValueError('%06X: a setup script sets the unknown variable %04X' % (at, variable))
    which = SETUP_VALUES.index(variable)
    s.put(at, which.to_bytes(2, 'little'), was=WORD)
    if which == VALUE_TILE_SLOTS:
        s.link(at + WORD, rom.near(SETUP_BANK, rom.u16(at + WORD)), 'TILE_SLOT_STARTS')
    else:
        s.plain(at + WORD, WORD)


# ---- colours ----

def colour_sets(rom, out):
    """For each big enemy pairs of bytes, a set and the number of its colours, up to 0xFF. An empty one shares its only byte
    with an empty setup script in the cartridge, so it is made anew."""
    s = out.set('ENEMY_COLOUR_SETS')
    table = out.table('enemy_color_lists')
    colours = out.table('color_lists')
    spans, empty = [], set()
    for i in range(table.count):
        at = table.at(i)
        first = end = rom.near(SETUP_BANK, rom.u16(at))
        table.link(at, first, 'ENEMY_COLOUR_SETS')
        while rom.u8(end) != END:
            if rom.u8(end) >= COLOUR_SETS or rom.u8(end + 1) >= colours.count:
                raise ValueError('%06X: set %d with the colours %d' % (end, rom.u8(end), rom.u8(end + 1)))
            end += 2
        if end == first:
            empty.add(first)
        else:
            spans.append((first, end + 1))
    put_spans(s, spans)
    for at in sorted(empty):
        s.add(bytes([END]), at=at)
    links = [rom.near(PROGRAM_BANK, rom.u16(colours.at(i))) for i in range(colours.count)]
    for i, to in enumerate(links):
        colours.link(colours.at(i), to, 'COLOUR_LISTS')


def colour_lists(rom, out):
    """The lists of 16 colours, one behind the other."""
    first = rom.ver(0xC2F19C, 0xC2F1C0)
    count = 114
    out.set('COLOUR_LISTS').stretch(first, first + count * COLOURS)
