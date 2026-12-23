/* object_walk.c: walking of the objects that are no heroes, and what the ground and a push do to anyone's step. */
#include "engine/object_walk.h"

#include <stdlib.h>

#include "engine/events.h"
#include "engine/map_leave.h"
#include "engine/objects.h"
#include "engine/weapon_touch.h"
#include "input/controls.h"
#include "plus/plus.h"

const TileGround object_no_ground = { 0 };

/* What the ground of a tile does, in the high digit of its edge; the low digit says how. */
enum {
    GROUND_KIND = 0xF0, GROUND_STAIRS = 0x20, GROUND_CARRIES = 0x30, GROUND_SOUNDS = 0x40, GROUND_HAS_EVENT = 0xD0,
    STAIRS_DOWN_TO_RIGHT = 0x01, STAIRS_GO_ACROSS = 0x02
};

/* The animations of a hero who walks. */
enum {
    HERO_STANDS = 0, HERO_WALKS = 1, HERO_RUNS = 2, HERO_STANDS_ARMED = 3, HERO_CREEPS = 4, HERO_PUSHES = 8,
    RUNS_FROM_SPEED = 3
};

/* A speed held down to a limit, the same way. */
static s8 held_down(s8 speed, int limit)
{
    if (abs(speed) <= limit)
        return speed;
    return (s8)(speed < 0 ? -limit : limit);
}

/* Turns a hero to where his speed takes him; across goes before down. */
static void face_by_speed(Actor *hero)
{
    if (hero->speed_x != 0)
        hero->facing = hero->speed_x < 0 ? FACING_LEFT : FACING_RIGHT;
    else if (hero->speed_y != 0)
        hero->facing = hero->speed_y < 0 ? FACING_UP : FACING_DOWN;
}

/*
 * @routine C0:D47A ObjectForgetMeeting
 * WHAT IT DOES: Forgets that the object has met another.
 */
static void ObjectForgetMeeting(Actor *a)
{
    a->met_flags = 0;
}

/* The animation of a hero whom nothing ails. */
static u8 usual_animation(const ObjectStep *step)
{
    Actor *hero = step->a;
    int speed = step->across != 0 ? step->across : step->down;

    if (hero->met_flags & MET_PUSHABLE) {
        ObjectForgetMeeting(hero);
        return HERO_PUSHES;
    }
    if (speed == 0)
        return g.map_has_fights && hero->recharge == 0 ? HERO_STANDS_ARMED : HERO_STANDS;
    if (g.map_has_fights && (hero->charge_step != 0 || hero->charge_level != 0))
        return HERO_CREEPS;
    return abs(speed) < RUNS_FROM_SPEED ? HERO_WALKS : HERO_RUNS;
}

/* In a "New Game +" the ailment that slows an actor down holds it where it is, but no hero while the map is left or an event runs. */
bool ObjectHeldFast(const Actor *a)
{
    return plus_game() && (a->condition & AILMENT_SLOWED) && (!actor_is_hero(a) || (g.leave_state == 0 && g.event_state == EVENT_NONE));
}

/* A dead hero follows at speed 2 at most, one in a barrel or tangled creeps; not while the map is being left. */
static void slow_by_ailments(ObjectStep *step)
{
    u16 ailments = step->a->condition;

    if (g.leave_state != 0 || g.event_state != EVENT_NONE)      /* what an event has him walk is reckoned without them */
        return;
    if (ailments & AILMENT_DEAD) {
        step->across = held_down(step->across, 2);
        step->down = held_down(step->down, 2);
    }
    if (ailments & (AILMENT_BARREL | AILMENT_TANGLED)) {
        step->across = held_down(step->across, 1);
        step->down = held_down(step->down, 1);
    }
}

/*
 * @routine C0:D482 ObjectWalkAnimation
 * WHAT IT DOES: Turns a hero to where he goes and chooses his animation, and slows down one with certain ailments.
 * HOW: An object that is no hero, and a hero who is busy, walks by a script or is on fire, a balloon, petrified or frozen,
 * only has his meeting forgotten. An animation set for him goes before all others. Without ailments a hero who has met
 * something keeps on pushing; else he stands (with the weapon ready where there are fights), walks, runs from speed 3 on, or
 * creeps while his weapon is charged. The shoulder buttons keep him from turning once.
 */
static void ObjectWalkAnimation(ObjectStep *step)
{
    enum {
        OUT_OF_ACTION = AILMENT_ON_FIRE | AILMENT_BALLOON | AILMENT_PETRIFIED | AILMENT_FROZEN,
        SLOWED = AILMENT_DEAD | AILMENT_BARREL | AILMENT_TANGLED | AILMENT_SLOWED
    };
    Actor *a = step->a;

    if (!actor_is_hero(a) || a->deed != DEED_NONE || a->effect != EFFECT_NONE) {
        ObjectForgetMeeting(a);
        return;
    }
    if (a->set_animation != 0) {
        a->animation = a->set_animation;
        return;
    }
    if (a->walking || (a->condition & OUT_OF_ACTION)) {
        ObjectForgetMeeting(a);
        return;
    }

    if (!(a->condition & SLOWED)) {
        if (a->buttons & (BUTTON_L | BUTTON_R))
            a->buttons = 0;
        else
            face_by_speed(a);
        a->animation = usual_animation(step);
        return;
    }

    slow_by_ailments(step);
    face_by_speed(a);
    bool dead = (a->condition & AILMENT_DEAD) != 0;
    if (!dead && (a->condition & AILMENT_BARREL))
        a->animation = HERO_CREEPS;
    else if ((step->across == 0 && step->down == 0) || ObjectHeldFast(a))
        a->animation = HERO_STANDS;
    else
        a->animation = dead ? HERO_WALKS : HERO_CREEPS;
}

/* The step after meeting another object: stopped or pushed, across and down. */
static void heed_meeting(ObjectStep *step)
{
    Actor *a = step->a;
    u8 met = a->met_flags;

    if (met & MET_ACROSS) {
        met &= (u8)~PUSHED_ACROSS;
        step->across = 0;
    }
    if (met & MET_DOWN) {
        met &= (u8)~PUSHED_DOWN;
        step->down = 0;
    }
    if (met & PUSHED_ACROSS)
        step->across = a->pushed_x;
    if (met & PUSHED_DOWN)
        step->down = a->pushed_y;
    a->met_flags = met & MET_PUSHABLE;
}

/* Stairs: slanting steps, or a pause between steps. */
static void walk_on_stairs(ObjectStep *step)
{
    enum { STEP_TIME = 0x04, SOUND_OF_STEPS = 0xEF, SOUND_WAITS = 0x80 };
    Actor *a = step->a;
    bool go_across = (a->ground & STAIRS_GO_ACROSS) != 0;

    if (g.frame_counter & STEP_TIME) {
        if (go_across && !(g.frame_counter & 1) && step->across != 0)
            step->down = (s8)(a->ground & STAIRS_DOWN_TO_RIGHT ? step->across : -step->across);
        return;
    }
    if ((go_across ? step->across : step->down) == 0)
        return;
    step->across = 0;
    step->down = 0;
    if (!(g.object_sound & SOUND_WAITS) && a->player != 0 && (g.frame_counter & 0x07) == 0)
        ObjectAskSoundAtPlace(a, SOUND_OF_STEPS);
}

/* The ground carries it along: bits 0 and 1 the direction, bits 2 and 3 the speed less 1. */
static void carry_along(ObjectStep *step)
{
    enum { CARRIED_UP, CARRIED_DOWN, CARRIED_LEFT, CARRIED_RIGHT };
    int by = (step->a->ground >> 2 & 0x03) + 1;

    switch (step->a->ground & 0x03) {
    case CARRIED_UP:
        step->down = (s8)(step->down - by);
        break;
    case CARRIED_DOWN:
        step->down = (s8)(step->down + by);
        break;
    case CARRIED_LEFT:
        step->across = (s8)(step->across - by);
        break;
    case CARRIED_RIGHT:
        step->across = (s8)(step->across + by);
        break;
    }
}

/* Something pushed onto its place on the ground: it stays there and the tile's event begins, with the hero who pushed it as
   the led one. */
static void start_tile_event(ObjectStep *step)
{
    Actor *a = step->a;

    if (a->deed != DEED_NONE || a->lift != 0)
        return;
    /* one that nobody has pushed counts as the first hero's */
    g.led_hero = a->pusher != NULL ? a->pusher : &g.actors[0];
    g.event_object = a;
    step->across = 0;
    step->down = 0;
    a->speed_x = 0;
    a->speed_y = 0;
    u16 event = (u16)(a->ground_event << 4 | (a->ground & 0x0F));
    a->ground = 0;
    a->ground_event = 0;
    EventStart(event);
}

/* "New Game +": a weapon of the last level is no burden, however long it is charged. */
static bool carries_lightly(const Actor *a)
{
    enum { LAST_LEVEL = 8 };

    return plus(PLUS_LEVEL_9_WEAPON_PERK) && actor_is_hero(a) && g.pack[PACK_WEAPONS + a->weapon_type].thing == LAST_LEVEL;
}

/* Whether the ground does nothing to this object just now. During an event the led hero and the event's own object are left
   alone too. */
static bool ground_is_idle(const Actor *a)
{
    enum { HELD_BY_EVENT = 0x80 };

    if (a->effect != EFFECT_NONE || a->deed != DEED_NONE || (g.hold_marks & HELD_BY_EVENT))
        return true;
    if (g.event_state == EVENT_NONE)
        return false;
    return a == (actor_is_hero(a) ? g.led_hero : g.event_object);
}

/*
 * @routine C0:D2E0 ObjectWalkOnGround
 * WHAT IT DOES: Changes a step by what the object has run into and by the ground it stands on, and sets a hero's
 * animation.
 * HOW: Another object may have stopped or pushed it. One whose charging goes on creeps at speed 1, but not an object that is
 * no hero during an event. Then the ground: stairs, where for four frames of eight an object stands, a led hero with a
 * sound, and in the others, where the stairs go across, goes up or down by every second step across; ground that carries it
 * along, for which the animation is chosen before; ground with a sound; and ground with an event, for an object that
 * events of the ground work for, while no event runs.
 */
void ObjectWalkOnGround(ObjectStep *step)
{
    Actor *a = step->a;

    heed_meeting(step);
    if (ground_is_idle(a)) {
        ObjectWalkAnimation(step);
        return;
    }
    if ((actor_is_hero(a) || g.event_state == EVENT_NONE) && (a->charge_level != 0 || a->charge_step >= 2) && !carries_lightly(a)) {
        step->across = held_down(step->across, 1);
        step->down = held_down(step->down, 1);
    }

    switch (a->ground & GROUND_KIND) {
    case GROUND_HAS_EVENT:
        if ((a->body_traits & TRAIT_GROUND_EVENTS) && g.event_state == EVENT_NONE) {
            start_tile_event(step);
            return;
        }
        break;
    case GROUND_STAIRS:
        walk_on_stairs(step);
        break;
    case GROUND_CARRIES:
        ObjectWalkAnimation(step);
        carry_along(step);
        return;
    case GROUND_SOUNDS: {
        u8 sound = (a->ground & 0x0F) | 0x70;
        if (sound != g.object_sound)
            ObjectAskSound(a, sound | 0x80);
        break;
    }
    default:                    /* the other kinds do nothing to one who stands on them */
        break;
    }
    ObjectWalkAnimation(step);
}

/*
 * @routine C0:D2C2 ObjectRise
 * WHAT IT DOES: Changes an object's height by its speed upward.
 * HOW: The height stays from 0 to 127; at either end the speed becomes 0.
 */
void ObjectRise(Actor *a)
{
    enum { HIGHEST = 0x7F };
    int lift = a->lift + a->rise;

    if (lift < 0 || lift > HIGHEST) {
        a->rise = 0;
        lift = lift < 0 ? 0 : HIGHEST;
    }
    a->lift = (s16)lift;
}

/* Whether this frame is one in which the object moves; with a pace it is one of several. */
static bool its_turn(Actor *a)
{
    if (a->pace == 0)
        return true;
    if (a->pace_count != 0) {
        a->pace_count--;
        return false;
    }
    a->pace_count = a->pace;
    return true;
}

bool ObjectStepBegin(ObjectStep *step, Actor *a, u8 width)
{
    if (!actor_in_play(a) || !its_turn(a))
        return false;
    if (!(a->effect & EFFECT_CASTS) && a->rise != 0)
        ObjectRise(a);

    bool second = (a->plane & PLANE_SECOND) != 0;
    step->a = a;
    step->from_x = a->x;
    step->from_y = a->y;
    step->across = a->speed_x;
    step->down = a->speed_y;
    step->camera_x = second ? g.map_second_scroll_x : g.map_scroll_x;
    step->camera_y = second ? g.map_second_scroll_y : g.map_scroll_y;
    step->width = width;
    step->plane = a->plane;
    ObjectWalkOnGround(step);
    return step->across != 0 || step->down != 0;
}

void ObjectTakePriority(const ObjectStep *step)
{
    enum { GROUND_LEAVES_PRIORITY = 0x0004 };
    u8 priority = (step->ground->flags & GROUND_PRIORITY) >> 8;

    if (!(step->ground->flags & GROUND_LEAVES_PRIORITY) && priority != 0)
        step->a->priority = priority;
}

/*
 * @routine C0:D229 ObjectWalkOther
 * WHAT IT DOES: Moves an object that is no hero by its speed.
 * HOW: How far it reaches follows from the size of its shadow. The step is tried against the map, except for an enemy without
 * a shadow, which just goes: it is taken to be on the ground that the one before it came to, so stairs and carrying ground
 * under a hero slow or carry an enemy in the air as well. That is how the original goes wrong.
 */
static void ObjectWalkOther(Actor *a, const TileGround **ground)
{
    ObjectStep step = { .ground = *ground };

    if (ObjectStepBegin(&step, a, (u8)((a->shadow_size + 1) * 4 + 6))) {
        bool free = true;
        if (!g.map_has_fights || a->has_shadow) {
            free = ObjectWalkTryGround(&step);
            if (free)
                ObjectTakePriority(&step);
        }
        if (free)
            ObjectWalkTakeStep(&step);
    }
    *ground = step.ground;
}

/*
 * @routine C0:D1FE ObjectWalkOthers
 * WHAT IT DOES: Moves all objects that are no heroes by their speeds.
 * HOW: Nothing while a boss is in play. There are three on a map with fights, else nine.
 */
void ObjectWalkOthers(const TileGround *ground)
{
    int end = g.map_has_fights ? HEROES + ENEMIES : ACTORS;

    if (g.boss_in_play)
        return;
    for (int i = HEROES; i < end; i++)
        ObjectWalkOther(&g.actors[i], &ground);
}
