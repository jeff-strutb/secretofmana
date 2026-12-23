/* step.c: the parts of the game one after the other, a turn of the running one and the end of a frame in each step. */
#include "system/step.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "engine/map_run.h"
#include "engine/players.h"
#include "engine/vertical_blank.h"
#include "engine/views.h"
#include "menu/ring.h"
#include "menu/ring_open.h"
#include "menu/text.h"
#include "menu/text_choice.h"
#include "menu/text_start.h"
#include "plus/plus.h"
#include "plus/plus_data.h"
#include "sprite/transfer_queue.h"
#include "sprite/unpacker.h"
#include "system/flow.h"
#include "system/frame.h"
#include "system/language.h"
#include "system/state.h"
#include "title/title.h"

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

/* The title has all of its state for itself (KEEP_HERE), so a network game does not go there. */
static bool is_played(FlowPart part) { return part != TitleProgramIntro && part != TitleProgramSky && part != MenuTitleChoice; }

static KEEP bool in_net_game;           /* the steps are those of a network game: such a part is not begun, */
static KEEP bool stands;                /* and the game stands before it */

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
    if (stands)
        return;
    if (frames_held > 0) {
        frames_held--;
        return;
    }
    while (leaving || running() == DONE || leaving) {        /* leaving before it runs: from the pause menu */
        if (in_net_game && !is_played(following)) {
            stands = true;
            return;
        }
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
void game_to_title(void)
{
    stands = false;
    frames_held = 0;
    while (EffectBlankTaken())
        EffectBlankGive();
    BootTitleFirst();
}

static bool on_title(void) { return running == NULL || running == TitleProgramIntro || running == MenuTitleChoice; }

/* Nothing of a game is on the screen there, so it need not wait for anything. */
void game_follow_language(void)
{
    if (!on_title())
        return;
    if (language_wanted() == language_of_game()) {
        language_show();
        return;
    }
    language_turn(language_wanted());
    if (running == MenuTitleChoice)
        flow_leave_for(MenuTitleChoice);
    else if (running != NULL)
        game_to_title();
}

/* ---- a step ---- */

void game_begin(void)
{
    BootTitleFirst();
    begin_following();
}

int game_guide(void)
{
    switch (touch_scene(0)) {
    case SCENE_RING:
        return ring.player;
    case SCENE_MENU:
        return g.menu_pad;
    case SCENE_EVENT:
        return TextChooser();
    default:
        return -1;
    }
}

/* When he has gone, with his machine or his controller, the first player guides it to its end. */
static void tell(const Turn *turn)
{
    const int player = game_guide();
    Telling all[PLAYERS];

    memcpy(all, turn->told, sizeof all);
    if (player > 0 && turn->seats.machine[player] == OWN_MACHINE && !(all[player].flags & TOLD_THERE))
        all[player] = all[0];
    told_step(all);
}

bool game_step(const Turn *turn, bool in_net)
{
    in_net_game = in_net;
    if (stands && in_net)
        return false;
    view.x = turn->seats.view_x;
    view.y = turn->seats.view_y;
    if (in_net)
        plus_switches_follow(turn->seats.switches);
    plus_data_update();
    if (!on_title())
        language_update(turn->seats.in_japanese);
    tell(turn);
    if (!is_played(running)) {
        run_parts();
        end_frame();
        return !stands;
    }
    ViewsSeats(&turn->seats, in_net);
    PlayersCome(&turn->seats, in_net);
    run_parts();
    if (!stands)
        end_frame();
    return !stands;
}

bool game_stands(void) { return stands; }
bool game_in_net(void) { return in_net_game; }
void game_go_on(void) { stands = false; }
bool game_is_played(void) { return running != NULL && is_played(running); }
bool game_is_on_map(void) { return running == MapRun; }
bool game_ends_in_sky(void) { return stands && following == TitleProgramSky; }
