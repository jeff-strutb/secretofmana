/* magic_common.c: what the actors that show a boss's spell have in common, and the course of each kind. */
#include "actor/magic_common.h"

#include "actor/actor.h"
#include "actor/boss_scripts.h"
#include "audio/orders.h"
#include "engine/objects.h"
#include "menu/battle_messages.h"

/* ---- the character it is on ---- */

/* What makes a spell leave him alone. */
static bool out_of_reach(const Actor *target)
{
    return target->condition & (AILMENT_SLOWED | AILMENT_FROZEN | AILMENT_PETRIFIED | AILMENT_BALLOON | AILMENT_BARREL |
                                AILMENT_ON_FIRE | AILMENT_DEAD);
}

/* What he is to do next, unless he is out of reach or already busy. */
static void react(Actor *target, u8 act)
{
    if (!out_of_reach(target) && target->effect == EFFECT_NONE)
        target->act = act;
}

/*
 * @routine C2:98F6 MagicTargetReact
 * WHAT IT DOES: Asks the character a spell is aimed at to react to it.
 */
void MagicTargetReact(Actor *a)
{
    enum { ACT_STRUCK_BY_SPELL = 0x19 };

    react(magic_own(a)->target, ACT_STRUCK_BY_SPELL);
}

/*
 * @routine C2:9E55 MagicTargetDragged
 * WHAT IT DOES: Asks the character to react to having been dragged to the caster.
 */
void MagicTargetDragged(Actor *a)
{
    enum { ACT_DRAGGED = 0x24 };

    react(magic_own(a)->target, ACT_DRAGGED);
}

/*
 * @routine C2:9910 MagicTargetHold
 * WHAT IT DOES: Keeps the character a spell is aimed at in its grip for the next moment.
 */
void MagicTargetHold(Actor *a)
{
    enum { HELD_TIME = 32 };
    Actor *target = magic_own(a)->target;

    if (out_of_reach(target))
        return;
    target->condition |= AILMENT_FLINCHES;
    target->ailment_timers[TIMER_DOWN] = HELD_TIME;
}

/*
 * @routine C2:9FBD MagicTargetHit
 * @routine C2:992D MagicTargetFree
 * WHAT IT DOES: The spell takes effect: lets go of the target, and notes that the caster has hit him, so that the harm is worked
 * out.
 */
void MagicTargetHit(Actor *a)
{
    Actor *target = magic_own(a)->target;

    target->condition &= (u16)~AILMENT_FLINCHES;
    target->hit_by |= (u8)(1 << (actor_number(a->boss.owner) - HEROES));
    a->has_hit |= hero_bit(target);
}

/*
 * @routine C2:993D MagicMoveOnTarget
 * WHAT IT DOES: Movement each frame: keeps the spell's picture on the character it is aimed at.
 */
void MagicMoveOnTarget(Actor *a)
{
    const Actor *target = magic_own(a)->target;

    set_whole(&a->boss.place_x, target->x);
    set_whole(&a->boss.place_y, target->y);
}

/* ---- signs, pictures and sounds ---- */

/*
 * @routine C2:98DA MagicShowPlace
 * WHAT IT DOES: Puts a spell's actor in play with no height and no fractions in its place.
 */
static void show_place(Actor *a)
{
    boss_show(a, true);
    a->boss.place_x &= ~0xFFFF;
    a->boss.place_y &= ~0xFFFF;
    a->boss.altitude = 0;
    a->plane = 1;
}

/*
 * @routine C2:9A2B MagicCastSound
 * WHAT IT DOES: Plays the sound of a spell being cast, if it has one.
 */
static void play(u16 sound)
{
    if (sound != 0)
        SoundPlayEffect((u8)sound, true, 0);
}

/*
 * @routine C2:9AD1 MagicHitSound
 * WHAT IT DOES: Plays the sound of a spell reaching its target.
 */
void MagicHitSound(Actor *a)
{
    play(data.magic_hit_sounds[magic_own(a)->spell]);
}

/* The spell's sign at the caster, with its sound, in front of everything. */
void MagicSignAlone(Actor *a)
{
    enum { LAST_LINE = 0x07FF };
    int spell = magic_own(a)->spell;

    ActorSetAnimation(a, data.magic_sign_animations[spell]);
    play(data.magic_cast_sounds[spell]);
    a->boss.state++;
    a->screen_y = LAST_LINE;
    show_place(a);
}

/*
 * @routine C2:9A01 MagicCastSign
 * WHAT IT DOES: First state of most spells: shows the spell's text and its sign at the caster.
 */
void MagicCastSign(Actor *a)
{
    TextSayEnemyAttack(magic_own(a)->spell);
    MagicSignAlone(a);
}

/*
 * @routine C2:9AAF MagicShowOnTarget
 * WHAT IT DOES: Starts the spell's picture and sound on its target and makes the target react.
 */
static void show_on_target(Actor *a)
{
    MagicShowOwn *own = magic_own(a);

    a->boss.frames = 0;
    show_place(a);
    ActorSetAnimation(a, data.magic_hit_animations[own->spell]);
    MagicHitSound(a);
    MagicMoveOnTarget(a);
    own->colours_now = own->first_colours;
    MagicTargetReact(a);
}

/*
 * @routine C2:9A67 MagicFirstTarget
 * WHAT IT DOES: Shows the spell on its first target, and keeps it there.
 */
void MagicFirstTarget(Actor *a)
{
    a->boss.move_routine = MagicMoveOnTarget;
    magic_own(a)->aim++;
    show_on_target(a);
}

/*
 * @routine C2:9A74 MagicNextTarget
 * WHAT IT DOES: Goes on to the next character if the spell is aimed at all of them. Those who are not in play or have fallen are
 * passed over. True when no target is left.
 * HOW: The number of the one aimed at counts on from target to target. For all it began with 4, so the low bits are the next one.
 */
bool MagicNextTarget(Actor *a)
{
    enum { FOR_ALL = 4 };
    MagicShowOwn *own = magic_own(a);

    if (own->aim < FOR_ALL)
        return true;
    while (own->aim < FOR_ALL + HEROES) {
        own->target = &g.actors[own->aim - FOR_ALL];
        own->aim++;
        if (own->target->state == ACTOR_IN_PLAY && own->target->effect_done == 0 && !(own->target->condition & AILMENT_DEAD)) {
            show_on_target(a);
            return false;
        }
    }
    return true;
}

/* ---- the course of each kind ---- */

/*
 * @routine C2:99CD MagicGiveUp
 * WHAT IT DOES: A spell whose caster is beaten is over.
 */
static bool gives_up(const Actor *a)
{
    return a->boss.owner->condition & AILMENT_DEAD;
}

/*
 * @routine C2:994D MagicStrikeUpdate
 * WHAT IT DOES: Runs a plain spell: a sign at the caster, then a picture on each target.
 */
bool MagicStrikeUpdate(Actor *a)
{
    enum { SIGN, BEGIN, SHOW };

    if (gives_up(a))
        return true;
    switch (a->boss.state) {
    case SIGN:
        MagicCastSign(a);
        break;
    case BEGIN:
        MagicStrikeBegin(a);
        break;
    case SHOW:
        return MagicStrikeShow(a);
    }
    return false;
}

/*
 * @routine C2:995D MagicBoltUpdate
 * WHAT IT DOES: Runs a spell that flies from the caster to the target.
 */
bool MagicBoltUpdate(Actor *a)
{
    enum { SIGN, BEGIN, FLY };

    if (gives_up(a))
        return true;
    switch (a->boss.state) {
    case SIGN:
        MagicCastSign(a);
        break;
    case BEGIN:
        MagicBoltBegin(a);
        break;
    case FLY:
        return MagicBoltFly(a);
    }
    return false;
}

/*
 * @routine C2:996D MagicShimmerUpdate
 * WHAT IT DOES: Runs a short spell on each target in turn.
 */
bool MagicShimmerUpdate(Actor *a)
{
    enum { SIGN, BEGIN, SHOW };

    if (gives_up(a))
        return true;
    switch (a->boss.state) {
    case SIGN:
        MagicCastSign(a);
        break;
    case BEGIN:
        MagicShimmerBegin(a);
        break;
    case SHOW:
        return MagicShimmerShow(a);
    }
    return false;
}

/*
 * @routine C2:997D MagicPlainUpdate
 * WHAT IT DOES: Runs a spell that shows nothing on its targets but their reaction.
 */
bool MagicPlainUpdate(Actor *a)
{
    enum { SIGN, BEGIN, SHOW };

    if (gives_up(a))
        return true;
    switch (a->boss.state) {
    case SIGN:
        MagicCastSign(a);
        break;
    case BEGIN:
        MagicPlainBegin(a);
        break;
    case SHOW:
        return MagicPlainShow(a);
    }
    return false;
}

/*
 * @routine C2:998D MagicColourUpdate
 * WHAT IT DOES: Runs a spell whose picture changes colours while it stands on the target.
 */
bool MagicColourUpdate(Actor *a)
{
    enum { SIGN, BEGIN, SHOW };

    if (gives_up(a))
        return true;
    switch (a->boss.state) {
    case SIGN:
        MagicCastSign(a);
        break;
    case BEGIN:
        MagicStrikeBegin(a);
        break;
    case SHOW:
        return MagicColourShow(a);
    }
    return false;
}

/*
 * @routine C2:999D MagicPullUpdate
 * WHAT IT DOES: Runs a spell that drags the target to the caster.
 */
bool MagicPullUpdate(Actor *a)
{
    enum { START, BEGIN, DRAG, END };

    if (gives_up(a))
        return true;
    switch (a->boss.state) {
    case START:
        MagicPullStart(a);
        break;
    case BEGIN:
        MagicPullBegin(a);
        break;
    case DRAG:
        MagicPullDrag(a);
        break;
    case END:
        return MagicPullEnd(a);
    }
    return false;
}

/*
 * @routine C2:99AD MagicHoldUpdate
 * WHAT IT DOES: Runs a spell that holds each target until its animation is over.
 */
bool MagicHoldUpdate(Actor *a)
{
    enum { START, BEGIN, SHOW };

    if (gives_up(a))
        return true;
    switch (a->boss.state) {
    case START:
        MagicHoldStart(a);
        break;
    case BEGIN:
        MagicHoldBegin(a);
        break;
    case SHOW:
        return MagicHoldShow(a);
    }
    return false;
}

/*
 * @routine C2:99BD MagicDropUpdate
 * WHAT IT DOES: Runs a spell that falls on the target from high up.
 */
bool MagicDropUpdate(Actor *a)
{
    enum { START, FALL, LAND };

    if (gives_up(a))
        return true;
    switch (a->boss.state) {
    case START:
        MagicDropStart(a);
        break;
    case FALL:
        MagicDropFall(a);
        break;
    case LAND:
        return MagicDropLand(a);
    }
    return false;
}
