/* main.c: the parts of the game one after the other, a turn of the running one and the end of a frame in each update, and what
   the engine is given. */
#include <stdio.h>
#include <stdlib.h>

#include "audio/sound.h"
#include "data/data.h"
#include "engine/flight.h"
#include "engine/map_run.h"
#include "engine/map_view.h"
#include "engine/vertical_blank.h"
#include "input/controls.h"
#include "input/touch.h"
#include "input/typing.h"
#include "menu/menu_loop.h"
#include "menu/text_start.h"
#include "nshvc/nshvc.h"
#include "pause/pause.h"
#include "save/quick_save.h"
#include "save/save.h"
#include "sprite/transfer_queue.h"
#include "sprite/unpacker.h"
#include "system/flow.h"
#include "system/frame.h"
#include "system/settings.h"
#include "system/state.h"
#include "title/title.h"
#include "video/video.h"

KEEP Game g;

/* ---- the running part (flow.h) ---- */

KEEP u32 flow_round = 1;        /* a Step that was never used has 0 */
KEEP_HERE u32 flow_rounds = 1;

static KEEP FlowPart running;
static KEEP FlowPart following; /* NULL: nobody has said yet what comes next */
KEPT_LINK(running);
KEPT_LINK(following);
static KEEP bool leaving;
static KEEP int frames_held;
static KEEP FrameEnd frame_end;

void flow_next(FlowPart part)
{
    if (!leaving)
        following = part;
}

bool flow_runs(FlowPart part) { return running == part; }

void flow_leave_for(FlowPart part)
{
    if (!leaving) {
        following = part;
        leaving = true;
    }
}

bool flow_leaving(void) { return leaving; }

void flow_hold(int frames) { frames_held += frames; }

FrameEnd frame_end_set(FrameEnd end)
{
    FrameEnd before = frame_end;

    frame_end = end;
    return before;
}

static void begin_following(void)
{
    if (following == NULL) {
        fprintf(stderr, "a part of the game ended, and nothing follows it\n");
        exit(1);
    }
    running = following;
    following = NULL;
    leaving = false;
    frame_end = FRAME_END_NONE;
    g.blank_wanted = 0;
    flow_restart();
}

/* The running part has its turn, and when it ends or leaves, the next one too. */
static void run_parts(void)
{
    if (frames_held > 0) {
        frames_held--;
        return;
    }
    while (leaving || running() == DONE || leaving) {        /* leaving before it runs: from the pause menu */
        begin_following();
        if (frames_held > 0)
            return;
    }
}

/* ---- the end of a frame (frame.h) ---- */

static void end_frame(void)
{
    if (EffectBlankTaken()) {
        EffectBlankHandler();
        return;
    }
    switch (frame_end) {
    case FRAME_END_NONE:
        break;
    case FRAME_END_MAP:
        if (g.blank_wanted & WANT_FRAME)
            g.frame_counter++;
        ScreenVerticalBlank();
        break;
    case FRAME_END_GLOBE:
        g.frame_counter++;
        break;
    case FRAME_END_FLAT_MAP:
        g.frame_counter = (u16)((g.frame_counter & 0xFF00) | (u8)(g.frame_counter + 1));
        break;
    }
}

/* From the pause menu, wherever the running part is: nothing it left half done may reach into the title. */
static void go_to_title(void)
{
    frames_held = 0;
    while (EffectBlankTaken())
        EffectBlankGive();
    BootTitleFirst();
}

/* ---- what the engine calls ---- */

enum { RUN_AHEAD = 1 };          /* updates by which the game shows walking, a turning ring or a turn in flight late: docs/som/native/RUNAHEAD.md */

static void init(void)
{
    kept_open();
    data_load();
    sound_init();
    video_open();
    save_open();
    quick_save_open();
    settings_open();
}

/* While the game is held the window can still change: full screen is chosen, a phone is turned. */
static void follow_window(void)
{
    const View before = view;

    view_choose();
    MapViewUpdate();
    if (flow_runs(FlightRun) && (view.x != before.x || view.y != before.y))
        FlightFollowView();
}

static void update(const nshvc_input *input)
{
    static bool begun;

    controls_read(input);
    PauseSays says = pause_update(input, running == NULL || running == TitleProgramIntro || running == MenuTitleChoice, running == MapRun);

    typing_update(says == PAUSE_GAME_RUNS && g.menu_pad == 0 && MenuTakesName());
    switch (says) {
    case PAUSE_GAME_RUNS:
        break;
    case PAUSE_GAME_HELD:
        if (!begun)
            break;
        follow_window();
        return;
    case PAUSE_TO_TITLE:
        go_to_title();
        break;
    }
    view_choose();
    if (!begun) {                       /* not in init(): the engine takes messages for the sound only from here on */
        begun = true;
        sound_begin();
        BootTitleFirst();
        begin_following();
    }
    run_parts();
    end_frame();
    MapViewUpdate();
}

/* A step ahead of the real update, which the engine takes back again (kept.h): the game goes on with the same buttons held. The pause
   menu, the window and the settings are the real update's alone. */
static void ahead(const nshvc_input *input)
{
    if (pause_is_open()) {
        nshvc_ahead_stop();
        return;
    }
    controls_read(input);
    run_parts();
    end_frame();
    MapViewUpdate();
}

static void draw(float between)
{
    (void)between;
    video_draw();
    touch_draw(pause_is_open());
    pause_draw();
}

int main(int argc, char **argv)
{
    static const nshvc_game game = {
        .title = JP ? "Seiken Densetsu 2" : "Secret of Mana",
        .id = JP ? "seiken-densetsu-2" : "secret-of-mana",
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
