/* event_actors.c: event orders for one hero or actor: joining and leaving, healing, walking, animations, values of his record. */
#include "engine/event_orders.h"

#include <stdio.h>
#include <stdlib.h>

#include "engine/health_frames.h"
#include "engine/object_rest.h"
#include "engine/objects.h"
#include "engine/party_health.h"
#include "engine/players.h"
#include "sprite/script_run.h"

/* An event that belongs to nobody has the boy there, as in the original. */
Actor *EventOwner(void)
{
    return g.event_object != NULL ? g.event_object : &g.actors[BOY];
}

Actor *EventWhom(u8 who)
{
    enum { OWNER = 0x80 };

    if (who == 0) {
        return g.led_hero;
    }
    return who >= OWNER ? EventOwner() : &g.actors[who - 1];
}

/*
 * @routine C1:ECA0 EventOrderJoin
 * WHAT IT DOES: Event order $2B: a hero, by his number from 0, joins the party.
 * HOW: He is put where the event's actor stands, at rest, on the led hero's plane and turned the other way round than he. Then his
 * script starts and the status line is made again.
 */
EventGoes EventOrderJoin(const u8 *order)
{
    Actor *hero = &g.actors[order[1] & 0x0F];
    const Actor *at = EventOwner();
    const Actor *led = g.led_hero;

    hero->state = ACTOR_IN_PLAY;
    hero->effect_done = 0;
    hero->x = at->x;
    hero->y = at->y;
    hero->speed_x = 0;
    hero->speed_y = 0;
    hero->rise = 0;
    EventPass(2);
    hero->plane = led->plane;
    hero->priority = led->priority;
    hero->tile = led->tile;
    hero->facing = facing_opposite(led->facing);
    hero->animated = ANIMATE_ANEW;
    ActorScriptStart(hero, hero->kind);
    ScreenHealthRebuild();
    return EVENT_RESTS;
}

/*
 * @routine C1:ED01 EventOrderLeave
 * WHAT IT DOES: Event order $2C: a hero, by his number from 0, leaves the party. A player who led him is given another one.
 */
EventGoes EventOrderLeave(const u8 *order)
{
    Actor *hero = &g.actors[order[1] & 0x0F];

    hero->state = ACTOR_OUT_OF_PLAY;
    hero->effect_done = 0;
    EventPass(2);
    if (hero->player != 0) {
        int player = hero->player - 1;

        hero->player = 0;
        g.player_hero_bits[player] = 0;
        PartyJoinOrLeave(player);
    }
    ScreenHealthRebuild();
    return EVENT_RESTS;
}

/*
 * @routine C1:EE83 EventCure
 * WHAT IT DOES: Gives a hero back his magic points or his hit points, or cures him, by the top bits of the order's byte.
 */
static void heal(Actor *hero, u8 what)
{
    enum { MAGIC_POINTS = 0x80, CURE = 0x40 };

    if (what & MAGIC_POINTS) {
        hero->magic_points = hero->magic_points_most;
    } else if (what & CURE) {
        ObjectTurnBefell(hero, true);
    } else {
        hero->hit_points = hero->hit_points_most;
    }
}

/*
 * @routine C1:EDEF EventOrderHeal
 * WHAT IT DOES: Event order $2F: gives heroes back their hit points or magic points, or cures them.
 * HOW: The rest of the byte says who: 0 the led hero, 1 to 3 one hero, more all three. Behind bit 7, bit 6 is a part of that too.
 */
EventGoes EventOrderHeal(const u8 *order)
{
    u8 what = order[1];
    int who = what & (what & 0x80 ? 0x7F : 0x3F);

    EventPass(2);
    if (who == 0) {
        heal(g.led_hero, what);
    } else if (who <= HEROES) {
        heal(&g.actors[who - 1], what);
    } else {
        for (int i = 0; i < HEROES; i++) {
            heal(&g.actors[i], what);
        }
    }
    return EVENT_GOES_ON;
}

/*
 * @routine C1:EFDF EventOrderShowHealth
 * WHAT IT DOES: Event order $35: shows the hit points as they are now.
 */
EventGoes EventOrderShowHealth(const u8 *order)
{
    (void)order;
    EventPass(1);
    ScreenHealthWrite();
    return EVENT_RESTS;
}

/*
 * @routine C1:EEAF EventStartAnimation
 * WHAT IT DOES: Brings somebody to rest and gives him an animation. A hero who is a statue, of stone or of ice, has only the first, that of
 * standing: in any other the game would go astray.
 */
static void EventStartAnimation(const u8 *order, u8 deed, bool event_waits)
{
    enum { FIRST_STATUE = 0xEC, LAST_STATUE = 0xEF };
    Actor *a = EventWhom(order[1]);
    bool statue = actor_is_hero(a) && a->kind >= FIRST_STATUE && a->kind <= LAST_STATUE;

    EventPass(3);
    ObjectBringToRest(a);
    if (!statue) {
        a->deed = deed;
    }
    a->animation = statue ? 0 : order[2];
    a->animated = ANIMATE_ANEW;
    a->event_waits = event_waits;
}

/*
 * @routine C1:EEA9 EventOrderAnimate
 * WHAT IT DOES: Event order $31: who and an animation, for whose end the event can wait.
 */
EventGoes EventOrderAnimate(const u8 *order)
{
    EventStartAnimation(order, DEED_POSE, true);
    return EVENT_GOES_ON;
}

/*
 * @routine C1:EFD1 EventOrderAnimateFree
 * WHAT IT DOES: Event order $34: who and an animation that goes on and on, so that the event cannot wait for it.
 */
EventGoes EventOrderAnimateFree(const u8 *order)
{
    EventStartAnimation(order, DEED_EVENT_POSE, false);
    return EVENT_GOES_ON;
}

/*
 * @routine C1:EEEA EventOrderWalk
 * WHAT IT DOES: Event order $32: lets somebody walk two dots a frame, or only turn.
 * HOW: Behind who stands a byte with the way in its top two bits, up, down, right, left, and the number of frames; with none he turns
 * and stays. One who is no hero gets the walking animation too, or the standing one if he only turns; with TRAIT_NO_WALK or
 * TRAIT_FACES_UP it is always the standing one, and with the latter he always faces up.
 */
EventGoes EventOrderWalk(const u8 *order)
{
    enum { SPEED = 2, FRAMES = 0x3F, WAY_AT = 6, STANDS = 0, WALKS = 1 };
    static const struct { s8 across, down; u8 facing; } ways[4] = {
        { 0, -SPEED, FACING_UP }, { 0, SPEED, FACING_DOWN }, { SPEED, 0, FACING_RIGHT }, { -SPEED, 0, FACING_LEFT }
    };
    Actor *a = EventWhom(order[1]);
    int way = order[2] >> WAY_AT;
    u8 frames = order[2] & FRAMES;
    bool moves = frames != 0;

    EventPass(3);
    a->deed = DEED_NONE;
    a->slant = 0;
    a->stun = moves ? frames : 1;
    a->walking = false;
    a->event_waits = true;
    a->speed_x = moves ? ways[way].across : 0;
    a->speed_y = moves ? ways[way].down : 0;
    a->facing = ways[way].facing;

    if (actor_number(a) >= HEROES) {
        a->animated = ANIMATE_ANEW;
        if (a->body_traits & (TRAIT_FACES_UP | TRAIT_NO_WALK)) {
            if (a->body_traits & TRAIT_FACES_UP) {
                a->facing = FACING_UP;
            }
            a->animation = STANDS;
        } else {
            a->animation = moves ? WALKS : STANDS;
        }
    }
    return EVENT_GOES_ON;
}

/* ---- values of a record ---- */

static _Noreturn void no_such_value(u8 which)
{
    fprintf(stderr, "An event speaks of the value %d of an actor, which does not exist.\n", which);
    exit(EXIT_FAILURE);
}

static u16 with_low(u16 word, u8 low) { return (u16)((word & 0xFF00) | low); }
static u16 with_high(u16 word, u8 high) { return (u16)((word & 0x00FF) | high << 8); }

enum { SECOND_WEAPON = 0x80 };          /* in VALUE_WEAPON_TYPE */

u8 EventValueOf(const Actor *a, u8 which)
{
    switch (which) {
    case VALUE_KIND:
        return a->kind;
    case VALUE_LEVEL:
        return a->level;
    case VALUE_HIT_POINTS_LOW:
        return (u8)a->hit_points;
    case VALUE_HIT_POINTS_HIGH:
        return (u8)(a->hit_points >> 8);
    case VALUE_CONDITION_LOW:
        return (u8)a->condition;
    case VALUE_CONDITION_HIGH:
        return (u8)(a->condition >> 8);
    case VALUE_CHARGE:
        return a->charge;
    case VALUE_TARGET:
        return a->turn_targets[0];
    case VALUE_WEAPON_IN_HAND:
        return a->weapon_in_hand;
    case VALUE_WEAPON_TYPE:
        return (u8)(a->weapon_type | (a->second_in_hand ? SECOND_WEAPON : 0));
    }
    if (which < VALUE_SPELLS || which >= EVENT_VALUES) {
        no_such_value(which);
    }
    return a->spells_known[which - VALUE_SPELLS];
}

void EventSetValue(Actor *a, u8 which, u8 value)
{
    switch (which) {
    case VALUE_KIND:
        a->kind = value;
        return;
    case VALUE_LEVEL:
        a->level = value;
        return;
    case VALUE_HIT_POINTS_LOW:
        a->hit_points = with_low(a->hit_points, value);
        return;
    case VALUE_HIT_POINTS_HIGH:
        a->hit_points = with_high(a->hit_points, value);
        return;
    case VALUE_CONDITION_LOW:
        a->condition = with_low(a->condition, value);
        return;
    case VALUE_CONDITION_HIGH:
        a->condition = with_high(a->condition, value);
        return;
    case VALUE_CHARGE:
        a->charge = value;
        return;
    case VALUE_TARGET:
        a->turn_targets[0] = value;
        return;
    case VALUE_WEAPON_IN_HAND:
        a->weapon_in_hand = value;
        return;
    case VALUE_WEAPON_TYPE:
        a->weapon_type = (u8)(value & ~SECOND_WEAPON);
        a->second_in_hand = (value & SECOND_WEAPON) != 0;
        return;
    }
    if (which < VALUE_SPELLS || which >= EVENT_VALUES) {
        no_such_value(which);
    }
    a->spells_known[which - VALUE_SPELLS] = value;
}

/*
 * @routine C1:F010 EventOrderSetValue
 * WHAT IT DOES: Event order $39: who, which of his values, and what it becomes.
 */
EventGoes EventOrderSetValue(const u8 *order)
{
    EventPass(4);
    EventSetValue(EventWhom(order[1]), order[2], order[3]);
    return EVENT_RESTS;
}

/*
 * @routine C1:F0E9 EventOrderNothing3D
 * WHAT IT DOES: Event order $3D, only in a "New Game +": somebody turns. Behind it stand who and which way. The original has nothing here.
 */
EventGoes EventOrderTurn(const u8 *order)
{
    EventPass(3);
    EventWhom(order[1])->facing = order[2];
    return EVENT_RESTS;
}

/*
 * @routine C1:F04B EventOrderSetFrame
 * WHAT IT DOES: Event order $3A: shows one fixed frame of somebody for a time. Who is the led hero with 0, else always a number from 1.
 */
EventGoes EventOrderSetFrame(const u8 *order)
{
    Actor *a = order[1] == 0 ? g.led_hero : &g.actors[order[1] - 1];

    EventPass(4);
    a->forced_frame = order[2];
    a->forced_time = order[3];
    return EVENT_RESTS;
}
