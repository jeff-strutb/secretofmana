/* missile_flight.c: what a thrown or shot weapon does each frame: it flies, meets the other side, lands or comes back. */
#include "engine/missiles.h"

#include <stdlib.h>

#include "engine/object_ground.h"
#include "engine/object_walk.h"
#include "engine/objects.h"
#include "engine/weapon_touch.h"
#include "plus/plus.h"

enum {
    LIES_FOR = 8,                       /* frames where it struck */
    LIES_FOR_IN_PLUS = 4,
    TIME_OUT = 0xFF,                    /* it has lost its speed */
    ARC_TOP = 0x80,                     /* from here on it sinks */
    RAIN_HITS_FROM = 0x30,              /* height from which an arrow of a rain meets anybody */
    IN_REACH = 0x60, CAUGHT = 8         /* dots */
};

/* The missile has struck a wall or the ground: it lies there for a while, with its next picture. */
static void come_down(Missile *m)
{
    m->lies_time = plus(PLUS_STRONG_AND_WEAK_ATTACKS) ? LIES_FOR_IN_PLUS : LIES_FOR;
    m->piece.tile += 2;
}

/* How far an object is from a missile's place on the screen, across, and down from its body in the air. */
static int off_across(const Actor *a, ScreenSpot at)
{
    return a->screen_x - at.x;
}

static int off_down(const Actor *a, ScreenSpot at)
{
    return a->screen_y - a->height - a->lift - at.y;
}

/* The bit that stands for an actor among the three of his side. */
static u8 mark_on_side(const Actor *a)
{
    return (u8)(1 << (actor_is_hero(a) ? actor_number(a) : actor_number(a) - HEROES));
}

/*
 * @routine C2:C5B4 WeaponMissileTouches
 * WHAT IT DOES: Tells whether a missile touches one object, and marks the object as hit by the owner.
 * HOW: The object must be in play and alive, on the missile's layer and have a box. The boxes meet when twice the distance is less than
 * the box and the missile's own size together, 32 for the long kind and 16 for the others. Down it is a line more.
 */
static bool WeaponMissileTouches(const Actor *owner, Actor *a, const Missile *m, ScreenSpot at)
{
    if (!actor_in_play(a) || (a->condition & AILMENT_DEAD) || ((a->plane & PLANE_SECOND) != 0) != m->second_layer)
        return false;
    if (a->body_box.w == 0 && a->body_box.h == 0)
        return false;
    if (m->rains && m->height > RAIN_HITS_FROM)
        return false;
    if (plus(PLUS_NO_DAMAGE_WHILE_RECOVERING) && ObjectRecovers(a))
        return false;

    int size = m->kind == MISSILE_LONG ? 32 : 16;
    int across = abs(off_across(a, at));
    int down = abs(off_down(a, at) - 1);
    if (across >= IN_REACH || across * 2 >= (u8)(a->body_box.w + size))
        return false;
    if (down >= IN_REACH || down * 2 >= (u8)(a->body_box.h + size))
        return false;
    a->hit_by |= mark_on_side(owner);
    return true;
}

/*
 * @routine C2:C54E WeaponMissileFindHit
 * WHAT IT DOES: Tries a missile on the three objects of the other side.
 * HOW: Whom this attack has met already is marked with the owner, so nobody is struck twice; the first new one ends the search.
 */
static bool WeaponMissileFindHit(Actor *owner, const Missile *m, ScreenSpot at)
{
    Actor *opponents = actor_is_hero(owner) ? &g.actors[HEROES] : &g.actors[0];

    for (int i = 0; i < ENEMIES; i++) {
        u8 mark = (u8)(1 << i);
        if (!(owner->detour_and_hits & mark) && WeaponMissileTouches(owner, &opponents[i], m, at)) {
            owner->detour_and_hits |= mark;
            return true;
        }
    }
    return false;
}

/*
 * @routine C2:C64E WeaponMissileAwayFromOwner
 * WHAT IT DOES: Tells whether a missile on its way back is still away from its owner: 8 dots or more.
 */
static bool WeaponMissileAwayFromOwner(const Actor *owner, ScreenSpot at)
{
    return abs(off_across(owner, at)) >= CAUGHT || abs(off_down(owner, at) - 1) >= CAUGHT;
}

/* A step of the given size towards something, or what is left when that is little. */
static int step_towards(int difference, int step)
{
    if (difference < 0)
        return difference >= -CAUGHT ? difference : -step;
    return difference < CAUGHT ? difference : step;
}

/* In the line of the throw a missile that comes back moves only against it, even when its owner has walked past it. */
static int only_back(int step, u8 way)
{
    bool to_smaller = way == WAY_DOWN || way == WAY_RIGHT;

    return (step < 0) != to_smaller ? -step : step;
}

/*
 * @routine C2:C681 WeaponMissileReturn
 * WHAT IT DOES: Flies a missile back towards its owner.
 * HOW: Its speed, 0 when it turned round, grows by 8 a frame as long as it stays in a byte; the step is up to 8 dots along a quarter of a
 * sine wave.
 */
static void WeaponMissileReturn(const Actor *owner, Missile *m, ScreenSpot at)
{
    if (m->time_step < 0xF8)
        m->time_step += 8;
    int step = data.quarter_sine[m->time_step] >> 5;
    int across = step_towards(off_across(owner, at), step);
    int down = step_towards(off_down(owner, at), step);

    if (m->way == WAY_RIGHT || m->way == WAY_LEFT)
        across = only_back(across, m->way);
    else
        down = only_back(down, m->way);
    m->y = place_after(m->y, down, g.map_wrap_height);
    m->x = place_after(m->x, across, g.map_wrap_width);
}

/* What becomes of a missile that meets somebody, or is back. */
typedef enum Met {
    MET_NOBODY,
    MET_AND_STOPS,
    MET_STEP_IS_OVER                    /* it flies back, or its owner has it */
} Met;

/*
 * @routine C2:C526 WeaponMissileMeet
 * WHAT IT DOES: Looks whether a missile meets an opponent, and brings one that comes back to its owner.
 * HOW: One that comes back goes on after a hit; when its time in the air is up it flies towards the owner and vanishes when it is there.
 */
static Met WeaponMissileMeet(Actor *owner, Missile *m)
{
    ScreenSpot at = WeaponMissileOnScreen(m);

    if (m->kind < MISSILE_COMES_BACK)
        return WeaponMissileFindHit(owner, m, at) ? MET_AND_STOPS : MET_NOBODY;
    if (m->time != TIME_OUT || plus(PLUS_STRONG_AND_WEAK_ATTACKS)) {   /* there it also strikes on its way back */
        if (WeaponMissileFindHit(owner, m, at) && m->quick)
            m->time = TIME_OUT;
        if (m->time != TIME_OUT)
            return MET_NOBODY;
    }
    if (WeaponMissileAwayFromOwner(owner, at))
        WeaponMissileReturn(owner, m, at);
    else
        m->kind = 0;
    return MET_STEP_IS_OVER;
}

/* Its time in the air and its place on the arc go on, up to 255. The time's end takes the pace away, before the arc has got it. */
static void pass_time(Missile *m)
{
    int time = m->time + m->time_step;
    if (time > TIME_OUT) {
        m->time_step = 0;
        time = TIME_OUT;
    }
    m->time = (u8)time;

    int arc = m->arc + m->time_step;
    m->arc = (u8)(arc > 0xFF ? 0xFF : arc);
}

/* Climbs or sinks along its arc, up to 4 dots and less at the top; it climbs one and a half times as fast. Hands back in `lines` what that
   makes down the screen. False: it has come down to the ground. */
static bool change_height(Missile *m, int *lines)
{
    int from_ground = m->arc < ARC_TOP ? m->arc : m->arc ^ 0xFF;
    int step = 4 - (data.quarter_sine[from_ground * 2] >> 6);

    if (m->arc >= ARC_TOP) {
        if (m->height < step)
            return false;
        m->height -= step;
        *lines = step;
        return true;
    }
    step += step >> 1;
    int height = m->height + step;
    m->height = (u8)height;
    *lines = height > 0xFF ? step : -step;      /* over 255 the height starts again at 0, and the missile goes down */
    return true;
}

/* One frame of an arrow of a rain: it falls down the screen, and the last stretch to the ground at once. */
static void rain_down(Missile *m)
{
    enum { DOTS = 10 };

    if (m->height < RAIN_HITS_FROM) {
        come_down(m);
        return;
    }
    m->height--;
    m->y = place_after(m->y, DOTS, g.map_wrap_height);
}

/*
 * @routine C2:C26C WeaponMissileStep
 * WHAT IT DOES: One frame of one missile.
 * HOW: The time in the air slows it down along a quarter of a sine wave from 8 dots a frame. Those that come back keep their height.
 * Upwards a missile goes a dot a frame further than the other ways, a slip of the original.
 */
static void WeaponMissileStep(Actor *owner, Missile *m)
{
    if (m->kind == 0)
        return;
    if (m->wait != 0) {
        m->wait--;
        return;
    }
    if (m->lies_time != 0) {
        if (--m->lies_time == 0)
            m->kind = 0;
        return;
    }

    Met met = WeaponMissileMeet(owner, m);
    if (met == MET_STEP_IS_OVER)
        return;
    if (met == MET_AND_STOPS) {
        come_down(m);
        return;
    }
    int ground = ObjectShotOverGround(owner, m);
    if (ground < 0)
        return;
    if (ground >= m->height) {
        come_down(m);
        return;
    }

    if (m->rains) {
        rain_down(m);
        return;
    }
    pass_time(m);
    int step = 8 - (data.quarter_sine[m->time] >> 5);
    int lines = 0;
    if (m->kind < MISSILE_COMES_BACK && !change_height(m, &lines)) {
        come_down(m);
        return;
    }
    switch (m->way) {
    case WAY_UP:
        m->y = place_after(m->y, -step - 1, g.map_wrap_height);
        break;
    case WAY_DOWN:
        m->y = place_after(m->y, step, g.map_wrap_height);
        break;
    case WAY_RIGHT:
        m->y = place_after(m->y, lines, g.map_wrap_height);
        m->x = place_after(m->x, step, g.map_wrap_width);
        break;
    case WAY_LEFT:
        m->y = place_after(m->y, lines, g.map_wrap_height);
        m->x = place_after(m->x, -step, g.map_wrap_width);
        break;
    }
}

/*
 * @routine C2:C221 WeaponMissilesStep
 * WHAT IT DOES: Moves the missiles an object has in the air, and ends its attack when none is left or the object is under a spell: the
 * charge is gone and the weapon recharges, for 50 frames and half of what the agility lacks to 100.
 */
void WeaponMissilesStep(Actor *owner)
{
    bool any = false;

    for (int i = 0; i < ACTOR_MISSILES; i++)
        any |= owner->missiles[i].kind != 0;
    if (!any || (owner->effect & 0x80)) {
        owner->missiles_fly = false;
        owner->charge = 0;
        if (!plus(PLUS_TURBO_MODE))
            owner->recharge = ((u8)(100 - owner->agility) >> 1) + 50;
        return;
    }
    for (int i = 0; i < ACTOR_MISSILES; i++)
        WeaponMissileStep(owner, &owner->missiles[i]);
}
