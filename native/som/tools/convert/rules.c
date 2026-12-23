/* rules.c: the fighting rules' records: weapons, the great enemies' weapons, enemies, drops, and what the heroes start with. */
#include "convert.h"

#include <string.h>

/* The original packs a weapon's bonuses in two bits each; these are the values of weapon_bonus_values. */
static const uint8_t bonuses[] = { 0, 1, 5, 0xFB };

/* A table of records of `size` bytes, whose count counts bytes. */
static Part *records(const char *name, int entry, int size)
{
    Part *table = out_table(name, entry);

    if (table_count(table) % size)
        stop("%s: %d bytes are no whole number of records of %d", name, table_count(table), size);
    return table;
}
#define EACH(at, table, size) (Place at = table_at(table, 0); at < table_end(table); at += (size))

/* 12 bytes: type, bonuses, strength bonus, second shape, colours, against, critical, hit, attack, ailments (2), chance.
   The byte `against` comes last here; only a "New Game +" heeds it. */
static void weapons(const Source *rom)
{
    Part *table = records("weapons", 15, 12);

    for EACH(at, table, 12) {
        const uint8_t *w = bytes_at(rom, at, 12);

        if (w[2] & 0x3C)
            stop("%06llX: bits %02X beside the strength bonus", (unsigned long long)at + 2, w[2]);
        put(table, at, (uint8_t[]){ w[0], bonuses[w[2] & 3], bonuses[w[1] >> 6], bonuses[w[1] >> 4 & 3], bonuses[w[1] >> 2 & 3],
                                    bonuses[w[1] & 3], w[3], w[4], w[6], w[7], w[8], w[9], w[10], w[11], w[5] }, 15, 12);
    }
}

/* 7 bytes: against, elements, hit, attack, ailments (2), chance. The first two are 0 in every entry. */
static void boss_weapons(const Source *rom)
{
    Part *table = records("boss_weapons", 5, 7);

    for EACH(at, table, 7) {
        if (u16_at(rom, at))
            stop("%06llX: a great enemy's weapon with elements", (unsigned long long)at);
        drop(table, at, 2);
        plain(table, at + 2, 5);
    }
}

/* 29 bytes. Those that differ in the native record: byte $16, which nothing reads; $19, flags; $1A, two skill levels. */
static void enemies(const Source *rom)
{
    Part *table = records("enemies", 31, 0x1D);

    for EACH(at, table, 0x1D) {
        const uint8_t *e = bytes_at(rom, at, 0x1D);
        unsigned flags = e[0x19];

        if (e[0x16] || flags & 0x20)
            stop("%06llX: the unread byte of an enemy is not 0, or an unknown bit is in the flags %02X", (unsigned long long)at, flags);
        plain(table, at, 0x16);
        drop(table, at + 0x16, 1);
        plain(table, at + 0x17, 2);
        put(table, at + 0x19, (uint8_t[]){ (flags & 1) | (flags >> 6 & 2) | (flags >> 4 & 4), flags & 1, flags >> 1 & 0x0F }, 3, 1);
        put(table, at + 0x1A, (uint8_t[]){ e[0x1A] >> 4, e[0x1A] & 0x0F }, 2, 1);
        plain(table, at + 0x1B, 2);
    }
}

/* 5 bytes: chance, lock and trap level, rule, first thing, second thing. */
static void drops(const Source *rom)
{
    Part *table = records("drops", 6, 5);

    for EACH(at, table, 5) {
        unsigned both = u8_at(rom, at + 1);

        plain(table, at, 1);
        put(table, at + 1, (uint8_t[]){ (uint8_t)(both >> 4), both & 0x0F }, 2, 1);
        plain(table, at + 2, 3);
    }
}

/* Three links to four bytes each: three pieces of armour and the weapon. */
static void hero_starts(const Source *rom)
{
    Part *table = out_table("hero_starts", 4);

    for (int hero = 0; hero < table_count(table); hero++) {
        Place link = VER(0xC04E2B, 0xC04D8F) + 2 * hero;
        const uint8_t *start = bytes_at(rom, near_to(link, u16_at(rom, link)), 4);

        if (start[0] >= 0x3F || start[1] >= 0x3F || start[2] >= 0x3F || start[3] >= 0x48)
            stop("%06llX: a hero starts with no such thing", (unsigned long long)link);
        table_add(table, start, 4);
    }
}

void walk_rules(const Source *rom)
{
    if (memcmp(bytes_at(rom, VER(0xC04B79, 0xC04ADD), 4), bonuses, 4) != 0)
        stop("other weapon bonuses than expected");
    weapons(rom);
    boss_weapons(rom);
    enemies(rom);
    drops(rom);
    hero_starts(rom);
}
