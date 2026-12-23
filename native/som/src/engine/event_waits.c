/* event_waits.c: what a running event waits for, and the led hero made to stand still for it. */
#include "engine/event_orders.h"

#include <string.h>

#include "engine/objects.h"
#include "engine/screen_fades.h"
#include "input/controls.h"
#include "menu/text.h"

static KEEP u8 wait_frames;             /* so many are left of EVENT_WAITS_FRAMES */
static KEEP bool text_runs;             /* the text machine works for the event */

void EventsForgetMap(void)
{
    g.event_object = NULL;
    text_runs = false;
    wait_frames = 0;
}

void EventWaitForFrames(u8 frames)
{
    wait_frames = frames;
    g.event_state = EVENT_WAITS_FRAMES;
}

void EventWaitForText(void)
{
    text_runs = true;
    g.event_state = EVENT_WAITS_TEXT;
}

bool EventTextRuns(void)
{
    return text_runs;
}

void EventTextOver(void)
{
    text_runs = false;
}

/* The one who leads the hero of the event, or who gets him back later. If the hero is lost to him, it is a player who is held for the
   event, and if there is none the first who plays, who is held from now on. */
int EventPlayer(void)
{
    enum { DOES_NOT_COUNT = 0x80 };
    const int leads = g.led_hero->player != 0 ? g.led_hero->player : g.led_hero->player_waits;

    if (leads != 0 && g.player_hero_bits[leads - 1] != 0)
        return leads - 1;
    for (int player = 0; player < COUNT(g.player_hero_bits); player++) {
        if (g.player_hero_bits[player] & DOES_NOT_COUNT)
            return player;
    }
    for (int player = 0; player < COUNT(g.player_hero_bits); player++) {
        if (g.player_hero_bits[player] != 0) {
            g.player_hero_bits[player] |= DOES_NOT_COUNT;
            return player;
        }
    }
    return 0;
}

static u16 *awaited_presses(void)
{
    return &g.pads_pressed[EventPlayer()];
}

/*
 * @routine C1:F31C EventWaitButton
 * WHAT IT DOES: Whether that player has pressed a button, any but Start and Select. EventWaitOver takes the presses.
 */
static bool button_pressed(void)
{
    enum { ANY = BUTTON_A | BUTTON_B | BUTTON_X | BUTTON_Y | BUTTON_L | BUTTON_R };

    return (*awaited_presses() & ANY) != 0;
}

bool EventButtonCame(void)
{
    return g.event_state == EVENT_WAITS_BUTTON && button_pressed();
}

/*
 * @routine C1:F348 EventWaitActors
 * WHAT IT DOES: Whether no actor is busy with an order of the event any more. On a map with fights only the heroes and the three
 * enemies are looked at, with a boss in play only the heroes.
 */
static bool actors_are_done(void)
{
    int count = ACTORS;

    if (g.map_has_fights) {
        count = g.boss_in_play ? HEROES : HEROES + ENEMIES;
    }
    for (int i = 0; i < count; i++) {
        if (actor_in_play(&g.actors[i]) && g.actors[i].event_waits) {
            return false;
        }
    }
    return true;
}

/*
 * @routine C1:F2E9 EventWaitGather
 * @routine C1:F310 EventWaitFrames
 * @routine C1:F37B EventWaitScroll
 * WHAT IT DOES: Whether what the event waits for has come. It is asked once in each turn of the event, and frames are counted by
 * these turns, one in five frames.
 */
bool EventWaitOver(void)
{
    switch (g.event_state) {
    case EVENT_WAITS_GATHER:
        return g.party_gathering == 0;
    case EVENT_WAITS_TEXT:
        return !text_runs;
    case EVENT_WAITS_FRAMES:
        return --wait_frames == 0;
    case EVENT_WAITS_BUTTON:
        if (!button_pressed()) {
            return false;
        }
        *awaited_presses() = 0;
        WindowWaitSign(false);
        return true;
    case EVENT_WAITS_ACTORS:
        return actors_are_done();
    case EVENT_WAITS_SCROLL:
        return !(g.screen_effects & SCREEN_TO_HERO);
    case EVENT_NONE:
    case EVENT_READS:
        break;
    }
    return true;
}

/*
 * @routine C1:F390 EventHaltHero
 * WHAT IT DOES: Makes the hero who leads stand still when an event starts, with an empty recharge figure.
 * HOW: The picture is chosen anew, since no animation counts as the running one.
 */
void EventHaltHero(Actor *hero)
{
    enum { TILE_NO_LEVEL = 0x17, TILE_SKILL = 0x28 };
    HeroGauge *gauge = &g.gauges[actor_number(hero)];

    memset(gauge->tiles, 0, sizeof gauge->tiles);
    gauge->level_tile = TILE_NO_LEVEL;
    gauge->skill_tile = TILE_SKILL;
    hero->charge_step = 0;
    hero->charge_level = 0;
    hero->forced_time = 0;
    hero->deed = DEED_NONE;
    hero->runs = false;
    hero->buttons = 0;
    hero->animation = 0;
    hero->slant = 0;
    hero->animated = ANIMATE_ANEW;
    hero->may_run = false;
    hero->figure_time = 0;
}
