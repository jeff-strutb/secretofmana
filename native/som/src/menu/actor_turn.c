/* actor_turn.c: an actor's turn in the fighting rules: what has happened to it, and what of that is to be shown. */
#include "menu/actor_turn.h"

#include "engine/ailments.h"
#include "engine/objects.h"
#include "menu/actor_acts.h"
#include "menu/actor_points.h"
#include "menu/actor_timers.h"
#include "menu/actor_values.h"
#include "menu/strike_rules.h"
#include "plus/plus.h"
#include "sprite/script_run.h"

enum {
    /* while one of these has just begun or ended no act and no number is told */
    AILMENTS_SETTLING = AILMENT_DEAD | AILMENT_ON_FIRE | AILMENT_MOOGLE | AILMENT_BARREL | AILMENT_TINY | AILMENT_BALLOON
                        | AILMENT_PETRIFIED | AILMENT_FROZEN,
    /* with one of these an act that waits is dropped */
    AILMENTS_NO_ACT = AILMENT_DEAD | AILMENT_ON_FIRE | AILMENT_BARREL | AILMENT_BALLOON | AILMENT_PETRIFIED | AILMENT_FROZEN
                      | AILMENT_ASLEEP,
    /* with one of these neither death nor sleep is told */
    AILMENTS_NOT_TOLD = AILMENT_ON_FIRE | AILMENT_BARREL | AILMENT_BALLOON | AILMENT_PETRIFIED | AILMENT_FROZEN,
    /* these break into the actor's script, the second set only when no player leads him */
    AILMENTS_BREAK_IN = AILMENT_ON_FIRE | AILMENT_BALLOON | AILMENT_PETRIFIED | AILMENT_FROZEN,
    AILMENTS_BREAK_IN_ALONE = AILMENTS_BREAK_IN | AILMENT_MOOGLE | AILMENT_BARREL | AILMENT_TINY,

    MARK_OF_LIMITS = 999 >> 8,  /* StatusActorUpdate leaves this in ActorNews.walk_on_mark */
    MARK_OF_SCRIPT = 0x64,      /* and the common script for an enemy's ailments this, the high byte of its place */
    SCRIPT_RETURNS = 16,

    GATHERING_TURNS = 64,       /* then EFFECT_GATHERS is taken off */
    KIND_OPENED_CHEST = 0xEA
};

static ActorNews no_news(void)
{
    return (ActorNews){ .kind = NEWS_NONE };
}

static ActorNews act_news(u8 act)
{
    return (ActorNews){ .kind = NEWS_ACT, .act = act, .walk_on_mark = act };
}

/* Puts the ailments into force, and gives what the original has in the high byte of its answer after that: 0 when nothing
   has changed or when the messages were made, else what the last step looked at. */
static u8 enforce_ailments(Actor *who)
{
    u16 allowed = (u16)~who->guarded_ailments;
    u16 given = g.rules_ailments_given & allowed;
    u16 lasting = (u16)((who->condition | given) & allowed & ~AILMENTS_DOWN);
    bool changed = given != 0 || lasting != who->condition_in_force;

    StatusAilmentsEnforce(who);
    if (!changed) {
        return 0;
    }
    for (int i = 0; i < HEROES; i++) {
        if (g.actors[i].state != ACTOR_FREE && g.actors[i].hit_points != 0) {
            return 0;
        }
    }
    if ((who->marks & MARK_BOSS) || (who->condition & (AILMENT_DEAD | AILMENT_ON_FIRE | AILMENT_BALLOON))) {
        return MARK_OF_LIMITS;
    }
    return (u8)(who->condition >> 8);
}

/* The changes that wait, if any; they count as told. */
static ActorNews take_changes(Actor *who, u16 ailments)
{
    ActorNews news = no_news();

    if (who->changes != 0) {
        news = (ActorNews){ .kind = NEWS_CHANGED, .changes = who->changes, .ailments = ailments };
        who->changes = 0;
    }
    return news;
}

/*
 * @routine C0:3E80 StatusActorNewConditions
 * WHAT IT DOES: Takes in that an actor's ailments or its look have changed, and gives the ailments that have begun or
 * ended, 0 when they are not looked at.
 * HOW: With a new kind or look the values are worked out anew, and the magic on the weapon ends. A hero who has died or
 * come back gets the mark for the act that tells it.
 */
static u16 StatusActorNewConditions(Actor *who, u8 *walk_on_mark)
{
    if (who->changes & (CHANGED_KIND | CHANGED_LOOK)) {
        if (!plus(PLUS_PERSISTENT_SABER_BUFFS))
            who->weapon_magic_left = 0;
        StatusActorUpdate(who);
        *walk_on_mark = MARK_OF_LIMITS;
    }
    if (!(who->changes & CHANGED_AILMENTS) || (who->marks & MARK_BOSS)) {
        return 0;
    }

    u16 changed = who->condition ^ who->condition_before;
    if ((changed & AILMENT_DEAD) && (who->marks & MARK_HERO)) {
        who->shields |= SHIELD_LIFE_CHANGED;
    }
    u16 begun = changed & who->condition;
    if (begun & AILMENTS_BREAK_IN) {
        who->marks |= MARK_ACTED_ON;
    }
    if (begun & (who->player != 0 ? AILMENTS_BREAK_IN : AILMENTS_BREAK_IN_ALONE)) {
        who->marks |= MARK_TELL_SCRIPT;
    }
    who->condition_before = who->condition;
    *walk_on_mark = (u8)(who->condition >> 8);
    return changed;
}

/*
 * @routine C0:3F08 StatusActorTellSprites
 * WHAT IT DOES: Has the common script for a grave ailment break into the actor's own, once.
 * HOW: The Japanese version leaves it when the script has eleven or more returns stacked.
 */
static void StatusActorTellSprites(Actor *who, u8 *walk_on_mark)
{
    if (!(who->marks & MARK_TELL_SCRIPT)) {
        return;
    }
    who->marks &= (u8)~MARK_TELL_SCRIPT;
    *walk_on_mark = who->script_depth + 1 < SCRIPT_RETURNS ? MARK_OF_SCRIPT : 0;
    ActorScriptInterrupt(who, (who->marks & MARK_HERO) ? SCRIPT_HERO_AILING : SCRIPT_ENEMY_AILING);
}

/*
 * @routine C0:3AC8 StatusActorMarked
 * WHAT IT DOES: The turn of an actor that has been acted on, is at a chest, waits for a spell or does not fight.
 * HOW: One that has been acted on goes into animation 0, unless a spell is at work with it. So does one whose
 * "attacker" is an opened chest still there. Else there is nothing to tell, and it is no longer at a chest.
 */
static ActorNews StatusActorMarked(Actor *who, u8 walk_on_mark)
{
    if ((who->marks & MARK_ACTED_ON) && (who->effect == EFFECT_NONE || who->effect == EFFECT_NUMBER)) {
        who->marks &= (u8)~MARK_ACTED_ON;
        return act_news(0);
    }
    if (who->attacker != ACTOR_NOBODY) {
        const Actor *chest = &g.actors[who->attacker];
        if (chest->kind == KIND_OPENED_CHEST && chest->state != ACTOR_FREE) {
            return act_news(0);
        }
        walk_on_mark = (u8)(who->attacker * 2);
    }
    who->marks &= (u8)~MARK_AT_CHEST;
    return (ActorNews){ .kind = NEWS_NONE, .walk_on_mark = walk_on_mark };
}

/* The act or the number that waits. An act that the ailments forbid is dropped, and the number has its turn. */
static ActorNews take_act_or_number(Actor *who)
{
    if (who->act != ACT_NONE) {
        u8 act = who->act;

        who->act = ACT_NONE;
        if (!((who->condition | who->condition_before) & AILMENTS_NO_ACT)) {
            return act_news(act);
        }
    }
    if (who->show_number != SHOW_NOTHING) {
        ActorNews news = { .kind = NEWS_NUMBER, .manner = who->show_number, .number = who->number };

        who->show_number = SHOW_NOTHING;
        return news;
    }
    return no_news();
}

/* A hero's death or return, or that one has fallen asleep. */
static ActorNews take_life_or_sleep(Actor *who)
{
    if (who->shields & SHIELD_LIFE_CHANGED) {
        who->shields &= (u8)~SHIELD_LIFE_CHANGED;
        return act_news((who->condition & AILMENT_DEAD) ? ACT_LIES_DEAD : ACT_HERO_HEALED);
    }
    if (who->shields & SHIELD_FELL_ASLEEP) {
        who->shields &= (u8)~SHIELD_FELL_ASLEEP;
        if (who->condition & AILMENT_ASLEEP) {
            return act_news((who->marks & (MARK_HERO | MARK_SPECIAL)) ? ACT_HERO_ASLEEP : ACT_ENEMY_ASLEEP);
        }
    }
    return no_news();
}

/* What there is to tell of the actor itself, the first of all that waits. */
static ActorNews look_for_news(Actor *who, u8 *walk_on_mark)
{
    ActorNews news = no_news();

    if (!((who->condition ^ who->condition_before) & AILMENTS_SETTLING)) {
        news = take_act_or_number(who);
    }
    if (news.kind == NEWS_NONE && !(who->condition_before & AILMENTS_NOT_TOLD)) {
        news = take_life_or_sleep(who);
    }
    if (news.kind == NEWS_NONE) {
        *walk_on_mark = (u8)(who->condition_before >> 8);
        u16 ailments = StatusActorNewConditions(who, walk_on_mark);

        news = take_changes(who, ailments);
        news.walk_on_mark = *walk_on_mark;
    }
    return news;
}

/*
 * @routine C0:3B16 StatusActorFullTurn
 * WHAT IT DOES: The whole turn of an actor: ailments, blows, timers, damage and healing, and then the first thing of all
 * that which is to be shown. The others keep until the next turn.
 */
static ActorNews StatusActorFullTurn(Actor *who)
{
    StatusLeavePlaceMark(who);
    if (who->condition & AILMENT_CONFUSED) {
        StatusPadsTurn();
    }
    StatusAilmentsEnforce(who);
    StatusBlowsTaken(who);
    StatusTimers(who);
    u8 walk_on_mark = enforce_ailments(who);
    StatusPointsSettle(who);                            /* what this leaves in the byte is always replaced below */
    StatusActorTellSprites(who, &walk_on_mark);

    if (who->marks & MARK_ACTED_ON) {
        return StatusActorMarked(who, walk_on_mark);
    }
    if (who->effect == EFFECT_NONE || who->effect == EFFECT_NUMBER) {
        ActorNews news = look_for_news(who, &walk_on_mark);

        if (news.kind != NEWS_NONE) {
            return news;
        }
    }
    if ((who->marks & MARK_HERO) && g.party_changed) {
        g.party_changed = false;
        return (ActorNews){ .kind = NEWS_PARTY };
    }
    return (ActorNews){ .kind = NEWS_NONE, .walk_on_mark = walk_on_mark };
}

/*
 * @routine C0:3A3A StatusActorRefresh
 * WHAT IT DOES: The short form of an actor's turn: brings its ailments and its look up to date.
 * HOW: When nobody plays, the first player is given the first hero.
 */
ActorNews StatusActorRefresh(Actor *who)
{
    if (g.player_hero_bits[0] == 0 && g.player_hero_bits[1] == 0 && g.player_hero_bits[2] == 0) {
        g.player_hero_bits[0] = 0x80 | 1;
        g.actors[0].player = 1;
    }
    u8 walk_on_mark = enforce_ailments(who);
    u16 ailments = StatusActorNewConditions(who, &walk_on_mark);
    ActorNews news = take_changes(who, ailments);

    news.walk_on_mark = walk_on_mark;
    return news;
}

/*
 * @routine C0:3A79 StatusActorTurn
 * WHAT IT DOES: Settles once a frame what has happened to an actor in the fight.
 * HOW: One that has gathered power for 64 turns is let go of. One that rests gets nothing this turn, and at the end of
 * the rest the blows it was dealt in the meantime are forgotten.
 */
ActorNews StatusActorTurn(Actor *who)
{
    g.rules_strength = 0;

    if (who->effect == EFFECT_GATHERS) {
        who->effect_turns++;
        if (who->effect_turns == GATHERING_TURNS) {
            who->effect = EFFECT_NONE;
            who->effect_turns = 0;
        }
    } else {
        who->effect_turns = 0;
    }

    if (who->rest != 0) {
        who->rest--;
        if (who->rest == 0) {
            who->hit_by = 0;
        }
        return no_news();
    }
    if (who->marks & (MARK_ACTED_ON | MARK_AT_CHEST | MARK_WAITS_FOR_SPELL | MARK_NO_FIGHTER)) {
        return StatusActorMarked(who, 0);
    }
    return StatusActorFullTurn(who);
}
