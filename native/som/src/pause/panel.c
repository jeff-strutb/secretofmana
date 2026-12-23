/* panel.c: the pause menu's layout and its picture. */
#include "pause/panel.h"
#include "system/language.h"

#include <stdio.h>
#include <stdlib.h>

/* The menu speaks the language of the game. */
#define SAYS(in_english, in_japanese) (japanese ? (in_japanese) : (in_english))

/* What each button does where most of the game is played, on a map; the menus of the game and the flight use them alike. */
static const struct { u16 button; const char *name, *in_japanese; } controls[BUTTONS] = {
    { BUTTON_UP, "MOVE UP", "上へ動く" },
    { BUTTON_DOWN, "MOVE DOWN", "下へ動く" },
    { BUTTON_LEFT, "MOVE LEFT", "左へ動く" },
    { BUTTON_RIGHT, "MOVE RIGHT", "右へ動く" },
    { BUTTON_B, "ATTACK/TALK", "攻撃/話す" },
    { BUTTON_A, "RUN", "ダッシュ" },
    { BUTTON_Y, "RING MENU/BACK", "リング/戻る" },
    { BUTTON_X, "ALLY RING MENU", "仲間のリング" },
    { BUTTON_SELECT, "SWITCH HERO", "キャラ切りかえ" },
    { BUTTON_START, "JOIN/LEAVE/MAP", "出入り/マップ" },
    { BUTTON_L, "STRAFE/PREV", "向きそのまま/前" },
    { BUTTON_R, "STRAFE/NEXT", "向きそのまま/次" }
};

u16 control_button(int item) { return controls[item].button; }
const char *control_name(int item) { return SAYS(controls[item].name, controls[item].in_japanese); }

/* ---- the lists ---- */

enum { LISTS = 4, LIST_ITEMS = 4, COLUMNS = 2 };

static const struct List { const char *name, *in_japanese; int column; int items[LIST_ITEMS]; } lists[LISTS] = {      /* 0 ends one */
    { "GAME", "ゲーム", 0, { ITEM_RESUME, ITEM_QUICK_SAVE, ITEM_QUICK_LOAD } },
    { "LEAVE", "やめる", 0, { ITEM_LEAVE, ITEM_TITLE, ITEM_QUIT } },
    { "SETTINGS", "せってい", 1, { ITEM_LANGUAGE, ITEM_FULL_SCREEN, ITEM_CONTROLS, ITEM_PLUS } },
    { "PLAY TOGETHER", "いっしょにあそぶ", 1, { ITEM_HOST, ITEM_WATCH } }
};

static const char *item_name(int item)
{
    switch (item) {
    case ITEM_RESUME:
        return SAYS("RESUME", "続ける");
    case ITEM_QUICK_SAVE:
        return SAYS("QUICK SAVE", "クイックセーブ");
    case ITEM_QUICK_LOAD:
        return SAYS("QUICK LOAD", "クイックロード");
    case ITEM_LEAVE:
        return SAYS("LEAVE GAME", "ゲームをぬける");
    case ITEM_TITLE:
        return SAYS("QUIT TO TITLE", "タイトルへ");
    case ITEM_QUIT:
        return SAYS("QUIT GAME", "ゲームを終わる");
    case ITEM_LANGUAGE:
        return SAYS("LANGUAGE", "ことば");
    case ITEM_FULL_SCREEN:
        return SAYS("FULL SCREEN", "フルスクリーン");
    case ITEM_CONTROLS:
        return SAYS("CONTROLS", "ボタン");
    case ITEM_PLUS:
        return SAYS("NEW GAME +", "ニューゲーム+");
    case ITEM_HOST:
        return SAYS("HOST GAME", "ホスト");
    case ITEM_WATCH:
        return SAYS("WATCH ONLY", "みるだけ");
    case ITEM_DEFAULTS:
        return SAYS("DEFAULTS", "ボタン戻す");
    default:
        return SAYS("BACK", "戻る");
    }
}

/* What stands at the right of an item: what it is set to, that it leads to a page, or that it wants to be chosen again. */
static const char *item_now(int item, const PanelLook *look)
{
    switch (item) {
    case ITEM_LANGUAGE:
        return SAYS("ENGLISH", "にほんご");
    case ITEM_FULL_SCREEN:
        return look->full_screen ? "ON" : "OFF";
    case ITEM_HOST:
        if (look->asked_again == item)
            return look->guests ? SAYS("KICK ALL?", "本当に?") : SAYS("SURE?", "本当に?");
        return look->hosting ? "ON" : "OFF";
    case ITEM_CONTROLS: case ITEM_PLUS:
        return SAYS("...", "‥");
    default:
        return look->asked_again == item ? SAYS("SURE?", "本当に?") : "";
    }
}

/* ---- the layout, in dots of the original's screen ---- */

enum { LINE = 16, ONE_LINE = LINE + 2 * WINDOW_CELL };          /* a line of letters, and a window with one */
enum { ROW = 20, LIST_NAME = 16, APART = 8, INWARDS = 8 };      /* a line that a finger finds, a list's name, the room between two lists */
enum { LEFT = 8, WIDE = SCREEN_ACROSS - 2 * LEFT, COLUMN_WIDE = (WIDE - 2 * WINDOW_CELL) / COLUMNS, TOP = 8 };
enum { BUTTON_WIDE = 72, PROMPT_HIGH = PROMPT_LINES * LINE + 2 * WINDOW_CELL };

static bool is_there(int item, u32 items_there) { return items_there >> item & 1; }
static bool is_control(int item) { return item < BUTTONS; }
static bool is_player(int item) { return item >= ITEM_PLAYER_1; }
static bool on_controls(u32 items_there) { return is_there(0, items_there); }

static int list_rows(const struct List *l, u32 items_there)
{
    int rows = 0;

    for (int i = 0; i < LIST_ITEMS; i++)
        rows += l->items[i] != 0 && is_there(l->items[i], items_there);
    return rows;
}

/* From the top of the column to the list, or to the end of the column when the list is NULL. */
static int down_to_list(int column, const struct List *to, u32 items_there)
{
    int down = 0;

    for (const struct List *l = lists; l < lists + LISTS && l != to; l++)
        if (l->column == column && list_rows(l, items_there) > 0)
            down += (down > 0 && to == NULL ? APART : 0) + LIST_NAME + list_rows(l, items_there) * ROW + (to != NULL ? APART : 0);
    return down;
}

static Area page_window(u32 items_there)
{
    if (on_controls(items_there)) {
        const int players = items_there >> ITEM_PLAYER_1 != 0 ? WINDOW_CELL * 3 : 0;

        return (Area){ LEFT, TOP, WIDE, 2 * WINDOW_CELL + PAGE_HEAD + players + CONTROLS_A_COLUMN * LINE };
    }

    const int one = down_to_list(0, NULL, items_there), other = down_to_list(1, NULL, items_there);
    const int wide = other > 0 ? WIDE : COLUMN_WIDE + 2 * WINDOW_CELL;
    const int high = (2 * WINDOW_CELL + PAGE_HEAD + (one > other ? one : other) + 2 * WINDOW_CELL - 1) / (2 * WINDOW_CELL) * (2 * WINDOW_CELL);

    return (Area){ (SCREEN_ACROSS - wide) / 2, (SCREEN_DOWN - high) / 2, wide, high };
}

static Area list_name_box(const struct List *l, u32 items_there)
{
    const Area page = page_window(items_there);

    return (Area){ page.x + WINDOW_CELL + l->column * COLUMN_WIDE, page.y + WINDOW_CELL + PAGE_HEAD + down_to_list(l->column, l, items_there),
                   COLUMN_WIDE, LIST_NAME };
}

static Area list_item_box(int item, u32 items_there)
{
    for (const struct List *l = lists; l < lists + LISTS; l++) {
        Area box = list_name_box(l, items_there);

        box = (Area){ box.x + INWARDS, box.y + LIST_NAME, box.w - INWARDS, ROW };
        for (int i = 0; i < LIST_ITEMS && l->items[i] != 0; i++) {
            if (l->items[i] == item)
                return box;
            box.y += is_there(l->items[i], items_there) ? ROW : 0;
        }
    }
    return (Area){ 0, 0, 0, 0 };
}

static Area item_box(int item, u32 items_there)
{
    const Area page = page_window(items_there);
    const int inside = page.x + WINDOW_CELL, bottom = page.y + page.h;

    if (is_control(item))
        return (Area){ inside + item / CONTROLS_A_COLUMN * COLUMN_WIDE, bottom - WINDOW_CELL - (CONTROLS_A_COLUMN - item % CONTROLS_A_COLUMN) * LINE,
                       COLUMN_WIDE, LINE };
    if (is_player(item))
        return (Area){ inside + (item - ITEM_PLAYER_1) * BUTTON_WIDE, page.y + WINDOW_CELL + PAGE_HEAD, BUTTON_WIDE, ROW };
    if (item == ITEM_DEFAULTS || item == ITEM_BACK)
        return (Area){ SCREEN_ACROSS / 2 - (item == ITEM_DEFAULTS ? BUTTON_WIDE : 0), bottom, BUTTON_WIDE, ONE_LINE };
    return list_item_box(item, items_there);
}

int item_at(int x, int y, u32 items_there)
{
    for (int item = 0; item < ITEMS; item++) {
        Area box = item_box(item, items_there);

        if (is_there(item, items_there) && x >= box.x && x < box.x + box.w && y >= box.y && y < box.y + box.h)
            return item;
    }
    return -1;
}

/* ---- from item to item ---- */

/* The next one that is there of those from `first` to `last`, coming round at the end. */
static int along(int item, int step, int first, int last, u32 items_there)
{
    const int all = last - first + 1;

    do
        item = first + (item - first + step + all) % all;
    while (!is_there(item, items_there));
    return item;
}

/* The items of a column follow each other in their numbers. */
static int item_beside_in_lists(int item, int step, bool sideways, u32 items_there)
{
    const bool in_first = item < ITEM_LANGUAGE;
    const Area from = item_box(item, items_there);
    int nearest = item, least = SCREEN_DOWN;

    if (!sideways)
        return in_first ? along(item, step, ITEM_RESUME, ITEM_QUIT, items_there) : along(item, step, ITEM_LANGUAGE, ITEM_WATCH, items_there);
    for (int other = ITEM_RESUME; other <= ITEM_WATCH; other++) {
        const int away = abs(item_box(other, items_there).y - from.y);

        if (is_there(other, items_there) && (other < ITEM_LANGUAGE) != in_first && away < least) {
            nearest = other;
            least = away;
        }
    }
    return nearest;
}

int item_beside(int item, u16 direction, u32 items_there, int player)
{
    const int step = direction == BUTTON_LEFT || direction == BUTTON_UP ? -1 : 1;
    const bool sideways = direction == BUTTON_LEFT || direction == BUTTON_RIGHT;
    const int players = items_there >> ITEM_PLAYER_1 != 0 ? ITEM_PLAYER_1 + player : -1;

    if (!on_controls(items_there))
        return item_beside_in_lists(item, step, sideways, items_there);
    if (is_player(item)) {
        if (sideways)
            return along(item, step, ITEM_PLAYER_1, ITEM_PLAYER_3, items_there);
        return step < 0 ? ITEM_BACK : 0;
    }
    if (is_control(item)) {
        const int row = item % CONTROLS_A_COLUMN + step, below = item < CONTROLS_A_COLUMN ? ITEM_DEFAULTS : ITEM_BACK;

        if (sideways)
            return (item + CONTROLS_A_COLUMN) % BUTTONS;
        if (row < 0 && players >= 0)
            return players;
        return row < 0 || row >= CONTROLS_A_COLUMN ? below : item + step;
    }
    if (sideways)
        return item == ITEM_BACK ? ITEM_DEFAULTS : ITEM_BACK;
    if (step > 0 && players >= 0)
        return players;
    return (item == ITEM_BACK ? CONTROLS_A_COLUMN : 0) + (step < 0 ? CONTROLS_A_COLUMN - 1 : 0);
}

/* ---- the picture ---- */

static Area line_in(Area window) { return (Area){ window.x, window.y + WINDOW_CELL, window.w, LINE }; }

/* A name, and at the right what belongs to it. */
static void draw_row(Canvas *c, Area row, const char *name, const char *now, bool chosen)
{
    enum { ASIDE = 8, BETWEEN = 4 };
    const int y = row.y + (row.h - LINE) / 2, right = row.x + row.w - ASIDE;
    const int from = right - text_width(now), least = row.x + ASIDE + text_width(name) + BETWEEN;

    canvas_text(c, name, row.x + ASIDE, y, right, INK_WHITE);
    canvas_text(c, now, from > least ? from : least, y, right, INK_YELLOW);
    if (chosen)
        canvas_corners(c, row);
}

static void draw_lists(Canvas *c, const PanelLook *look)
{
    for (const struct List *l = lists; l < lists + LISTS; l++) {
        const Area name = list_name_box(l, look->items_there);

        if (list_rows(l, look->items_there) == 0)
            continue;
        canvas_text(c, SAYS(l->name, l->in_japanese), name.x + WINDOW_CELL, name.y, name.x + name.w, INK_BLUE);
        for (int i = 0; i < LIST_ITEMS && l->items[i] != 0; i++) {
            const int item = l->items[i];

            if (is_there(item, look->items_there))
                draw_row(c, item_box(item, look->items_there), item_name(item), item_now(item, look), item == look->chosen);
        }
    }
}

static void draw_players(Canvas *c, const PanelLook *look)
{
    for (int item = ITEM_PLAYER_1; item < ITEMS; item++) {
        const Area box = item_box(item, look->items_there);
        const int player = item - ITEM_PLAYER_1;
        char text[24];

        if (!is_there(item, look->items_there))
            continue;
        snprintf(text, sizeof text, SAYS("PLAYER %d", "プレイヤー%d"), player + 1);
        canvas_text_centred(c, text, (Area){ box.x, box.y + (ROW - LINE) / 2, box.w, LINE }, player == look->player ? INK_YELLOW : INK_GREY);
        if (item == look->chosen)
            canvas_corners(c, box);
    }
}

static void draw_controls(Canvas *c, const PanelLook *look)
{
    const Area page = page_window(look->items_there), prompt = { page.x, page.y + page.h, page.w, PROMPT_HIGH };

    draw_players(c, look);
    for (int item = 0; item < BUTTONS; item++)
        draw_row(c, item_box(item, look->items_there), control_name(item), item == look->awaiting ? SAYS("...", "‥") : look->bound_to[item],
                 item == look->chosen);
    if (look->awaiting >= 0) {
        canvas_window(c, prompt, false, true);
        for (int i = 0; i < PROMPT_LINES; i++)
            canvas_text_centred(c, look->prompt[i], (Area){ prompt.x, prompt.y + WINDOW_CELL + i * LINE, prompt.w, LINE }, INK_WHITE);
        return;
    }
    for (int item = ITEM_DEFAULTS; item <= ITEM_BACK; item++) {
        const Area button = item_box(item, look->items_there);

        canvas_window(c, button, item == look->chosen, true);
        canvas_text_centred(c, item_name(item), line_in(button), INK_WHITE);
    }
}

/* While the menu opens, its window grows from the middle up and down, as a talk's does. */
void panel_draw(Canvas *c, const PanelLook *look)
{
    const Area page = page_window(look->items_there);

    canvas_clear(c);
    if (look->opening < PANEL_OPEN) {
        const int high = 2 * WINDOW_CELL + (page.h - 2 * WINDOW_CELL) * look->opening / PANEL_OPEN / (2 * WINDOW_CELL) * (2 * WINDOW_CELL);

        canvas_window(c, (Area){ page.x, page.y + (page.h - high) / 2, page.w, high }, false, true);
        return;
    }
    canvas_page(c, page, on_controls(look->items_there) ? SAYS("CONTROLS", "ボタン") : SAYS("PAUSED", "ポーズ"));
    if (on_controls(look->items_there))
        draw_controls(c, look);
    else
        draw_lists(c, look);
}
