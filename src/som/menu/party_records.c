/* The three characters' records: joining, new weapons, and what fighting left in them; money from enemies. */
#include "som.h"

enum {
    RULES_PAGE = 0x0300,        /* the rules' direct page */
    RECORD = 0x200,             /* bytes from one character's record to the next */
    CHARACTERS = 3,
    WEAPON_TYPES = 8,
    LEVELS_A_TYPE = 9,
    WEAPON_SIZE = 12,
    NONE = 0xFF,
    IS_HERO = 0x80,             /* $E1FB */
    DEAD = 0x80,                /* $E191 */
    ACT_LIES_DEAD = 0x2F,
    LOOK_CHANGED = 0x04,        /* $E1FA */
    ALL_CHANGED = 0x07,
    OTHER_LOOK = 0xC760         /* ailments of $E190 in which the weapon is not seen */
};

/* Works out the values of all three characters. */
static void update_all(void)
{
    /* Y means nothing here; the routine only hands it through */
    for (u16 who = 0; who < CHARACTERS * RECORD; who += RECORD) {
        (void)StatusActorUpdate(who, 0, RULES_PAGE);
    }
}

/*
 * @routine C0:44F0 StatusMoneyFromEnemy
 * WHAT IT DOES: Gives the party the money of a beaten enemy.
 * HOW: The sum is made in three bytes at $03D0, capped at 9,999,999 and written back.
 * WAITS: no.
 * Entry: the enemy's record offset at $0385. Exit: nothing.
 */
void StatusMoneyFromEnemy(void)
{
    u16 enemy = rd16(rules_second);
    u16 sum = rd16(actor_money + enemy);
    bool carry = false;

    sum = add16(sum, rd16(party_money), &carry);
    wr16(rules_sum, sum);
    wr8(rules_sum + 2, add8(0, rd8(party_money + 2), &carry));
    StatusCapSum();
    wr16(party_money, rd16(rules_sum));
    wr8(party_money + 2, rd8(rules_sum + 2));
}

/*
 * @routine C0:4C28 StatusPartyClear
 * WHAT IT DOES: Clears what is waiting in the three characters' records, takes over the controller setups and
 * works all values out anew.
 * HOW: Damage, healing, magic points to come, the waiting act and number, the attacker and the magic on the
 * weapon go. The two Mana Magic timers are cleared in the same loop, with the record's offset added although
 * there is only one pair: with the second and third character that clears a word at $CE78 and one at $D078
 * too. A dead character's act is lying dead, with bit 3 of $E1B1.
 * WAITS: no.
 * Entry: an actor record, which is only noted. Exit: Y, 0.
 */
u16 StatusPartyClear(u16 actor)
{
    u16 who, left;

    (void)StatusBeginActor(actor);
    who = 0;
    wr16(rules_seed, 0);
    wr16(rules_count, CHARACTERS);
    do {
        wr16(actor_damage + who, 0);
        wr16(actor_healing + who, 0);
        wr16(actor_magic_loss + who, 0);
        wr16(mana_magic_timers + who, 0);
        wr8(actor_act + who, 0);
        wr8(actor_weapon_magic_left + who, 0);
        wr8(actor_show_number + who, 0);
        wr8(actor_act + who, NONE);
        wr8(actor_attacker + who, NONE);
        /* the high byte of the offset at $03B4 */
        (void)inc16(rules_seed + 1);
        (void)inc16(rules_seed + 1);
        who = rd16(rules_seed);
    } while (dec16(rules_count) != 0);

    wr8(pad_setups_chosen, rd8(pad_layouts));
    wr8(pad_setups_chosen + 1, rd8(pad_layouts + 1));
    wr8(pad_setups_chosen + 2, rd8(pad_layouts + 2));
    update_all();

    who = 0;
    wr16(rules_seed, 0);
    left = CHARACTERS;
    do {
        if (rd8(actor_condition_now + 1 + who) & DEAD) {
            wr8(actor_act + who, ACT_LIES_DEAD);
            set8(actor_shields + who, 0x08);
        }
        (void)inc8(rules_seed + 1);
        (void)inc8(rules_seed + 1);
        who = rd16(rules_seed);
        left--;
    } while (left != 0);
    return left;
}

/* The party's weapon of the type a character uses; its number goes to $03A8. False if there is none. */
static bool find_weapon(u16 who)
{
    wr8(rules_sum, WEAPON_TYPES - 1);
    wr8(rules_new_conditions, rd8(actor_weapon_type + who));
    do {
        u8 owned = rd8(weapon_kinds_owned + rd16(rules_sum));
        u8 number;
        u16 record;

        if (owned == NONE || (owned & 0x3F) == 0) {
            continue;
        }
        wr8(rules_scratch, owned & 0x3F);
        wr8(WRMPYA, rd8(rules_sum));
        wr8(WRMPYB, LEVELS_A_TYPE);
        number = rd8(RDMPYL);
        number = (u8)(number + rd8(rules_scratch));
        wr8(rules_scratch_third, number);
        wr8(WRMPYA, number);
        wr8(WRMPYB, WEAPON_SIZE);
        record = rd16(RDMPYL);
        if (rd8(kind_look_table + record) == rd8(rules_new_conditions)) {
            return true;
        }
    } while (!(dec8(rules_sum) & 0x80));
    return false;
}

/*
 * @routine C0:4CB8 StatusPartyWeapons
 * WHAT IT DOES: Puts the best forged weapons in the three characters' hands: each gets the party's weapon of
 * the type he is using, at the level it has now.
 * HOW: The party has one weapon of each of eight types at $CC54, whose number is the type's place times 9
 * plus the level. The weapon's record tells its type. The number goes into the character's record, and the
 * look is marked as changed; the picture's number is only written when no ailment hides the weapon. At the
 * end all values are worked out anew.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void StatusPartyWeapons(void)
{
    u16 who = 0;

    wr16(rules_product, 0);
    wr8(rules_sum + 1, 0);
    wr8(rules_count_or_limit, CHARACTERS);
    do {
        if (find_weapon(who)) {
            u8 weapon = rd8(rules_scratch_third);

            wr8(actor_first_weapon + who, weapon);
            wr8(rules_scratch_second, weapon);
            set8(actor_changes + who, LOOK_CHANGED);
            if (!(rd16(actor_condition_now + who) & OTHER_LOOK)) {
                weapon = rd8(rules_scratch_second);
                wr8(actor_weapon_in_hand + who, weapon);
                wr8(actor_first_weapon + who, weapon);
            }
        }
        (void)inc8(rules_product + 1);
        (void)inc8(rules_product + 1);
        who = rd16(rules_product);
    } while (dec8(rules_count_or_limit) != 0);
    update_all();
}

/*
 * @routine C0:4D72 StatusHeroBuild
 * WHAT IT DOES: Builds the record of a character who joins, with the things he brings along.
 * HOW: Empties the record, loads the level's values and fills hit points and magic points. A table has the
 * place of four bytes for each character: three pieces of armour and the weapon. The armour goes into the
 * party's bags too, marked with the character's number plus 1; so does the weapon, with $80 added to its
 * number. A 0 is no piece.
 * WAITS: no.
 * Entry: the character's record offset. Exit: nothing.
 */
void StatusHeroBuild(u16 actor)
{
    u16 who, brings;
    u8 name, thing;

    wr16(update_actor, actor);
    StatusRecordClear(actor);
    who = rd16(update_actor);
    name = rd8(update_actor + 1) >> 1;
    wr8(update_number, name);
    name = (u8)(name + 0x80);
    wr8(member_kind + who, name);
    wr8(actor_name + who, name);
    who = StatusHeroAbilities(who);
    wr16(object_hit_points + who, rd16(object_hit_points_most + who));
    wr8(object_magic_points + who, rd8(object_magic_points_most + who));
    wr8(actor_changes + who, ALL_CHANGED);

    brings = rd16(hero_brings_table + (u8)(rd8(update_number) << 1));
    wr16(rules_seed, brings);
    who = rd16(update_actor);
    wr8(actor_marks + who, IS_HERO);
    wr8(actor_armour + who, rd8(rules_data_bank + brings));
    wr8(actor_armour + 1 + who, rd8(rules_data_bank + 1 + brings));
    wr8(actor_armour + 2 + who, rd8(rules_data_bank + 2 + brings));
    thing = rd8(rules_data_bank + 3 + brings);
    wr8(actor_weapon_in_hand + who, thing);
    wr8(actor_first_weapon + who, thing);

    (void)inc8(update_number);
    thing = rd8(rules_data_bank + brings);
    if (thing != 0) {
        SaveBagAddMarkedDoor(thing, rd8(update_number));
    }
    brings = rd16(rules_seed);
    thing = rd8(rules_data_bank + 1 + brings);
    if (thing != 0) {
        SaveBagAddMarkedDoor(thing, rd8(update_number));
    }
    brings = rd16(rules_seed);
    thing = rd8(rules_data_bank + 2 + brings);
    if (thing != 0) {
        SaveBagAddMarkedDoor(thing, rd8(update_number));
    }
    brings = rd16(rules_seed);
    thing = (u8)(rd8(rules_data_bank + 3 + brings) + 0x80);
    SaveBagAddMarkedDoor(thing, rd8(update_number));
    who = rd16(update_actor);
    /* Y means nothing here */
    (void)StatusActorUpdate(who, 0, RULES_PAGE);
}

/*
 * @routine C0:4E31 StatusRecordClear
 * WHAT IT DOES: Empties the part of an actor's record that belongs to the fighting rules.
 * HOW: Clears the 144 bytes from $E170 to $E1FF, eight rows of 18 side by side, then sets the places where
 * "none" is not 0: the one who gets the reward ($0F), the attacker, the waiting act and $E1FC ($FF).
 * WAITS: no.
 * Entry: the record's offset. Exit: nothing.
 */
void StatusRecordClear(u16 who)
{
    u16 place = who;

    for (u16 left = 9; left != 0; left--) {
        wr16(menu_actor_spell + place, 0);
        wr16(object_hit_points + place, 0);
        wr16(actor_weapon_against + place, 0);
        wr16(actor_defence + 1 + place, 0);
        wr16(actor_wall_count + place, 0);
        wr16(actor_drop_number + place, 0);
        wr16(actor_magic_skill_points + 4 + place, 0);
        wr16(actor_condition_in_force + place, 0);
        place = (u16)(place + 2);
    }
    wr8(actor_killer + who, 0x0F);
    wr8(actor_attacker + who, NONE);
    wr8(actor_act + who, NONE);
    wr8(actor_effect_turns + who, NONE);
}
