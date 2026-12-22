"""The scripts of enemies, people and unled heroes: SET_ACTOR_SCRIPTS, and common_scripts, which points into it."""

SCRIPTS = 0xD04F15          # both versions have the same scripts at the same places
END = 0xD0BA4C
KINDS = 0xD00000            # the records of the kinds of objects; their links to the scripts are object_move.py's
KIND_COUNT, KIND_SIZE, KIND_SCRIPT = 256, 16, 9
FIRST_COMMAND = 3           # a script that is started over begins behind these bytes
SPELLS = 42

RETURN, JUMP, CALL = 0x00, 0x01, 0xFF
CASTS = (0xE9, 0xEA)
NAMED = (0x36, 0x3C, 0x42, 0x48, 0xF0, 0xF1)            # their own byte is an actor's number, which no script has

SELF, FIRST_TARGET, SECOND_TARGET, PARTY = 0x80, 0x81, 0x82, 0xFF
HEROES = (0, 1, 2)
FIGHTING_WAY = 0x73         # the only value with PARTY
INSIDE_A_COMMAND = 0xD0B3A6     # here the script of kinds 0x54 and 0x83 goes on when it is started over
NO_ACTOR = 0x41             # and asks whether this actor is on the screen: script_if_off_screen in script_values.c

# The values a script speaks of, as enum ScriptField has them (src/sprite/script_commands.h).
BYTE_VALUES = {0x00, 0x01, 0x02, 0x03, 0x04, 0x06, 0x10, 0x11, 0x19, 0x1D, 0x2A, 0x2B, 0x2C, 0x2E, 0x31, 0x38, 0x3B, 0x3D,
               0x48, 0x64, 0x67, 0x6D}
WORD_VALUES = {0x02, 0x10, 0x19, 0x2A, 0x3D}
CHANGED_VALUES = {0x06, 0x11, 0x2A, 0x2B, 0x6D}

BYTE_TESTS, WORD_TESTS, CHANGES, SCREEN_TESTS = range(0x2D, 0x31), range(0xBA, 0xBE), range(0xDA, 0xDD), (0x5F, 0x60)


def numbers(*parts):
    """The numbers of commands: single ones, and pairs for all from the first to the last."""
    found = set()
    for part in parts:
        found.update(range(part[0], part[1] + 1) if isinstance(part, tuple) else (part,))
    return found


# As the table in src/sprite/script_commands.c: which commands end in a jump, how many bytes of their own come before it, and
# which start the script over. What is not named has none.
TESTS = numbers((0x01, 0x19), (0x2D, 0x5C), 0x5F, 0x60, (0x62, 0x7C), 0x9D, 0x9E, (0xBA, 0xBD), 0xD6, 0xF2, 0xF5, 0xF6)
RESTARTS = numbers((0x7D, 0x9C), 0xA2, 0xA3, 0xC2, 0xC3, 0xD9, 0xDD, 0xDE, 0xF8)
OWN_BYTES = {
    1: numbers((0x0A, 0x19), (0x25, 0x2C), 0x5F, 0x60, 0xE2, 0xED, 0xF2, 0xF5, 0xF9, 0xFA, *NAMED),
    2: numbers(0xBE, 0xBF, (0xE3, 0xE7), (0xE9, 0xEB), 0xEF, 0xF7, 0xFD, 0xFE, 0xFF),
    3: numbers((0x2D, 0x30), (0xDA, 0xDC), 0xE0),
    4: numbers((0xBA, 0xBD)),
}


def walk(rom, out):
    scripts = out.set('ACTOR_SCRIPTS')
    scripts.stretch(SCRIPTS, END)
    common = out.table('common_scripts')

    starts = []
    for kind in range(KIND_COUNT):
        script = SCRIPTS + rom.u16(KINDS + kind * KIND_SIZE + KIND_SCRIPT)
        starts += [script, script + FIRST_COMMAND]
    for i in range(common.count):
        link = common.u16(common.at(i))
        to = None if link == 0xFFFF else SCRIPTS + link
        common.link(common.at(i), to, 'ACTOR_SCRIPTS')
        if to is not None:
            starts.append(to)

    commands = read_all(rom, starts)
    calls = {at for at in commands if rom.u8(at) == CALL}
    for at in sorted(calls):
        scripts.link(at + 1, call_place(rom, at), 'ACTOR_SCRIPTS')

    # The bytes of a call change, so no other command may lie over them.
    changed = {at + i: at for at in calls for i in (1, 2)}
    for at, size in commands.items():
        for byte in range(at, at + size):
            if changed.get(byte, at) != at:
                raise ValueError(f'{at:06X}: the command lies over the call at {changed[byte]:06X}')


def call_place(rom, at):
    return SCRIPTS + (rom.u8(at + 1) << 8 | rom.u8(at + 2))


def read_all(rom, starts):
    """All commands that can be reached: the address of each, and its size with its jump."""
    commands = {}
    left = list(starts)
    while left:
        at = left.pop()
        if at in commands:
            continue
        if not SCRIPTS <= at < END:
            raise ValueError(f'{at:06X}: a script leads out of the scripts')
        number = rom.u8(at)
        end = at + 1 + own_bytes(number)
        check(rom, at, number)
        if number in TESTS:
            end, to = jump(rom, end)
            left.append(to)
        elif number == CALL:
            left.append(call_place(rom, at))
        if number not in (RETURN, JUMP) and number not in RESTARTS:
            left.append(end)
        if end > END:
            raise ValueError(f'{at:06X}: the command does not end within the scripts')
        commands[at] = end - at
    return commands


def own_bytes(number):
    for count, which in OWN_BYTES.items():
        if number in which:
            return count
    return 0


def jump(rom, at):
    """The address behind the jump at `at`, and where it leads."""
    first = rom.u8(at)
    if first & 0x80:
        end = at + 1
        distance = (first & 0x7F) - (0x80 if first & 0x40 else 0)
    else:
        end = at + 2
        distance = (first << 8 | rom.u8(at + 1)) - (0x8000 if first & 0x40 else 0)
    return end, end + distance


def check(rom, at, number):
    """Stops at whatever the native commands do not know."""
    who, value = rom.u8(at + 1), rom.u8(at + 2)
    if number in NAMED:
        raise ValueError(f'{at:06X}: a script names actor {who:02X}')
    if number in CASTS and value >= SPELLS:
        raise ValueError(f'{at:06X}: spell {value:02X}')
    if number in SCREEN_TESTS:
        if who not in (SELF, FIRST_TARGET, SECOND_TARGET) and (at, who) != (INSIDE_A_COMMAND, NO_ACTOR):
            raise ValueError(f'{at:06X}: asks whether actor {who:02X} is on the screen')
    elif number in BYTE_TESTS:
        if (who, value) != (PARTY, FIGHTING_WAY):
            check_value(at, who, value, (*HEROES, SELF, FIRST_TARGET, SECOND_TARGET), BYTE_VALUES)
    elif number in WORD_TESTS:
        check_value(at, who, value, (*HEROES, SELF, FIRST_TARGET, SECOND_TARGET), WORD_VALUES)
    elif number in CHANGES:
        check_value(at, who, value, (SELF,), CHANGED_VALUES)


def check_value(at, who, value, known, values):
    if who not in known or value not in values:
        raise ValueError(f'{at:06X}: value {value:02X} of actor {who:02X}')
