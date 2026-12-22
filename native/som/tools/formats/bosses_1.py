"""The scripts the catching boss picks from, the pictures of the wall's eyes that have a picture beside them, and the places
where the second arm of the boss from the ground lands by a mistake of the original."""

SCRIPT_BANK = 0xC20000

SCRIPT_TABLES = (
    'enemy_holder_turn_scripts', 'holder_steps_turned', 'holder_steps_same', 'enemy_holder_far_scripts',
    'enemy_holder_far_scripts_2', 'enemy_holder_near_scripts', 'enemy_holder_near_scripts_2',
)

# The original compares the lower 16 bits of a picture's address alone. The banks are those the eyes' animations read these
# pictures from: 0x118, 0x11A and 0x12E for the first two, 0 for the third, the eye that is not there.
EYE_PICTURE_BANKS = {'us': (0xC70000, 0xC70000, 0xCA0000), 'jp': (0xCA0000, 0xCA0000, 0xCA0000)}


def walk(rom, out):
    for name in SCRIPT_TABLES:
        table = out.table(name)
        for i in range(table.count):
            at = table.at(i)
            table.link(at, rom.near(SCRIPT_BANK, rom.u16(at)), 'ENEMY_SCRIPTS')
    banks = EYE_PICTURE_BANKS[rom.ver('us', 'jp')]
    for name in ('enemy_wall_left_pictures', 'enemy_wall_right_pictures'):
        table = out.table(name)
        if table.count != len(banks):
            raise ValueError('%s: %d pictures, not %d' % (name, table.count, len(banks)))
        for i in range(table.count):
            at = table.at(i)
            table.link(at, rom.near(banks[i], rom.u16(at)), 'ACTOR_PICTURES')
    wrong_arm_places(rom, out.table('rooted_wrong_arm_places', entry=2))


def wrong_arm_places(rom, table):
    """The boss reads the second arm's place at 8 times a wrong variant behind the first variant's place for that arm: the
    upper eight buttons of the first player, 32 KB further on when the second player holds R. All but two entries are
    not places. What matters of those that lie outside every map is only whether they are above it, as the arm then turns
    round by chance; they become one of two places far off."""
    first = rom.ver(0xC24643, 0xC24666) + 4
    for shoulder_button in (0, 0x8000):
        for buttons in range(256):
            at = first + shoulder_button + buttons * 8
            x, y = rom.s16(at), rom.s16(at + 2)
            if not (on_a_map(x) and on_a_map(y)):
                x, y = (0, -0x4000) if y < 0 and -y // 2 >= abs(x) else (-0x4000, 0)
            table.add(x.to_bytes(2, 'little', signed=True) + y.to_bytes(2, 'little', signed=True))


def on_a_map(place):
    """In a map of 128 squares of 16 dots, or so near that it can be seen or reach there."""
    return -256 <= place < 2048 + 256
