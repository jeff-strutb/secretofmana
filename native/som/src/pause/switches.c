/* switches.c: see switches.h. */
#include "pause/switches.h"

#include <stdio.h>

#include "plus/plus.h"
#include "input/controls.h"
#include "system/language.h"

#define SAYS(in_english, in_japanese) (japanese ? (in_japanese) : (in_english))

enum { LINE = 16, ONE_LINE = LINE + 2 * WINDOW_CELL, LEFT = 8, WIDE = SCREEN_ACROSS - 2 * LEFT, ASIDE = 8 };
static const Area page_window = { LEFT, 8, WIDE, 2 * WINDOW_CELL + PAGE_HEAD + SWITCHES_A_PAGE * LINE };

static int pages(void) { return (plus_switches() + SWITCHES_A_PAGE - 1) / SWITCHES_A_PAGE; }

int switches_number(SwitchesPlace place) { return place.page * SWITCHES_A_PAGE + place.chosen; }

static int switches_on_page(int page)
{
    int left = plus_switches() - page * SWITCHES_A_PAGE;

    return left < SWITCHES_A_PAGE ? left : SWITCHES_A_PAGE;
}

static bool is_there(int item, int page) { return item >= SWITCHES_A_PAGE || item < switches_on_page(page); }

static Area item_box(int item)
{
    enum { BUTTON_WIDE = 72 };

    if (item < SWITCHES_A_PAGE)
        return (Area){ LEFT + WINDOW_CELL, page_window.y + WINDOW_CELL + PAGE_HEAD + item * LINE, WIDE - 2 * WINDOW_CELL, LINE };
    return (Area){ (SCREEN_ACROSS - 3 * BUTTON_WIDE) / 2 + (item - SWITCHES_BEFORE) * BUTTON_WIDE, page_window.y + page_window.h,
                   BUTTON_WIDE, ONE_LINE };
}

int switches_at(int x, int y, int page)
{
    for (int item = 0; item < SWITCHES_ITEMS; item++) {
        Area box = item_box(item);

        if (is_there(item, page) && x >= box.x && x < box.x + box.w && y >= box.y && y < box.y + box.h)
            return item;
    }
    return -1;
}

int switches_page_beside(int page, int by) { return (page + by + pages()) % pages(); }

SwitchesPlace switches_beside(SwitchesPlace place, u16 direction)
{
    const int last = switches_on_page(place.page) - 1, step = direction == BUTTON_LEFT || direction == BUTTON_UP ? -1 : 1;
    const bool sideways = direction == BUTTON_LEFT || direction == BUTTON_RIGHT, on_button = place.chosen >= SWITCHES_A_PAGE;

    if (sideways && on_button) {
        place.chosen = SWITCHES_BEFORE + (place.chosen - SWITCHES_BEFORE + step + 3) % 3;
    } else if (sideways) {
        place.page = switches_page_beside(place.page, step);
        if (!is_there(place.chosen, place.page))
            place.chosen = switches_on_page(place.page) - 1;
    } else if (on_button) {
        place.chosen = step < 0 ? last : 0;
    } else if (place.chosen + step < 0 || place.chosen + step > last) {
        place.chosen = SWITCHES_BACK;
    } else {
        place.chosen += step;
    }
    return place;
}

/* ---- the picture ---- */

SwitchesLook switches_look(SwitchesPlace place)
{
    SwitchesLook look = { .place = place };

    for (int item = 0; item < switches_on_page(place.page); item++)
        look.on |= (u32)plus_switch_on(switches_number((SwitchesPlace){ place.page, item })) << item;
    return look;
}

static Area line_in(Area window) { return (Area){ window.x, window.y + WINDOW_CELL, window.w, LINE }; }

/* The heading is that of the list the chosen switch is in. */
static void draw_title(Canvas *c, SwitchesPlace place)
{
    const int right = page_window.x + page_window.w - WINDOW_CELL - ASIDE, y = page_window.y + WINDOW_CELL;
    const SwitchesPlace of = { place.page, place.chosen < SWITCHES_A_PAGE ? place.chosen : 0 };
    char text[48];

    snprintf(text, sizeof text, SAYS("NEW GAME +: %s", "ニューゲーム+ %s"), plus_switch_part(switches_number(of)));
    canvas_page(c, page_window, text);
    snprintf(text, sizeof text, "%d/%d", place.page + 1, pages());
    canvas_text(c, text, right - text_width(text), y, right, INK_GREY);
}

static void draw_switch(Canvas *c, int number, bool on, Area row)
{
    const char *now = on ? "ON" : "OFF";
    const int right = row.x + row.w - ASIDE;

    canvas_text(c, plus_switch_name(number), row.x + ASIDE, row.y, right, INK_WHITE);
    canvas_text(c, now, right - text_width(now), row.y, right, on ? INK_YELLOW : INK_GREY);
}

void switches_draw(Canvas *c, const SwitchesLook *look)
{
    const char *const buttons[] = { SAYS("PREVIOUS", "前へ"), SAYS("BACK", "戻る"), SAYS("NEXT", "次へ") };
    const SwitchesPlace place = look->place;

    canvas_clear(c);
    draw_title(c, place);
    for (int item = 0; item < switches_on_page(place.page); item++)
        draw_switch(c, switches_number((SwitchesPlace){ place.page, item }), look->on >> item & 1, item_box(item));
    for (int item = SWITCHES_BEFORE; item < SWITCHES_ITEMS; item++) {
        canvas_window(c, item_box(item), item == place.chosen, true);
        canvas_text_centred(c, buttons[item - SWITCHES_BEFORE], line_in(item_box(item)), INK_WHITE);
    }
    if (place.chosen < SWITCHES_A_PAGE)
        canvas_corners(c, item_box(place.chosen));
}
