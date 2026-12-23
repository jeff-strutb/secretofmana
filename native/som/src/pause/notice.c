/* notice.c: who plays with what, told when a controller comes or goes, and who comes and goes in a network game. */
#include "pause/notice.h"

#include <stdio.h>
#include <string.h>

#include "engine/players.h"
#include "input/controls.h"
#include "input/told.h"
#include "net/session.h"
#include "net/steps.h"
#include "nshvc/nshvc.h"
#include "pause/canvas.h"
#include "pause/pause.h"
#include "system/language.h"

enum { SHOWN_FOR = 3 * 60, NOT_IN_THE_FIRST = 2 * 60 };         /* updates: the controllers there from the start are no news */
enum { TEXT_SIZE = 56 };

enum { NEWS = PLAYERS, WAITING_FOR, NOTICES };

static char lines[NOTICES][TEXT_SIZE];
static int updates, left, news_left;
static bool changed;
static bool waits;                      /* the game waits for a player who chooses something in a picture of his own */

static void line_of(int player, char *line)
{
    int controller = controls_controller(player);
    const char *name = controller >= 0 ? nshvc_controller_name((u32)controller) : japanese ? "キーボード" : "KEYBOARD";

    line[0] = 0;
    if (controller >= 0 || (player == 0 && !touch_shown()))
        snprintf(line, TEXT_SIZE, japanese ? "%d: %.32s" : "PLAYER %d: %.32s", player + 1,
            *name != 0 ? name : japanese ? "コントローラー" : "CONTROLLER");
}

/* Somebody of another machine has come into the game or left it, or this one's player has got his place. */
static void look_who_came(void)
{
    static int before[PLAYERS];
    static bool run_before, guest_before;
    const bool guest = session_is_guest(), run = steps_run();

    for (int player = 0; player < PLAYERS; player++) {
        const int now = session_machine_of(player);
        const bool here = run && player == player_here();
        const char *says = here && guest ? (japanese ? "あなたはプレイヤー%d" : "YOU ARE PLAYER %d.")
                           : now != OWN_MACHINE ? (japanese ? "プレイヤー%dがきました" : "PLAYER %d HAS JOINED.")
                           : (japanese ? "プレイヤー%dがぬけました" : "PLAYER %d HAS LEFT.");

        if (now == before[player])
            continue;
        before[player] = now;
        if ((guest || guest_before) && !(run && run_before))
            continue;                           /* who was there before him is no news to one who comes, nor that he has left to himself */
        snprintf(lines[NEWS], TEXT_SIZE, says, player + 1);
        changed = true;
        news_left = SHOWN_FOR;
    }
    run_before = run;
    guest_before = guest;
}

static void look_for_whom_it_waits(void)
{
    static int before = -1;
    const int now = steps_wait_for();

    if (now == before)
        return;
    before = now;
    waits = now >= 0;
    lines[WAITING_FOR][0] = 0;
    if (waits)
        snprintf(lines[WAITING_FOR], TEXT_SIZE, japanese ? "プレイヤー%dがえらんでいます" : "PLAYER %d IS CHOOSING.", now + 1);
    changed = true;
}

void notice_update(void)
{
    static bool in_japanese;
    bool same_news = japanese != in_japanese;           /* only its words are others now */

    in_japanese = japanese;
    if (updates < NOT_IN_THE_FIRST)
        updates++;
    if (left > 0 && --left == 0)
        changed = true;
    if (news_left > 0 && --news_left == 0) {
        lines[NEWS][0] = 0;
        changed = true;
    }
    look_who_came();
    look_for_whom_it_waits();
    for (int player = 0; player < PLAYERS && !session_is_guest(); player++) {       /* there he has another number */
        char line[TEXT_SIZE];

        line_of(player, line);
        if (strcmp(line, lines[player]) == 0)
            continue;
        strcpy(lines[player], line);
        changed = true;
        if (updates >= NOT_IN_THE_FIRST && !same_news)
            left = player == 0 && line[0] == 0 ? 0 : SHOWN_FOR;     /* the controls on the glass tell of themselves */
    }
}

/* The lines of the controllers are shown together, and only for news of one; who came or is waited for stands alone. */
static bool is_shown(int line) { return lines[line][0] != 0 && (line >= PLAYERS || (left > 0 && !session_is_guest())); }

/* A window in the upper left corner, as wide as the longest line. */
static void draw_window(Canvas *c)
{
    enum { PLACE = 8, LINE = 16 };
    Area window = { PLACE, PLACE, 0, 2 * WINDOW_CELL };
    int y = PLACE + WINDOW_CELL;

    for (int line = 0; line < NOTICES; line++) {
        if (!is_shown(line))
            continue;

        int wide = (text_width(lines[line]) + WINDOW_CELL - 1) / WINDOW_CELL * WINDOW_CELL + 2 * WINDOW_CELL;

        if (wide > window.w)
            window.w = wide;
        window.h += LINE;
    }
    if (window.w > SCREEN_ACROSS - 2 * PLACE)
        window.w = SCREEN_ACROSS - 2 * PLACE;
    canvas_clear(c);
    canvas_window(c, window, false, false);
    for (int line = 0; line < NOTICES; line++) {
        if (!is_shown(line))
            continue;
        canvas_text(c, lines[line], window.x + WINDOW_CELL, y, window.x + window.w - WINDOW_CELL, INK_WHITE);
        y += LINE;
    }
}

void notice_draw(bool hidden)
{
    static Canvas canvas;
    static Sheet sheet;

    if ((left == 0 && news_left == 0 && !waits) || hidden) {
        sheet_lift(OVERLAY_NOTICE);
        return;
    }
    if (changed || !sheet_fits(&sheet)) {
        changed = false;
        draw_window(&canvas);
        sheet_take(&sheet, &canvas);
    }
    sheet_lay(&sheet, OVERLAY_NOTICE);
}
