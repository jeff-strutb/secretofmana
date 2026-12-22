/* Filling an actor's record for a fight, and the party's bags for a new game. */
#include "som.h"

static void copy_word(u32 to, u32 from)
{
    wr16(to, rd16(from));
}

/*
 * @routine C0:55EC EnemySetUpRecord
 * WHAT IT DOES: Fills an actor's record: with an enemy's numbers, or, for a
 * number of $80 and more, with nothing but the number, for one who does not fight.
 * HOW: An enemy has 29 bytes in the table at D0:1C00: level, hit points, magic
 * points, the numbers for hitting and defending, what it leaves. The record is
 * cleared, the table's fields are spread over it, and the sums that follow from
 * them are worked out by a call. A byte of the drop record goes in last. One
 * already marked by bit 0 of $E1FB gets $D2 in $E033 besides.
 * WAITS: no.
 * Entry: the enemy's number and the record's address. Exit: nothing.
 */
void EnemySetUpRecord(u8 number, u16 address)
{
    enum { ENEMY_SIZE = 0x1D, DROP_SIZE = 5, DIRECT_PAGE = 0x0300 };

    u16 actor = address & 0x1FFF;
    wr16(rules_first, actor);
    actor = rd16(rules_first);
    wr8(rules_count, number);

    if (number >= 0x80) {
        wr8(member_kind + actor, number);
        wr8(actor_name + actor, number);
        wr16(actor_condition_now + actor, 0);
        wr16(actor_condition_in_force + actor, 0);
        wr16(actor_condition_before + actor, 0);
        wr8(actor_weapon_in_hand + actor, 0);
        wr8(actor_second_weapon + actor, 0);
        wr8(actor_first_weapon + actor, 0);
        wr8(actor_marks + actor, 0);
        wr8(actor_changes + actor, 7);
        (void)StatusActorUpdate(actor, actor, DIRECT_PAGE);
        return;
    }

    wr8(WRMPYA, number);
    wr8(WRMPYB, ENEMY_SIZE);
    StatusRecordClear(actor);
    actor = rd16(rules_first);
    u16 enemy = rd16(RDMPYL);

    u16 life = rd16(enemy_hit_points + enemy);
    wr16(object_hit_points + actor, life);
    wr16(object_hit_points_most + actor, life);
    copy_word(actor_family + actor, enemy_family + enemy);
    copy_word(actor_defence + actor, enemy_defence + enemy);
    copy_word(actor_magic_defence + actor, enemy_magic_defence + enemy);
    copy_word(actor_guarded_ailments + actor, enemy_guarded_ailments + enemy);
    copy_word(actor_first_weapon + actor, enemy_weapons + enemy);
    copy_word(actor_strength + actor, enemy_strength + enemy);
    copy_word(actor_intelligence + actor, enemy_intelligence + enemy);
    copy_word(actor_experience + actor, enemy_experience + enemy);
    copy_word(actor_money + actor, enemy_money + enemy);

    number = rd8(rules_count);
    wr8(member_kind + actor, number);
    wr8(actor_name + actor, number);
    wr8(actor_level + actor, rd8(enemy_level + enemy));
    u8 magic = rd8(enemy_magic_points + enemy);
    wr8(object_magic_points + actor, magic);
    wr8(object_magic_points_most + actor, magic);
    wr8(actor_evade_percent + actor, rd8(enemy_evade_percent + enemy));
    wr8(actor_magic_evade_percent + actor, rd8(enemy_magic_evade_percent + enemy));

    /* Bits 0, 7 and 6 of the byte become bits 0, 1 and 2 of $E1B1. */
    u8 flags = rd8(enemy_flags + enemy);
    wr8(actor_drop_number + actor, flags);
    wr8(rules_scratch, flags);
    wr8(actor_shields + actor, flags & 0x01);
    flags = (rd8(rules_scratch) & 0x80) >> 6;
    set8(actor_shields + actor, flags);
    flags = (rd8(rules_scratch) & 0x40) >> 4;
    set8(actor_shields + actor, flags);

    wr8(actor_magic_skills + actor, rd8(enemy_skill_levels + enemy) & 0x0F);
    wr8(actor_weapon_skills + actor, rd8(enemy_skill_levels + enemy) >> 4);
    wr8(actor_weapon_in_hand + actor, rd8(actor_first_weapon + actor));

    actor = StatusEnemyUpdate(rd16(rules_first), DIRECT_PAGE);
    wr8(WRMPYA, rd8(actor_name + actor));
    wr8(WRMPYB, DROP_SIZE);
    u16 drop = rd16(RDMPYL);
    actor = rd16(rules_first);
    wr8(actor_chest_chance + actor, rd8(drop_chest_chance + drop));
    actor = rd16(rules_first);
    if (rd8(actor_marks + actor) & 1) {
        wr8(object_body_bank + actor, 0xD2);
    }
}

/*
 * @routine C0:5745 SaveNewGameBags
 * WHAT IT DOES: Empties the party's bags and sets the money and a few other
 * numbers as a new game has them.
 * HOW: 92 bytes of $FF from $7E:CC00 on are the places for spells, armor,
 * items and weapons with nothing in them. The twelfth place of the three armor
 * rows is $FE, which closes the row. The rest comes from a small table in ROM.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void SaveNewGameBags(void)
{
    enum { EMPTY = 0xFF, CLOSED = 0xFE, FIRST_PART = 0x24, SECOND_PART = 0x38 };

    for (u16 place = 0; place < FIRST_PART + SECOND_PART; place++) {
        wr8(names_and_pack + place, EMPTY);
    }
    wr8(pack_armour + 11, CLOSED);
    wr8(pack_armour + 23, CLOSED);
    wr8(pack_armour + 35, CLOSED);

    copy_word(party_money, new_game_money);
    copy_word(hero_extra_force, new_game_extra_force);
    copy_word(member_fighting_ways, new_game_fighting_ways);
    wr8(member_fighting_ways + 2, rd8(new_game_fighting_ways + 2));
    wr8(action_grid_chosen, rd8(new_game_grid_squares));
    wr8(action_grid_chosen + 1, rd8(new_game_grid_squares + 1));
    wr8(action_grid_chosen + 2, rd8(new_game_grid_squares + 2));
}
