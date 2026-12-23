/* strikes.c: see strikes.h. */
#include "plus/strikes.h"

#include "engine/objects.h"
#include "input/controls.h"
#include "plus/plus.h"
#include "plus/plus_data.h"

/* Which directions are held. */
typedef enum Held { HELD_NONE, HELD_ONE, HELD_SLANT_UP, HELD_SLANT_DOWN, HELD_KINDS } Held;

/* A blow: an animation of the weapon, or one of plus/scripts.inc, marked, by the number of its first script. */
enum { OWN = 0x80 };
#define SCRIPT_OF(name) (OWN | SCRIPT_##name)

enum { ROW_BOW = 5, ROW_MOOGLE = 8, ROW_PYGMY, ROWS };
static const u8 blows[ROWS][HELD_KINDS] = {
    { SCRIPT_OF(PUNCH_UP), SCRIPT_OF(KICK_UP), SCRIPT_OF(KICK_UP), SCRIPT_OF(KICK_UP) },                                    /* glove */
    { 2, SCRIPT_OF(SWORD_THRUST_UP), SCRIPT_OF(SWORD_THRUST_SLANT_UP), SCRIPT_OF(SWORD_THRUST_SLANT_DOWN) },                /* sword */
    { SCRIPT_OF(AXE_SLASH_UP), SCRIPT_OF(AXE_CHOP_UP), SCRIPT_OF(AXE_CHOP_UP), SCRIPT_OF(AXE_CHOP_UP) },                    /* axe */
    { 1, SCRIPT_OF(SPEAR_THRUST_UP), SCRIPT_OF(SPEAR_THRUST_UP), SCRIPT_OF(SPEAR_THRUST_UP) },                              /* spear */
    { 2, 1, 1, 1 },                                                                                                        /* whip */
    { SCRIPT_OF(ARROW_RAIN_UP), 1, 1, 1 },                                                                                 /* bow */
    { 1, SCRIPT_OF(QUICK_THROW_UP), SCRIPT_OF(QUICK_THROW_UP), SCRIPT_OF(QUICK_THROW_SLANT_DOWN) },                         /* boomerang */
    { 1, SCRIPT_OF(JAVELIN_STAB_UP), SCRIPT_OF(JAVELIN_STAB_UP), SCRIPT_OF(JAVELIN_STAB_UP) },                              /* javelin */
    { 12, 1, 1, 1 },                                                                                                       /* a moogle */
    { 0, 1, 1, 1 }                                                                                                         /* a pygmy */
};
static const u8 bow_turned_over[HELD_KINDS] = { 1, SCRIPT_OF(ARROW_RAIN_UP), SCRIPT_OF(ARROW_RAIN_UP), SCRIPT_OF(ARROW_RAIN_UP) };

static Held held_by(int player)
{
    const u16 held = g.pads_held[player];

    if (!(held & (BUTTON_LEFT | BUTTON_RIGHT)))
        return held & (BUTTON_UP | BUTTON_DOWN) ? HELD_ONE : HELD_NONE;
    return held & BUTTON_DOWN ? HELD_SLANT_DOWN : held & BUTTON_UP ? HELD_SLANT_UP : HELD_ONE;
}

/* The row of `blows` for what he holds, or for what he has become; none: -1. */
static int row_of(const Actor *hero)
{
    enum { FIRST_HERO = 0x80, FIRST_MOOGLE = 0xF0, FIRST_PYGMY = 0xF6, LAST_PYGMY = 0xF8 };

    if (hero->kind >= FIRST_HERO && hero->kind < FIRST_HERO + HEROES)
        return hero->weapon_type < WEAPON_KINDS ? hero->weapon_type : -1;
    if (hero->kind < FIRST_MOOGLE || hero->kind > LAST_PYGMY)
        return -1;
    return hero->kind < FIRST_PYGMY ? ROW_MOOGLE : ROW_PYGMY;
}

bool plus_strikes(const Actor *hero)
{
    enum { STRIKES_AS_HE_CAN = 0xCD73 };        /* ailments */

    return hero->player != 0 && !(hero->condition & STRIKES_AS_HE_CAN);
}

void plus_strike(Actor *hero)
{
    const int row = row_of(hero);
    const Held held = held_by(hero->player - 1);
    const u8 blow = row < 0 ? 0 : row == ROW_BOW && plus(PLUS_ALTERNATE_ATTACK_SET) ? bow_turned_over[held] : blows[row][held];

    hero->strike_shown = blow & OWN ? (blow & ~OWN) + 1 : 0;
    hero->animation = blow & OWN ? 0 : blow;
}

const u8 *plus_strike_script(Actor *a)
{
    enum { SHOWS_ANOTHER = 0xDF70, WAY = 0x0F };        /* ailments, among them those that make another being of him */

    if (a->strike_shown == 0)
        return NULL;
    if (a->deed != DEED_STRIKES || (a->condition & SHOWS_ANOTHER)) {
        a->strike_shown = 0;
        return NULL;
    }

    const PlusScript script = a->strike_shown - 1;
    const bool one_for_all = script == SCRIPT_SWORD_THRUST_SLANT_UP || script == SCRIPT_SWORD_THRUST_SLANT_DOWN
                             || script == SCRIPT_QUICK_THROW_SLANT_DOWN;

    return plus_script(one_for_all ? script : script + (a->facing & WAY));
}

bool plus_strike_rains(const Actor *hero) { return hero->strike_shown == SCRIPT_ARROW_RAIN_UP + 1; }

bool plus_strike_quick(const Actor *hero)
{
    return hero->strike_shown == SCRIPT_QUICK_THROW_UP + 1 || hero->strike_shown == SCRIPT_QUICK_THROW_SLANT_DOWN + 1;
}

u16 plus_falls_above(Actor *struck, u16 damage, u16 most)
{
    enum { GLOVE, SWORD, AXE, SPEAR, WHIP, BOW, BOOMERANG, JAVELIN };

    if (struck->attacker >= HEROES || (struck->marks & MARK_BOSS))
        return most;

    const Actor *hero = &g.actors[struck->attacker];

    switch (hero->weapon_type) {
    case GLOVE:                                 /* always, and he flies away */
        struck->facing = facing_opposite(hero->facing);
        return 0;
    case WHIP:                                  /* always, and he is drawn nearer */
        struck->facing = hero->facing;
        return 0;
    case AXE:
    case BOOMERANG:
        return most;
    default:
        if (damage > most)
            struck->facing = facing_opposite(hero->facing);
        return most;
    }
}
