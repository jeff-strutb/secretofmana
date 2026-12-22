/* An actor's five abilities (strength, agility, constitution, intelligence, wisdom) and what changes them. */
#include "som.h"

enum {
    ABILITIES = 5,
    MOST = 99,
    MOST_WORD = 999,
    BYTES_A_CHARACTER = 0x318,  /* 99 levels of 8 bytes */
    ENEMY_SIZE = 0x1D,
    IS_CHANGED = 0x08,          /* $E191: acts as another kind of enemy */
    SLOWED = 0x08,              /* $E190 */
    /* fields as offsets from the pointers at $03C0 (weapon) and $03C3, $03C6, $03C9 (armour) */
    WEAPON_BONUS_FOUR = 0x1001,
    WEAPON_BONUS_STRENGTH = 0x1002,
    ARMOUR_BONUS = 0x3ED0
};

/* Whether the character with this bit is led by a player; the third character's bit is 4. */
static bool led_by_player(void)
{
    u8 bit = (u8)(rd8(update_number) + 1);

    if (bit == 3) {
        bit++;
    }
    wr8(rules_scratch, bit);
    if ((rd8(player_hero_bits) & 0x0F) == rd8(rules_scratch)) {
        return true;
    }
    if ((rd8(player_hero_bits + 1) & 0x0F) == rd8(rules_scratch)) {
        return true;
    }
    return (rd8(player_hero_bits + 2) & 0x0F) == rd8(rules_scratch);
}

/*
 * @routine C0:464F StatusHeroAbilities
 * WHAT IT DOES: Loads what a character has at his level: most hit points and magic points, the five
 * abilities, and the experience the next level takes.
 * HOW: The table has 99 levels of 8 bytes for each character: hit points (2), magic points, strength,
 * agility, constitution, intelligence, wisdom. The original multiplies by adding. A second table has the
 * experience, 3 bytes a level. A character no player leads then gets small changes by the square of the
 * action grid he is set to: a byte with two bits each for strength, agility and constitution: 1 and 2 add as
 * much, 3 takes 1 away.
 * WAITS: no.
 * Entry: the record's offset; his number at $03BA. Exit: the offset.
 */
u16 StatusHeroAbilities(u16 who)
{
    u8 hero = (u8)(rd8(actor_name + who) - 0x80);
    u16 table = 0, level, needed, place;

    wr16(rules_scratch, BYTES_A_CHARACTER);
    for (; hero != 0; hero--) {
        table = (u16)(table + rd16(rules_scratch));
    }
    wr16(rules_seed, table);
    level = (u16)((rd16(actor_level + who) & 0xFF) << 3);
    level = (u16)(level + rd16(rules_seed));
    wr16(object_hit_points_most + who, rd16(hero_level_table + level));
    wr8(object_magic_points_most + who, rd8(hero_level_table + 2 + level));
    wr8(actor_strength + who, rd8(hero_level_table + 3 + level));
    wr8(actor_agility + who, rd8(hero_level_table + 4 + level));
    wr8(actor_constitution + who, rd8(hero_level_table + 5 + level));
    wr8(actor_intelligence + who, rd8(hero_level_table + 6 + level));
    wr8(actor_wisdom + who, rd8(hero_level_table + 7 + level));

    wr8(WRMPYA, rd8(actor_level + who));
    wr8(WRMPYB, 3);
    needed = rd16(RDMPYL);
    wr16(actor_next_level_at + who, rd16(level_experience + needed));
    wr8(actor_next_level_at + 2 + who, rd8(level_experience + 2 + needed));

    place = rd16(update_actor);
    if (led_by_player()) {
        return place;
    }
    hero = rd8(update_number);
    wr8(rules_scratch, rd8(action_grid_abilities + rd8(action_grid_chosen + hero)));
    wr8(rules_scratch_second, 3);
    place = rd16(update_actor);
    do {
        switch (rd8(rules_scratch) & 3) {
        case 1:
            (void)inc8(actor_strength + place);
            break;
        case 2:
            (void)inc8(actor_strength + place);
            (void)inc8(actor_strength + place);
            break;
        case 3:
            (void)dec8(actor_strength + place);
            break;
        default:
            break;
        }
        wr8(rules_scratch, rd8(rules_scratch) >> 1);
        wr8(rules_scratch, rd8(rules_scratch) >> 1);
        place++;
    } while (dec8(rules_scratch_second) != 0);
    return rd16(update_actor);
}

/*
 * @routine C0:474F StatusEnemyAbilities
 * WHAT IT DOES: Loads an enemy's abilities, defence and other values from the enemy table.
 * HOW: The table has 29 bytes for each enemy. It is read by the name number, or by the kind for one that has
 * been changed into another enemy, unless that is a character. Everything is copied in words that overlap;
 * one of them, $E1A8, is written twice with the same. Bit 0 of byte $19 goes to bit 1 of $E1B1.
 * WAITS: no.
 * Entry: the record's offset. Exit: the offset.
 */
u16 StatusEnemyAbilities(u16 who)
{
    u16 enemy, place, flag;
    u8 number = 0;
    bool changed = false;

    wr8(actor_shields + who, rd8(actor_shields + who) & 0xFD);
    if (rd8(actor_condition_now + 1 + who) & IS_CHANGED) {
        number = rd8(member_kind + who);
        changed = !(number & 0x80);
    }
    if (!changed) {
        number = rd8(actor_name + who);
    }
    wr8(WRMPYA, number);
    wr8(WRMPYB, ENEMY_SIZE);
    enemy = rd16(RDMPYL);
    place = rd16(update_actor);
    wr16(actor_strength + place, rd16(enemy_strength + enemy));
    wr16(actor_intelligence + place, rd16(enemy_intelligence + enemy));
    wr16(actor_evade_percent + place, rd16(enemy_evade_percent + enemy));
    wr16(actor_defence + 1 + place, rd16(enemy_defence + 1 + enemy));
    wr16(actor_magic_defence + place, rd16(enemy_magic_defence + enemy));
    wr16(actor_family + place, rd16(enemy_family + enemy));
    wr16(actor_defence + place, rd16(enemy_defence + enemy));
    wr16(actor_magic_defence + place, rd16(enemy_magic_defence + enemy));
    wr16(actor_magic_forces + place, rd16(enemy_magic_forces + enemy));
    wr16(actor_guarded_ailments + place, rd16(enemy_guarded_ailments + enemy));
    flag = (u16)((rd16(enemy_flags + enemy) & 1) << 1);
    flag |= rd16(actor_shields + place);
    wr16(actor_shields + place, flag);
    wr16(actor_first_weapon + place, rd16(enemy_weapons + enemy));
    return place;
}

/* Adds one of the four possible bonuses of a weapon (0, 1, 5 or 5 less) to an ability. */
static void add_bonus(u32 ability, u8 which)
{
    u8 value = rd8(weapon_bonus_values + which);

    value = (u8)(value + rd8(ability));
    wr8(ability, value);
}

/*
 * @routine C0:4AFF StatusWeaponBonuses
 * WHAT IT DOES: Adds what the weapon in hand gives to the five abilities.
 * HOW: Two bits an ability pick 0, 1, 5 or -5 from a table: strength is in the weapon's third byte, the other
 * four are in its second one from the top down.
 * WAITS: no.
 * Entry: the record's offset; the weapon's pointer at $03C0. Exit: X, the offset from $03BD, and Y, the
 * offset as it was given.
 */
struct r_x16_y16 StatusWeaponBonuses(u16 who)
{
    u8 bits = rd8(rd24(weapon_pointer) + WEAPON_BONUS_STRENGTH);

    add_bonus(actor_strength + who, bits & 3);
    for (u16 i = 0; i < 4; i++) {
        bits = rd8(rd24(weapon_pointer) + WEAPON_BONUS_FOUR);
        add_bonus(actor_agility + who + i, (u8)(bits >> (6 - 2 * i)) & 3);
    }
    return (struct r_x16_y16){ rd16(update_actor), who };
}

/*
 * @routine C0:4B7D StatusArmourBonuses
 * WHAT IT DOES: Adds what the three pieces of armour give to the abilities.
 * HOW: The first byte of each piece's record says it; one call a piece.
 * WAITS: no.
 * Entry: the record's offset; the pieces' pointers at $03C9, $03C6 and $03C3. Exit: the offset.
 */
u16 StatusArmourBonuses(u16 who)
{
    who = StatusArmourBonus(rd8(rd24(armour_pointer_1) + ARMOUR_BONUS), who);
    who = StatusArmourBonus(rd8(rd24(armour_pointer_2) + ARMOUR_BONUS), who);
    return StatusArmourBonus(rd8(rd24(armour_pointer_3) + ARMOUR_BONUS), who);
}

/*
 * @routine C0:4B90 StatusArmourBonus
 * WHAT IT DOES: Adds what one piece of armour gives to the abilities.
 * HOW: Bits 4, 3, 2 and 1 stand for strength, agility, constitution and intelligence; each set one gives 5
 * more. Or 2 less, if the byte has a bit in common with work RAM $40: the original looks at that place where
 * it most likely meant the number $40, bit 6 of the byte.
 * WAITS: no.
 * Entry: the byte and the record's offset. Exit: the offset.
 */
u16 StatusArmourBonus(u8 bits, u16 who)
{
    u8 given;

    wr8(rules_scratch, bits);
    wr8(rules_scratch_second, 4);
    wr8(rules_scratch_fourth, 5);
    given = rd8(rules_scratch);
    if (given & rd8(text_layer_y)) {
        wr8(rules_scratch_fourth, (u8)-2);
    }
    do {
        if (rd8(rules_scratch) & 0x10) {
            u8 value = rd8(rules_scratch_fourth);

            value = (u8)(value + rd8(actor_strength + who));
            wr8(actor_strength + who, value);
        }
        wr8(rules_scratch, (u8)(rd8(rules_scratch) << 1));
        who++;
    } while (dec8(rules_scratch_second) != 0);
    return rd16(update_actor);
}

/*
 * @routine C0:4BBE StatusLimitAbilities
 * WHAT IT DOES: Slows an actor with the ailment that does that, and holds the five abilities between 1 and
 * 99.
 * HOW: Ailment bit 3 takes a sixteenth of the agility. The compares are unsigned, so an ability that fell
 * below 0 comes out as 99.
 * WAITS: no.
 * Entry: the record's offset. Exit: the offset.
 */
u16 StatusLimitAbilities(u16 who)
{
    if (rd8(actor_condition_now + who) & SLOWED) {
        u8 agility;

        wr8(rules_scratch, rd8(actor_agility + who) >> 4);
        agility = rd8(actor_agility + who);
        agility = (u8)(agility - rd8(rules_scratch));
        wr8(actor_agility + who, agility);
    }
    wr8(rules_scratch, ABILITIES);
    do {
        if (rd8(actor_strength + who) > MOST) {
            wr8(actor_strength + who, MOST);
        }
        if (rd8(actor_strength + who) <= 1) {
            wr8(actor_strength + who, 1);
        }
        who++;
    } while (dec8(rules_scratch) != 0);
    return rd16(update_actor);
}

/*
 * @routine C0:4BF9 StatusLimitDefence
 * WHAT IT DOES: Holds the two defences at 999 and the two evade percentages at 99.
 * HOW: Four compares, each with a write only when it is too much.
 * WAITS: no.
 * Entry: the record's offset. Exit: A: the 3 of 999 is still in its high byte, 99 in the low one.
 */
u16 StatusLimitDefence(u16 who)
{
    if (rd16(actor_magic_defence + who) > MOST_WORD) {
        wr16(actor_magic_defence + who, MOST_WORD);
    }
    if (rd16(actor_defence + who) > MOST_WORD) {
        wr16(actor_defence + who, MOST_WORD);
    }
    if (rd8(actor_evade_percent + who) > MOST) {
        wr8(actor_evade_percent + who, MOST);
    }
    if (rd8(actor_magic_evade_percent + who) > MOST) {
        wr8(actor_magic_evade_percent + who, MOST);
    }
    return W(HI(MOST_WORD), MOST);
}
