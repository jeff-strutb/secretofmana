/* The main loop of the game on a map, and what may take the heroes out of it. */
#include "engine/map_run.h"

#include "audio/sound.h"
#include "data/data.h"
#include "engine/events.h"
#include "engine/flight.h"
#include "engine/frame_sprites.h"
#include "engine/game_logo.h"
#include "engine/map_leave.h"
#include "engine/map_screen.h"
#include "engine/map_scroll.h"
#include "engine/map_setup.h"
#include "engine/map_tiles.h"
#include "engine/object_animate.h"
#include "engine/object_draw.h"
#include "engine/object_life.h"
#include "engine/object_walk.h"
#include "engine/objects.h"
#include "engine/pads.h"
#include "engine/party.h"
#include "engine/players.h"
#include "engine/screen_colours.h"
#include "engine/screen_fades.h"
#include "engine/views.h"
#include "input/controls.h"
#include "mode7/flammie.h"
#include "plus/companions.h"
#include "system/frame.h"
#include "system/state.h"

enum { FRAME_TURNS = 5, EVENT_TURN = 3 };
enum { SECRET_PRESSES = 0x27 };

/*
 * @routine C0:B102 MapReleaseHold
 * WHAT IT DOES: The hold on everybody ends once no spell or item is on anybody in play. Without fights only the heroes are looked at.
 */
static void MapReleaseHold(void)
{
    enum { ALL_HELD = 0x40 };
    int count = g.map_has_fights ? HEROES + ENEMIES : HEROES;

    if (!(g.hold_marks & ALL_HELD))
        return;
    for (int i = 0; i < count; i++)
        if (actor_in_play(&g.actors[i]) && g.actors[i].effect >= EFFECT_ON_TARGET)
            return;
    g.hold_marks &= (u8)~ALL_HELD;
}

/*
 * @routine C0:B0D3 MapRunShare
 * WHAT IT DOES: Does the part of the work that falls to this frame. WAITING while a great spell has its show or a ring menu is
 * open.
 * HOW: The buttons for the menus are obeyed in every frame; the original does it in one of five, so that a menu came up to four
 * frames late.
 */
static Progress MapRunShare(void)
{
    enum { BEGIN, OBJECTS, BUTTONS };
    static KEEP Step step;

    if (step_at(&step) == BEGIN) {
        if (g.frame_turn == 1)
            MapReleaseHold();
        else if (g.frame_turn == FRAME_TURNS - 1 && g.colour_shift.on)
            ScreenColoursStep();
        step_to(&step, OBJECTS);
    }
    if (step_at(&step) == OBJECTS) {
        static Progress (*const turns[FRAME_TURNS])(void) = {
            ObjectAnimateFirstThird, ObjectAnimateSecondThird, ObjectAnimateLastThird, ObjectAnimateParty, ObjectMakeHeldSecondThird
        };

        if (turns[g.frame_turn]() == WAITING)
            return WAITING;
        if (g.frame_turn == 0)
            ObjectSortDrawOrder();
        step_to(&step, BUTTONS);
    }
    if (PlayerObeyMenuButtons() == WAITING)
        return WAITING;
    return step_end(&step);
}

/* How far the screen is shaken in this frame: to and fro from one frame to the next. */
static void shake_screen(void)
{
    enum { DOWN_NOT_ACROSS = 0x80, BY_TWO = 0x40, BY_FOUR = 0x20, FRAMES_LEFT = 0x1F };
    u8 order = g.screen_shake;
    u8 shift = 0;

    if (g.frame_counter & 1)
        shift = (u8)((order & BY_TWO ? 2 : 0) | (order & BY_FOUR ? 4 : 0));
    g.map_shake_x = order & DOWN_NOT_ACROSS ? 0 : shift;
    g.map_shake_y = order & DOWN_NOT_ACROSS ? shift : 0;

    if (order & FRAMES_LEFT) {          /* else it goes on until something else ends it */
        g.screen_shake--;
        if ((g.screen_shake & FRAMES_LEFT) == 0)
            g.screen_shake = 0;
    }
}

/* The sound an object has asked for: played in one frame of four. */
static void play_waiting_sound(void)
{
    enum { WAITS = 0x80, EFFECT_ORDER = 0x02 };

    if (!(g.object_sound & WAITS) || (g.frame_counter & 3) != 0)
        return;
    g.object_sound &= (u8)~WAITS;
    sound_send(EFFECT_ORDER, g.object_sound, 0, g.object_sound_side);
}

/* The event of the tile a hero has just stepped on, if the tile has one. */
static void start_tile_event(void)
{
    enum { NUMBER = 0x0FFF };

    for (int i = HEROES - 1; i >= 0; i--) {
        Actor *hero = &g.actors[i];

        if (hero->lift != 0 || hero->tile_new < g.event_field_first)
            continue;
        /* the list begins with the event of the map itself, if it has one */
        int entry = hero->tile_new - g.event_field_first + (g.map_header_marks & MAP_HAS_ARRIVAL_EVENT ? 1 : 0);
        const u16le *events = (const u16le *)data_at(SET_MAP_EVENTS, data.map_event_lists[g.map_number]);
        hero->tile_new = 0;
        hero->speed_x = 0;
        hero->speed_y = 0;
        hero->rise = 0;
        g.led_hero = hero;
        EventStart(events[entry] & NUMBER);
        return;
    }
}

/* The opening scene ends: the picture goes up and darkens in the last 128 of 256 frames, then comes the show of the creature. */
static bool scene_is_dark(void)
{
    enum { FRAMES = 128, STEP = 8 };
    int frame = g.frame_counter & 0xFF;

    if (frame < FRAMES)
        return false;
    if (frame == FRAMES)
        ScreenFadeOutFast();
    g.scroll_step_y = -STEP;
    g.scroll_step_x = 0;
    MapScrollFirstLeads();
    return !(g.screen_effects & SCREEN_FADES);
}

/* The show of the creature; behind it the map begins anew. */
static Progress show_creature(void)
{
    if (FlightFlammieArrives() == DONE) {
        g.map_arrival_kind = ARRIVAL_AS_NOTED | ARRIVAL_SCENE;
        flow_leave_for(MapRun);
    }
    return WAITING;
}

/* A way out of the map that has begun, by g.leave_state. False when none has. */
static bool leave_goes_on(void)
{
    if (g.leave_state & LEAVING_FOR_FLIGHT) {
        if (!(g.screen_effects & SCREEN_FADES) && !EventBeforeFlight()) {
            bool by_itself = g.leave_state & LEAVING_FOR_SHOW;

            g.screen_effects = 0;
            g.leave_state = 0;
            FlightStartFromMap(by_itself);
        }
        return true;
    }
    if (g.leave_state & LEAVING_MAP) {
        if (g.leave_way != LEAVE_BY_NOTHING) {
            MapLeaveStart();
        } else if (!(g.screen_effects & SCREEN_FADES)) {
            g.screen_effects = 0;
            g.leave_state = 0;
            flow_leave_for(MapRun);
        }
        return true;
    }
    if (g.leave_state & LEAVING_WALKS) {
        MapLeaveWalkEnds();
        return true;
    }
    return false;
}

/*
 * @routine C0:B4FE MapCheckLeaving
 * WHAT IT DOES: Shakes the screen, plays a waiting sound and looks whether the heroes leave the map or step on a tile with an event.
 * HOW: Once R has been pressed 39 times with A and L held, on a map with fights, R held alone shows two other letters for a second.
 */
static Progress MapCheckLeaving(void)
{
    enum { BEGIN, LETTERS, SHOW };
    static KEEP Step step;

    if (step_at(&step) == BEGIN && g.secret_presses == SECRET_PRESSES) {
        if (!g.map_has_fights)
            g.secret_presses = 0;
        else if ((g.pads_held[0] & (BUTTON_A | BUTTON_X | BUTTON_L | BUTTON_R)) == BUTTON_R)
            step_to(&step, LETTERS);
    }
    if (step_at(&step) == LETTERS) {
        if (ScreenSwapLetters() == WAITING)
            return WAITING;
        g.secret_presses = 0;
        step_to(&step, BEGIN);
    }
    if (step_at(&step) == SHOW)
        return show_creature();

    shake_screen();
    play_waiting_sound();

    if (g.map_arrival_kind & ARRIVAL_ENDS_MAP) {
        if (!scene_is_dark())
            return step_end(&step);
        ScreenSwitchOff();
        step_to(&step, SHOW);
        return show_creature();
    }
    if (leave_goes_on())
        return step_end(&step);

    for (int i = 0; i < HEROES; i++) {
        if (g.actors[i].tile_calls) {
            MapLeaveTakenBack(&g.actors[i]);
            return step_end(&step);
        }
    }
    if (g.event_state == EVENT_NONE)
        start_tile_event();
    return step_end(&step);
}

/* What a frame of the map has come to. */
typedef enum FrameResult { FRAME_WAITS, FRAME_OVER, MAP_OVER } FrameResult;

/*
 * @routine C0:B08C MapRunFrame
 * WHAT IT DOES: One pass of the main loop: events, fades, scrolling, the pads, everybody's moves, the way out of the map, the
 * tiles that move and the drawing. A running event has its turn in one pass of five, and at once when the button it waits for
 * is pressed; the original lets that wait for the turn too.
 */
static FrameResult MapRunFrame(void)
{
    enum { BEGIN, EVENT, LOGO, LEAVING, SHARE };
    static KEEP Step step;

    if (step_at(&step) == BEGIN) {
        ViewsKeep();
        EventTextStep();
        step_to(&step, g.event_state != EVENT_NONE && (g.frame_turn == EVENT_TURN || EventButtonCame()) ? EVENT : LOGO);
        if (step_at(&step) == LOGO)
            SpriteBeginFrame();
    }
    if (step_at(&step) == EVENT) {
        switch (EventRun()) {
        case EVENT_HAS_SCREEN:
            return FRAME_WAITS;
        case EVENT_LEFT_MAP:
            return MAP_OVER;
        case EVENT_TURN_OVER:
            break;
        }
        if (flow_leaving())
            return MAP_OVER;
        SpriteBeginFrame();
        step_to(&step, LOGO);
    }
    if (step_at(&step) == LOGO) {
        if (ScreenLogoStep() == WAITING)
            return FRAME_WAITS;
        ViewsKeep();                    /* the event may have taken the party */
        ScreenEffectsStep();
        ViewsEach(MapScrollByItself);
        ScreenReadPads();
        if (flow_leaving())
            return MAP_OVER;
        PlayerSteerHeroes();
        plus_fetch_companions();
        ObjectWalkParty();
        step_to(&step, LEAVING);
    }
    if (step_at(&step) == LEAVING) {
        Progress left = MapCheckLeaving();

        if (flow_leaving())
            return MAP_OVER;
        if (left == WAITING)
            return FRAME_WAITS;
        MapScrollFindEdges();
        MapPicturesTurn();
        MapAnimateTiles();
        MapColourMotionStep();
        ObjectUpdateParty();
        step_to(&step, SHARE);
    }
    Progress shared = MapRunShare();
    if (flow_leaving())
        return MAP_OVER;
    if (shared == WAITING)
        return FRAME_WAITS;
    ViewsTurnToMain();
    ObjectDrawAll();
    SpriteHideLeftOver();
    step_end(&step);
    return FRAME_OVER;
}

static KEEP bool frame_is_over;

bool MapFrameIsOver(void) { return frame_is_over; }

/*
 * @routine C0:B03F MapRun
 * WHAT IT DOES: The main loop on a map: sets everything up, then one pass a frame.
 * HOW: g.frame_turn counts the passes from 0 to 4 and round again, for the work that is shared out over five frames.
 */
Progress MapRun(void)
{
    enum { BEGIN, SCREEN_READY, SHOWN, IN_FRAME };
    static KEEP Step step;

    frame_is_over = false;
    switch (step_at(&step)) {
    case BEGIN:
        ViewsForget();
        frame_end_set(FRAME_END_MAP);
        ScreenSwitchOff();
        MapClearVariables();
        MapSetUp();
        ObjectLoadPartyLooks();
        EventStartOnArrival();
        g.blank_wanted = WANT_BLANK;
        step_to(&step, SCREEN_READY);
        return WAITING;
    case SCREEN_READY:
        g.frame_turn = 0;
        break;
    case SHOWN:
        g.frame_turn = (g.frame_turn + 1) % FRAME_TURNS;
        break;
    }

    step_to(&step, IN_FRAME);
    switch (MapRunFrame()) {
    case FRAME_WAITS:
        return WAITING;
    case MAP_OVER:
        return step_end(&step);
    case FRAME_OVER:
        break;
    }
    g.blank_wanted |= WANT_FRAME;
    frame_is_over = true;
    step_to(&step, SHOWN);
    return WAITING;
}
