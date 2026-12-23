/* The flight over the world: its start, its loop, and what each frame does besides steering. */
#include "engine/flight_parts.h"

#include "audio/sound.h"
#include "engine/flight_ground.h"
#include "engine/flight_horizon.h"
#include "engine/flight_load.h"
#include "engine/flight_map.h"
#include "engine/flight_shows.h"
#include "engine/pads.h"
#include "engine/screen_fades.h"
#include "engine/world_maps.h"

KEEP FlightState flight;

enum { SPIN_FRAMES = 64, SPIN_TURN = 16, CIRCLE = 1024 };

/* What a pass, or its steering, ends with. */
typedef enum PassEnd { PASS_GOES_ON, PASS_LEAVES, PASS_OPENS_GLOBE, PASS_OPENS_FLAT_MAP } PassEnd;

/*
 * @routine C0:8038 FlightStartFromMap
 * WHAT IT DOES: Takes off from a map: begins the flight over the world, and puts the hovering thing somewhere near.
 */
void FlightStartFromMap(bool by_itself)
{
    g.flight_height = FLIGHT_START_HEIGHT;
    g.flight_show_asked = by_itself;
    g.flight_spin = by_itself ? SPIN_NONE : SPIN_UP;
    g.flight_spin_count = by_itself ? 0 : SPIN_FRAMES - 1;
    FlightHoverPlace(by_itself);
    flow_leave_for(FlightRun);
}

/* What a flight and the globe begin with. Buttons that are still held count again only when the pads have been read. */
void FlightClear(void)
{
    flight = (FlightState){ .slowness = FLIGHT_STANDS };
    g.flight_fade_brightness = 0;
    g.flight_by_itself = false;
    for (int player = 0; player < PLAYERS; player++) {
        g.pads_held[player] = 0;
        g.pads_pressed[player] = 0;
    }
}

/*
 * @routine C0:8366 FlightSetUpGround
 * WHAT IT DOES: Sets up the ground's scrolling and the mixing of colours for the haze: it is added to the ground, and the
 * far hills to the near ones.
 */
static void set_up_ground(void)
{
    enum { FIRST_HORIZON = 0x60, TILE = 8 };

    flight.tile_x = (u16)(g.world_x / TILE * TILE);
    flight.tile_y = (u16)(g.world_y / TILE * TILE);
    FlightScrollGround();
    flight.horizon = FIRST_HORIZON;
    video_plain();
    video_sums(SHOW_1 | SHOW_BACK);
    picture.fixed_colour = 0;
    picture.sub = SHOW_2;
}

/*
 * @routine C0:82C4 FlightSetUp
 * WHAT IT DOES: Puts everything in order for a flight, on a dark screen: the ground, the creature, the pictures, the music
 * and the fade in. The heading, the height, the view and the place are what the map or the globe left.
 */
static void set_up(void)
{
    picture.dark = true;
    video_screen(SCREEN_FLIGHT);
    FlightClear();
    FlightGroundForget();
    FlightCompassLoad();
    FlightBeginShow();
    FlightPlaceHorizon();
    set_up_ground();
    FlightLoadPictures();
    FlightMapFillPicture();
    FlightCreatureSetUp();
    ScreenFadeFromTo(0, 15, 1, 4);
    FlightMusicStart();
}

/*
 * @routine C0:87B7 FlightDarkenView
 * WHAT IT DOES: Begins the change to the other view of the ground.
 */
void FlightDarkenView(void)
{
    g.flight_fade = VIEW_DARKENS;
    g.flight_fade_brightness = 14;
}

/* The buttons for the other view: the shoulders, which turn the flight in a "New Game +". */
static u16 view_buttons(void) { return plus(PLUS_ENHANCED_WORLD_MAP) ? BUTTON_Y : BUTTON_L | BUTTON_R; }

void FlightPressView(void) { g.pads_pressed[0] |= view_buttons(); }

/*
 * @routine C0:87A2 FlightAskOtherView
 * WHAT IT DOES: Changes between the slanted view and the one from above, if that can be done now. Low over the ground
 * the view from above stays. While a change still runs the press is put back, to be looked at again in the next frame.
 */
static void ask_other_view(void)
{
    enum { LOW = 0x20 };

    if (g.flight_from_above && g.flight_height < LOW)
        return;
    if (g.flight_fade != VIEW_STAYS)
        FlightPressView();
    else
        FlightDarkenView();
}

/* Takes presses of some buttons and tells whether there was one. */
static bool take_presses(u16 buttons)
{
    bool pressed = g.pads_pressed[0] & buttons;
    g.pads_pressed[0] &= (u16)~buttons;
    return pressed;
}

/*
 * @routine C0:83A8 FlightSteer
 * @routine C0:8779 FlightTakePresses
 * WHAT IT DOES: Moves the flight on by one frame, by itself or by the pad: the height, the heading and the place, then
 * L and R for the other view and Start for the map of the world; in a "New Game +" Y for the view, Select for the world as a
 * globe and Start for the flat map. Nothing while the view spins or the hovering thing is entered.
 */
static PassEnd steer(void)
{
    if (g.flight_by_itself) {
        if (FlightShowStep())
            return PASS_LEAVES;
        FlightScrollGround();
        return PASS_GOES_ON;
    }
    if (g.flight_spin != SPIN_NONE || flight.entering != 0)
        return PASS_GOES_ON;

    FlightClimbOrSink();
    FlightTurnByPad();
    FlightMove();
    if (take_presses(view_buttons()) && !flight.hover_in_sight)
        ask_other_view();
    if (take_presses(BUTTON_SELECT) && plus(PLUS_ENHANCED_WORLD_MAP))
        return PASS_OPENS_GLOBE;
    if (take_presses(BUTTON_START))
        return plus(PLUS_ENHANCED_WORLD_MAP) ? PASS_OPENS_FLAT_MAP : PASS_OPENS_GLOBE;
    FlightScrollGround();
    return PASS_GOES_ON;
}

/*
 * @routine C0:8272 FlightFadeView
 * WHAT IT DOES: Goes on with the change between the two views. Without one it notes how deep the haze is for the height.
 * HOW: The brightness falls by 2 a frame; below 0 the view is exchanged, the brightening begins and the creature's parts are
 * put to their places at once. It rises by 1 a frame, and at 16 the change is over.
 */
static void fade_view(void)
{
    enum { DARKER = 2, OVER = 16, HIGHEST = 0xE0 };

    switch (g.flight_fade) {
    case VIEW_STAYS: {
        int lines = g.flight_height > HIGHEST ? 0x1FF - (g.flight_height + 0x1F) : HIGHEST - g.flight_height;
        flight.haze_from = (u8)((lines >> 3) + (lines >> 4));
        break;
    }
    case VIEW_DARKENS:
        if (g.flight_fade_brightness >= DARKER) {
            g.flight_fade_brightness -= DARKER;
            break;
        }
        g.flight_from_above = !g.flight_from_above;
        g.flight_fade = VIEW_BRIGHTENS;
        if (g.flight_from_above)
            flight.hover_in_sight = false;
        FlightPlaceParts();
        break;
    case VIEW_BRIGHTENS:
        if (g.flight_fade_brightness + 1 < OVER) {
            g.flight_fade_brightness++;
            break;
        }
        g.flight_fade = VIEW_STAYS;
        picture.mosaic = 1;
        break;
    }
}

/*
 * @routine C0:8093 FlightEachFrame
 * WHAT IT DOES: Goes on with the moving pictures of the ground, with the spin of a landing or a take-off, and starts the
 * sound of the hovering thing in the first frame of every 512.
 * HOW: The view turns by 16 a frame, one way or the other. A landing that is over enters the map; a take-off ends with a
 * press of the button for the other view made up.
 */
static void each_frame(void)
{
    enum { MOVING_PAIRS = 32, MIST_TILES = 16, SOUND_EVERY = 512, HOVER_SOUND = 0x16 };

    flight.moving_picture = (flight.moving_picture + 1) % MOVING_PAIRS;
    if (g.flight_kind & FLIGHT_CIRCLES)
        flight.mist_picture = (flight.mist_picture + 1) % MIST_TILES;

    switch (g.flight_spin) {
    case SPIN_DOWN:
        g.flight_heading = (g.flight_heading + SPIN_TURN) % CIRCLE;
        if (g.flight_spin_count + 1 < SPIN_FRAMES) {
            g.flight_spin_count++;
            break;
        }
        g.flight_spin = SPIN_NONE;
        g.flight_spin_count = 0;
        g.flight_height = FLIGHT_START_HEIGHT;
        g.screen_effects = 0;
        FlightEnterMap();
        break;
    case SPIN_UP:
        g.flight_heading = (g.flight_heading + CIRCLE - SPIN_TURN) % CIRCLE;
        if (--g.flight_spin_count != 0)
            break;
        g.flight_spin = SPIN_NONE;
        FlightPressView();
        g.flight_heading = (g.flight_heading + CIRCLE - SPIN_TURN) % CIRCLE;
        break;
    case SPIN_NONE:
        if (g.flight_kind & FLIGHT_HOVERING && g.frame_counter % SOUND_EVERY == 0)
            sound_send(2, HOVER_SOUND, 0, (u8)(g.frame_counter >> 8));
        break;
    }
}

/* One frame of the flight. */
static PassEnd pass(void)
{
    ScreenEffectsStep();
    PassEnd end = steer();
    if (end != PASS_GOES_ON)
        return end;
    FlightMapFetch();
    FlightMakeGround();
    FlightShadowDraw();
    FlightDrawFlyer();
    FlightCompassDraw();
    if (flow_leaving())
        return PASS_LEAVES;
    FlightReadPads();
    fade_view();
    each_frame();
    if (flow_leaving())
        return PASS_LEAVES;
    FlightShowFrame();
    return PASS_GOES_ON;
}

/*
 * @routine C0:803C FlightRun
 * WHAT IT DOES: The flight: sets everything up, then one pass a frame until a landing goes elsewhere.
 * HOW: The screen stays dark for two frames, which are not counted. After the map of the world, which has had the
 * screen for itself, the flight starts from its beginning.
 */
Progress FlightRun(void)
{
    enum { BEGIN, DARK, PASSES, MAP_OF_WORLD };
    static KEEP Step step;
    static KEEP WorldMap map;

    int at = step_at(&step);
    if (at == PASSES) {
        PassEnd end = pass();
        if (end == PASS_OPENS_GLOBE || end == PASS_OPENS_FLAT_MAP) {
            map = end == PASS_OPENS_GLOBE ? WORLD_MAP_GLOBE : WORLD_MAP_FLAT;
            at = MAP_OF_WORLD;
            step_to(&step, MAP_OF_WORLD);
        }
    }
    if (at == MAP_OF_WORLD) {
        if (MapGlobeShow(map) == WAITING)
            return WAITING;
        FlightHoverPushAway();
        at = BEGIN;
    }
    if (at == BEGIN) {
        set_up();
        step_to(&step, DARK);
    } else if (at == DARK) {
        step_to(&step, PASSES);
    }
    return WAITING;
}
