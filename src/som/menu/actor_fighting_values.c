/* What weapon, skill and armour make of an actor: attack, hits, critical hits, elements and defence. */
#include "som.h"

enum {
    ITEM_BANK = 0xD0,
    WEAPON_SIZE = 12,
    ARMOUR_SIZE = 10,
    MOST = 99,
    IS_HERO = 0x80,             /* $E1FB */
    IS_BOSS = 0x40,
    TYPE_SWORD = 1,
    MANA_SWORD = 0x80,          /* $E195 */
    ALWAYS_GUARDED = 0x0800,
    /* fields as offsets from the pointer at $03C0 */
    WEAPON_TYPE = 0x1000,
    WEAPON_AGAINST = 0x1005,
    WEAPON_CRITICAL = 0x1006,
    WEAPON_HIT = 0x1007,
    WEAPON_ATTACK = 0x1008,
    WEAPON_AILMENTS = 0x1009,
    /* fields as offsets from the pointers at $03C3, $03C6 and $03C9 */
    ARMOUR_DEFENCE = 0x3ED1,
    ARMOUR_EVADE = 0x3ED2,
    ARMOUR_MAGIC_DEFENCE = 0x3ED3,
    ARMOUR_MAGIC_EVADE = 0x3ED4,
    ARMOUR_ELEMENTS = 0x3ED6,
    ARMOUR_AILMENTS = 0x3ED7
};

/* A byte or a word of a weapon's or an armour's record; `pointer` is one of the four at $03C0. */
static u8 item_byte(u32 pointer, u16 field)
{
    return rd8(rd24(pointer) + field);
}

static u16 item_word(u32 pointer, u16 field)
{
    return rd16(rd24(pointer) + field);
}

/* The high half of a byte in work RAM comes down, a bit at a time. */
static void bring_down_half(u32 place)
{
    for (u8 bit = 0; bit < 4; bit++) {
        wr8(place, rd8(place) >> 1);
    }
}

/*
 * @routine C0:4860 StatusFindEquipment
 * WHAT IT DOES: Makes the pointers to the records of an actor's weapon and three pieces of armour.
 * HOW: Four 24-bit pointers from $03C0 on in bank $D0: the weapon's number times 12, and each piece's times
 * 10. The tables' own offsets, $1000 and $3ED0, are added where the pointers are used. A boss gets no weapon.
 * An actor whose weapon type has its top bit set has the number in the next byte. A character's weapon type
 * is then taken from the weapon's record.
 * WAITS: no.
 * Entry: the record's offset. Exit: nothing.
 */
void StatusFindEquipment(u16 who)
{
    u16 place;

    wr8(armour_pointer_1 + 2, ITEM_BANK);
    wr8(armour_pointer_2 + 2, ITEM_BANK);
    wr8(armour_pointer_3 + 2, ITEM_BANK);
    wr8(weapon_pointer + 2, ITEM_BANK);
    wr8(WRMPYA, ARMOUR_SIZE);
    wr8(WRMPYB, rd8(actor_armour + who));
    wr16(armour_pointer_1, rd16(RDMPYL));
    wr8(WRMPYB, rd8(actor_armour + 1 + who));
    wr16(armour_pointer_2, rd16(RDMPYL));
    wr8(WRMPYB, rd8(actor_armour + 2 + who));
    wr16(armour_pointer_3, rd16(RDMPYL));
    if (rd8(actor_marks + who) & IS_BOSS) {
        return;
    }
    place = rd16(update_actor);
    if (rd8(actor_weapon_type + who) & 0x80) {
        place++;
    }
    wr8(WRMPYA, rd8(actor_first_weapon + place));
    wr8(WRMPYB, WEAPON_SIZE);
    wr16(weapon_pointer, rd16(RDMPYL));
    if (rd8(actor_marks + who) & IS_HERO) {
        wr8(actor_weapon_type + who, item_byte(weapon_pointer, WEAPON_TYPE));
    }
}

/*
 * @routine C0:48E6 StatusWeaponSkill
 * WHAT IT DOES: Notes an actor's skill level with the weapon in hand, and with the first character how strong
 * the Mana Sword is.
 * HOW: The levels are kept two in a byte, those of odd weapons in the low half; an actor that is no character
 * has one level, the low half of the first byte. The rest is for actor 0 with a sword, while both Mana Magic
 * timers run: the sword's strength, $CC76, is the points of all eight skills divided by 100 plus an eighth of
 * the sum of the eight levels.
 * WAITS: no.
 * Entry: the record's offset; the actor's number at $03BA. Exit: nothing.
 */
void StatusWeaponSkill(u16 who)
{
    u16 place, points;
    u8 levels, strength;

    wr16(rules_sum, who);
    wr8(rules_work_number, rd8(actor_weapon_type + who));
    if (!(rd8(actor_marks + who) & IS_HERO)) {
        wr8(rules_work_number, 1);
    }
    wr8(rules_sum, rd8(rules_work_number) >> 1);
    place = rd16(rules_sum);
    wr8(rules_factor, rd8(actor_weapon_skills + place));
    if (!(rd8(rules_work_number) & 1)) {
        bring_down_half(rules_factor);
    }
    wr8(actor_weapon_skill + who, rd8(rules_factor) & 0x0F);

    if (rd8(update_number) != 0) {
        return;
    }
    wr8(mana_sword_strength, 0);
    if (!StatusBothManaMagics()) {
        return;
    }
    if (rd8(actor_weapon_type) != TYPE_SWORD) {
        return;
    }
    wr8(actor_weapon_elements + who, MANA_SWORD);
    wr16(rules_scratch, 0);
    place = 8;
    do {
        place--;
        points = rd16(actor_weapon_skill_points + place) & 0xFF;
        points = (u16)(points + rd16(rules_scratch));
        wr16(rules_scratch, points);
    } while (place != 0);
    wr16(WRDIVL, points);
    wr8(WRDIVB, 100);
    wr8(rules_scratch, rd8(RDDIVL));

    wr8(rules_scratch_second, 7);
    wr8(rules_scratch_fourth, 0);
    do {
        u8 weapon = rd8(rules_scratch_second);

        wr8(rules_scratch_third, rd8(actor_weapon_skills + (weapon >> 1)));
        if (!(weapon & 1)) {
            bring_down_half(rules_scratch_third);
        }
        levels = rd8(rules_scratch_third) & 0x0F;
        levels = (u8)(levels + rd8(rules_scratch_fourth));
        wr8(rules_scratch_fourth, levels);
    } while (!(dec8(rules_scratch_second) & 0x80));
    strength = rd8(rules_scratch_fourth) >> 3;
    strength = (u8)(strength + rd8(rules_scratch));
    wr8(mana_sword_strength, strength);
}

/*
 * @routine C0:499A StatusBothManaMagics
 * WHAT IT DOES: Tells whether both Mana Magic spells are at work, which makes the Mana Sword.
 * HOW: Neither of the two timers is 0.
 * WAITS: no.
 * Entry: nothing. Exit: the answer.
 */
bool StatusBothManaMagics(void)
{
    if (rd8(mana_magic_timers + 1) == 0) {
        return false;
    }
    return rd8(mana_magic_timers) != 0;
}

/*
 * @routine C0:49AA StatusAttackValues
 * WHAT IT DOES: Works out hit percentage and attack, and loads the weapon's ailments and what it is made
 * against.
 * HOW: The hit percentage is the weapon's plus a quarter of the agility, 99 at the most; the attack is the
 * weapon's plus the strength. The ailments are loaded, and the bits at $E195 cleared, only while no Mana
 * Magic is at work and no magic lies on the weapon. At the end the original puts the weapon's type together
 * with the top bit of $E1E4 and then leaves the result unused; only the note at $03A4 stays of it.
 * WAITS: no.
 * Entry: the record's offset; the weapon's pointer at $03C0. Exit: nothing.
 */
void StatusAttackValues(u16 who)
{
    u8 value;

    wr8(rules_scratch, rd8(actor_agility + who) >> 2);
    value = item_byte(weapon_pointer, WEAPON_HIT);
    value = (u8)(value + rd8(rules_scratch));
    if (value >= MOST) {
        value = MOST;
    }
    wr8(actor_hit_percent + who, value);
    value = item_byte(weapon_pointer, WEAPON_ATTACK);
    value = (u8)(value + rd8(actor_strength + who));
    wr8(actor_attack + who, value);
    if (rd16(mana_magic_timers) == 0 && rd8(actor_weapon_magic_left + who) == 0) {
        wr8(actor_weapon_elements + who, 0);
        wr16(actor_weapon_ailments + who, item_word(weapon_pointer, WEAPON_AILMENTS));
    }
    wr8(actor_weapon_against + who, item_byte(weapon_pointer, WEAPON_AGAINST));
    wr8(rules_scratch, item_byte(weapon_pointer, WEAPON_TYPE));
}

/*
 * @routine C0:4A0C StatusCriticalChance
 * WHAT IT DOES: Works out how often a character's blows are critical hits.
 * HOW: Three times the skill level plus the weapon's own number; half of that for the weapon types above 4.
 * WAITS: no.
 * Entry: the record's offset; the weapon's pointer at $03C0. Exit: nothing.
 */
void StatusCriticalChance(u16 who)
{
    u8 chance = (u8)(rd8(actor_weapon_skill + who) << 1);

    chance = (u8)(chance + rd8(actor_weapon_skill + who));
    wr8(rules_scratch, chance);
    chance = (u8)(chance + item_byte(weapon_pointer, WEAPON_CRITICAL));
    wr8(rules_scratch, chance);
    if (rd8(actor_weapon_type + who) > 4) {
        wr8(rules_scratch, rd8(rules_scratch) >> 1);
    }
    wr8(actor_critical + who, rd8(rules_scratch));
}

/* The elements an actor is weak against: the partners of the resisted ones at $03A6. The elements stand
   in pairs of neighbouring bits, which change places; the top pair is left out. */
static void find_weak_elements(u16 who)
{
    u8 swapped;

    wr8(rules_scratch, (u8)(rd8(rules_scratch_second) << 1) & 0x2A);
    swapped = (rd8(rules_scratch_second) >> 1) & 0x15;
    swapped |= rd8(rules_scratch);
    wr8(actor_weak_elements + 1 + who, swapped & 0x3F);
}

/*
 * @routine C0:4A2D StatusHeroElements
 * WHAT IT DOES: Works out which elements a character resists and which hurt him more.
 * HOW: Resisted is what any of the three pieces of armour resists; the partner of each of those elements
 * hurts more. The low bytes of both words are cleared.
 * WAITS: no.
 * Entry: the record's offset; the pieces' pointers at $03C9, $03C6 and $03C3. Exit: nothing.
 */
void StatusHeroElements(u16 who)
{
    u8 elements = item_byte(armour_pointer_1, ARMOUR_ELEMENTS);

    elements |= item_byte(armour_pointer_2, ARMOUR_ELEMENTS);
    elements |= item_byte(armour_pointer_3, ARMOUR_ELEMENTS);
    wr8(actor_resisted_elements + 1 + who, elements);
    wr8(actor_resisted_elements + who, 0);
    wr8(rules_scratch_second, elements);
    find_weak_elements(who);
    wr8(actor_weak_elements + who, 0);
}

/*
 * @routine C0:4A53 StatusEnemyElements
 * WHAT IT DOES: Works out which elements an enemy resists and which hurt it more.
 * HOW: The resisted elements are the byte at $E193 from the enemy table; the partner of each hurts more. The
 * original also reads $E192, the kinds of being the enemy counts as, but then drops it and clears $E1A2. So
 * what a weapon is made against ($E194) never comes into play.
 * WAITS: no.
 * Entry: the record's offset. Exit: nothing.
 */
void StatusEnemyElements(u16 who)
{
    u8 elements = rd8(actor_elements + who);

    wr8(rules_scratch_second, elements);
    wr8(actor_resisted_elements + 1 + who, elements);
    (void)rd8(actor_family + who);
    wr8(actor_resisted_elements + who, 0);
    find_weak_elements(who);
}

/* A percentage plus what the three pieces of armour add to it. */
static u8 with_armour(u8 value, u16 field)
{
    value = (u8)(value + item_byte(armour_pointer_1, field));
    value = (u8)(value + item_byte(armour_pointer_2, field));
    return (u8)(value + item_byte(armour_pointer_3, field));
}

/* A defence: an ability plus the numbers of the three pieces of armour, as a word. */
static u16 defence_from(u8 ability, u16 field)
{
    u16 sum;

    wr8(rules_scratch, ability);
    wr8(rules_scratch_second, item_byte(armour_pointer_1, field));
    wr8(rules_scratch_third, item_byte(armour_pointer_2, field));
    sum = item_byte(armour_pointer_3, field);
    sum = (u16)(sum + rd16(rules_scratch));
    sum = (u16)(sum + rd16(rules_scratch_second));
    return (u16)(sum + rd16(rules_scratch_third));
}

/*
 * @routine C0:4A75 StatusHeroDefence
 * WHAT IT DOES: Works out a character's evade percentages and defences, against blows and against magic, and
 * the ailments that cannot take hold of him.
 * HOW: Evade is a quarter of the agility plus the armour's, magic evade a quarter of the wisdom plus the
 * armour's. Defence is the constitution plus the armour's, magic defence the wisdom plus the armour's. The
 * ailments are those of all three pieces, and always bit 11.
 * WAITS: no.
 * Entry: the record's offset; the pieces' pointers at $03C9, $03C6 and $03C3. Exit: Y, the last field's
 * offset, $3ED7.
 */
u16 StatusHeroDefence(u16 who)
{
    u16 guarded;

    wr8(actor_evade_percent + who, with_armour(rd8(actor_agility + who) >> 2, ARMOUR_EVADE));
    wr8(actor_magic_evade_percent + who, with_armour(rd8(actor_wisdom + who) >> 2, ARMOUR_MAGIC_EVADE));
    wr8(rules_scratch + 1, 0);
    wr8(rules_scratch_second + 1, 0);
    wr8(rules_scratch_third + 1, 0);
    wr16(actor_defence + who, defence_from(rd8(actor_constitution + who), ARMOUR_DEFENCE));
    wr16(actor_magic_defence + who, defence_from(rd8(actor_wisdom + who), ARMOUR_MAGIC_DEFENCE));
    guarded = item_word(armour_pointer_1, ARMOUR_AILMENTS);
    guarded |= item_word(armour_pointer_2, ARMOUR_AILMENTS);
    guarded |= item_word(armour_pointer_3, ARMOUR_AILMENTS);
    wr16(actor_guarded_ailments + who, guarded | ALWAYS_GUARDED);
    return ARMOUR_AILMENTS;
}
