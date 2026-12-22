/* One place, two rules: using an item (American version) or opening a chest (Japanese version). */
#include "som.h"

/*
 * @routine C0:54E7 StatusItemUseOrChestOpen
 * WHAT IT DOES: In the American version, uses an item on an actor. In the Japanese one, which has its item
 * rule elsewhere, a character opens a chest.
 * HOW: American: the record rests for 16 turns, damage and blows not yet worked in are forgotten, and a jump
 * table by the item's number does the rest. The routines there get the number times 16. Japanese: the opener
 * is marked as acting on a chest and stands still for 2 turns, and the chest's number is noted as the one who
 * hit him. A table of 5 bytes for each enemy gives the lock's difficulty in the high half of the first byte.
 * If the chest's $E184 is not 0, or the difficulty times 8 is below the opener's agility, or else once in two
 * times, the trap is off and the chest gives what it holds. Else a message names the trap.
 * WAITS: no.
 * Entry: American: the item's number (0 to 15) and the actor record. Japanese: the opener's and the chest's
 * record offsets. Exit: American: A, of which only the high byte means anything, and the low byte of the
 * actor's offset. Japanese: nothing; the way here from the actor code reads no result.
 */
struct r_a16_y8 StatusItemUseOrChestOpen(u16 item, u16 actor)
{
#if JP
    enum { DOWN = 0x01, AT_CHEST = 0x06, CHEST_ROW = 5 };
    u16 opener = item, chest;
    u16 row;
    u8 locked, difficulty;
    bool gives;

    wr16(rules_first, opener);
    wr16(rules_second, actor);
    set8(actor_condition_now + opener, DOWN);
    wr8(actor_ailment_timers + 2 + opener, 2);
    set8(actor_marks + opener, AT_CHEST);
    wr8(actor_attacker + opener, rd8(rules_second + 1) >> 1);
    locked = rd8(object_hit_points_most + actor);
    wr8(WRMPYA, rd8(actor_drop_number + actor));
    wr8(WRMPYB, CHEST_ROW);
    row = rd16(RDMPYL);
    gives = locked != 0;
    if (!gives) {
        difficulty = (rd8(drop_lock_and_trap + row) & 0xF0) >> 1;
        gives = difficulty < rd8(actor_agility + opener);
    }
    if (!gives) {
        gives = (StatusRandom() & 1) != 0;
    }
    if (gives) {
        chest = rd16(rules_second);
        wr8(actor_money + chest, 0);
        wr8(object_hit_points + 1 + chest, 0xFF);
        EnemyChestGive(row);
    } else {
        TextSayTrapName();
    }
    EnemyChestReturn();
    return (struct r_a16_y8){ opener, LO(opener) };
#else
    enum { REST = 0x10, PARTY_CHANGED = 0x40 };
    u8 entry;
    u16 left;

    wr16(rules_new_conditions, item & 0x0F);
    wr8(actor_rest + actor, REST);
    set8(rules_flags, PARTY_CHANGED);
    entry = (u8)(rd8(rules_new_conditions) << 1);
    wr8(actor_damage + actor, 0);
    wr8(actor_damage + 1 + actor, 0);
    wr8(menu_actor_hit_by + actor, 0);
    left = StatusItemEffectTable(entry, (u8)(entry << 3), actor);
    return (struct r_a16_y8){ left, LO(actor) };
#endif
}
