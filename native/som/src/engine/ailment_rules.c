/* The ailments of an actor: which of them hold, which shut out others, and how long they last. */
#include "engine/ailments.h"

#include "engine/objects.h"
#include "menu/actor_timers.h"
#include "menu/actor_values.h"
#include "menu/battle_messages.h"
#include "plus/plus.h"
#include "sprite/script_run.h"

enum { SHORTEST_TIME = 20 };            /* turns for which an ailment holds at least */
enum { TIME_TO_LOOK = 5 };

/* What a timer stands for (TIMER_). */
enum {
    AILMENTS_LOW = AILMENT_TANGLED | AILMENT_SLOWED | AILMENT_ASLEEP | AILMENT_FROZEN | AILMENT_PETRIFIED,
    AILMENTS_CONFUSED = AILMENT_CONFUSED | AILMENT_BALLOON,
    AILMENTS_SHAPE = AILMENT_BARREL | AILMENT_OTHER_SHAPE | AILMENT_MOOGLE,
    AILMENTS_DRAIN = AILMENT_POISONED | AILMENT_ON_FIRE
};

/* A quarter of the strength they came with, less half of the actor's defence against magic, and of that only the low byte. */
static u8 ailment_time(const Actor *a)
{
    int left = g.rules_strength / 4 - a->magic_defence / 2;
    u8 time = left < 0 ? 0 : (u8)left;

    return time < SHORTEST_TIME ? SHORTEST_TIME : time;
}

/* Starts the timers of the groups that have a new ailment. */
static void start_timers(Actor *a, u16 begun)
{
    u8 time = ailment_time(a);

    if (begun & AILMENTS_DRAIN)
        a->ailment_timers[TIMER_DRAIN] = time;
    if (begun & AILMENTS_SHAPE)
        a->ailment_timers[TIMER_SHAPE] = time;
    if (begun & AILMENTS_CONFUSED)
        a->ailment_timers[TIMER_CONFUSED] = time;
    if (begun & AILMENTS_LOW)
        a->ailment_timers[TIMER_LOW] = time;
}

/*
 * @routine C8:E441 StatusAilmentsRise
 * WHAT IT DOES: Gives an actor that is no longer dead a fresh start: ailments, damage and magic points still to come are
 * forgotten.
 *
 * A character whom no player leads was to begin his script again. The original looks for his bit in the addresses of the
 * three bytes that say who leads whom instead of in the bytes: so the first two always count as led, and the third's script
 * is started again even while a player leads him.
 */
static void StatusAilmentsRise(Actor *a)
{
    enum { HERO_SCRIPTS = 0x80 };

    g.rules_ailments_begun = 0;
    a->condition = 0;
    a->damage = 0;
    a->magic_loss = 0;
    a->magic_gain = 0;
    if ((a->marks & MARK_HERO) && actor_number(a) == SPRITE_CHILD)
        ActorScriptStart(a, HERO_SCRIPTS + SPRITE_CHILD);
}

/*
 * @routine C8:E487 StatusAilmentsLowGroup
 * WHAT IT DOES: Of the ailments of TIMER_LOW only the gravest is left, and it shuts out others too. A petrified actor also
 * is left with half of his hit points and one, in a "New Game +" with three quarters.
 *
 * What slows down takes itself off again here: the original's mask has one bit too few, so it never holds. In a "New Game +" it does.
 */
static void StatusAilmentsLowGroup(Actor *a)
{
    enum {
        SHUT_OUT_BY_SLEEP = AILMENTS_DOWN | AILMENT_TANGLED | AILMENT_SLOWED | AILMENT_BARREL,
        SHUT_OUT_BY_FROST = SHUT_OUT_BY_SLEEP | AILMENT_ASLEEP | AILMENT_BALLOON | AILMENTS_DRAIN
    };

    if (a->condition & AILMENT_PETRIFIED) {
        a->condition &= (u16)~(SHUT_OUT_BY_FROST | AILMENT_FROZEN);
        a->hit_points = plus(PLUS_DEFENSIVE_PETRIFY) ? a->hit_points - a->hit_points / 4 : a->hit_points / 2 + 1;
    } else if (a->condition & AILMENT_FROZEN) {
        a->condition &= (u16)~SHUT_OUT_BY_FROST;
    } else if (a->condition & AILMENT_ASLEEP) {
        a->condition &= (u16)~SHUT_OUT_BY_SLEEP;
        a->shields |= SHIELD_FELL_ASLEEP;
    } else if (a->condition & AILMENT_SLOWED) {
        a->condition &= (u16)~(plus_game() ? SHUT_OUT_BY_SLEEP & ~AILMENT_SLOWED : SHUT_OUT_BY_SLEEP);
    } else if (a->condition & AILMENT_TANGLED) {
        a->condition &= (u16)~AILMENTS_DOWN;
    }
}

/*
 * @routine C8:E4D7 StatusAilmentsShapeGroup
 * WHAT IT DOES: Settles the ailments that give an actor another shape against each other and the rest.
 */
static void StatusAilmentsShapeGroup(Actor *a)
{
    enum {
        SHUT_OUT_BY_MOOGLE = AILMENT_BALLOON | AILMENT_BARREL | AILMENT_OTHER_SHAPE | AILMENTS_DRAIN,
        BEFORE_OTHER_SHAPE = AILMENT_TINY | AILMENT_PETRIFIED | AILMENT_FROZEN,
        SHUT_OUT_BY_OTHER_SHAPE = AILMENT_TANGLED | AILMENT_SLOWED | AILMENT_FROZEN | AILMENT_PETRIFIED | AILMENTS_CONFUSED
            | AILMENT_BARREL | AILMENTS_DRAIN,
        BEFORE_BARREL = AILMENTS_DOWN | AILMENT_SLOWED | AILMENT_ASLEEP | AILMENT_FROZEN | AILMENT_PETRIFIED | AILMENT_BALLOON
            | AILMENTS_DRAIN
    };

    if (a->condition & AILMENT_MOOGLE) {
        a->condition &= (u16)~SHUT_OUT_BY_MOOGLE;
    } else if (a->condition & AILMENT_OTHER_SHAPE) {
        if (a->condition & BEFORE_OTHER_SHAPE)
            a->condition &= (u16)~AILMENT_OTHER_SHAPE;
        else
            a->condition &= (u16)~SHUT_OUT_BY_OTHER_SHAPE;
    } else if ((a->condition & AILMENT_BARREL) && (a->condition & BEFORE_BARREL)) {
        a->condition &= (u16)~AILMENT_BARREL;
    }
}

/*
 * @routine C8:E50F StatusAilmentsDrainGroup
 * WHAT IT DOES: Settles the two ailments that take hit points one by one.
 */
static void StatusAilmentsDrainGroup(Actor *a)
{
    enum { BEFORE_POISON = AILMENT_MOOGLE | AILMENT_OTHER_SHAPE | AILMENT_PETRIFIED | AILMENT_FROZEN };

    if (a->condition & AILMENT_ON_FIRE)
        a->condition &= (u16)~(AILMENT_POISONED | AILMENT_BARREL | AILMENT_BALLOON);
    else if ((a->condition & AILMENT_POISONED) && (a->condition & BEFORE_POISON))
        a->condition &= (u16)~AILMENT_POISONED;
}

/* Whether anybody of the party still has hit points: else there is nothing more to tell. */
static bool party_alive(void)
{
    for (int i = 0; i < HEROES; i++)
        if (g.actors[i].state != ACTOR_FREE && g.actors[i].hit_points != 0)
            return true;
    return false;
}

/*
 * @routine C8:E301 StatusAilmentsEnforce
 * WHAT IT DOES: Puts an actor's ailments into force: the ones a blow, a spell or a trap has just given, and any other change
 * since the last time.
 */
void StatusAilmentsEnforce(Actor *a)
{
    enum { MARKED_AS_ACTED_ON = AILMENT_ON_FIRE | AILMENT_BARREL | AILMENT_BALLOON | AILMENT_PETRIFIED | AILMENT_FROZEN };
    u16 before = a->condition_in_force;
    u16 begun = g.rules_ailments_given & ~a->guarded_ailments;

    g.rules_ailments_given = 0;
    a->condition = (a->condition | begun) & ~a->guarded_ailments;
    begun |= a->condition & ~before & ~AILMENTS_DOWN;
    g.rules_ailments_begun = begun;
    if ((a->condition & ~AILMENTS_DOWN) != before)
        a->changes |= CHANGED_AILMENTS;
    else if (begun == 0)
        return;

    u16 ended = before & ~a->condition;
    bool life_changed = false;
    if (ended & AILMENT_DEAD) {
        StatusAilmentsRise(a);
        life_changed = true;
    }
    if (a->condition & AILMENT_DEAD) {
        a->condition = AILMENT_DEAD;
        g.rules_ailments_begun &= AILMENT_DEAD;
    }
    if (g.rules_ailments_begun & AILMENT_DEAD) {
        g.rules_ailments_begun = AILMENT_DEAD;
        a->condition = AILMENT_DEAD;
        life_changed = true;
    }
    a->condition_in_force = a->condition & ~AILMENTS_DOWN;

    StatusAilmentsLowGroup(a);
    StatusAilmentsShapeGroup(a);
    StatusAilmentsDrainGroup(a);
    g.rules_ailments_begun &= a->condition;
    if (g.rules_ailments_begun & MARKED_AS_ACTED_ON)
        a->marks |= MARK_ACTED_ON;
    start_timers(a, g.rules_ailments_begun);

    if (life_changed)
        a->act = ACT_NONE;
    if (ended & AILMENT_CONFUSED)
        StatusPadsTurn();
    StatusActorUpdate(a);
    a->look_timer = TIME_TO_LOOK;
    StatusLookSetBody(a);
    StatusLookSetHeld(a);
    g.party_changed = true;
    if (party_alive())
        TextSayAilments(a, g.rules_ailments_begun);
}
