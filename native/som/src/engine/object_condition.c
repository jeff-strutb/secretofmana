/* object_condition.c: what a change of an actor's condition does to its picture, to what it is doing and to the player who leads it. */
#include "engine/events.h"
#include "engine/object_animate.h"
#include "engine/object_life.h"
#include "engine/object_rest.h"
#include "engine/objects.h"
#include "engine/party.h"
#include "engine/party_icons.h"
#include "engine/players.h"
#include "plus/plus.h"
#include "sprite/script_run.h"

/* With one of these nobody leads a hero. */
enum { AILMENTS_HELPLESS = AILMENT_FROZEN | AILMENT_PETRIFIED | AILMENT_BALLOON | AILMENT_ON_FIRE };

/*
 * @routine C1:94EA ObjectClearAction
 * WHAT IT DOES: Breaks off everything an actor does: movement, animation, blow, spell and the script's order. One who sleeps keeps his
 * deed and its animation.
 */
void ObjectClearAction(Actor *a)
{
    ObjectBringToRest(a);
    if (!(a->condition & AILMENT_ASLEEP)) {
        a->deed = DEED_NONE;
        a->animation = 0;
    }
    a->held_pieces = 0;
    a->effect = EFFECT_NONE;
    a->missiles_fly = false;
    a->order_done = false;
    a->walk_length = 0;
    a->stun = 0;
}

static bool a_hero_lives(void)
{
    for (int i = 0; i < HEROES; i++) {
        if (actor_in_play(&g.actors[i]) && !(g.actors[i].condition & AILMENT_DEAD)) {
            return true;
        }
    }
    return false;
}

/* It lies still, a player who led it gets another hero or leaves, and with the last hero the game is lost. */
static void has_died(Actor *a)
{
    ObjectClearAction(a);
    if (actor_is_hero(a)) {
        PartyClearCharge(a);
    }
    if (a->condition & AILMENT_DEAD) {
        a->walking = false;
        if (!actor_is_hero(a)) {
            return;
        }

        u8 player = a->player != 0 ? a->player : a->player_waits;

        if (player != 0) {
            a->player = 0;
            a->player_waits = 0;
            g.player_hero_bits[player - 1] = 0;
            PartyJoinOrLeave(player - 1);
        }
    }
    if (!a_hero_lives()) {
        g.led_hero = &g.actors[BOY];
        EventStart(EVENT_ALL_DEAD);
    }
}

/* His player waits until he can act again; meanwhile he goes by his script. */
static void player_loses_hero(Actor *hero)
{
    if (hero->player_waits != 0 || hero->player == 0) {
        return;
    }
    hero->player_waits = hero->player;
    hero->player = 0;
    hero->order_done = false;
    hero->walk_length = 0;
    hero->speed_x = 0;
    hero->speed_y = 0;
    ActorScriptStart(hero, hero->kind);
}

/* The player who waited has him again, unless another one leads him or that player has left. */
static void player_gets_hero_back(Actor *hero)
{
    u8 player = hero->player_waits;

    if (player == 0) {
        return;
    }
    hero->player_waits = 0;
    if (hero->player != 0 || g.player_hero_bits[player - 1] == 0) {
        return;
    }
    hero->player = player;
    hero->slant = 0;
    g.player_hero_bits[player - 1] = hero_bit(hero);
}

/*
 * @routine C1:939C ObjectConditionChanged
 * WHAT IT DOES: Shows what the fighting rules have changed about an actor: its kind, its look, its ailments.
 */
void ObjectConditionChanged(Actor *a, u8 changes, u16 ailments)
{
    if (changes & CHANGED_KIND) {
        ObjectClearAction(a);
        ActorScriptStart(a, a->kind);
        if (actor_is_hero(a)) {
            ScreenIconsSend();
        }
        ObjectLoadColours(a);
        ObjectCopyKindValues(a);
        ObjectSetShape(a);
    }
    if (changes & CHANGED_LOOK) {
        if (!plus(PLUS_PERSISTENT_SABER_BUFFS) || a->weapon_magic_left == 0)
            a->colours = 0;
        ObjectClearAction(a);
        ObjectLoadLook(a);
    }
    if (!(changes & CHANGED_AILMENTS)) {
        return;
    }

    if (ailments & AILMENT_DEAD) {
        has_died(a);
        return;
    }
    if (ailments & AILMENT_POISONED) {
        ObjectLoadColours(a);
    }
    if ((ailments & AILMENTS_HELPLESS) && actor_is_hero(a)) {
        /* now those of the record count: one of them has begun or ended */
        if (a->condition & AILMENTS_HELPLESS) {
            player_loses_hero(a);
        } else {
            player_gets_hero_back(a);
        }
    }
}
