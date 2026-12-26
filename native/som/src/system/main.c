/* main.c: what the engine is given: a step of the game in each update, alone or in a network game, and its picture. */
#include <string.h>

#include "audio/sound.h"
#include "data/data.h"
#include "engine/map_view.h"
#include "input/controls.h"
#include "input/told.h"
#include "input/touch.h"
#include "input/typing.h"
#include "menu/menu_loop.h"
#include "menu/start_screen.h"
#include "net/session.h"
#include "net/steps.h"
#include "nshvc/nshvc.h"
#include "pause/pause.h"
#include "plus/quick.h"
#include "save/quick_save.h"
#include "save/save.h"
#include "system/language.h"
#include "system/settings.h"
#include "system/state.h"
#include "system/step.h"
#include "video/video.h"

/* On Android the game stands still while the device sleeps or another app is in front, and the pause menu is open after that. With other
   machines in it, it goes on, so that nobody waits. */
static void hold_in_background(void) { nshvc_background_hold(!session_is_guest() && session_guests() == 0); }

/* ---- what the engine calls ---- */

/* One step of a game that is played on this machine alone. */
static void step(const Telling told[PLAYERS])
{
    Turn turn = { .seats = { .view_x = (s16)view.x, .view_y = (s16)view.y, .in_japanese = language_wanted() } };

    memcpy(turn.told, told, sizeof turn.told);
    game_step(&turn, false);
    MapViewUpdate();
}

/* The steps of a network game that are due, and the picture of what came of them in this machine's window. */
static void net_steps(const Telling told[PLAYERS])
{
    const View own = view;

    session_run(told);
    view = own;
    if (steps_run())
        steps_show();
    MapViewUpdate();
    video_show_new();
}

static void init(void)
{
    kept_open();
    data_load();
    sound_init();
    video_open();
    save_open();
    quick_save_open();
    settings_open();
    session_open();
}

static void begin(void)
{
    static bool begun;

    if (begun)
        return;
    begun = true;
    sound_begin();                      /* not in init(): the engine takes messages for the sound only from here on */
    game_begin();
}

/* Nothing of it goes on: another machine's game may, and the network does. */
static void update_held(const Telling told[PLAYERS])
{
    if (steps_run()) {
        Telling still[PLAYERS];

        for (int player = 0; player < PLAYERS; player++)
            still[player] = (Telling){ .flags = told[player].flags & (TOLD_THERE | TOLD_CAN_SET | TOLD_BY_TOUCH | TOLD_BY_KEYBOARD) };
        net_steps(still);
    } else if (game_is_on_map()) {      /* full screen can be chosen now: a map can follow the window at once */
        MapViewUpdate();
    }
}

static void update(const nshvc_input *input)
{
    Telling told[PLAYERS];
    PauseSays says;
    bool was_guest;

    if (steps_run())
        steps_put_present();
    controls_read(input);
    begin();
    says = pause_update(input, !game_is_played(), game_is_on_map());
    typing_update(says == PAUSE_GAME_RUNS && g.menu_pad == player_here() && MenuTakesName());
    if (says == PAUSE_TO_TITLE) {
        session_leave();
        game_to_title();
    }
    if (says == PAUSE_GAME_HELD && !steps_run())
        language_show();
    else
        game_follow_language();
    view_choose();
    was_guest = session_is_guest();
    session_update();
    hold_in_background();
    if (was_guest && !session_is_guest() && session_why() != WHY_NOTHING)
        pause_open_games();             /* it says why */
    for (int player = 0; player < PLAYERS; player++)
        told[player] = telling_of_controls(player, true);
    if (says == PAUSE_GAME_HELD)
        update_held(told);
    else if (steps_run())
        net_steps(told);
    else if (!session_holds_game())
        step(told);
    if (StartScreenJoins()) {
        (void)session_search();
        pause_open_games();
    }
}

/* A step ahead of the real update, which the engine takes back again (kept.h): the game goes on with the same buttons held. The pause
   menu, the window and the settings are the real update's alone. */
static void ahead(const nshvc_input *input)
{
    Telling told[PLAYERS];

    if (pause_is_open() || steps_run() || session_holds_game()) {
        nshvc_ahead_stop();
        return;
    }
    controls_read(input);
    for (int player = 0; player < PLAYERS; player++)
        told[player] = telling_of_controls(player, false);
    step(told);
}

static void draw(float between)
{
    (void)between;
    video_draw();
    plus_quick_draw(pause_is_open());
    touch_draw(pause_is_open());
    pause_draw();
}

int main(int argc, char **argv)
{
    static const nshvc_game game = {
        .title = "Secret of Mana",
        .id = "secret-of-mana",
        .update_hz = 60,
        .init = init,
        .update = update,
        .draw = draw,
        .music = { .hz = SOUND_TICKS_A_SECOND, .tick = sound_tick, .queue_bytes = SOUND_QUEUE_BYTES },
        .save_in_game_folder = 1,
        .run_ahead = RUN_AHEAD,
        .ahead = ahead
    };

    return nshvc_run(&game, argc, argv);
}
