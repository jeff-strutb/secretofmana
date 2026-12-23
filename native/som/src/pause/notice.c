/* notice.c: who plays with what, told when a controller comes or goes. */
#include "pause/notice.h"

#include <stdio.h>
#include <string.h>

#include "input/controls.h"
#include "nshvc/nshvc.h"
#include "pause/canvas.h"
#include "pause/pause.h"

enum { SHOWN_FOR = 3 * 60, NOT_IN_THE_FIRST = 2 * 60 };         /* updates: the controllers there from the start are no news */
enum { TEXT_SIZE = 56 };

static char lines[PLAYERS][TEXT_SIZE];
static int updates, left;
static bool changed;

static void line_of(int player, char *line)
{
    int controller = controls_controller(player);
    const char *name = controller >= 0 ? nshvc_controller_name((u32)controller) : JP ? "キーボード" : "KEYBOARD";

    line[0] = 0;
    if (controller >= 0 || (player == 0 && !touch_shown()))
        snprintf(line, TEXT_SIZE, JP ? "%d: %.32s" : "PLAYER %d: %.32s", player + 1, *name != 0 ? name : JP ? "コントローラー" : "CONTROLLER");
}

void notice_update(void)
{
    if (updates < NOT_IN_THE_FIRST)
        updates++;
    if (left > 0)
        left--;
    for (int player = 0; player < PLAYERS; player++) {
        char line[TEXT_SIZE];

        line_of(player, line);
        if (strcmp(line, lines[player]) == 0)
            continue;
        strcpy(lines[player], line);
        changed = true;
        if (updates >= NOT_IN_THE_FIRST)
            left = player == 0 && line[0] == 0 ? 0 : SHOWN_FOR;     /* the controls on the glass tell of themselves */
    }
}

/* A window in the upper left corner, as wide as the longest line. */
static void draw_window(Canvas *c)
{
    enum { PLACE = 8, LINE = 16 };
    Area window = { PLACE, PLACE, 0, 2 * WINDOW_CELL };
    int y = PLACE + WINDOW_CELL;

    for (int player = 0; player < PLAYERS; player++) {
        int wide = (text_width(lines[player]) + WINDOW_CELL - 1) / WINDOW_CELL * WINDOW_CELL + 2 * WINDOW_CELL;

        if (wide > window.w)
            window.w = wide;
        if (lines[player][0] != 0)
            window.h += LINE;
    }
    if (window.w > SCREEN_ACROSS - 2 * PLACE)
        window.w = SCREEN_ACROSS - 2 * PLACE;
    canvas_clear(c);
    canvas_window(c, window, false, false);
    for (int player = 0; player < PLAYERS; player++) {
        if (lines[player][0] == 0)
            continue;
        canvas_text(c, lines[player], window.x + WINDOW_CELL, y, window.x + window.w - WINDOW_CELL, INK_WHITE);
        y += LINE;
    }
}

void notice_draw(bool hidden)
{
    static Canvas canvas;
    static Sheet sheet;

    if (left == 0 || hidden) {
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
