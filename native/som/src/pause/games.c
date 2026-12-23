/* games.c: see games.h. */
#include "pause/games.h"

#include <stdio.h>
#include <string.h>

#include "data/data.h"
#include "input/bindings.h"
#include "pause/letters.h"

#define SAYS(american, japanese) (JP ? (japanese) : (american))

enum { LINE = 16, ONE_LINE = LINE + 2 * WINDOW_CELL };
enum { LEFT = 8, WIDE = SCREEN_ACROSS - 2 * LEFT, TOP = 8, TITLE_WIDE = 80, BACK_WIDE = 56 };
enum { ROWS = 4, ROW = 2 * LINE };              /* games in sight, two lines each */
enum { NOTHING = -1 };

static const Area title_window = { (SCREEN_ACROSS - TITLE_WIDE) / 2, TOP, TITLE_WIDE, ONE_LINE };
static const Area list_window = { LEFT, TOP + ONE_LINE, WIDE, ROWS * ROW + 2 * WINDOW_CELL };
static const Area back_window = { (SCREEN_ACROSS - BACK_WIDE) / 2, TOP + ONE_LINE + ROWS * ROW + 2 * WINDOW_CELL, BACK_WIDE, ONE_LINE };

static bool lists(SessionState state, int count) { return state == SESSION_SEARCHES && count > 0; }

/* The game in the first row. */
static int first_shown(int chosen) { return chosen < GAMES_BACK && chosen >= ROWS ? chosen - ROWS + 1 : 0; }

static Area row_box(int row)
{
    return (Area){ list_window.x + WINDOW_CELL, list_window.y + WINDOW_CELL + row * ROW, list_window.w - 2 * WINDOW_CELL, ROW };
}

static bool is_in(Area a, int x, int y) { return x >= a.x && x < a.x + a.w && y >= a.y && y < a.y + a.h; }

int games_at(int x, int y, int chosen)
{
    const int first = first_shown(chosen);

    if (is_in(back_window, x, y))
        return GAMES_BACK;
    for (int row = 0; row < ROWS && lists(session_state(), search_count()) && first + row < search_count(); row++)
        if (is_in(row_box(row), x, y))
            return first + row;
    return NOTHING;
}

int games_beside(int chosen, u16 direction)
{
    const int count = session_state() == SESSION_SEARCHES ? search_count() : 0;

    if (direction == BUTTON_UP)
        return count == 0 ? GAMES_BACK : chosen == GAMES_BACK ? count - 1 : chosen > 0 ? chosen - 1 : chosen;
    if (direction == BUTTON_DOWN)
        return chosen + 1 < count ? chosen + 1 : GAMES_BACK;
    return chosen;
}

void games_look(GamesLook *look, int chosen)
{
    look->state = session_state();
    look->why = session_why();
    look->percent = look->state == SESSION_TAKES ? session_percent() : look->state == SESSION_PLAYS ? 100 : 0;
    look->chosen = chosen;
    look->count = look->state == SESSION_SEARCHES ? search_count() : 0;
    for (int i = 0; i < look->count; i++) {
        look->games[i].fits = search_found(i)->fits;
        memcpy(&look->games[i].game, &search_found(i)->game, sizeof look->games[i].game);
    }
}

/* ---- the picture ---- */

static void put_to_the_right(Canvas *c, const char *text, Area line, Ink ink)
{
    canvas_text(c, text, line.x + line.w - text_width(text), line.y, line.x + line.w, ink);
}

/* Who is in the party; at the right how many of its places for others are taken. Below that where they are, and how far. */
static void put_game(Canvas *c, const struct ShownGame *shown, Area row)
{
    enum { ASIDE = 8, APART = 8, NAME_MOST = 24, PLACES = 64, LEVEL_AT = JP ? 40 : 32, TAKEN_AT = JP ? 60 : 32 };
    const SavedGame *game = &shown->game.shown;
    Area line = { row.x + ASIDE, row.y, row.w - 2 * ASIDE, LINE };
    char text[NAME_MOST * 3 + 1];
    int x = line.x;

    if (!shown->fits) {
        canvas_text(c, SAYS("A GAME OF ANOTHER VERSION", "ちがうバージョンのゲーム"), line.x, line.y, line.x + line.w, INK_GREY);
        return;
    }
    for (int hero = 0; hero < HEROES; hero++) {
        if (!game->members[hero].in_party)
            continue;
        letters_of_game(game->members[hero].name, sizeof game->members[hero].name, text, sizeof text);
        canvas_text(c, text, x, line.y, line.x + line.w - TAKEN_AT, INK_WHITE);
        x += text_width(text) + APART;
    }
    snprintf(text, sizeof text, SAYS("%d OF %d", "%d/%d"), shown->game.taken, shown->game.seats);
    put_to_the_right(c, shown->game.taken < shown->game.seats ? text : SAYS("FULL", "いっぱい"), line, INK_YELLOW);
    line.y += LINE;
    letters_of_game(data_at(SET_PLACE_NAMES, data.place_name_pointers[game->place % PLACES]), NAME_MOST, text, sizeof text);
    canvas_text(c, text, line.x, line.y, line.x + line.w - LEVEL_AT, INK_GREY);
    snprintf(text, sizeof text, "L %d", game->members[0].level + 1);
    put_to_the_right(c, text, line, INK_GREY);
}

enum { SAYING_LINES = 3 };

static const char *const reasons[][SAYING_LINES] = {
    [WHY_FULL] = { SAYS("THIS GAME HAS NO FREE PLACE.", "このゲームはいっぱいです") },
    [WHY_OTHER_GAME] = { SAYS("THIS GAME IS ANOTHER VERSION.", "ちがうバージョンのゲームです"),
                         SAYS("BOTH NEED THE SAME ONE.", "おなじバージョンがひつようです") },
    [WHY_CLOSED] = { SAYS("THE HOST HAS ENDED THE GAME.", "ホストがゲームをおわりました") },
    [WHY_LOST] = { SAYS("THE HOST DOES NOT ANSWER ANY MORE.", "ホストからへんじがありません") },
    [WHY_NO_NETWORK] = { SAYS("THERE IS NO NETWORK HERE NOW.", "ネットワークがありません") },
    [WHY_APART] = { SAYS("THE TWO GAMES DID NOT STAY THE SAME.", "ゲームがあわなくなりました") }
};

static void say(const GamesLook *look, const char *lines[SAYING_LINES], char *room, size_t size)
{
    switch (look->state) {
    case SESSION_OFF:
        for (int i = 0; i < SAYING_LINES; i++)
            lines[i] = reasons[look->why][i];
        break;
    case SESSION_SEARCHES:
        lines[0] = SAYS("LOOKING FOR GAMES ON THIS NETWORK...", "ネットワークのゲームをさがしています‥");
        lines[1] = SAYS("WHOEVER HAS ONE CHOOSES “HOST” IN THE PAUSE MENU,", "ポーズメニューの「ホスト」で");
        lines[2] = SAYS("AND THE OTHERS CAN JOIN IT FROM HERE.", "ほかのひとがさんかできます");
        break;
    case SESSION_JOINS:
        lines[0] = SAYS("JOINING...", "さんかしています‥");
        break;
    case SESSION_TAKES: case SESSION_PLAYS:
        snprintf(room, size, SAYS("THE GAME IS ON ITS WAY: %d%%", "ゲームをうけとっています: %d%%"), look->percent);
        lines[0] = room;
        break;
    default:
        lines[0] = SAYS("THE HOST IS CHOOSING A GAME.", "ホストがゲームをえらんでいます");
        lines[1] = SAYS("YOU WILL BE BACK IN IT WHEN IT GOES ON.", "はじまるとゲームにもどります");
        break;
    }
}

static void put_saying(Canvas *c, const GamesLook *look)
{
    const char *lines[SAYING_LINES] = { NULL, NULL, NULL };
    char room[64];
    int count = 0;

    say(look, lines, room, sizeof room);
    while (count < SAYING_LINES && lines[count] != NULL)
        count++;
    for (int i = 0; i < count; i++)
        canvas_text_centred(c, lines[i], (Area){ list_window.x, list_window.y + (list_window.h - count * LINE) / 2 + i * LINE, list_window.w, LINE },
                            i == 0 ? INK_WHITE : INK_GREY);
}

void games_draw(Canvas *c, const GamesLook *look)
{
    const int first = first_shown(look->chosen);

    canvas_clear(c);
    canvas_window(c, title_window, false, true);
    canvas_text_centred(c, SAYS("JOIN GAME", "ゲームにさんか"), (Area){ title_window.x, title_window.y + WINDOW_CELL, title_window.w, LINE }, INK_WHITE);
    canvas_window(c, list_window, false, true);
    if (!lists(look->state, look->count))
        put_saying(c, look);
    for (int row = 0; row < ROWS && first + row < look->count; row++) {
        put_game(c, &look->games[first + row], row_box(row));
        if (first + row == look->chosen)
            canvas_corners(c, row_box(row));
    }
    canvas_window(c, back_window, look->chosen == GAMES_BACK, true);
    canvas_text_centred(c, SAYS("BACK", "戻る"), (Area){ back_window.x, back_window.y + WINDOW_CELL, back_window.w, LINE }, INK_WHITE);
}
