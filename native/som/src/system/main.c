/* main.c: the parts of the game one after the other, a turn of the running one and the end of a frame in each update, and what
   the engine is given. */
#include <stdio.h>
#include <stdlib.h>

#include "audio/sound.h"
#include "data/data.h"
#include "engine/map_view.h"
#include "engine/vertical_blank.h"
#include "input/controls.h"
#include "nshvc/nshvc.h"
#include "save/save.h"
#include "sprite/transfer_queue.h"
#include "sprite/unpacker.h"
#include "system/flow.h"
#include "system/frame.h"
#include "system/state.h"
#include "video/video.h"

Game g;

/* ---- the running part (flow.h) ---- */

u32 flow_round = 1;             /* a Step that was never used has 0 */

static FlowPart running;
static FlowPart following;      /* NULL: nobody has said yet what comes next */
static bool leaving;
static int frames_held;
static FrameEnd frame_end;

void flow_next(FlowPart part)
{
    if (!leaving)
        following = part;
}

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
    while (running() == DONE || leaving) {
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

/* ---- what the engine calls ---- */

static void init(void)
{
    data_load();
    sound_init();
    video_init();
    save_open();
}

static void update(const nshvc_input *input)
{
    static bool begun;

    view_choose();
    controls_read(input);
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

static void draw(float between)
{
    (void)between;
    video_draw();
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
        .save_in_game_folder = 1
    };

    return nshvc_run(&game, argc, argv);
}
