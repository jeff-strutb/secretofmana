/* touch_offers.c: what goes on in the game now, and which controls that calls for. */
#include "input/touch.h"

#include "engine/map_run.h"
#include "engine/objects.h"
#include "engine/players.h"
#include "menu/ring_menu.h"
#include "menu/text.h"
#include "menu/text_choice.h"
#include "system/settings.h"

typedef enum Scene { SCENE_PAD, SCENE_MAP, SCENE_EVENT } Scene;

/* Rings, shops, the menus that fill the screen, the title and the flights are worked with the console's buttons. */
static Scene scene_now(void)
{
    if (console_buttons_on() || !flow_runs(MapRun) || RingIsOpen() || g.text_mode == TEXT_IN_MENU)
        return SCENE_PAD;
    return g.event_state != EVENT_NONE ? SCENE_EVENT : SCENE_MAP;
}

static void offer(TouchOffers *o, TouchPiece piece, bool ready)
{
    o->there |= 1u << piece;
    if (ready)
        o->ready |= 1u << piece;
}

static void offer_pad(TouchOffers *o)
{
    for (TouchPiece piece = TOUCH_A; piece <= TOUCH_START; piece++)
        offer(o, piece, true);
}

/* A text rests until it is read, or asks something. Between its pages the event goes about its own business. */
static void offer_for_event(TouchOffers *o)
{
    bool goes_back = false;

    o->asks = TextAwaitsAnswer(&goes_back);
    if (o->asks || g.event_state == EVENT_WAITS_BUTTON || g.event_state == EVENT_WAITS_TEXT)
        offer(o, TOUCH_ACT, o->asks || g.event_state == EVENT_WAITS_BUTTON);
    if (goes_back)
        offer(o, TOUCH_BACK, true);
}

/* The heroes beside the player's own; a tap or a longer touch does something only for one who is free and well. */
static void offer_allies(TouchOffers *o, bool rests)
{
    int allies = 0;

    for (int i = 0; i < HEROES; i++) {
        Actor *hero = &g.actors[i];

        if (hero == o->hero || !actor_in_play(hero))
            continue;
        o->ally[allies] = hero;
        offer(o, allies == 0 ? TOUCH_ALLY : TOUCH_OTHER_ALLY, rests && !ObjectHeroIsTaken(hero));
        allies++;
    }
}

static void offer_on_map(TouchOffers *o)
{
    enum { HELD_LONG = 12 };                    /* updates: a blow alone does not bring it up */
    Actor *hero = PlayerHero(0);
    bool idle, rests;

    if (hero == NULL) {
        if (player_may_join(0))
            offer(o, TOUCH_JOIN, true);
        return;
    }
    o->hero = hero;
    o->person = ObjectInReach(hero);
    idle = hero->deed == DEED_NONE && hero->effect == EFFECT_NONE;
    rests = idle && !(g.pads_held[0] & BUTTON_B);
    if (o->person != NULL)
        offer(o, TOUCH_PERSON, true);
    if (g.map_has_fights || o->person != NULL)
        offer(o, TOUCH_ACT, idle);
    if (g.map_has_fights && touch_holds(TOUCH_ACT) >= HELD_LONG)
        offer(o, TOUCH_KEEP_FACING, true);
    offer(o, TOUCH_RUN, rests && hero->recharge == 0 && hero->stun == 0);
    if (g.event_flags[0] == 0)                  /* the story has not begun: nobody has a ring yet */
        return;
    offer(o, TOUCH_RING, rests);
    offer_allies(o, rests);
}

TouchOffers touch_offers(void)
{
    TouchOffers o = { .there = 1u << TOUCH_PAUSE | 1u << TOUCH_STICK | 1u << TOUCH_KNOB };

    o.ready = o.there;
    switch (scene_now()) {
    case SCENE_PAD:
        offer_pad(&o);
        break;
    case SCENE_EVENT:
        offer_for_event(&o);
        break;
    case SCENE_MAP:
        o.on_map = true;
        offer_on_map(&o);
        break;
    }
    return o;
}
