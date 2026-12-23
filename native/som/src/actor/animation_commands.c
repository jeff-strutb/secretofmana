/* animation_commands.c: the commands in the animations of the big enemies. */
#include "actor/animation_commands.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "actor/actor.h"
#include "actor/actor_companions.h"
#include "actor/actor_move.h"
#include "actor/boss_fields.h"
#include "actor/enemy_script.h"
#include "audio/orders.h"
#include "data/data.h"
#include "plus/bosses.h"

typedef struct Offset { s16 x, y; } Offset;

/* The character the actor is after. */
static Actor *target_hero(const Actor *a) { return &g.actors[(u8)a->boss.nearest_hero]; }

/* A place in the script, turned over as the actor's picture is. */
static Offset read_place(const Actor *a, const u8 *at)
{
    Offset place = { (s8)at[0], (s8)at[1] };

    if (a->boss.look & LOOK_MIRROR_ACROSS)
        place.x = (s16)-place.x;
    if (a->boss.look & LOOK_MIRROR_DOWN)
        place.y = (s16)-place.y;
    return place;
}

/* Whether a step along one axis is barred; it is taken back then. */
static bool step_is_barred(Actor *a, s32 *place, int step)
{
    set_whole(place, (s16)(whole(*place) + step));
    if (!ActorTouchesWall(a) && !ActorTouchesHero(a))
        return false;
    set_whole(place, (s16)(whole(*place) - step));
    return true;
}

/*
 * @routine C2:14AA AnimationMove
 * WHAT IT DOES: Command $0D: moves the actor by a number of dots across and down. Each way is tried by itself; where a
 * wall or a character stands the actor slips a little along it instead.
 */
static void move(Actor *a, Offset step)
{
    if (step_is_barred(a, &a->boss.place_x, step.x))
        ActorSlideDown(a);
    if (step_is_barred(a, &a->boss.place_y, step.y))
        ActorSlideAcross(a);
}

/*
 * @routine C2:1802 AnimationChange
 * WHAT IT DOES: Command $15: goes over to another animation, from its start.
 */
static const u8 *change(Actor *a, int animation)
{
    a->boss.animation = (u16)animation;
    a->boss.animation_at = data_at(SET_ACTOR_ANIMATIONS, data.animation_scripts[animation]);
    return a->boss.animation_at;
}

/*
 * @routine C2:183A AnimationHeroPose
 * WHAT IT DOES: Command $1D: gives the character the actor is after an act to do next, unless certain conditions or an
 * effect hold him.
 */
static void pose_hero(const Actor *a, u8 act)
{
    enum { HELD = 0xC568 };
    Actor *hero = target_hero(a);

    if (!(hero->condition & HELD) && hero->effect == 0)
        hero->act = act;
}

/*
 * @routine C2:186C AnimationPlaceHero
 * WHAT IT DOES: Command $1F: puts the character the actor is after at a place seen from the actor, as when it holds him.
 */
static void place_hero(const Actor *a, Offset from_actor)
{
    Actor *hero = target_hero(a);

    hero->x = (s16)(whole(a->boss.place_x) + from_actor.x);
    hero->y = (s16)(whole(a->boss.place_y) + from_actor.y);
}

/* He cannot act for five times the number of the script, in 8 bits. */
static void stun(Actor *hero, u8 number) { hero->stun = (u8)(number * 5); }

/*
 * @routine C2:18D6 AnimationHeroPush
 * WHAT IT DOES: Command $21: shows a frame of the character the actor is after for some time, stops him and stuns him for five
 * times as long.
 */
static void push_hero(const Actor *a, const u8 *numbers)
{
    Actor *hero = target_hero(a);

    hero->forced_frame = numbers[0];
    hero->forced_time = numbers[1];
    stun(hero, numbers[1]);
    hero->speed_x = 0;
    hero->speed_y = 0;
}

/* The data has a character's speed as its size, with bit 7 for the way left or up. */
static int hero_speed(u8 number) { return number & 0x80 ? -(number & 0x7F) : number; }

/*
 * @routine C2:1906 AnimationHeroSpeed
 * WHAT IT DOES: Command $23: gives the character the actor is after two speeds, across and down, and stuns him. The speeds are
 * not turned over with the picture.
 */
static void speed_hero(const Actor *a, const u8 *numbers)
{
    Actor *hero = target_hero(a);

    hero->speed_x = (s8)hero_speed(numbers[0]);
    hero->speed_y = (s8)hero_speed(numbers[1]);
    stun(hero, numbers[2]);
}

/*
 * @routine C2:1933 AnimationAddActor
 * @routine C2:1978 AnimationReadPlace
 * @routine C2:1A3E AnimationAddActorAs
 * WHAT IT DOES: Commands $25 and $33: put another actor beside this one that only plays an animation, at the same height and at a
 * place seen from it, which it keeps.
 * HOW: With all nine records taken none is made. The original does not look at that and writes the numbers into the first
 * page of memory, over the leader's record among others.
 */
static void add_actor(Actor *a, int animation, u16 look, Offset from_actor)
{
    Actor *made = ActorMake(ActorCarriedUpdate, look);

    if (made == NULL)
        return;
    made->boss.animation = (u16)animation;
    set_whole(&made->boss.place_x, (s16)(whole(a->boss.place_x) + from_actor.x));
    set_whole(&made->boss.place_y, (s16)(whole(a->boss.place_y) + from_actor.y));
    set_whole(&made->boss.altitude, whole(a->boss.altitude));
    made->boss.owner = a;
    carried_own(made)->x = from_actor.x;
    carried_own(made)->y = from_actor.y;
}

/* No animation has another byte here. */
static _Noreturn void stop(const Actor *a, int command)
{
    fprintf(stderr, "som: animation 0x%03X of a big enemy has a command 0x%02X, which there is not\n", a->boss.animation,
            (unsigned)command);
    exit(EXIT_FAILURE);
}

/*
 * @routine C2:1462 AnimationTurnAcross
 * @routine C2:146E AnimationTurnDown
 * @routine C2:147A AnimationPlainAcross
 * @routine C2:1486 AnimationPlainDown
 * @routine C2:1492 AnimationMirrorAcross
 * @routine C2:149E AnimationMirrorDown
 * @routine C2:17E4 AnimationNothing
 * @routine C2:17E7 AnimationGoTo
 * @routine C2:17F0 AnimationSetNumber
 * @routine C2:181A AnimationSound
 * @routine C2:1834 AnimationRepeat
 * @routine C2:19CE AnimationClearLayer
 * @routine C2:1A06 AnimationFlickerOn
 * @routine C2:1A12 AnimationFlickerOff
 * @routine C2:1A1E AnimationEvent
 * @routine C2:1A2A AnimationSetLine
 * @routine C2:1A34 AnimationShiftPicture
 * @routine C2:1425 ActorAnimationCommand
 * WHAT IT DOES: Carries out one command of an animation.
 */
const u8 *ActorAnimationCommand(Actor *a, AnimationCommand command, const u8 *at)
{
    enum { LOOK_KEPT = 0x88E7, LOOK_ADDED = 0x0220 };

    switch (command) {
    case ANIMATION_TURN_ACROSS:
        a->boss.look ^= LOOK_MIRROR_ACROSS;
        return at;
    case ANIMATION_TURN_DOWN:
        a->boss.look ^= LOOK_MIRROR_DOWN;
        return at;
    case ANIMATION_PLAIN_ACROSS:
        a->boss.look &= (u16)~LOOK_MIRROR_ACROSS;
        return at;
    case ANIMATION_MIRROR_ACROSS:
        a->boss.look |= LOOK_MIRROR_ACROSS;
        return at;
    case ANIMATION_PLAIN_DOWN:
        a->boss.look &= (u16)~LOOK_MIRROR_DOWN;
        return at;
    case ANIMATION_MIRROR_DOWN:
        a->boss.look |= LOOK_MIRROR_DOWN;
        return at;
    case ANIMATION_MOVE:
        move(a, read_place(a, at));
        return at + 2;
    case ANIMATION_NOTHING:
        return at;
    case ANIMATION_GO_TO:
        a->boss.animation_at = data_at(SET_ACTOR_ANIMATIONS, data_u16(at));
        return a->boss.animation_at;
    case ANIMATION_SET_NUMBER:
        ActorSetField(a, (BossField)data_u16(at), data_u16(at + 2));
        return at + 4;
    case ANIMATION_CHANGE:
        return change(a, data_u16(at));
    case ANIMATION_SOUND:
        SoundPlayEffect(at[0], true, 0);
        return at + 2;
    case ANIMATION_REPEAT:
        return data_at(SET_ACTOR_ANIMATIONS, data.animation_scripts[a->boss.animation]);
    case ANIMATION_HERO_POSE:
        pose_hero(a, at[0]);
        return at + 1;
    case ANIMATION_PLACE_HERO:
        place_hero(a, read_place(a, at));
        return at + 2;
    case ANIMATION_HERO_PUSH:
        push_hero(a, at);
        return at + 2;
    case ANIMATION_HERO_SPEED:
        speed_hero(a, at);
        return at + 3;
    case ANIMATION_ADD_ACTOR:
        add_actor(a, data_u16(at), (u16)((a->boss.look & LOOK_KEPT) | LOOK_ADDED), read_place(a, at + 2));
        return at + 4;
    case ANIMATION_CLEAR_LAYER:
        memset(g.actor_layer_map, 0, sizeof g.actor_layer_map);
        return at;
    case ANIMATION_FLICKER_ON:
        a->boss.flags |= ACTOR_FLICKERS;
        return at;
    case ANIMATION_FLICKER_OFF:
        a->boss.flags &= (u16)~(ACTOR_FLICKERS | ACTOR_FLICKER_TURN);
        return at;
    case ANIMATION_EVENT:
        ActorAskForMessage(at[1], at[0]);
        return at + 2;
    case ANIMATION_SET_LINE:
        a->screen_y = (s16)data_u16(at);
        return at + 2;
    case ANIMATION_SHIFT_PICTURE:
        a->boss.picture_shift_x = (s8)at[0];
        a->boss.picture_shift_y = (s8)at[1];
        return at + 2;
    case ANIMATION_ADD_ACTOR_AS:
        add_actor(a, data_u16(at), data_u16(at + 2), read_place(a, at + 4));
        return at + 6;
    case ANIMATION_PULL_HEROES:
        plus_boss_pulls(a);
        return at;
    case ANIMATION_WATERSPOUT:
        plus_boss_waterspout(a);
        return at;
    }
    stop(a, command);
}
