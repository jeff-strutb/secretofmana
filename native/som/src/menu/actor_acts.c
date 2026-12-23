/* actor_acts.c: the animations an actor goes into when it is struck, dodges, falls or is healed. */
#include "menu/actor_acts.h"

#include "menu/status_random.h"
#include "plus/plus.h"
#include "plus/strikes.h"

enum {
    /* these keep an actor as it is */
    AILMENTS_CANNOT_MOVE = AILMENT_DEAD | AILMENT_ON_FIRE | AILMENT_BARREL | AILMENT_BALLOON | AILMENT_PETRIFIED
                           | AILMENT_FROZEN | AILMENT_ASLEEP | AILMENT_SLOWED,
    AILMENTS_CANNOT_DODGE = AILMENTS_CANNOT_MOVE | AILMENT_TANGLED | AILMENT_FLINCHES,

    NEVER_FALLS = 0xF000,
    SHORTEST_FALL = 6,          /* turns */
    LAST_FALL = 32,
    MAGIC_LOST_TURNS = 3
};

/* The one of two acts that fits: the heroes' and that of the special enemies, or the other enemies'. */
static u8 act_for(const Actor *who, u8 hero_act, u8 enemy_act)
{
    return (who->marks & (MARK_HERO | MARK_SPECIAL)) ? hero_act : enemy_act;
}

/*
 * @routine C0:4F6E StatusActSet
 * WHAT IT DOES: Sets the act an actor does next, but not while a number is still to be shown over its head.
 */
static void StatusActSet(Actor *who, u8 act)
{
    if (who->show_number == 0) {
        who->act = act;
    }
}

/*
 * @routine C0:4E6B StatusActDodgeFar
 * @routine C0:4E6F StatusActDodge
 * WHAT IT DOES: Has an actor dodge a blow that missed, in one of three ways by chance. Not when another act or a number
 * waits.
 */
void StatusActDodge(Actor *who)
{
    if ((who->condition & AILMENTS_CANNOT_DODGE) || who->act != ACT_NONE || who->show_number != 0) {
        return;
    }
    int way = StatusRandom() * 3 / 256;

    if (plus(PLUS_MANUAL_BLOCK) && (who->marks & (MARK_HERO | MARK_SPECIAL)))
        way = 2;                                        /* he leaps out of the way: the others are what blocking looks like */
    who->act = (u8)(act_for(who, ACT_HERO_DODGES, ACT_ENEMY_DODGES) + way);
}

/*
 * @routine C0:4EA9 StatusActFallDead
 * WHAT IT DOES: Has an actor without hit points fall, the act after the one for being struck.
 */
static void StatusActFallDead(Actor *who, u8 struck_act)
{
    who->act = (u8)(struck_act + 1);
    who->condition = (u16)((who->condition & 0xFF00) | AILMENT_FALLEN);     /* the lesser ailments are gone */
    who->ailment_timers[TIMER_DOWN] = LAST_FALL;
}

/*
 * @routine C0:4EBC StatusActStruck
 * WHAT IT DOES: Has an actor fall from damage above a quarter of the most hit points it can have, and flinch from less.
 * HOW: An enemy stays so for an eighth of the damage in turns, a hero for one turn.
 */
void StatusActStruck(Actor *who, u16 damage)
{
    if (who->condition & AILMENTS_CANNOT_MOVE) {
        return;
    }
    u8 act = act_for(who, ACT_HERO_STRUCK, ACT_ENEMY_STRUCK);
    if (who->hit_points == 0) {
        StatusActFallDead(who, act);
        return;
    }
    u16 down = AILMENT_FLINCHES;
    u16 falls_above = plus(PLUS_QUICK_RECOVERY) ? NEVER_FALLS : who->hit_points_most / 4;

    if (plus(PLUS_STRONG_AND_WEAK_ATTACKS))
        falls_above = plus_falls_above(who, damage, falls_above);
    if (damage > falls_above) {
        act++;
        down = AILMENT_FALLEN;
    }
    StatusActSet(who, act);
    who->condition = (u16)((who->condition & ~AILMENTS_DOWN) | down);

    u8 turns = (u8)(damage / 8);                        /* 999 / 8 at the most */
    if (turns < SHORTEST_FALL) {
        turns = SHORTEST_FALL;
    }
    who->ailment_timers[TIMER_DOWN] = (who->marks & MARK_HERO) || plus(PLUS_QUICK_RECOVERY) ? 1 : turns;
}

/*
 * @routine C0:4F1E StatusActMagicLost
 * WHAT IT DOES: Has an actor flinch from the loss of magic points, harder when it is above a quarter of the most it can
 * have. No ailment goes with it.
 */
void StatusActMagicLost(Actor *who, u8 loss)
{
    if (who->condition & AILMENTS_CANNOT_MOVE) {
        return;
    }
    u8 act = act_for(who, ACT_HERO_STRUCK, ACT_ENEMY_STRUCK);
    if (loss > who->magic_points_most / 4) {
        act++;
    }
    StatusActSet(who, act);
    who->ailment_timers[TIMER_DOWN] = MAGIC_LOST_TURNS;
}

/*
 * @routine C0:4F4F StatusActHealed
 * WHAT IT DOES: Has an actor show that it was healed.
 */
void StatusActHealed(Actor *who)
{
    if (!(who->condition & AILMENTS_CANNOT_MOVE)) {
        StatusActSet(who, act_for(who, ACT_HERO_HEALED, ACT_ENEMY_HEALED));
    }
}
