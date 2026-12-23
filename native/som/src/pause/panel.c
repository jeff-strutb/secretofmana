/* panel.c: the pause menu's layout and its picture. */
#include "pause/panel.h"

#include <stdio.h>
#include <stdlib.h>

/* The menu speaks the language of the game. */
#define SAYS(american, japanese) (JP ? (japanese) : (american))

/* What each button does where most of the game is played, on a map; the menus of the game and the flight use them alike. */
static const struct { u16 button; const char *name; } controls[BUTTONS] = {
    { BUTTON_UP, SAYS("MOVE UP", "上へ動く") },
    { BUTTON_DOWN, SAYS("MOVE DOWN", "下へ動く") },
    { BUTTON_LEFT, SAYS("MOVE LEFT", "左へ動く") },
    { BUTTON_RIGHT, SAYS("MOVE RIGHT", "右へ動く") },
    { BUTTON_B, SAYS("ATTACK/TALK", "攻撃/話す") },
    { BUTTON_A, SAYS("RUN", "ダッシュ") },
    { BUTTON_Y, SAYS("RING MENU/BACK", "リング/戻る") },
    { BUTTON_X, SAYS("ALLY RING MENU", "仲間のリング") },
    { BUTTON_SELECT, SAYS("SWITCH HERO", "キャラ切りかえ") },
    { BUTTON_START, SAYS("JOIN/LEAVE/MAP", "出入り/マップ") },
    { BUTTON_L, SAYS("STRAFE/PREV", "向きそのまま/前") },
    { BUTTON_R, SAYS("STRAFE/NEXT", "向きそのまま/次") }
};

u16 control_button(int item) { return controls[item].button; }
const char *control_name(int item) { return controls[item].name; }

static const char *button_text(int item, const PanelLook *look)
{
    switch (item) {
    case ITEM_RESUME:
        return SAYS("RESUME", "続ける");
    case ITEM_QUICK_SAVE:
        return SAYS("QUICK SAVE", "クイックセーブ");
    case ITEM_QUICK_LOAD:
        return SAYS("QUICK LOAD", "クイックロード");
    case ITEM_DEFAULTS:
        return SAYS("DEFAULTS", "ボタン戻す");
    case ITEM_FULL_SCREEN:
        return look->full_screen ? SAYS("FULL SCREEN ON", "フルスクリーンON") : SAYS("FULL SCREEN OFF", "フルスクリーンOFF");
    case ITEM_WATCH:
        return SAYS("WATCH", "みるだけ");
    case ITEM_LEAVE:
        return look->asked_again == item ? SAYS("REALLY?", "本当に?") : SAYS("LEAVE GAME", "ゲームをぬける");
    case ITEM_HOST:
        if (look->asked_again == item)
            return look->guests ? SAYS("KICK ALL?", "本当に?") : SAYS("REALLY?", "本当に?");
        return look->hosting ? SAYS("HOST: ON", "ホストON") : SAYS("HOST: OFF", "ホストOFF");
    default:
        if (look->asked_again == item)
            return SAYS("REALLY QUIT?", "本当に?");
        return item == ITEM_TITLE ? SAYS("QUIT TO TITLE", "タイトルへ戻る") : SAYS("QUIT GAME", "ゲームを終わる");
    }
}

/* ---- the layout, in dots of the original's screen ---- */

enum { LINE = 16, ONE_LINE = LINE + 2 * WINDOW_CELL };          /* a line of letters, and a window with one */
enum { LEFT = 8, WIDE = SCREEN_ACROSS - 2 * LEFT, TOP = 8 };
enum { CONTROLS_TOP = TOP + ONE_LINE, CONTROLS_HIGH = CONTROLS_A_COLUMN * LINE + 2 * WINDOW_CELL };
enum { BUTTONS_TOP = CONTROLS_TOP + CONTROLS_HIGH, BUTTON_ROWS = 2, BUTTON_GAP = 0 };
enum { PLAYER_WIDE = JP ? 64 : 56, TITLE_WIDE = JP ? 40 : 56 };
enum { ALONE_TOP = (SCREEN_DOWN - (1 + BUTTON_ROWS) * ONE_LINE) / 2 };         /* the title over the buttons, without controls */

static const Area control_window = { LEFT, CONTROLS_TOP, WIDE, CONTROLS_HIGH };
static const Area prompt_window = { LEFT, BUTTONS_TOP + (BUTTON_ROWS * ONE_LINE - 48) / 2, WIDE, PROMPT_LINES * LINE + 2 * WINDOW_CELL };

static bool is_there(int item, u32 items_there) { return items_there >> item & 1; }
static bool is_control(int item) { return item < BUTTONS; }
static bool is_player(int item) { return item >= ITEM_PLAYER_1 && item < ITEMS; }
static bool has_controls(u32 items_there) { return is_there(0, items_there); }

static bool is_on_top(int item, u32 items_there) { return is_player(item) || (item == ITEM_HOST && has_controls(items_there)); }
static bool is_button(int item, u32 items_there) { return is_there(item, items_there) && !is_control(item) && !is_on_top(item, items_there); }

static int button_row(int item) { return item >= ITEM_FULL_SCREEN && item != ITEM_HOST; }

static Area title_box(u32 items_there)
{
    if (has_controls(items_there))
        return (Area){ LEFT, TOP, TITLE_WIDE, ONE_LINE };
    return (Area){ (SCREEN_ACROSS - TITLE_WIDE) / 2, ALONE_TOP, TITLE_WIDE, ONE_LINE };
}

/* As wide as its text, whole cells of it. */
static int button_wide(int item)
{
    enum { AIR = JP ? 0 : 8 };
    static const PanelLook plain = { .asked_again = -1 };       /* no other text of a button is longer */
    int text = text_width(button_text(item, &plain)) + AIR;

    return (text + WINDOW_CELL - 1) / WINDOW_CELL * WINDOW_CELL + 2 * WINDOW_CELL;
}

static Area button_box(int item, u32 items_there)
{
    int before = 0, all = -BUTTON_GAP, top = has_controls(items_there) ? BUTTONS_TOP : ALONE_TOP + ONE_LINE;

    for (int other = ITEM_RESUME; other < ITEM_PLAYER_1; other++) {
        if (!is_button(other, items_there) || button_row(other) != button_row(item))
            continue;
        if (other < item)
            before += button_wide(other) + BUTTON_GAP;
        all += button_wide(other) + BUTTON_GAP;
    }
    return (Area){ (SCREEN_ACROSS - all) / 2 + before, top + button_row(item) * ONE_LINE, button_wide(item), ONE_LINE };
}

static Area item_box(int item, u32 items_there)
{
    enum { COLUMN_WIDE = 112, FIRST = LEFT + WINDOW_CELL };

    if (is_control(item))
        return (Area){
            item < CONTROLS_A_COLUMN ? FIRST : SCREEN_ACROSS - FIRST - COLUMN_WIDE,
            CONTROLS_TOP + WINDOW_CELL + item % CONTROLS_A_COLUMN * LINE, COLUMN_WIDE, LINE
        };
    if (item == ITEM_HOST && has_controls(items_there) && is_there(ITEM_PLAYER_3, items_there))
        return title_box(items_there);
    if (item == ITEM_HOST && has_controls(items_there))
        item = ITEM_PLAYER_3;
    if (is_player(item))
        return (Area){ LEFT + WIDE - (ITEMS - item) * PLAYER_WIDE, TOP, PLAYER_WIDE, ONE_LINE };
    return button_box(item, items_there);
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

/* The button of a row whose middle is nearest; -1 when the row has none. */
static int button_near(int row, int middle, u32 items_there)
{
    int nearest = -1;
    int least = 0;

    for (int item = ITEM_RESUME; item < ITEM_PLAYER_1; item++) {
        if (!is_button(item, items_there) || button_row(item) != row)
            continue;

        Area box = item_box(item, items_there);
        int away = abs(box.x + box.w / 2 - middle);

        if (nearest < 0 || away < least) {
            nearest = item;
            least = away;
        }
    }
    return nearest;
}

/* The next one of its row, coming round at the end. */
static int button_along(int item, int step, u32 items_there)
{
    enum { ALL = ITEM_PLAYER_1 - ITEM_RESUME };
    int row = button_row(item);

    do
        item = ITEM_RESUME + (item - ITEM_RESUME + step + ALL) % ALL;
    while (!is_button(item, items_there) || button_row(item) != row);
    return item;
}

/* The next one of the top row. */
static int top_along(int item, int step, u32 items_there)
{
    enum { ALL = ITEMS - ITEM_HOST };

    do
        item = ITEM_HOST + (item - ITEM_HOST + step + ALL) % ALL;
    while (!is_there(item, items_there));
    return item;
}

int item_beside(int item, u16 direction, u32 items_there, int player)
{
    int step = direction == BUTTON_LEFT || direction == BUTTON_UP ? -1 : 1;
    bool sideways = direction == BUTTON_LEFT || direction == BUTTON_RIGHT;

    if (is_on_top(item, items_there)) {
        if (sideways)
            return top_along(item, step, items_there);
        return step < 0 ? item : item == ITEM_PLAYER_3 || item == ITEM_HOST ? CONTROLS_A_COLUMN : 0;
    }
    if (is_control(item)) {
        int row = item % CONTROLS_A_COLUMN + step;

        if (sideways)
            return (item + CONTROLS_A_COLUMN) % BUTTONS;
        if (row < 0)
            return ITEM_PLAYER_1 + player;
        return row < CONTROLS_A_COLUMN ? item + step : button_near(0, item < CONTROLS_A_COLUMN ? 0 : SCREEN_ACROSS, items_there);
    }
    if (sideways)
        return button_along(item, step, items_there);

    Area box = item_box(item, items_there);
    int middle = box.x + box.w / 2;
    int row = button_row(item) + step;

    if (row < 0 && !has_controls(items_there))
        return item;
    if (row < 0)
        return middle < SCREEN_ACROSS / 2 ? CONTROLS_A_COLUMN - 1 : BUTTONS - 1;

    int next = row < BUTTON_ROWS ? button_near(row, middle, items_there) : -1;

    return next < 0 ? item : next;
}

/* ---- the picture ---- */

/* While the menu opens, its windows grow from the middle up and down, as a talk's does. */
static void draw_window(Canvas *c, Area window, int opening, bool lit, bool full)
{
    int high = 2 * WINDOW_CELL + opening * 2 * WINDOW_CELL;

    if (high < window.h) {
        window.y += (window.h - high) / 2;
        window.h = high;
    }
    canvas_window(c, window, lit, full);
}

static bool is_open(const PanelLook *look) { return look->opening >= PANEL_OPEN; }

static Area line_in(Area window) { return (Area){ window.x, window.y + WINDOW_CELL, window.w, LINE }; }

/* What a control does, and at the right what it is bound to. */
static void draw_control(Canvas *c, int item, const PanelLook *look)
{
    enum { ASIDE = 8, APART = 4 };
    Area row = item_box(item, look->items_there);
    const char *name = controls[item].name;
    const char *bound_to = item == look->awaiting ? SAYS("...", "‥") : look->bound_to[item];
    int right = row.x + row.w - ASIDE;
    int from = right - text_width(bound_to), least = row.x + ASIDE + text_width(name) + APART;

    canvas_text(c, name, row.x + ASIDE, row.y, right, INK_WHITE);
    canvas_text(c, bound_to, from > least ? from : least, row.y, right, INK_YELLOW);
    if (item == look->chosen)
        canvas_corners(c, row);
}

static void draw_players(Canvas *c, const PanelLook *look)
{
    for (int player = 0; player < PLAYERS; player++) {
        int item = ITEM_PLAYER_1 + player;
        Area window = item_box(item, look->items_there);
        bool shown = player == look->player;
        char text[24];

        if (!is_there(item, look->items_there))
            continue;
        snprintf(text, sizeof text, SAYS("PLAYER %d", "プレイヤー%d"), player + 1);
        draw_window(c, window, look->opening, item == look->chosen, shown);
        if (is_open(look))
            canvas_text_centred(c, text, line_in(window), shown ? INK_YELLOW : INK_WHITE);
    }
}

static void draw_buttons(Canvas *c, const PanelLook *look)
{
    for (int item = ITEM_RESUME; item < ITEM_PLAYER_1; item++) {
        Area window = item_box(item, look->items_there);

        if (!is_there(item, look->items_there))
            continue;
        draw_window(c, window, look->opening, item == look->chosen, false);
        if (is_open(look))
            canvas_text_centred(c, button_text(item, look), line_in(window), INK_WHITE);
    }
}

static void draw_prompt(Canvas *c, const PanelLook *look)
{
    Area line = line_in(prompt_window);

    canvas_window(c, prompt_window, false, false);
    for (int i = 0; i < PROMPT_LINES; i++, line.y += LINE)
        canvas_text_centred(c, look->prompt[i], line, INK_WHITE);
}

void panel_draw(Canvas *c, const PanelLook *look)
{
    const Area title = title_box(look->items_there);
    const bool title_taken = is_there(ITEM_HOST, look->items_there) && item_box(ITEM_HOST, look->items_there).x == title.x;

    canvas_clear(c);
    if (!title_taken) {
        draw_window(c, title, look->opening, false, false);
        if (is_open(look))
            canvas_text_centred(c, SAYS("PAUSED", "ポーズ"), line_in(title), INK_WHITE);
    }
    if (has_controls(look->items_there)) {
        draw_window(c, control_window, look->opening, false, false);
        for (int item = 0; item < BUTTONS && is_open(look); item++)
            draw_control(c, item, look);
    }
    draw_players(c, look);
    if (look->awaiting >= 0)
        draw_prompt(c, look);
    else
        draw_buttons(c, look);
}
