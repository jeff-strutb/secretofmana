/* text_print.c: printing the letters of a text: the steps of a line, a frame each, and how a page begins and ends. */
#include "menu/text_inside.h"
#include "menu/window.h"

/*
 * @routine C0:197C TextStartLine
 */
void TextStartLine(void)
{
    text.line_shown = 0;
    text.reading_column = 0;
}

/*
 * @routine C0:193F TextStartPage
 * WHAT IT DOES: The text goes on in the first line of an empty window.
 */
void TextStartPage(void)
{
    text.next_tile = TILE_LETTERS;
    g.text_free_tile = text.kind == WINDOW_MONEY ? TILE_MONEY_LETTERS : TILE_LETTERS;
    text.column = text.left_column;
    text.row = text.top_row;
    text.line = 0;
    text.print_step = PRINT_READ;
    TextStartLine();
}

/*
 * @routine C0:11AA TextAskWindowSend
 */
void TextAskWindowSend(void)
{
    g.text_status.tiles = true;
    g.text_status.update = true;
    g.text_status.window_open = true;
    g.text_status.map_changed = true;
}

/*
 * @routine C0:1150 TextStepLoadLetters
 * WHAT IT DOES: Draws the letters of the line. An empty line is over at once.
 */
static void draw_step(void)
{
    if (text.count == 0) {
        TextNextLine();
        text.print_step = PRINT_LINE_SHOWN;
        return;
    }
    TextDrawLine();
    text.print_step++;
}

/* A frame in which the original drew. In the Japanese one, while it lays the letters side by side for a message of the fight, the
   window that was shown before goes from the screen, unless the money's is open. */
static void draws_on_step(void)
{
    if (text.print_step >= PRINT_JOINS && text.caller == CALLER_FIGHT && !text.money_open) {
        text.map_empty = true;
        g.text_status.update = true;
        g.text_status.window_open = false;
    }
    text.print_step++;
    if (text.print_step == PRINT_JOINS && !japanese)
        text.print_step = PRINT_FILL;
}

/* The background comes behind the line. A message's window gets its colours only now, and counts as open. */
static void fill_step(void)
{
    TextFillBackground(&text.drawn, &text.drawn);
    text.print_step++;
    if (text.kind == WINDOW_MESSAGE) {
        WindowLoadColours();
        g.text_status.window_open = true;
    }
}

/*
 * @routine C0:1175 TextStepShow
 * @routine C0:118B TextStepShowMore
 * WHAT IT DOES: Shows the letters: in the flight a quarter of the line as sprites, in a talk the next letter, else the whole line,
 * upon which the page is over.
 */
static void show_step(void)
{
    if (g.text_mode == TEXT_OF_SPRITES) {
        TextSpritesNextBlock();
        return;
    }
    if (text.kind == WINDOW_TALK) {
        if (TextShowNextLetter())
            text.print_step = PRINT_LINE_SHOWN;
    } else {
        TextShowWholeLine();
        text.print_step = PRINT_PAGE_DONE;
    }
    TextAskWindowSend();
}

/*
 * @routine C0:126F TextNextStep
 * WHAT IT DOES: Decides, when a line is shown, whether another one follows or the page is over.
 * HOW: The text stops where answers are complete, and behind the last line of the window. A text of sprites has one line a page.
 */
static void line_shown_step(void)
{
    text.print_step = PRINT_READ;
    text.closing = false;
    text.reading_column = 0;
    if (text.state.stopped) {
        text.print_step = PRINT_PAGE_DONE;
        return;
    }
    if (text.state.line_full) {
        text.state.line_full = false;
        if (text.line == text.rows / 2 - 1) {
            text.print_step = PRINT_PAGE_DONE;
            return;
        }
        text.line++;
    }
    text.order = 0;
    if (g.text_mode == TEXT_OF_SPRITES) {
        text.print_step = PRINT_PAGE_DONE;
        text.order = TEXT_LETTERS;
    }
}

/*
 * @routine C0:12BE TextPageDone
 * WHAT IT DOES: Ends a page: the player chooses when there are answers, else the script goes on. The next letters begin a new page.
 */
static void page_done_step(void)
{
    text.clear_step = 0;
    text.close_step = 0;
    text.state.no_order_there = true;
    text.state.clear_asked = true;
    if (text.state.stopped) {
        text.state.clear_asked = false;
        text.state.stopped = false;
        text.order = TEXT_CHOOSE;
        text.choice_step = 0;
    } else {
        text.order = 0;
        TextGoBackToPlace();
    }
    if (g.text_mode == TEXT_OF_SPRITES)
        TextSpritesReport();
    text.print_step = PRINT_READ;
}

/*
 * @routine C0:111A TextOrderLetters
 * @routine C0:113F TextStepReadLine
 * @routine C0:1157 TextStepLoadMarks
 * @routine C0:115E TextStepFourth
 * @routine C0:1165 TextStepFifth
 * WHAT IT DOES: Prints the text, one step a frame. In a full window the page is turned first.
 */
void TextOrderLetters(void)
{
    if (text.state.clear_asked) {
        text.state.clear_asked = false;
        text.order = TEXT_NEW_PAGE;
        return;
    }
    switch (text.print_step) {
    case PRINT_READ:
        TextReadLine();
        text.print_step++;
        break;
    case PRINT_DRAW:
        draw_step();
        break;
    case PRINT_FILL:
        fill_step();
        break;
    case PRINT_SHOW:
        show_step();
        break;
    case PRINT_LINE_SHOWN:
        line_shown_step();
        break;
    case PRINT_PAGE_DONE:
        page_done_step();
        break;
    default:
        draws_on_step();
        break;
    }
}
