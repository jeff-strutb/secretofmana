/* text_script.c: running the text: an order or a step of printing a frame, the turn of the money's window, and what is shown. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "menu/staff_roll.h"
#include "menu/text_inside.h"
#include "video/video.h"

KEEP TextMachine text;
KEPT_LINK(text.after_order);
KEPT_LINK(text.after_name);
KEPT_LINK(text.owner);

void TextFail(const char *what, int value)
{
    fprintf(stderr, "text on map %d: %s %d (0x%X)\n", g.map_number, what, value, (unsigned)value);
    exit(1);
}

/*
 * @routine C0:0D8B WindowLoadPlace
 * WHAT IT DOES: Takes the place and size of the window in turn from the tables; the size twice, as one copy counts down while
 * the window is drawn.
 * HOW: While a window is closed its opened frame's place is handed back, and the places of the text are left alone.
 */
RowColumn WindowLoadPlace(void)
{
    RowColumn size = data.window_size[text.kind];

    text.rows = text.rows_left = size.row;
    text.columns = text.columns_left = size.column;
    text.map_rows = data.window_map_rows[text.kind];
    if (text.order == TEXT_CLOSE_WINDOW)
        return data.window_close_place[text.kind];
    text.line_letters = data.window_text_size[text.kind].column;
    text.top_row = data.window_text_place[text.kind].row;
    text.left_column = data.window_text_place[text.kind].column;
    return data.window_open_place[text.kind];
}

/*
 * @routine C0:0F08 TextKeepPlace
 * WHAT IT DOES: Keeps the place in the text behind the order, and the text's window, while the money's has its turn.
 */
static void keep_place(void)
{
    if (text.kind == WINDOW_MONEY)
        return;
    text.after_order = g.text_pointer + 1;
    text.kind_kept = text.kind;
}

/*
 * @routine C0:0F2C TextGoBackToPlace
 * WHAT IT DOES: Ends the turn of the money's window: the text goes on in its own, from the top.
 */
void TextGoBackToPlace(void)
{
    if (text.kind != WINDOW_MONEY)
        return;
    text.kind = text.kind_kept;
    WindowLoadPlace();
    TextStartPage();
    g.text_pointer = text.after_order;
}

/*
 * @routine C0:0F7D TextTurnToMoney
 */
static void turn_to_money(void)
{
    keep_place();
    text.kind = WINDOW_MONEY;
}

/*
 * @routine C0:0F6C TextOrderOpenMoney
 * WHAT IT DOES: The order that opens the money's window. When that is open already the text's own is opened again.
 */
static void open_money(void)
{
    text.order = TEXT_OPEN_WINDOW;
    if (text.money_open)
        return;
    text.money_open = true;
    turn_to_money();
}

/*
 * @routine C0:0F59 TextOrderCloseMoney
 * WHAT IT DOES: The order that closes the money's window. When it is not open the text only goes on.
 * HOW: Original: that is the last step of closing the talk's window, which takes a piece out of its frame and its colours away.
 */
static void close_money(void)
{
    if (text.money_open) {
        text.order = TEXT_CLOSE_WINDOW;
        turn_to_money();
        return;
    }
    text.order = 0;
    g.text_pointer++;
    text.state.stopped = !text.talk_open;
}

/*
 * @routine C0:0F87 TextOrderPrintMoney
 * WHAT IT DOES: The order that writes the party's money in its window: a text of its own, printed as any other.
 */
static void print_money(void)
{
    turn_to_money();
    g.text_pointer = TextMakeMoney();
    WindowLoadPlace();
    TextStartPage();
    text.order = TEXT_LETTERS;
    text.state.clear_asked = false;
}

/* The text is over. When its window is closed too, nothing holds the screen any more but the money's window. */
static void end_of_text(void)
{
    text.print_step = PRINT_READ;
    g.text_status.runs = false;
    if (!text.state.stopped)
        return;
    text.state.stopped = false;
    g.text_status.answered = false;
    if (!text.money_open) {
        g.text_status.window_open = false;
        g.text_window_open = false;
        text.message_holds = false;
    }
}

static void run_order(void)
{
    switch (text.order) {
    case TEXT_OPEN_WINDOW:
        TextOrderOpenWindow();
        break;
    case TEXT_CLOSE_WINDOW:
        TextOrderCloseWindow();
        break;
    case TEXT_NEW_PAGE:
        TextPageTurn();
        break;
    case TEXT_CHOOSE:
        ChoiceRunStep();
        break;
    case TEXT_OPEN_MONEY:
        open_money();
        break;
    case TEXT_CLOSE_MONEY:
        close_money();
        break;
    case TEXT_PRINT_MONEY:
        print_money();
        break;
    default:                    /* 0x53 to 0x59, 0x5B and 0x5C: codes that stand at the beginning of a line */
        TextOrderLetters();
        break;
    }
}

bool TextCanTurnLanguage(void)
{
    if (g.text_mode == TEXT_IN_MENU || g.text_status.runs || text.order != 0 || text.money_open)
        return false;
    return !text.message_holds || !g.text_window_open;
}

void TextTurnLanguage(void) { text.opens_again = g.text_window_open; }

/* The window of the other language goes, and one of this language's size comes in its place, unless the text closes it now anyway. */
static void open_again(u8 next)
{
    enum { CLOSE_LAST_STEP = 4 };

    text.opens_again = false;
    if (WindowHasNoFrame())
        g.skin_backgrounds[g.window_skin] = text.pattern_kept;
    memset(g.window_map, 0, sizeof(g.window_map));
    TextAskScreenUpdate((TextStatus){ .update = true, .map_changed = true });
    text.order = next == TEXT_CLOSE_WINDOW ? next : TEXT_OPEN_WINDOW;
    text.close_step = next == TEXT_CLOSE_WINDOW ? CLOSE_LAST_STEP : 0;
    text.state.opens_unasked = next != TEXT_CLOSE_WINDOW && next != TEXT_OPEN_WINDOW;
}

/*
 * @routine C0:0165 TextScriptFrame
 * WHAT IT DOES: One frame's work: an order that takes several frames goes on, else the next byte of the text says what is done.
 * HOW: 0x50 to 0x5F are orders, 0x7D the staff roll, from 0x60 on letters begin, and below 0x50 the text ends. While new letters
 * wait to be shown nothing is done. In the flight every window is the messages'.
 */
static void run_script(void)
{
    enum { MODE_BITS = 7, FIRST_ORDER = 0x50, FIRST_LETTER = 0x60 };

    g.text_mode = g.map_screen_mode & MODE_BITS;
    if (g.text_mode == TEXT_OF_SPRITES)
        text.kind = WINDOW_MESSAGE;
    if (g.text_status.tiles)
        return;
    g.text_status.runs = true;
    if (text.order == 0) {
        u8 next = *g.text_pointer;

        if (next < FIRST_ORDER) {
            end_of_text();
            return;
        }
        text.order = next >= FIRST_LETTER && next != TEXT_STAFF_ROLL ? TEXT_LETTERS : next;
        if (text.opens_again)
            open_again(next);
    }
    if (text.order == TEXT_STAFF_ROLL)
        text.order = TextRollFrame() == WAITING ? TEXT_STAFF_ROLL : 0;
    else
        run_order();
}

/*
 * @routine C0:0113 TextMessageFrame
 */
void TextMessageFrame(bool in_fight)
{
    text.caller = in_fight ? CALLER_FIGHT : CALLER_RING;
    if (text.kind != WINDOW_MONEY) {
        text.kind = WINDOW_MESSAGE;
        text.message_holds = true;
    }
    run_script();
    text.caller = CALLER_RING;
}

/*
 * @routine C0:0FE1 TextRestartAsTalk
 * WHAT IT DOES: Drops the message that is on the screen, so that a talk can begin.
 */
static void restart_as_talk(void)
{
    text.kind = WINDOW_TALK;
    TextClearAll();
}

/*
 * @routine C0:012C TextTalkFrame
 * HOW: A message is dropped when it is being closed or its window is open. Then the talk's window is taken, unless the money's
 * has the turn.
 */
void TextTalkFrame(void)
{
    if (text.kind != WINDOW_MONEY) {
        text.caller = CALLER_TALK;
        if (text.message_holds) {
            text.message_holds = false;
            if (text.order == TEXT_CLOSE_WINDOW || g.text_window_open)
                restart_as_talk();
        }
        text.kind = WINDOW_TALK;
    }
    run_script();
    text.caller = CALLER_RING;
}

bool TextIsShownNow(void)
{
    return g.text_mode == TEXT_OF_SPRITES || text.money_open || text.kind != WINDOW_MESSAGE;
}

/*
 * @routine C0:0FFA TextAskScreenUpdate
 */
void TextAskScreenUpdate(TextStatus changed)
{
    if (changed.window_open)
        g.text_window_open = true;
    if (!TextIsShownNow())
        return;
    g.text_status.runs |= changed.runs;
    g.text_status.update |= changed.update;
    g.text_status.tiles |= changed.tiles;
    g.text_status.map_changed |= changed.map_changed;
    g.text_status.window_open |= changed.window_open;
}

/* The window's map from its first row on; the first row of the layer's own map lies above the picture. */
static void show_map(const u16 *cells)
{
    enum { COLUMNS = 32, FIRST_ROW = 1 };

    if (text.map_rows > 0)
        video_map(MAP_TEXT, 0, FIRST_ROW, COLUMNS, text.map_rows, cells);
}

/*
 * @routine C0:1BF7 TextSendAll
 * @routine C0:1C1A WindowSendMap
 * @routine C0:1C75 WindowClearMap
 * WHAT IT DOES: Shows the window's map, or an empty one in its place, and lets the text go on.
 * HOW: The letters' tiles are shown where they are made. A text of sprites has no map, and its wish to be shown stays.
 */
void TextFrameEnd(void)
{
    static const u16 empty[COUNT(g.window_map)];

    if (!g.text_status.update)
        return;
    if (g.text_mode == TEXT_OF_SPRITES) {
        g.text_status.tiles = false;
        g.text_status.map_changed = false;
        return;
    }
    if (text.map_empty) {
        if (!text.money_open)
            g.text_status.window_open = false;
        text.map_empty = false;
        show_map(empty);
    } else if (g.text_status.map_changed) {
        show_map(g.window_map);
    }
    g.text_status.tiles = false;
    g.text_status.map_changed = false;
    g.text_status.update = false;
}
