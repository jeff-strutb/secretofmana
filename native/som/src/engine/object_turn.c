/* object_turn.c: what has befallen an object since its last turn, and the running of the effect it is under. */
#include "engine/object_rest.h"

#include "data/data.h"
#include "engine/effect_pictures.h"
#include "engine/held_pictures.h"
#include "engine/number_show.h"
#include "engine/object_life.h"
#include "engine/objects.h"
#include "engine/party_health.h"
#include "engine/spells.h"
#include "menu/actor_acts.h"
#include "menu/actor_turn.h"
#include "plus/plus.h"

/*
 * @routine C1:80BA ObjectTurnBefell
 * WHAT IT DOES: Has the fighting rules settle what happened to an actor and shows it: a number over its head, an animation, the heroes'
 * hit points, or what a change of its condition brings.
 */
void ObjectTurnBefell(Actor *a, bool by_event)
{
    enum { COMMON_LIST = 0x80 };
    ActorNews news = by_event ? StatusActorRefresh(a) : StatusActorTurn(a);

    switch (news.kind) {
    case NEWS_NONE:
        break;
    case NEWS_NUMBER:
        a->effect_colours = news.manner;
        EffectNumberStart(a, news.number);
        break;
    case NEWS_ACT:
        a->animation = news.act | COMMON_LIST;
        ObjectDropAttack(a);
        a->deed = news.act == ACT_HERO_TURNS_AWAY ? DEED_TURNS_AWAY : DEED_POSE;
        a->strike_shown = 0;
        a->speed_x = 0;
        a->speed_y = 0;
        a->animated = ANIMATE_ANEW;
        break;
    case NEWS_PARTY:
        ScreenHealthWrite();
        break;
    case NEWS_CHANGED:
        if (news.changes & 0x0F) {
            ObjectConditionChanged(a, news.changes, news.ailments);
        }
        break;
    }
}

/*
 * @routine C1:8089 ObjectTurnRules
 * WHAT IT DOES: Asks the fighting rules what has happened to an object, unless the fight stands still.
 * HOW: Not under the logo, while the map is left or entered or an event holds the party, and not for the actor an event has in hand: of the
 * enemies the one it belongs to, of the heroes the led one. Others than heroes have a turn only on a map with fights.
 */
bool ObjectTurnRules(Actor *a)
{
    enum { HELD_BY_EVENT = 0x80 };

    if (g.logo_stage != LOGO_OFF || g.leave_state != 0 || (g.hold_marks & HELD_BY_EVENT) || (g.map_arrival_kind & ARRIVAL_ENDS_MAP)) {
        return false;
    }
    if (g.event_state != EVENT_NONE && a == (actor_is_hero(a) ? g.led_hero : g.event_object)) {
        return false;
    }
    if (g.map_has_fights || actor_is_hero(a)) {
        ObjectTurnBefell(a, false);
    }
    return g.menu_draws;
}

/* The number over the head, at its place in the swing: the whole number goes up, the outer digits lie a half and a quarter of it lower. */
static void swing_number(Actor *a)
{
    u8 phase = a->number_swing.phase;
    int half = (phase & 0x80 ? phase ^ 0xFF : phase) & 0x7F;
    int wave = data.quarter_sine[half * 2];
    int up = (wave > 0xFF ? 0xFF : wave) * a->number_swing.height >> 8;

    a->free_y = (s16)(a->height - up);
    a->held_list_made[0].y = (s8)(up / 2);
    a->held_list_made[2].y = (s8)(up / 4);
}

/* The outer digits one dot nearer to the middle one. */
static void close_up_digits(Actor *a)
{
    Piece *digits = a->held_list_made;

    if (digits[0].x != digits[1].x) {
        digits[0].x++;
    }
    if (digits[2].x != digits[1].x) {
        digits[2].x--;
    }
}

/* The number has gone, and what the object holds comes back. */
static void end_number(Actor *a)
{
    a->new_frame = 0;
    a->hit_by = 0;
    a->effect = EFFECT_NONE;
    a->held_pieces = 0;
    if (g.boss_in_play && !actor_is_hero(a)) {
        a->effect_done = 1;
        return;
    }
    a->new_frame = 1;
    EffectColoursOfWeapon(a);
    EffectTilesEmpty(a);
}

/* One frame of a number: each swing is faster and half as high, then it rests a while, and at last the digits close up. */
static void move_number(Actor *a)
{
    enum { REST_TIME = 0xFF, REST_STEP = 7, CLOSE_UP = 0x38 };
    enum { SHORT_REST_TIME = 0x7F, LONG_REST_STEP = 14 };
    const u8 rest_step = plus(PLUS_QUICK_NUMBERS) ? LONG_REST_STEP : REST_STEP;

    if (a->number_swing.time_left == 0) {
        a->number_swing.phase += a->number_swing.pace;
        if (a->number_swing.phase == 0) {
            a->number_swing.pace *= 2;
            a->number_swing.height /= 2;
        }
        if (a->number_swing.phase != 0 || a->number_swing.height >= 2) {
            swing_number(a);
            EffectNumberColours(a);
            return;
        }
        a->number_swing.time_left = plus(PLUS_QUICK_NUMBERS) ? SHORT_REST_TIME : REST_TIME;
    }

    if (a->number_swing.time_left < rest_step) {
        a->number_swing.time_left -= rest_step;
        end_number(a);
        return;
    }
    a->number_swing.time_left -= rest_step;
    if (a->number_swing.time_left < CLOSE_UP) {
        close_up_digits(a);
    }
    EffectNumberColours(a);
}

/*
 * @routine C1:833A ObjectEffectMove
 * WHAT IT DOES: One frame of the effect an object is under. A number over the head swings up and down, less each time, then its digits close
 * up and it goes; shots and landed spells go on in routines of their own.
 */
void ObjectEffectMove(Actor *a)
{
    enum { KIND = 0xE0 };

    switch (a->effect & KIND) {
    case EFFECT_SHOTS:
        MagicShotsMove(a);
        break;
    case EFFECT_ON_TARGET:
        MagicLandedMove(a);
        break;
    case EFFECT_NUMBER:
        move_number(a);
        break;
    default:                                    /* none, or one that does not move by itself */
        break;
    }
}
