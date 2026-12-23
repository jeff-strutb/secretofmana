/* What an actor's ailments make of his look: the shape of his body and of what he holds. */
#include "engine/ailments.h"

#include "menu/actor_values.h"
#include "menu/status_random.h"
#include "plus/plus.h"

/* Kinds of body that ailments give. */
enum {
    BODY_MOOGLE = 0x70, BODY_TINY_MOOGLE = 0x73, BODY_TINY = 0x76,      /* added to a hero's name: one for each hero */
    BODY_SNOWMAN = 0x83, BODY_SNOWMAN_IN_FIGHT = 0x54,                                                /* an enemy's */
    BODY_DEAD = 0xE4,                                                   /* and the hero's number */
    BODY_PETRIFIED = 0xEC, BODY_FROZEN = 0xEE                           /* a hero's; one more: a tiny one's */
};

/*
 * What stands in the place of the weapon (Actor.weapon_in_hand). The heroes and the enemies that hold things as they do have
 * pictures of their own; other enemies have only some, and nothing for the rest.
 */
enum {
    HELD_NOTHING = 0x00,
    HELD_NOTHING_BY_HERO = 0xF1,
    HELD_BALLOONS_ENEMY = 0xF2,         /* to 0xF4, by the level of the spell */
    HELD_BARREL_ENEMY = 0xF5,
    HELD_FIRE_ENEMY = 0xF6,
    HELD_BALLOONS = 0xF7,               /* to 0xF9 */
    HELD_TINY = 0xFA,
    HELD_BARREL = 0xFB,                 /* one more, and with fire too: a tiny one's */
    HELD_FIRE = 0xFD,
    HELD_JUST_DIED = 0xFF
};
enum { TIME_TO_LIE_DOWN = 0x1E };       /* turns until StatusTimers gives one who has died HELD_NOTHING_BY_HERO */

static bool is_tiny(const Actor *a)
{
    return (a->condition & AILMENT_TINY) != 0;
}

/* The weapon he has when nothing ails him. */
static u8 own_weapon(const Actor *a)
{
    return a->second_in_hand ? a->second_weapon : a->first_weapon;
}

static u8 hero_body(const Actor *a)
{
    if (a->condition & AILMENT_PETRIFIED)
        return (u8)(BODY_PETRIFIED + is_tiny(a));
    if (a->condition & AILMENT_FROZEN)
        return (u8)(BODY_FROZEN + is_tiny(a));
    if (a->condition & AILMENT_DEAD)
        return (u8)(BODY_DEAD + actor_number(a));
    if (a->condition & AILMENT_MOOGLE)
        return (u8)(a->name + (is_tiny(a) ? BODY_TINY_MOOGLE : BODY_MOOGLE));
    if (is_tiny(a))
        return (u8)(a->name + BODY_TINY);
    return a->name;
}

/*
 * @routine C8:E52F StatusLookSetBody
 * WHAT IT DOES: Gives an actor the shape that goes with his ailments. An enemy keeps his when he dies; the ailment that makes
 * another of him draws one of eight, and his values and what he holds are worked out for it.
 */
void StatusLookSetBody(Actor *a)
{
    enum { OTHER_SHAPES = 8 };
    u8 body;

    if (a->marks & MARK_HERO) {
        body = hero_body(a);
    } else if (a->condition & AILMENT_DEAD) {
        return;
    } else if (a->condition & AILMENT_FROZEN) {
        body = plus(PLUS_KILLABLE_SNOWMEN) ? BODY_SNOWMAN_IN_FIGHT : BODY_SNOWMAN;
    } else if (a->condition & AILMENT_OTHER_SHAPE) {
        a->kind = data.changed_enemy_shapes[StatusRandom() % OTHER_SHAPES];
        a->changes |= CHANGED_ALL;
        StatusActorUpdate(a);
        a->weapon_in_hand = own_weapon(a);
        return;
    } else {
        body = a->name;
    }

    if (body != a->kind) {
        a->kind = body;
        a->changes |= CHANGED_KIND;
    }
}

/* What an actor who lives has in his hands, or in their place. */
static u8 held_by_ailments(const Actor *a)
{
    bool as_hero = (a->marks & (MARK_HERO | MARK_SPECIAL)) != 0;

    if (a->condition & AILMENT_ON_FIRE)
        return as_hero ? (u8)(HELD_FIRE + is_tiny(a)) : HELD_FIRE_ENEMY;
    if (a->condition & AILMENT_BALLOON) {
        int size = g.magic_level >= 8 ? 2 : g.magic_level >= 4 ? 1 : 0;

        return (u8)((as_hero ? HELD_BALLOONS : HELD_BALLOONS_ENEMY) + size);
    }
    if (a->condition & (AILMENT_MOOGLE | AILMENT_PETRIFIED | AILMENT_FROZEN))
        return as_hero ? HELD_NOTHING_BY_HERO : HELD_NOTHING;
    if (a->condition & AILMENT_BARREL)
        return as_hero ? (u8)(HELD_BARREL + is_tiny(a)) : HELD_BARREL_ENEMY;
    if (is_tiny(a))
        return HELD_TINY;
    return own_weapon(a);
}

/*
 * @routine C8:E5FF StatusLookSetHeld
 * @routine C8:E5FB StatusLookSetHeldFar
 * WHAT IT DOES: Gives an actor the number of what he holds, or of the picture that stands in its place, by his ailments. A
 * great enemy keeps what he has, and so does a dead one of those that hold things as the heroes do.
 */
void StatusLookSetHeld(Actor *a)
{
    enum { FROM_BALLOON_ON = 0xFF00 };
    u8 held;

    if (a->marks & MARK_BOSS)
        return;
    if (!(a->condition & AILMENT_DEAD)) {
        held = held_by_ailments(a);
    } else if (a->marks & MARK_HERO) {
        held = HELD_NOTHING_BY_HERO;
        if (g.rules_ailments_begun & FROM_BALLOON_ON) {        /* he has only now died */
            a->look_timer = TIME_TO_LIE_DOWN;
            a->show_number = 0;
            held = HELD_JUST_DIED;
        }
    } else if (a->marks & MARK_SPECIAL) {
        return;
    } else {
        held = HELD_NOTHING;
    }

    if (held != a->weapon_in_hand) {
        a->weapon_in_hand = held;
        a->changes |= CHANGED_LOOK;
    }
}
