/* object_script_commands.c: the orders of an animation that wait or end it, and what an object does next. */
#include "engine/object_orders.h"

#include "engine/missiles.h"
#include "engine/object_animate.h"
#include "engine/object_life.h"
#include "engine/objects.h"
#include "engine/party.h"
#include "engine/spells.h"
#include "plus/plus.h"

/*
 * @routine C0:F8B3 ObjectChooseDeed
 * WHAT IT DOES: Lets an object choose what to do next by its script, if it may. While the party gathers a hero only has his walk
 * ended.
 */
bool ObjectChooseDeed(Actor *a, ScriptCall call)
{
    if (g.logo_stage != LOGO_OFF || g.leave_state != 0 || g.hold_marks != 0 || (g.map_arrival_kind & ARRIVAL_ENDS_MAP)
        || (a->state & ACTOR_OUT_OF_PLAY)) {
        return call.nobody_on_screen;
    }
    if (actor_is_hero(a)) {
        if (a->hidden != 0 || (a->condition & AILMENT_DEAD)) {
            return call.nobody_on_screen;
        }
        call.nobody_on_screen = (g.party_gathering & 0x40) != 0;        /* while he leaves the map by a door or by steps */
        if (g.party_gathering & 0x80) {
            a->walking = false;
            return call.nobody_on_screen;
        }
    } else if (a->scriptless || a == g.event_object) {
        return call.nobody_on_screen;
    }
    return ObjectObeyScript(a, call);
}

/*
 * @routine C0:F8EE ObjectAnimateNextDeed
 * WHAT IT DOES: An animation is over: the object chooses its next deed and is animated anew. One whom a player leads, one under an
 * effect and one whose last order is not carried out do not choose.
 */
static ScriptGoes ObjectAnimateNextDeed(Actor *a, bool nobody_on_screen)
{
    a->animated = ANIMATE_ANEW;
    if (a->player == 0 && a->effect == EFFECT_NONE && a->order_done) {
        nobody_on_screen = ObjectChooseDeed(a, (ScriptCall){ .after_animation = true, .nobody_on_screen = nobody_on_screen });
    }
    return ObjectAnimateBody(a, nobody_on_screen) == WAITING ? SCRIPT_WAITS : SCRIPT_RESTS;
}

/* A blow is over and the weapon recharges: 50 turns, and half of what the agility lacks to 100. */
static void recharge(Actor *a, bool *nobody_on_screen)
{
    u8 lacking = (u8)(100 - a->agility);    /* more than 100 would wrap round, as in the original */

    a->charge = 0;
    a->recharge = (u8)(lacking / 2 + 50);
    *nobody_on_screen = a->recharge >= 0x80;
}

/* The end of an animation. */
static ScriptGoes end_of_script(Actor *a, const u8 **at, bool *nobody_on_screen)
{
    a->frame_time = 0;
    if (a->steps_away != 0) {
        a->steps_away = 0;
        *at = a->steps_back;
        return SCRIPT_GOES_ON;
    }
    a->strike_shown = 0;

    if (a->deed != DEED_NONE) {
        bool charged = a->deed & DEED_STRIKES_CHARGED;

        if (charged) {
            a->charge_step = 0;
            a->charge_level = 0;
        }
        if (charged || a->deed == DEED_STRIKES) {
            if (plus(PLUS_TURBO_MODE)) {
                PartyGaugeAtRest(a);
                if (!a->missiles_fly)
                    a->charge = 0;
            } else if (!a->missiles_fly) {  /* else the last of them does this */
                recharge(a, nobody_on_screen);
            }
        } else if (a->deed == DEED_EVENT_POSE && g.event_state != EVENT_NONE) {
            *at = a->script_start;
            return SCRIPT_GOES_ON;
        }
        a->deed = DEED_NONE;
        a->animation = 0;
        a->forced_time = 0;
        a->event_waits = false;
        a->speed_x = 0;
        a->speed_y = 0;
        a->rise = 0;
    }
    return ObjectAnimateNextDeed(a, *nobody_on_screen);
}

/* The object waits at this order until its next turn. */
static ScriptGoes stay_here(Actor *a, const u8 *at)
{
    a->script_next = at;
    return SCRIPT_RESTS;
}

static ScriptGoes past_order(const u8 **at)
{
    ++*at;
    return SCRIPT_GOES_ON;
}

/*
 * @routine C0:F90B ObjectScriptCommand
 * WHAT IT DOES: Carries out one order of an animation.
 */
ScriptGoes ObjectScriptCommand(Actor *a, const u8 **at, bool *nobody_on_screen)
{
    enum { SHOOT = 0xFB, HOLD_BY_EFFECT = 0xFC, LET_SPELL_GO = 0xFD, HOLD_BY_AILMENT = 0xFE };
    enum {
        AILMENTS_HOLD = AILMENTS_DOWN | AILMENT_SLOWED | AILMENT_ASLEEP | AILMENT_FROZEN | AILMENT_PETRIFIED
    };

    switch (**at) {
    case SCRIPT_END:
        return end_of_script(a, at, nobody_on_screen);
    case HOLD_BY_AILMENT:
        return a->condition & AILMENTS_HOLD ? stay_here(a, *at) : past_order(at);
    case SHOOT:
        if (!a->missiles_fly && a->shot_shape != 0) {
            *nobody_on_screen = false;
        }
        ObjectShoot(a);
        return past_order(at);
    case HOLD_BY_EFFECT:
        return (a->effect & EFFECT_NUMBER) || (a->condition & AILMENTS_DOWN) ? stay_here(a, *at) : past_order(at);
    case LET_SPELL_GO:
        if (a->effect == EFFECT_NONE) {
            return past_order(at);
        }
        a->script_next = *at;
        if (a->effect != EFFECT_GATHERS) {
            return SCRIPT_RESTS;
        }
        return MagicSpellLetGo(a) == WAITING ? SCRIPT_WAITS : SCRIPT_RESTS;
    default:
        *at = ObjectScriptOrder(a, *at, nobody_on_screen);
        /* the order may have ended the object */
        return a->state == ACTOR_FREE ? stay_here(a, *at) : SCRIPT_GOES_ON;
    }
}
