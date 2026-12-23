/*
 * save_slot.c: one copy of a save slot, field by field.
 *
 * The bytes lie as they do in the original's battery memory, so a save can be taken over from there and back. Each part goes
 * both ways through the same function, so that saving and loading cannot differ. Bytes the original saves and never reads
 * are written as 0. Behind the original's bytes stand the names in the other language (save_slot.h).
 */
#include "save/save_slot.h"

#include <string.h>

#include "menu/hero_names.h"
#include "plus/plus.h"

/* The next byte of the slot, and which way it goes. */
typedef struct Mover {
    u8 *at;
    bool loads;
} Mover;

static void move8(Mover *m, u8 *field)
{
    if (m->loads)
        *field = *m->at;
    else
        *m->at = *field;
    m->at++;
}

static void move16(Mover *m, u16 *field)
{
    u8 low = (u8)*field, high = (u8)(*field >> 8);

    move8(m, &low);
    move8(m, &high);
    *field = (u16)(low | high << 8);
}

static void move24(Mover *m, u32 *field)
{
    u16 low = (u16)*field;
    u8 high = (u8)(*field >> 16);

    move16(m, &low);
    move8(m, &high);
    *field = low | (u32)high << 16;
}

static void move_place(Mover *m, s16 *field)
{
    u16 dots = (u16)*field;

    move16(m, &dots);
    *field = (s16)dots;
}

static void move_all(Mover *m, u8 *fields, int count)
{
    for (int i = 0; i < count; i++)
        move8(m, &fields[i]);
}

/* Small numbers, two to a byte, the first one in the upper half. */
static void move_pairs(Mover *m, u8 *fields, int count)
{
    for (int i = 0; i < count; i += 2) {
        u8 both = (u8)(fields[i] << 4 | (fields[i + 1] & 0x0F));

        move8(m, &both);
        if (!m->loads)
            continue;
        fields[i] = both >> 4;
        fields[i + 1] = both & 0x0F;
    }
}

static void skip(Mover *m, int count)
{
    if (!m->loads)
        memset(m->at, 0, (size_t)count);
    m->at += count;
}

/* A place of the bags: armour and weapons with the wearer in bits 6 and 7, items with the count from bit 5 on, in a "New Game +", which
   has more of them, from bit 4 on. */
static void move_pack_place(Mover *m, int number)
{
    PackPlace *place = &g.pack[number];
    bool item = number >= PACK_ITEMS && number < PACK_WEAPONS;
    int shift = item ? plus_game() ? 4 : 5 : 6;
    u8 byte = place->thing;

    if (byte != PACK_FREE && byte != PACK_CLOSED)
        byte |= (u8)((item ? place->count : place->wearer) << shift);
    move8(m, &byte);
    if (!m->loads)
        return;

    *place = (PackPlace){ .thing = byte };
    if (byte == PACK_FREE || byte == PACK_CLOSED)
        return;
    place->thing = byte & ((1 << shift) - 1);
    if (item)
        place->count = byte >> shift;
    else
        place->wearer = byte >> shift;
}

/*
 * @routine C7:56E1 SaveWriteBlock
 * @routine C7:587A SaveLoadBlock
 * WHAT IT DOES: The names, the bags, the money and what goes with them: 128 bytes. The original moves the heroes' values with it
 * too, see move_hero.
 */
static void move_bags(Mover *m)
{
    move_all(m, g.names[0], sizeof g.names);
    for (int place = 0; place < PACK_PLACES; place++)
        move_pack_place(m, place);
    skip(m, 14);
    move24(m, &g.party_money);
    move_all(m, g.pad_setups_chosen, COUNT(g.pad_setups_chosen));
    skip(m, 3);
    move_all(m, g.member_fighting_ways, HEROES);
    move8(m, &g.mana_sword_strength);
    move8(m, &g.hero_weapon_kept);
    move_all(m, g.mana_magic_timers, COUNT(g.mana_magic_timers));
    move_all(m, g.action_grid_chosen, HEROES);
    move_all(m, g.hero_charge_wanted, HEROES);
}

/* The values of a hero that belong to the fighting rules: 128 bytes. */
static void move_hero(Mover *m, Actor *a)
{
    move8(m, &a->kind);
    move8(m, &a->level);
    move16(m, &a->hit_points);
    move16(m, &a->hit_points_most);
    move8(m, &a->magic_points);
    move8(m, &a->magic_points_most);
    move8(m, &a->strength);
    move8(m, &a->agility);
    move8(m, &a->constitution);
    move8(m, &a->intelligence);
    move8(m, &a->wisdom);
    move24(m, &a->experience);
    move16(m, &a->condition);
    move8(m, &a->family);
    move8(m, &a->elements);
    skip(m, 1);                         /* kinds of being the weapon is made against: never had an effect */
    move8(m, &a->weapon_elements);
    move8(m, &a->critical);
    move8(m, &a->hit_percent);
    move8(m, &a->attack);
    move16(m, &a->weapon_ailments);
    move8(m, &a->charge);
    move8(m, &a->weapon_skill);
    move8(m, &a->weapon_magic_left);
    move16(m, &a->condition_before);
    skip(m, 1);                         /* kinds of being, always 0; and so before the next */
    move8(m, &a->weak_elements);
    skip(m, 1);
    move8(m, &a->resisted_elements);
    move8(m, &a->evade_percent);
    move16(m, &a->defence);
    move8(m, &a->magic_evade_percent);
    move16(m, &a->magic_defence);
    move16(m, &a->guarded_ailments);
    move_all(m, a->turn_targets, COUNT(a->turn_targets));

    u8 weapon_magic[2] = { a->sure_criticals, a->weapon_magic };
    move_pairs(m, weapon_magic, 2);
    a->sure_criticals = weapon_magic[0];
    a->weapon_magic = weapon_magic[1];

    move8(m, &a->blow_sound);
    move8(m, &a->magic);
    move8(m, &a->shields);
    move_all(m, a->ailment_timers, AILMENT_TIMERS);
    move8(m, &a->attack_magic_time);
    move8(m, &a->wall_count);
    move8(m, &a->look_timer);
    move8(m, &a->hit_magic_time);
    move8(m, &a->evade_magic_time);
    move8(m, &a->defence_magic_time);
    move16(m, &a->wall_points);
    move8(m, &a->wall_strength);
    move_pairs(m, a->weapon_skills, WEAPON_KINDS);
    move_pairs(m, a->magic_skills, SPIRITS);
    move_all(m, a->spells_known, COUNT(a->spells_known));
    move_all(m, a->weapon_skill_points, WEAPON_KINDS);
    move_all(m, a->magic_skill_points, SPIRITS);
    move_all(m, a->armour, COUNT(a->armour));
    move8(m, &a->weapon_in_hand);

    u8 weapon_type = (u8)(a->weapon_type | (a->second_in_hand ? 0x80 : 0));
    move8(m, &weapon_type);
    a->weapon_type = weapon_type & 0x7F;
    a->second_in_hand = weapon_type & 0x80;

    move8(m, &a->act);
    move8(m, &a->extra_force);
    move8(m, &a->name);
    move8(m, &a->first_weapon);
    move8(m, &a->second_weapon);
    skip(m, 2);
    move8(m, &a->killer);
    move8(m, &a->recharge);
    move16(m, &a->condition_in_force);
    move8(m, &a->attacker);
    move16(m, &a->damage);
    move16(m, &a->healing);
    move8(m, &a->magic_loss);
    move8(m, &a->magic_gain);
    move8(m, &a->ailment_chance);
    move8(m, &a->rest);
    skip(m, 1);
    move8(m, &a->changes);
    move8(m, &a->marks);
    move8(m, &a->effect_turns);
    move_all(m, a->magic_forces, COUNT(a->magic_forces));
    skip(m, 1);
}

/*
 * @routine C7:571E SaveWriteHeads
 * @routine C7:57B1 SaveWriteSix
 * @routine C7:58A8 SaveLoadHeads
 * WHAT IT DOES: Whether the heroes are in the party, and where they stand.
 */
static void move_heads(Mover *m)
{
    for (int hero = 0; hero < HEROES; hero++) {
        Actor *a = &g.actors[hero];

        move8(m, &a->state);
        move8(m, &a->effect_done);
        move_place(m, &a->x);
        move_place(m, &a->y);
    }
}

/*
 * @routine C7:574F SaveWriteLeader
 * @routine C7:58FA SaveLoadLeader
 * WHAT IT DOES: Which hero the leading player had, the first one if nobody led: after loading the first player has him, and nobody
 * else plays.
 * HOW: The leading one of the three has bit 7 set while the menu is open.
 */
static void move_leader(Mover *m)
{
    enum { LEADS = 0x80, HERO = 0x0F };
    u8 leader = 1;

    for (int player = COUNT(g.player_hero_bits) - 1; player >= 0; player--)
        if (g.player_hero_bits[player] & LEADS)
            leader = g.player_hero_bits[player] & HERO;
    move8(m, &leader);
    if (m->loads) {
        g.player_hero_bits[0] = leader;
        g.player_hero_bits[1] = 0;
        g.player_hero_bits[2] = 0;
    }
}

/*
 * @routine C7:56F6 SaveWriteFlags
 * @routine C7:588B SaveLoadFlags
 * @routine C7:5731 SaveWriteThree
 * @routine C7:58D1 SaveLoadThree
 * @routine C7:576F SaveWriteSeventeen
 * @routine C7:5906 SaveLoadSeventeen
 * @routine C7:579F SaveWritePair
 * @routine C7:592E SaveLoadPair
 * @routine C7:5787 SaveWriteTwelve
 * @routine C7:591A SaveLoadEight
 * @routine C7:5948 SaveLoadGrids
 * @routine C7:56D0 SaveWriteLastWord
 * @routine C7:58EB SaveLoadLastWord
 * WHAT IT DOES: The whole game in the order a slot keeps it: the bags, the event flags, the heroes, the settings, the map and
 * a door an event has noted. The two save numbers before the door are left to save.c.
 */
static void move_game(u8 *copy, bool loads)
{
    Mover m = { copy + SAVED_FIRST, loads };

    move_bags(&m);
    move_pairs(&m, g.event_flags, COUNT(g.event_flags));
    for (int hero = 0; hero < HEROES; hero++)
        move_hero(&m, &g.actors[hero]);
    move_heads(&m);
    move_all(&m, g.pad_layouts, COUNT(g.pad_layouts));
    move_leader(&m);
    for (int skin = 0; skin < COUNT(g.skin_main_colour); skin++)
        move16(&m, &g.skin_main_colour[skin]);
    move8(&m, &g.window_skin);
    move16(&m, &g.saved_map);
    move_all(&m, g.skin_backgrounds, COUNT(g.skin_backgrounds));
    move_all(&m, g.member_grid_square, HEROES);
    m.at = copy + SAVED_DOOR;
    move16(&m, &g.door_kept);
}

/* ---- the names in the two languages ---- */

static const u8 OWN_MARK[4] = { 'S', 'O', 'M', '1' };
enum { OWN_LANGUAGE = OWN_FIRST + sizeof OWN_MARK };

/* Of the names, and what stands from one place to another. */
static u16 sum_with_names(const u8 *copy, int from, int to)
{
    u16 sum = 0;

    for (int i = 0; i < HEROES * NAME_CODES; i++)
        sum = (u16)(sum * 31 + copy[SAVED_FIRST + i]);
    for (int i = from; i < to; i++)
        sum = (u16)(sum * 31 + copy[i]);
    return sum;
}

static u16 own_sum(const u8 *copy) { return sum_with_names(copy, OWN_FIRST, OWN_SUM); }

static void write_own(u8 *copy)
{
    memset(&copy[OWN_FIRST], 0, OWN_SUM - OWN_FIRST);
    memcpy(&copy[OWN_FIRST], OWN_MARK, sizeof OWN_MARK);
    copy[OWN_LANGUAGE] = language_of_game();
    for (int hero = 0; hero < HEROES; hero++)
        memcpy(&copy[OWN_NAMES + hero * NAME_CODES], HeroNameTwin(hero), NAME_CODES);
    *(u16le *)&copy[OWN_SUM] = own_sum(copy);
}

static bool has_own(const u8 *copy)
{
    return memcmp(&copy[OWN_FIRST], OWN_MARK, sizeof OWN_MARK) == 0 && data_u16(&copy[OWN_SUM]) == own_sum(copy);
}

/* A save without those comes from a cartridge or from a time before there were two languages. No English name has one of the codes that
   begin kana. */
static bool names_japanese(const u8 *copy)
{
    enum { KANA_FIRST = 0x60, KANA_LAST = 0x7E };

    if (has_own(copy))
        return copy[OWN_LANGUAGE] == 1;
    for (int i = 0; i < HEROES * NAME_CODES; i++)
        if (copy[SAVED_FIRST + i] >= KANA_FIRST && copy[SAVED_FIRST + i] <= KANA_LAST)
            return true;
    return false;
}

/* A hero's name in the language of now, and in the other one. */
static void read_name(const u8 *copy, int hero, u8 name[NAME_CODES], u8 twin[NAME_CODES])
{
    const u8 *kept = &copy[SAVED_FIRST + hero * NAME_CODES], *other = &copy[OWN_NAMES + hero * NAME_CODES];
    bool as_now = names_japanese(copy) == japanese;
    u8 turned[NAME_CODES];

    if (has_own(copy))
        memcpy(turned, other, NAME_CODES);
    else
        HeroNameTurn(kept, turned, !names_japanese(copy));
    memcpy(name, as_now ? kept : turned, NAME_CODES);
    memcpy(twin, as_now ? turned : kept, NAME_CODES);
}

/* ---- a "New Game +" ---- */

static const u8 PLUS_MARK[4] = { 'P', 'L', 'U', '1' };
_Static_assert(PLUS_KEPT + PLUS_BYTES <= PLUS_SUM, "what a \"New Game +\" keeps has no room in a slot");

static void write_plus(u8 *copy)
{
    memset(&copy[PLUS_FIRST], 0, PLUS_SUM + 2 - PLUS_FIRST);
    if (!plus_game())
        return;
    memcpy(&copy[PLUS_FIRST], PLUS_MARK, sizeof PLUS_MARK);
    plus_write(&copy[PLUS_KEPT]);
    *(u16le *)&copy[PLUS_SUM] = sum_with_names(copy, PLUS_FIRST, PLUS_SUM);
}

static bool is_plus(const u8 *copy)
{
    return memcmp(&copy[PLUS_FIRST], PLUS_MARK, sizeof PLUS_MARK) == 0
        && data_u16(&copy[PLUS_SUM]) == sum_with_names(copy, PLUS_FIRST, PLUS_SUM);
}

static void read_plus(const u8 *copy)
{
    if (is_plus(copy))
        plus_read(&copy[PLUS_KEPT]);
    else
        plus_begin(false);
}

/* ---- both ways ---- */

void save_slot_write(u8 *copy)
{
    move_game(copy, false);
    write_own(copy);
    write_plus(copy);
}

void save_slot_load(const u8 *copy)
{
    u8 bytes[SAVED_LAST_MARK];

    read_plus(copy);
    memcpy(bytes, copy, sizeof bytes);
    move_game(bytes, true);
    for (int hero = 0; hero < HEROES; hero++) {
        u8 twin[NAME_CODES];

        read_name(copy, hero, g.names[hero], twin);
        HeroNameTwinSet(hero, twin);
    }
}

/* ---- what the lists show ---- */

/* Places in a copy of what they need. */
enum {
    MONEY = 109, FLAGS = 131, VALUES = 259, HEADS = 643,
    VALUES_SIZE = 128, HEAD_SIZE = 6,
    LEVEL = 1, HIT_POINTS = 2, HIT_POINTS_MOST = 4, MAGIC_POINTS = 6, MAGIC_POINTS_MOST = 7     /* in a hero's values */
};
enum { FLAG_PLACE_HIGH = 0xFD, FLAG_PLACE_LOW = 0xFE };

static u8 saved_flag(const u8 *copy, int flag)
{
    u8 both = copy[FLAGS + flag / 2];

    return flag & 1 ? both & 0x0F : both >> 4;
}

/*
 * @routine C0:2A14 SaveCountMana
 * WHAT IT DOES: Counts the Mana Seeds with the value 1 in a saved game.
 */
static u8 SaveCountMana(const u8 *copy)
{
    u8 count = 0;

    for (int seed = 0; seed < 8; seed++)
        count += saved_flag(copy, FLAG_MANA_SEEDS + seed) == 1;
    return count;
}

void save_slot_look(const u8 *copy, SavedGame *shown)
{
    enum { NAME_OF_PLACE = 0x7F, SAVE_NUMBER = 0x7F };      /* the original loses the bit above them */

    for (int hero = 0; hero < HEROES; hero++) {
        SavedMember *who = &shown->members[hero];
        const u8 *values = &copy[VALUES + hero * VALUES_SIZE];
        u8 twin[NAME_CODES];

        who->in_party = copy[HEADS + hero * HEAD_SIZE] == 1;
        read_name(copy, hero, who->name, twin);
        who->level = values[LEVEL];
        who->hp = data_u16(&values[HIT_POINTS]);
        who->hp_most = data_u16(&values[HIT_POINTS_MOST]);
        who->mp = values[MAGIC_POINTS];
        who->mp_most = values[MAGIC_POINTS_MOST];
    }
    shown->money = u24_value(*(const u24le *)&copy[MONEY]);
    shown->place = (u8)(saved_flag(copy, FLAG_PLACE_HIGH) << 4 | saved_flag(copy, FLAG_PLACE_LOW)) & NAME_OF_PLACE;
    shown->number = copy[SAVED_NUMBER] & SAVE_NUMBER;
    shown->mana = SaveCountMana(copy);
    shown->plus = is_plus(copy);
}

const u8 *save_slot_armour(const u8 *copy, int hero)
{
    enum { ARMOUR = 96 };                       /* in a hero's values */

    return &copy[VALUES + hero * VALUES_SIZE + ARMOUR];
}

/*
 * @routine C0:29FC StatusCountMana
 * WHAT IT DOES: Counts the Mana Seeds with the value 1, which the status screen shows as Mana power.
 */
u8 StatusCountMana(void)
{
    u8 count = 0;

    for (int seed = 0; seed < 8; seed++)
        count += g.event_flags[FLAG_MANA_SEEDS + seed] == 1;
    return count;
}

SavedGame save_shown_now(void)
{
    u8 slot[SLOT_USED] = { 0 };
    SavedGame now;

    memset(&now, 0, sizeof now);
    save_slot_write(slot);
    save_slot_look(slot, &now);
    for (int hero = 0; hero < HEROES; hero++) {
        now.members[hero].in_party = g.actors[hero].state != 0;
        memcpy(now.members[hero].name, g.names[hero], sizeof now.members[hero].name);
    }
    return now;
}
