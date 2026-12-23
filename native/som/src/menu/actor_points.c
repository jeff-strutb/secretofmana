/* actor_points.c: damage and healing: what a turn does to an actor's hit points and magic points. */
#include "menu/actor_points.h"

#include "audio/sound.h"
#include "menu/actor_acts.h"
#include "menu/actor_death.h"
#include "menu/actor_turn.h"
#include "plus/feedback.h"
#include "plus/spells.h"
#include "video/view.h"

enum {
    MOST_HIT_POINTS = 999,      /* given or taken at a time */
    MOST_MAGIC_POINTS = 99
};

static int lesser(int a, int b)
{
    return a < b ? a : b;
}

/* What is left after taking away, not below 0. */
static int rest_of(int had, int less)
{
    return had > less ? had - less : 0;
}

/*
 * @routine C0:4157 StatusSoundOfBlow
 * WHAT IT DOES: Plays the sound of a blow from the side where the one struck stands.
 * HOW: The side is in steps of 16 dots of its place on the screen.
 */
void StatusSoundOfBlow(const Actor *who, u8 sound)
{
    enum { PLAY_EFFECT = 2, START_AGAIN = 0x0F };

    sound_send(PLAY_EFFECT, sound, START_AGAIN, view_sound_side(who->screen_x));
}

static void show_number(Actor *who, u16 number, u8 manner)
{
    who->number = number;
    who->show_number = manner;
}

static void give_hit_points(Actor *who)
{
    int given = lesser(who->healing, MOST_HIT_POINTS);

    who->hit_points = (u16)lesser(who->hit_points + given, who->hit_points_most);
    who->healing = 0;
    StatusActHealed(who);
    show_number(who, (u16)given, SHOW_HEALING);
}

/* Damage to an actor behind a wall: the wall takes it, and no number is shown. */
static void wear_wall(Actor *who)
{
    plus_was_ghost(who);
    StatusSoundOfBlow(who, SOUND_WALL);
    who->wall_points = (u16)rest_of(who->wall_points, lesser(who->damage, MOST_HIT_POINTS));
    if (who->wall_points == 0) {
        who->shields &= (u8)~SHIELD_BARRIER;
    }
    who->damage = 0;
}

static void take_hit_points(Actor *who)
{
    u16 taken = (u16)lesser(who->damage, MOST_HIT_POINTS);

    if (!plus_was_ghost(who))
        StatusSoundOfBlow(who, who->blow_sound);
    who->hit_points = (u16)rest_of(who->hit_points, taken);
    if (who->hit_points == 0) {
        StatusActorDies(who);
    }
    who->damage = 0;
    StatusActStruck(who, taken);
    show_number(who, taken, SHOW_DAMAGE);
}

static void give_magic_points(Actor *who)
{
    int given = lesser(who->magic_gain, MOST_MAGIC_POINTS);

    who->magic_points = (u8)lesser(who->magic_points + given, who->magic_points_most);
    who->magic_gain = 0;
    StatusActHealed(who);
    show_number(who, (u16)given, SHOW_MAGIC_GIVEN);
}

static void take_magic_points(Actor *who)
{
    u8 taken = (u8)lesser(who->magic_loss, MOST_MAGIC_POINTS);

    who->magic_points = (u8)rest_of(who->magic_points, taken);
    who->magic_loss = 0;
    StatusActMagicLost(who, taken);
    show_number(who, taken, SHOW_MAGIC_LOST);
}

/*
 * @routine C0:4004 StatusPointsSettle
 * WHAT IT DOES: Works in what has been done to an actor's points since the last turn, one thing a turn: hit points given,
 * damage, magic points given, magic points lost.
 * HOW: Nothing happens while an act or a number waits, while a spell is at work with the actor, or to the dead. A wall
 * holds off damage only when it comes from an actor's blow.
 */
void StatusPointsSettle(Actor *who)
{
    if (who->act != ACT_NONE || who->show_number != SHOW_NOTHING || who->effect != EFFECT_NONE
        || (who->condition & AILMENT_DEAD)) {
        return;
    }
    if (who->healing != 0) {
        give_hit_points(who);
    } else if (who->damage != 0) {
        if (who->attacker != ACTOR_NOBODY && plus_fire_barrier(who)) {
            plus_fire_barrier_burns(who);
            take_hit_points(who);
        } else if ((who->shields & SHIELD_BARRIER) && who->attacker != ACTOR_NOBODY) {
            wear_wall(who);
        } else {
            take_hit_points(who);
        }
    } else if (who->magic_gain != 0) {
        give_magic_points(who);
    } else if (who->magic_loss != 0) {
        take_magic_points(who);
    }
}
