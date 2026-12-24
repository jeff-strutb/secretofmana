/* touch_offers.c: what goes on in the game now, and which controls that calls for. */
#include "input/touch.h"
#include "input/told.h"

#include "engine/flight.h"
#include "engine/map_run.h"
#include "engine/objects.h"
#include "engine/players.h"
#include "engine/world_maps.h"
#include "menu/menu_screens.h"
#include "menu/ring.h"
#include "menu/ring_open.h"
#include "menu/ring_touch.h"
#include "menu/shop.h"
#include "menu/status_screen.h"
#include "menu/text.h"
#include "menu/text_choice.h"
#include "plus/blocking.h"
#include "plus/plus.h"
#include "plus/quick.h"
#include "plus/running.h"
#include "plus/second_weapon.h"
#include "title/title.h"
#include "system/language.h"

#define SAYS(in_english, in_japanese) (japanese ? (in_japanese) : (in_english))

/* A menu that fills the screen can stand over a ring, and a ring over an event. */
TouchScene touch_scene(int player)
{
    if (g.text_mode == TEXT_IN_MENU)
        return SCENE_MENU;
    if (flow_runs(TitleProgramIntro))
        return SCENE_TITLE;
    if (flow_runs(FlightRun) && !g.flight_by_itself)
        return WorldMapShown() == NO_WORLD_MAP ? SCENE_FLIGHT : SCENE_WORLD;
    if (!flow_runs(MapRun))
        return SCENE_NONE;
    if (RingIsOpen())
        return SCENE_RING;
    if (g.event_state != EVENT_NONE)
        return SCENE_EVENT;
    return plus_quick(player) != NULL ? SCENE_QUICK : SCENE_MAP;
}

static void offer(TouchOffers *o, TouchPiece piece, bool ready)
{
    o->there |= (u64)1 << piece;
    if (ready)
        o->ready |= (u64)1 << piece;
}

/* With another word on it than usual. */
static void offer_as(TouchOffers *o, TouchPiece piece, bool ready, const char *word)
{
    offer(o, piece, ready);
    o->word[piece] = word;
}

static void offer_stick(TouchOffers *o)
{
    offer(o, TOUCH_STICK, true);
    offer(o, TOUCH_KNOB, true);
}

/* ---- on a map ---- */

/* A text rests until it is read: only then is the arrow there, not while the letters come or the event goes about its own business. Or it
   asks something, and the answers in it are tapped. */
static void offer_for_event(TouchOffers *o)
{
    bool goes_back = false;

    o->asks = TextAwaitsAnswer(&goes_back);
    if (o->asks && TextChooser() != player_here())
        return;                                 /* another player answers */
    if (!o->asks && g.event_state == EVENT_WAITS_BUTTON)
        offer(o, TOUCH_ACT, true);
    if (goes_back)
        offer(o, TOUCH_BACK, true);
}

int touch_other_hero(int shown, int which)
{
    for (int hero = 0; hero < HEROES; hero++)
        if (hero != shown && actor_in_play(&g.actors[hero]) && which-- == 0)
            return hero;
    return -1;
}

/* The heroes beside the one shown; `ready`: a touch does something for him now. */
static void offer_others(TouchOffers *o, bool (*ready)(int hero))
{
    for (int which = 0; which < COUNT(o->ally); which++) {
        int hero = touch_other_hero(actor_number(o->hero), which);

        if (hero < 0)
            return;
        o->ally[which] = &g.actors[hero];
        offer(o, TOUCH_ALLY + which, ready(hero));
    }
}

static bool rests(const Actor *hero)
{
    return hero->deed == DEED_NONE && hero->effect == EFFECT_NONE && !(g.pads_held[player_here()] & BUTTON_B);
}

/* A tap or a longer touch does something only for one who is free and well. */
static bool can_be_asked(int hero) { return rests(PlayerHero(player_here())) && !ObjectHeroIsTaken(&g.actors[hero]); }

static void offer_on_map(TouchOffers *o)
{
    enum { HELD_LONG = 40 };                    /* updates: he charges, and no blow alone takes so long */
    Actor *hero = PlayerHero(player_here());
    bool idle, blocks, keeps_facing;

    offer_stick(o);
    if (hero == NULL) {
        if (player_may_join(player_here()))
            offer(o, TOUCH_JOIN, true);
        return;
    }
    o->hero = hero;
    o->person = ObjectInReach(hero);
    idle = hero->deed == DEED_NONE && hero->effect == EFFECT_NONE && !plus_barrel_hinders(hero);
    if (o->person != NULL)
        offer(o, TOUCH_PERSON, true);
    if (g.map_has_fights || o->person != NULL)
        offer(o, TOUCH_ACT, idle);
    blocks = g.map_has_fights && plus(PLUS_MANUAL_BLOCK);
    if (blocks)
        offer(o, TOUCH_BLOCK, plus_can_block(hero));
    keeps_facing = g.map_has_fights && touch_holds(TOUCH_ACT) >= HELD_LONG && touch_presses(TOUCH_STICK);
    if (keeps_facing)
        offer(o, TOUCH_KEEP_FACING, true);
    if (g.map_has_fights && plus(PLUS_EQUIP_2ND_WEAPON) && plus_second_weapon(hero) != NO_SECOND)
        offer(o, TOUCH_SECOND, plus_can_swap(hero));
    offer(o, TOUCH_RUN, rests(hero) && (hero->recharge == 0 || plus_runs_tired(hero)) && hero->stun == 0);
    if (g.event_flags[0] == 0)                  /* the story has not begun: nobody has a ring yet */
        return;
    if (!(blocks && keeps_facing))              /* which has its place then, and nobody opens a ring while he charges */
        offer(o, TOUCH_RING, rests(hero));
    if (plus_quick_offered(hero))
        offer(o, TOUCH_QUICK, true);
    offer_others(o, can_be_asked);
}

/* ---- in the quick menu of a "New Game +" ---- */

/* Whose spells, or the items; then what there is of these, and once that is chosen the targets themselves. */
static void offer_in_quick(TouchOffers *o)
{
    const Quick *q = plus_quick(player_here());

    o->hero = PlayerHero(player_here());
    o->ally[0] = &g.actors[GIRL];
    o->ally[1] = &g.actors[SPRITE_CHILD];
    offer(o, TOUCH_BACK, true);
    if (q->stage == QUICK_AIMS) {
        if (q->targets.all_allowed)
            offer(o, TOUCH_ALL, true);
        return;
    }
    if (plus_quick_opens(GIRL))
        offer(o, TOUCH_ALLY, true);
    if (plus_quick_opens(SPRITE_CHILD))
        offer(o, TOUCH_OTHER_ALLY, true);
    if (plus_quick_opens(BOY))
        offer(o, TOUCH_BAG, true);
    offer(o, TOUCH_PANEL, true);
}

/* ---- in a ring menu ---- */

/* What the shopkeeper says is read, or answered with yes or no. */
static void offer_for_talk(TouchOffers *o)
{
    o->asks = ring.talk == RING_TALK_ASKS;
    if (!ring.talk_waits)
        return;
    offer(o, TOUCH_ACT, true);
    if (o->asks)
        offer(o, TOUCH_BACK, true);
}

static void offer_in_ring(TouchOffers *o)
{
    const bool still = ring.picking_target || (ring.motion == RING_AT_REST && ring.turn == 0 && !RingTouchTurns());

    if (ring.player != player_here())                       /* another player guides it */
        return;
    if (ring.talk != RING_TALK_NONE) {
        offer_for_talk(o);
        return;
    }
    o->asks = true;
    offer(o, TOUCH_ACT, still);
    offer(o, TOUCH_BACK, still);
    if (ring.picking_target) {
        if (ring.targets.all_allowed)
            offer(o, TOUCH_ALL, true);
        return;
    }
    if (RingHasOtherKinds()) {
        offer(o, TOUCH_NEXT_KIND, still);
        offer(o, TOUCH_KIND_BEFORE, still);
    }
    if (plus(PLUS_EQUIP_2ND_WEAPON) && ring.menu == RING_MENU_CHARACTER && ring.kind == RING_WEAPONS && still)
        offer(o, TOUCH_SET_SECOND, plus_second_weapon(RingHero()) != ForgeFindWeapon());
    if (ring.menu == RING_MENU_CHARACTER) {
        o->hero = RingHero();
        offer_others(o, RingMayGoTo);
    }
}

/* ---- in a menu that fills the screen ---- */

static bool is_shown_too(int hero) { return MenuIsMemberThere(hero); }

/* "New Game +": from the skills to the other heroes' and to the status. */
static void offer_from_skills(TouchOffers *o)
{
    if (!plus(PLUS_NEW_FULLSCREEN_MENU_CONTROLS))
        return;
    o->hero = &g.actors[g.menu_character];
    offer_others(o, is_shown_too);
    offer(o, TOUCH_STATUS, true);
}

static void offer_in_menu(TouchOffers *o)
{
    if (g.menu_pad != player_here())
        return;
    switch (g.menu_screen) {
    case MENU_SCREEN_GAME_SELECT:
        return;                                 /* nothing lies behind it */
    case MENU_SCREEN_NAME_ENTRY:
        offer(o, TOUCH_DONE, true);
        offer(o, TOUCH_ERASE, true);
        return;
    case MENU_SCREEN_SAVE_CONFIRM:
        offer_as(o, TOUCH_DONE, true, SAYS("SAVE", "セーブ"));
        break;
    case MENU_SCREEN_ACTION_GRID: case MENU_SCREEN_WINDOW_EDIT: case MENU_SCREEN_CONTROLLER_EDIT:
        offer(o, TOUCH_DONE, true);
        break;
    case MENU_SCREEN_STATUS:
        o->hero = &g.actors[g.menu_character];
        offer_others(o, is_shown_too);
        if (plus(PLUS_NEW_FULLSCREEN_MENU_CONTROLS))
            offer_as(o, TOUCH_SWITCH, true, SAYS("SKILLS", "レベル"));
        break;
    case MENU_SCREEN_WEAPON_SKILL:
        if (g.menu_character != BOY)            /* he has no magic */
            offer_as(o, TOUCH_SWITCH, true, SAYS("MAGIC", "魔法"));
        offer_from_skills(o);
        break;
    case MENU_SCREEN_MAGIC_SKILL:
        offer_as(o, TOUCH_SWITCH, true, SAYS("WEAPON", "武器"));
        offer_from_skills(o);
        break;
    default:
        break;
    }
    offer(o, TOUCH_BACK, true);
}

/* ---- in the air ---- */

static void offer_in_flight(TouchOffers *o)
{
    const bool steers = g.flight_spin == SPIN_NONE;

    offer_stick(o);
    offer(o, TOUCH_RISE, steers);
    offer(o, TOUCH_SINK, steers);
    offer(o, TOUCH_MAP, steers);
    offer_as(o, TOUCH_SWITCH, steers, SAYS("VIEW", "みかた"));
    o->other = plus(PLUS_ENHANCED_WORLD_MAP) ? BUTTON_Y : BUTTON_R;
}

static void offer_on_world_map(TouchOffers *o)
{
    const bool globe = WorldMapShown() == WORLD_MAP_GLOBE;

    offer_stick(o);
    offer(o, TOUCH_BACK, true);
    o->back = BUTTON_B;
    offer_as(o, TOUCH_SWITCH, true, globe ? SAYS("MAP", "ちず") : SAYS("GLOBE", "ちきゅう"));
    o->other = globe ? BUTTON_R : BUTTON_L;
}

TouchOffers touch_offers(void)
{
    static void (*const offer_for[])(TouchOffers *o) = {
        [SCENE_MAP] = offer_on_map, [SCENE_EVENT] = offer_for_event, [SCENE_FLIGHT] = offer_in_flight,
        [SCENE_WORLD] = offer_on_world_map, [SCENE_RING] = offer_in_ring, [SCENE_MENU] = offer_in_menu,
        [SCENE_QUICK] = offer_in_quick
    };
    TouchOffers o = { .scene = touch_scene(player_here()), .back = BUTTON_Y };

    offer(&o, TOUCH_PAUSE, true);
    if (offer_for[o.scene] != NULL)
        offer_for[o.scene](&o);
    return o;
}
