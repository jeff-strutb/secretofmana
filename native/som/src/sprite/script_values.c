/* The scripts of actors: tests and changes of the values in an actor's record, and tests of its place. */
#include <stdio.h>
#include <stdlib.h>

#include "data/data.h"
#include "engine/object_tiles.h"
#include "menu/status_random.h"
#include "plus/plus.h"
#include "sprite/script_commands.h"

/* Neither version has a script that comes here. */
static _Noreturn void bad_script(const char *what, int number)
{
    fprintf(stderr, "An actor's script speaks of %s %d, which does not exist.\n", what, number);
    exit(EXIT_FAILURE);
}

Actor *script_actor(int number)
{
    if (number < 0 || number >= ACTORS)
        bad_script("actor", number);
    return &g.actors[number];
}

/* ---- whose value ---- */

/* Who is meant; NULL for a target that is nobody. */
static Actor *whose(Actor *a, u8 who)
{
    u8 number = who;

    if (who == WHOSE_SELF)
        return a;
    if (who == WHOSE_FIRST_TARGET || who == WHOSE_SECOND_TARGET) {
        number = a->turn_targets[who - WHOSE_FIRST_TARGET];
        if (number == ACTOR_NOBODY)
            return NULL;
    }
    return script_actor(number);
}

/* A value of a byte, or the byte of a word that is meant. */
static u8 byte_of(const Actor *a, u8 field)
{
    switch ((ScriptField)field) {
    case FIELD_KIND:
        return a->kind;
    case FIELD_LEVEL:
        return a->level;
    case FIELD_HIT_POINTS:
        return (u8)a->hit_points;
    case FIELD_HIT_POINTS_HIGH:
        return (u8)(a->hit_points >> 8);
    case FIELD_HIT_POINTS_MOST_LOW:
        return (u8)a->hit_points_most;
    case FIELD_MAGIC_POINTS:
        return a->magic_points;
    case FIELD_CONDITION:
        return (u8)a->condition;
    case FIELD_CONDITION_HIGH:
        return (u8)(a->condition >> 8);
    case FIELD_WEAPON_AILMENTS:
        return (u8)a->weapon_ailments;
    case FIELD_WEAPON_MAGIC_LEFT:
        return a->weapon_magic_left;
    case FIELD_GUARDED_AILMENTS:
        return (u8)a->guarded_ailments;
    case FIELD_GUARDED_AILMENTS_HIGH:
        return (u8)(a->guarded_ailments >> 8);
    case FIELD_FIRST_TARGET:
        return a->turn_targets[0];
    case FIELD_WEAPON_MAGIC:
        return (u8)(a->sure_criticals << 4 | a->weapon_magic);
    case FIELD_SHIELDS:
        return a->shields;
    case FIELD_WALL_COUNT:
        return a->wall_count;
    case FIELD_EVADE_MAGIC_TIME:
        return a->evade_magic_time;
    case FIELD_WALL_POINTS:
        return (u8)a->wall_points;
    case FIELD_CHEST_OUTCOME:
        return a->chest_outcome;
    case FIELD_WEAPON_TYPE:
        return (u8)(a->second_in_hand << 7 | a->weapon_type);
    case FIELD_NAME:
        return a->name;
    case FIELD_RECHARGE:
        return a->recharge;
    case FIELD_FIGHTING_WAY:
        break;
    }
    bad_script("value", field);
}

static u16 word_of(const Actor *a, u8 field)
{
    switch (field) {
    case FIELD_HIT_POINTS:
        return a->hit_points;
    case FIELD_CONDITION:
        return a->condition;
    case FIELD_WEAPON_AILMENTS:
        return a->weapon_ailments;
    case FIELD_GUARDED_AILMENTS:
        return a->guarded_ailments;
    case FIELD_WALL_POINTS:
        return a->wall_points;
    }
    bad_script("value", field);
}

static void set_byte(Actor *a, u8 field, u8 value)
{
    switch (field) {
    case FIELD_MAGIC_POINTS:
        a->magic_points = value;
        return;
    case FIELD_CONDITION_HIGH:
        a->condition = (u16)(value << 8 | (a->condition & 0xFF));
        return;
    case FIELD_GUARDED_AILMENTS:
        a->guarded_ailments = (u16)((a->guarded_ailments & 0xFF00) | value);
        return;
    case FIELD_GUARDED_AILMENTS_HIGH:
        a->guarded_ailments = (u16)(value << 8 | (a->guarded_ailments & 0xFF));
        return;
    case FIELD_RECHARGE:
        a->recharge = value;
        return;
    }
    bad_script("a change of value", field);
}

/* An original mistake: many scripts ask for a value of a target without a look whether there is one. Nobody's record, by his
   number 0xFF, is where the colours of the sprites were loaded, from the first of the fifth palette on: such a script goes by the
   map's colours. */
static u8 byte_of_nobody(int field)
{
    enum { FIRST_COLOUR = 64 };
    u16 colour = g.sprite_palettes_plain[FIRST_COLOUR + field / 2];

    return (u8)(field % 2 != 0 ? colour >> 8 : colour);
}

/* How the hero fights by himself. A person who looks like a hero has the same script. The girl among the enemies on map 38 is
   actor 3, for whom the original finds the byte behind the three of the heroes. */
static u8 fighting_way(const Actor *a)
{
    int hero = actor_number(a) & 3;

    return hero < HEROES ? g.member_fighting_ways[hero] : g.mana_sword_strength;
}

static u8 byte_meant(Actor *a, const ScriptStep *step)
{
    const Actor *who;

    if (step->own[0] == WHOSE_PARTY && step->own[1] == FIELD_FIGHTING_WAY)
        return fighting_way(a);
    who = whose(a, step->own[0]);
    return who != NULL ? byte_of(who, step->own[1]) : byte_of_nobody(step->own[1]);
}

static u16 word_meant(Actor *a, const ScriptStep *step)
{
    const Actor *who = whose(a, step->own[0]);
    u8 field = step->own[1];

    return who != NULL ? word_of(who, field) : (u16)(byte_of_nobody(field) | byte_of_nobody(field + 1) << 8);
}

/* ---- commands on values ---- */

/*
 * @routine C1:1FEB ActorScriptFindValue
 * @routine C1:2042 ActorScriptIfBitsClear
 * WHAT IT DOES: Command 0x2D: none of the bits in the script is set in a value.
 */
bool script_if_bits_clear(Actor *a, const ScriptStep *step)
{
    return (byte_meant(a, step) & step->own[2]) == 0;
}

/*
 * @routine C1:205A ActorScriptIfBitsSet
 * WHAT IT DOES: Command 0x2E: one of the bits in the script is set.
 */
bool script_if_bits_set(Actor *a, const ScriptStep *step)
{
    return (byte_meant(a, step) & step->own[2]) != 0;
}

/*
 * @routine C1:2072 ActorScriptIfAtLeast
 * WHAT IT DOES: Command 0x2F: a value is not below the number in the script.
 */
bool script_if_at_least(Actor *a, const ScriptStep *step)
{
    return byte_meant(a, step) >= step->own[2];
}

/*
 * @routine C1:208A ActorScriptIfAtMost
 * WHAT IT DOES: Command 0x30: a value is not above the number in the script.
 */
bool script_if_at_most(Actor *a, const ScriptStep *step)
{
    /* a weapon that does not recharge gives a script nothing to wait for: two times in three it goes on */
    if (plus(PLUS_TURBO_MODE) && step->own[1] == FIELD_RECHARGE)
        return StatusRandomBelow(3) != 0;
    return byte_meant(a, step) <= step->own[2];
}

/*
 * @routine C1:20A4 ActorScriptIfWordBitsClear
 * WHAT IT DOES: Commands 0xBA to 0xBD: the same four with values of two bytes.
 */
bool script_if_word_bits_clear(Actor *a, const ScriptStep *step)
{
    return (word_meant(a, step) & data_u16(step->own + 2)) == 0;
}

/*
 * @routine C1:20BE ActorScriptIfWordBitsSet
 */
bool script_if_word_bits_set(Actor *a, const ScriptStep *step)
{
    return (word_meant(a, step) & data_u16(step->own + 2)) != 0;
}

/*
 * @routine C1:20D8 ActorScriptIfWordAtLeast
 */
bool script_if_word_at_least(Actor *a, const ScriptStep *step)
{
    return word_meant(a, step) >= data_u16(step->own + 2);
}

/*
 * @routine C1:20F2 ActorScriptIfWordAtMost
 */
bool script_if_word_at_most(Actor *a, const ScriptStep *step)
{
    return word_meant(a, step) <= data_u16(step->own + 2);
}

/* Whose value is changed: somebody's. */
static Actor *who_is_changed(Actor *a, const ScriptStep *step)
{
    Actor *who = whose(a, step->own[0]);

    if (who == NULL)
        bad_script("a change of value of actor", ACTOR_NOBODY);
    return who;
}

/*
 * @routine C1:210E ActorScriptSetBits
 * WHAT IT DOES: Command 0xDA: sets the bits in the script in a value.
 */
ScriptEnd script_set_bits(Actor *a, const ScriptStep *step)
{
    Actor *who = who_is_changed(a, step);

    set_byte(who, step->own[1], byte_of(who, step->own[1]) | step->own[2]);
    return GO_ON;
}

/*
 * @routine C1:2124 ActorScriptKeepBits
 * WHAT IT DOES: Command 0xDB: clears all other bits of a value.
 */
ScriptEnd script_keep_bits(Actor *a, const ScriptStep *step)
{
    Actor *who = who_is_changed(a, step);

    set_byte(who, step->own[1], byte_of(who, step->own[1]) & step->own[2]);
    return GO_ON;
}

/*
 * @routine C1:213A ActorScriptSetValue
 * WHAT IT DOES: Command 0xDC: gives a value the number in the script.
 */
ScriptEnd script_set_value(Actor *a, const ScriptStep *step)
{
    set_byte(who_is_changed(a, step), step->own[1], step->own[2]);
    return GO_ON;
}

/*
 * @routine C1:2226 ActorScriptIfChargeWanted
 * WHAT IT DOES: Command 0xF2: with 0 in the script, a hero's weapon is charged as far as the player has set for him; with any
 * other number, it is not.
 * HOW: For the girl on map 38 (fighting_way) the original finds a byte that nothing sets: 0.
 */
bool script_if_charge_wanted(Actor *a, const ScriptStep *step)
{
    int hero = actor_number(a) & 3;
    u8 wanted = hero < HEROES ? g.hero_charge_wanted[hero] : 0;
    bool charged = wanted <= a->charge;

    return charged == (step->own[0] == 0);
}

/* ---- places ---- */

typedef struct Seen { s16 x, line; } Seen;

/* Nobody's place on the screen (byte_of_nobody): three of the map's colours. */
static Seen place_of_nobody(void)
{
    enum { ACROSS = 16, DOWN = 17, HEIGHT = 34 };

    return (Seen){ (s16)g.map_colours[ACROSS], (s16)(g.map_colours[DOWN] - (g.map_colours[HEIGHT] >> 8)) };
}

/* The place of "actor 0x41", for script_if_off_screen: three numbers of the tiles that were unpacked for actor 4. */
static Seen place_in_tiles(void)
{
    const Actor *owner = &g.actors[4];
    const u8 *places = ObjectTile(owner, 17);
    const u8 *height = ObjectTile(owner, 18) + 5;

    return (Seen){ (s16)data_u16(places), (s16)(data_u16(places + 2) - *height) };
}

static bool is_on_screen(Actor *a, const ScriptStep *step)
{
    enum { LEFT = 8, RIGHT = 0xF8, TOP = 8, BOTTOM = 0xD8 };
    enum { INSIDE_A_COMMAND = 0x41 };
    Seen seen;

    if (step->call.nobody_on_screen)
        return false;
    if (step->own[0] == INSIDE_A_COMMAND) {
        seen = place_in_tiles();
    } else {
        const Actor *who = whose(a, step->own[0]);

        seen = who != NULL ? (Seen){ who->screen_x, (s16)ActorSeenLine(who) } : place_of_nobody();
    }
    return seen.x >= LEFT && seen.x <= RIGHT && seen.line >= TOP && seen.line <= BOTTOM;
}

/*
 * @routine C1:2194 ActorScriptIfOnScreen
 * WHAT IT DOES: Command 0x5F: the actor named in the script is on the screen, 8 to 0xF8 across and 8 to 0xD8 down.
 */
bool script_if_on_screen(Actor *a, const ScriptStep *step)
{
    return is_on_screen(a, step);
}

/*
 * @routine C1:21DD ActorScriptIfOffScreen
 * WHAT IT DOES: Command 0x60: the actor named in the script is not on the screen.
 * HOW: The script of kinds 0x54 and 0x83, a frozen enemy, begins with a test of seven bytes. Started over it begins at the
 * fourth, and these bytes ask whether actor 0x41 is off the screen. What lies there decides whether the enemy walks round in
 * a square or stands still from then on.
 */
bool script_if_off_screen(Actor *a, const ScriptStep *step)
{
    return !is_on_screen(a, step);
}

static bool has_moved(const Actor *a)
{
    return a->screen_x != a->kept_x || ActorSeenLine(a) != a->kept_line;
}

/*
 * @routine C1:214D ActorScriptIfMoved
 * WHAT IT DOES: Command 0x9D: the actor has moved since the script last kept its place.
 */
bool script_if_moved(Actor *a, const ScriptStep *step)
{
    (void)step;
    return has_moved(a);
}

/*
 * @routine C1:2168 ActorScriptIfNotMoved
 * WHAT IT DOES: Command 0x9E: it has not.
 */
bool script_if_not_moved(Actor *a, const ScriptStep *step)
{
    (void)step;
    return !has_moved(a);
}

/*
 * @routine C1:2183 ActorScriptKeepPlace
 * WHAT IT DOES: Command 0x9F: keeps the actor's place on the screen, to test later whether it moved.
 */
ScriptEnd script_keep_place(Actor *a, const ScriptStep *step)
{
    (void)step;
    a->kept_x = a->screen_x;
    a->kept_line = (s16)ActorSeenLine(a);
    return GO_ON;
}
