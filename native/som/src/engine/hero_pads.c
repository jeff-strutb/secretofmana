/* What the pads make the heroes do on a map: walking, striking, charging and talking. */
#include "engine/events.h"
#include "engine/objects.h"
#include "engine/party.h"
#include "engine/players.h"
#include "engine/weapon_charge.h"
#include "input/controls.h"
#include "plus/plus.h"
#include "plus/running.h"

/*
 * @routine C0:B710 ObjectSteerHero
 * WHAT IT DOES: Turns one player's pad into the speed of his hero and into the marks for running.
 * HOW: L and R count only together with B. A hero who is stunned or busy keeps what he had. While the run button is held nothing
 * changes for one who runs; once he stops, his weapon recharges from 50 and half of what his agility lacks to 100.
 */
void ObjectSteerHero(Actor *hero, u16 held)
{
    enum { WALK = 2, RUNNING = 2 /* the animation */ };
    u8 buttons = held & (BUTTON_X | BUTTON_L | BUTTON_R);
    bool stops;

    if (!(held & BUTTON_B))
        buttons &= BUTTON_X;
    hero->walking = false;
    if (hero->deed != DEED_NONE || hero->effect != EFFECT_NONE || hero->stun != 0)
        return;

    if (held & BUTTON_A) {
        hero->runs = true;
        hero->buttons = buttons;
        if (hero->animation == RUNNING) {
            if (plus(PLUS_RUN_FREELY))
                plus_turn_running(hero, held);
            return;
        }
        stops = hero->may_run;
    } else {
        stops = hero->runs;
    }
    if (stops && !plus(PLUS_TURBO_MODE))
        hero->recharge = (u8)((u8)(100 - hero->agility) / 2 + 50);
    hero->runs = false;
    hero->buttons = buttons;
    hero->speed_x = held & BUTTON_RIGHT ? WALK : held & BUTTON_LEFT ? -WALK : 0;
    hero->speed_y = held & BUTTON_DOWN ? WALK : held & BUTTON_UP ? -WALK : 0;
}

/* The B button of one player: a new press talks or strikes; on a map with fights a button held charges and one let go releases
   the charge. */
static void act_for_player(int player)
{
    Actor *hero = PlayerHero(player);

    if (hero == NULL)
        return;
    if (g.pads_pressed[player] & BUTTON_B) {
        g.pads_pressed[player] &= (u16)~BUTTON_B;
        ObjectTalkOrStrike(hero);
    } else if (g.map_has_fights) {
        if (g.pads_held[player] & BUTTON_B)
            WeaponCharge(hero);
        else
            WeaponLetGo(hero);
    }
}

/*
 * @routine C0:B799 ObjectActOnButtons
 * WHAT IT DOES: Lets each player's B button act, and charges the weapons of the heroes nobody leads.
 */
void ObjectActOnButtons(void)
{
    PlayerRunAll();
    if (g.hold_marks != 0)
        return;
    for (int player = 0; player < PLAYERS; player++)
        act_for_player(player);
    if (!g.map_has_fights)
        return;
    for (int i = 0; i < HEROES; i++)
        if (g.actors[i].player == 0 && g.actors[i].charges_alone)
            WeaponCharge(&g.actors[i]);
}

/* Is the object one to talk to, ready for it, and near enough to the hero? */
static bool within_reach(const Actor *hero, const Actor *object)
{
    enum { PERSONS = 0x80, NEAR = 8, FAR = 28, ACROSS_ASIDE = 1, DOWN_ASIDE = 3, HEIGHTS = 4 };
    const HeroGap *gap = &object->gaps[actor_number(hero)];
    int reach;

    if (!actor_in_play(object) || object->deed != DEED_NONE || object->effect != EFFECT_NONE || !(object->place_kind & PERSONS))
        return false;
    switch (object->event_by) {
    case EVENT_BY_SPEAKING_NEAR:
        reach = NEAR;
        break;
    case EVENT_BY_SPEAKING_FAR:
    case EVENT_BY_SPEAKING_FACING:
        reach = FAR;
        break;
    default:
        return false;
    }
    bool faces_up_or_down = hero->facing < FACING_RIGHT;
    if (gap->across >= (faces_up_or_down ? ACROSS_ASIDE : reach) || gap->down >= (faces_up_or_down ? reach : DOWN_ASIDE))
        return false;
    return actors_on_one_level(hero, object) && hero->lift + object->lift < HEIGHTS;
}

/* Is the object in the direction the hero looks in? */
static bool looks_at(const Actor *hero, const HeroGap *gap)
{
    switch (hero->facing) {
    case FACING_UP:
        return !gap->hero_above;
    case FACING_DOWN:
        return gap->hero_above;
    case FACING_RIGHT:
        return gap->hero_left;
    default:
        return !gap->hero_left;
    }
}

/* An object of the one kind must look at the hero already; to any other the hero turns. */
static bool stands_before(const Actor *hero, const Actor *object)
{
    if (object->event_by == EVENT_BY_SPEAKING_FACING)
        return object->facing == facing_opposite(hero->facing);
    return looks_at(hero, &object->gaps[actor_number(hero)]);
}

/* Goes through the objects from the last one down, fewer where there are enemies and fewer still with a boss. While an event runs nobody is
   turned, and the search is over at the first who would be. */
Actor *ObjectInReach(const Actor *hero)
{
    enum { LAST_WITH_FIGHTS = 5, LAST_WITH_BOSS = 4 };
    int last = !g.map_has_fights ? ACTORS - 1 : g.boss_in_play ? LAST_WITH_BOSS : LAST_WITH_FIGHTS;

    for (int i = last; i >= HEROES; i--) {
        Actor *object = &g.actors[i];

        if (within_reach(hero, object) && stands_before(hero, object))
            return object->event_by != EVENT_BY_SPEAKING_FACING && g.event_state != EVENT_NONE ? NULL : object;
    }
    return NULL;
}

/* Both stand still and the event starts. */
static void talk(Actor *hero, Actor *object)
{
    g.event_object = object;
    g.led_hero = hero;
    hero->speed_x = hero->speed_y = hero->rise = 0;
    object->speed_x = object->speed_y = object->rise = 0;
    EventStart(object->event);
}

/*
 * @routine C0:B851 ObjectTalkOrStrike
 * WHAT IT DOES: A press of the B button: every hero who can has his own look back, and the hero talks to whom he faces, or strikes
 * where there are fights.
 * HOW: Whom he talks to turns to him, unless it is of the kind that must look at him already.
 */
void ObjectTalkOrStrike(Actor *hero)
{
    Actor *object;

    if (plus_barrel_hinders(hero))
        return;
    if (!plus(PLUS_REMOVE_BARRELS_ON_RUN))
        PartyChangeBackAll();
    object = ObjectInReach(hero);
    if (object == NULL) {
        if (g.map_has_fights)
            WeaponStrike(hero);
        return;
    }
    if (object->event_by != EVENT_BY_SPEAKING_FACING) {
        object->stun = 0;
        object->deed = DEED_NONE;
        object->animation = 0;
        object->facing = facing_opposite(hero->facing);
    }
    talk(hero, object);
}
