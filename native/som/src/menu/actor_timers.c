/* actor_timers.c: what wears off with time in an actor: ailments, magic, poison, the Mana Sword; and the players' pads. */
#include "menu/actor_timers.h"

#include <string.h>

#include "engine/ailments.h"
#include "engine/objects.h"
#include "menu/actor_acts.h"
#include "menu/actor_death.h"
#include "menu/actor_values.h"
#include "menu/battle_messages.h"
#include "menu/status_money.h"
#include "plus/plus.h"

enum {
    SOUND_POISON = 0x39,
    HELD_LIES_DEAD = 0xF1,      /* Actor.weapon_in_hand: the picture of a hero who lies dead */
    PLACE_REACH = 12            /* dots from a marked place in each direction */
};

/* Where each hero stood when StatusPlaceMark marked the place. */
static KEEP struct { u16 x, y; } marked_places[HEROES];

/* All marked places become 0, 0. The original does it in TextQueueReset, which clears 512 bytes from the messages on. */
void StatusPlaceForget(void)
{
    memset(marked_places, 0, sizeof marked_places);
}

/* Counts a timer down; true at its end. One that stands at 0 already goes on from 255. */
static bool timer_ends(u8 *timer)
{
    (*timer)--;
    return *timer == 0;
}

/*
 * @routine C0:3CA5 StatusFallAndDeath
 * WHAT IT DOES: Lets an actor get up again after a fall, and settles that one without hit points is dead.
 * HOW: A fall does not end while a number is still to be shown. One without hit points is dead after it. One that is not
 * down dies at once: for an enemy its end is dealt with, a hero goes into the act of lying dead.
 */
static void StatusFallAndDeath(Actor *who)
{
    bool was_down = (who->condition & AILMENTS_DOWN) != 0;

    if (was_down) {
        if (!timer_ends(&who->ailment_timers[TIMER_DOWN])) {
            return;
        }
        if (who->show_number != 0) {
            who->ailment_timers[TIMER_DOWN]++;          /* ends again next turn */
            return;
        }
        who->condition &= (u16)~AILMENTS_DOWN;
    } else if (who->condition & AILMENT_DEAD) {
        return;
    }
    if (who->hit_points != 0) {
        return;
    }
    if (who->marks & MARK_HERO) {
        who->act = ACT_LIES_DEAD;
        g.party_changed = true;
    } else {
        who->changes |= CHANGED_AILMENTS;
        who->condition_in_force = 0;
        who->condition_before = 0;
        who->condition = AILMENT_DEAD;
        StatusActorDies(who);
        return;
    }
    who->condition = (u16)(AILMENT_DEAD | (who->condition & 0x00FF));   /* the ailments of the low byte stay for now */
}

/*
 * @routine C0:3D1C StatusTimerAilments
 * WHAT IT DOES: Counts the time of the ailments from tangled to petrified and ends them. A fallen actor's time runs too.
 */
static void StatusTimerAilments(Actor *who)
{
    enum { ENDING = AILMENT_TANGLED | AILMENT_SLOWED | AILMENT_ASLEEP | AILMENT_FROZEN | AILMENT_PETRIFIED };

    if ((who->condition & (ENDING | AILMENT_FALLEN)) && timer_ends(&who->ailment_timers[TIMER_LOW])) {
        who->condition &= (u16)~ENDING;
    }
}

/*
 * @routine C0:3D31 StatusTimerConfusion
 * WHAT IT DOES: Counts the time of being confused or a balloon and ends both.
 */
static void StatusTimerConfusion(Actor *who)
{
    enum { ENDING = AILMENT_CONFUSED | AILMENT_BALLOON };

    if ((who->condition & ENDING) && timer_ends(&who->ailment_timers[TIMER_CONFUSED])) {
        who->condition &= (u16)~ENDING;
    }
}

/*
 * @routine C0:3D4D StatusTimerBits3And4
 * WHAT IT DOES: Counts the time of being a moogle or another enemy and ends both.
 */
static void StatusTimerBits3And4(Actor *who)
{
    enum { ENDING = AILMENT_OTHER_SHAPE | AILMENT_MOOGLE };

    if ((who->condition & ENDING) && timer_ends(&who->ailment_timers[TIMER_SHAPE])) {
        who->condition &= (u16)~ENDING;
    }
}

/*
 * @routine C0:3D5F StatusTimerPoison
 * WHAT IT DOES: Takes a hit point at a time, with a sound, from an actor that is poisoned or on fire.
 * HOW: Never the last one: with one point left, or at the end of the time, the two ailments are gone. In a "New Game +" the poison takes
 * a sixty-fourth of all he can have, the fire of what he has.
 */
static void StatusTimerPoison(Actor *who)
{
    enum { ENDING = AILMENT_POISONED | AILMENT_ON_FIRE };

    if (!(who->condition & ENDING)) {
        return;
    }
    if (!timer_ends(&who->ailment_timers[TIMER_DRAIN])) {
        g.party_changed = true;
        if (who->hit_points > 1) {
            int taken = 1;

            if (plus(PLUS_DANGEROUS_POISON_AND_ENGULF))
                taken = ((who->condition & AILMENT_ON_FIRE ? who->hit_points : who->hit_points_most) + 63) / 64;
            who->hit_points = taken < who->hit_points ? (u16)(who->hit_points - taken) : 1;
            StatusPlaySound(SOUND_POISON);
            return;
        }
    }
    who->condition &= (u16)~ENDING;
}

static void count_magic(Actor *who, u8 bits, u8 *timer)
{
    if ((who->magic & bits) && timer_ends(timer)) {
        who->magic &= (u8)~bits;
    }
}

/*
 * @routine C0:3D91 StatusTimerMagic
 * WHAT IT DOES: Counts the time of the four kinds of magic that raise or lower an actor's values. When the last of them has
 * ended a message says that the magic has faded.
 */
static void StatusTimerMagic(Actor *who)
{
    if (who->magic == 0) {
        return;
    }
    count_magic(who, MAGIC_DEFENCE_UP | MAGIC_DEFENCE_DOWN, &who->defence_magic_time);
    count_magic(who, MAGIC_EVADE_UP | MAGIC_EVADE_DOWN, &who->evade_magic_time);
    count_magic(who, MAGIC_HIT_UP | MAGIC_HIT_DOWN, &who->hit_magic_time);
    count_magic(who, MAGIC_ATTACK_UP | MAGIC_ATTACK_DOWN, &who->attack_magic_time);
    if (who->magic == 0) {
        TextSayMagicFaded(who);
    }
}

/*
 * @routine C0:3C88 StatusManaSwordEnds
 * WHAT IT DOES: One of the two Mana Magics on the first hero's sword ends: he gets the weapon back that he had before, and a
 * message says that the magic has faded. When the other one ends there is nothing left to do.
 */
static void StatusManaSwordEnds(Actor *hero)
{
    if (hero->first_weapon != WEAPON_MANA_SWORD) {
        return;
    }
    hero->first_weapon = g.hero_weapon_kept;
    StatusLookSetHeld(hero);
    hero->changes |= CHANGED_LOOK;
    StatusActorUpdate(hero);
    TextSayMagicFaded(hero);
}

static void count_mana_magic(Actor *hero, u8 *timer)
{
    if (*timer != 0 && timer_ends(timer)) {
        StatusManaSwordEnds(hero);
    }
}

/*
 * @routine C0:3C19 StatusTimers
 * WHAT IT DOES: Counts everything in an actor that ends by itself.
 * HOW: look_timer goes down each turn and round; at 0 a dead hero is shown lying. The fall is looked at each turn, all other
 * ailments and magic every fourth. An ailment that a cure has left behind is told in a message.
 */
void StatusTimers(Actor *who)
{
    if (timer_ends(&who->look_timer) && (who->condition & AILMENT_DEAD) && (who->marks & MARK_HERO)) {
        who->changes |= CHANGED_LOOK;
        who->weapon_in_hand = HELD_LIES_DEAD;
    }
    StatusFallAndDeath(who);
    if (who->look_timer % 4 != 0) {
        return;
    }
    StatusTimerAilments(who);
    StatusTimerConfusion(who);
    StatusTimerBits3And4(who);
    StatusTimerPoison(who);
    StatusTimerMagic(who);
    if (who == &g.actors[0]) {
        count_mana_magic(who, &g.mana_magic_timers[1]);
        count_mana_magic(who, &g.mana_magic_timers[0]);
    }
    if (who->shields & SHIELD_CURE_TRIED) {
        who->shields &= (u8)~SHIELD_CURE_TRIED;
        if (who->condition != 0) {
            TextSayRecoveryFailed();
        }
    }
}

/* Whether a place is within reach of the marked one. Where that is less than 12 dots from the map's edge the original's
   lower bound wraps round, so that no place is. */
static bool in_reach(u16 place, u16 marked)
{
    u16 end = (u16)(marked + PLACE_REACH);
    u16 first = (u16)(end - 2 * PLACE_REACH);

    return place < end && place >= first;
}

/*
 * @routine C0:3DDC StatusLeavePlaceMark
 * WHAT IT DOES: Notices when a hero has left the place that was marked for him: he loses the mark, and the event flag for it
 * is cleared.
 */
void StatusLeavePlaceMark(Actor *who)
{
    if (!(who->shields & SHIELD_PLACE_MARKED)) {
        return;
    }
    int hero = actor_number(who);
    if (!in_reach((u16)who->x, marked_places[hero].x) || !in_reach((u16)who->y, marked_places[hero].y)) {
        g.event_flags[FLAG_AT_MARKED_PLACE] = 0;
        who->shields &= (u8)~SHIELD_PLACE_MARKED;
    }
}

/*
 * @routine C0:3E35 StatusPlaceMark
 * WHAT IT DOES: Marks the place where a hero stands: the one of the first player whose buttons do not count just now, the one
 * who has started the event.
 */
void StatusPlaceMark(void)
{
    for (int player = 0; player < COUNT(g.player_hero_bits); player++) {
        u8 bits = g.player_hero_bits[player];

        if (!(bits & 0x80)) {
            continue;
        }
        int hero = (bits & 1) ? BOY : (bits & 2) ? GIRL : SPRITE_CHILD;
        Actor *who = &g.actors[hero];

        who->shields |= SHIELD_PLACE_MARKED;
        marked_places[hero].x = (u16)who->x;
        marked_places[hero].y = (u16)who->y;
        return;
    }
}

/*
 * @routine C0:3F28 StatusPadsTurnFar
 * @routine C0:3F2C StatusPadsTurn
 * WHAT IT DOES: Gives the players the controller setups they have chosen, and turns the directions round for each whose hero is
 * confused.
 */
void StatusPadsTurn(void)
{
    for (int player = 0; player < COUNT(g.pad_layouts); player++) {
        g.pad_layouts[player] = g.pad_setups_chosen[player];
    }
    for (int i = HEROES - 1; i >= 0; i--) {
        const Actor *hero = &g.actors[i];

        if ((hero->condition & AILMENT_CONFUSED) && hero->player != 0) {
            int player = hero->player - 1;

            g.pad_layouts[player] ^= 3;
        }
    }
}
