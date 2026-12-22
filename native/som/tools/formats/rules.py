"""The fighting rules' records: weapons, the great enemies' weapons, enemies, drops, and what the heroes start with."""

# The original packs a weapon's bonuses in two bits each; these are the values of weapon_bonus_values.
BONUSES = (0, 1, 5, 0xFB)


def walk(rom, out):
    bonus_table(rom)
    weapons(out.table('weapons', entry=14))
    boss_weapons(out.table('boss_weapons', entry=5))
    enemies(out.table('enemies', entry=31))
    drops(out.table('drops', entry=6))
    hero_starts(rom, out.table('hero_starts', entry=4))


def entries(table, size):
    """The place of each record of `size` bytes."""
    if table.count % size:
        raise ValueError('%06X: %d bytes are no whole number of records of %d' % (table.at(0), table.count, size))
    return range(table.at(0), table.at(0) + table.count, size)


def bonus_table(rom):
    at = rom.ver(0xC04B79, 0xC04ADD)
    if tuple(rom.bytes(at, 4)) != BONUSES:
        raise ValueError('%06X: other weapon bonuses than %r' % (at, BONUSES))


def weapons(table):
    """12 bytes: type, bonuses, strength bonus, second shape, colours, against, critical, hit, attack, ailments (2), chance.
    The byte `against` has no effect and is left out."""
    for at in entries(table, 12):
        codes = table.u8(at + 1)
        strength = table.u8(at + 2)
        if strength & 0x3C:
            raise ValueError('%06X: bits %02X beside the strength bonus' % (at + 2, strength))
        bonuses = [strength & 3, codes >> 6, codes >> 4 & 3, codes >> 2 & 3, codes & 3]
        table.put(at, bytes([table.u8(at)] + [BONUSES[code] for code in bonuses]
                            + [table.u8(at + 3), table.u8(at + 4), table.u8(at + 6), table.u8(at + 7), table.u8(at + 8),
                               table.u8(at + 9), table.u8(at + 10), table.u8(at + 11)]), 12)


def boss_weapons(table):
    """7 bytes: against, elements, hit, attack, ailments (2), chance. The first two are 0 in every entry."""
    for at in entries(table, 7):
        if table.u8(at) or table.u8(at + 1):
            raise ValueError('%06X: a great enemy\'s weapon with elements' % at)
        table.drop(at, 2)
        table.plain(at + 2, 5)


def enemies(table):
    """29 bytes. Those that differ in the native record: byte $16, which nothing reads; $19, flags; $1A, two skill levels."""
    for at in entries(table, 0x1D):
        table.plain(at, 0x16)
        if table.u8(at + 0x16):
            raise ValueError('%06X: the unread byte of an enemy is not 0' % (at + 0x16))
        table.drop(at + 0x16, 1)
        table.plain(at + 0x17, 2)
        flags = table.u8(at + 0x19)
        if flags & 0x20:
            raise ValueError('%06X: an unknown bit in the flags %02X' % (at + 0x19, flags))
        shields = flags & 1 | flags >> 6 & 2 | flags >> 4 & 4
        table.put(at + 0x19, bytes([shields, flags & 1, flags >> 1 & 0x0F]), 1)
        skills = table.u8(at + 0x1A)
        table.put(at + 0x1A, bytes([skills >> 4, skills & 0x0F]), 1)
        table.plain(at + 0x1B, 2)


def drops(table):
    """5 bytes: chance, lock and trap level, rule, first thing, second thing."""
    for at in entries(table, 5):
        table.plain(at, 1)
        both = table.u8(at + 1)
        table.put(at + 1, bytes([both >> 4, both & 0x0F]), 1)
        table.plain(at + 2, 3)


def hero_starts(rom, table):
    """Three links to four bytes each: three pieces of armour and the weapon."""
    links = rom.ver(0xC04E2B, 0xC04D8F)
    for hero in range(table.count):
        link = links + 2 * hero
        start = rom.bytes(rom.near(link, rom.u16(link)), 4)
        if max(start[:3]) >= 0x3F or start[3] >= 0x48:
            raise ValueError('%06X: a hero starts with no such thing: %s' % (link, bytes(start).hex()))
        table.add(bytes(start))
