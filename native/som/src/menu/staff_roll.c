/* staff_roll.c: the staff roll: a text of its own kind that runs up the screen, called for by order $7D of a text. */
#include "menu/staff_roll.h"

#include "data/data.h"
#include "menu/text.h"
#include "sprite/effect_wanderers.h"
#include "system/state.h"
#include "video/video.h"

enum { MAP_COLUMNS = 32, MAP_ROWS = 32, MAP_CELLS = MAP_COLUMNS * MAP_ROWS };
enum { FIRST_LINE = 1, LINE_CELLS = 2 * MAP_COLUMNS, DOTS_A_LINE = 16 };

/* the orders in the roll's text; all below them are letters */
enum { ROLL_COLUMN = 0x7C, ROLL_COUNT_AFRESH, ROLL_TEXT_END, ROLL_LINE_END };

typedef enum RollStep {
    LOAD_DOTS,                          /* what the first order after the start of the text machine does */
    LOAD, CLEAR, READ_LINE, MOVE_LINE, MOVE_OUT, END
} RollStep;

static KEEP RollStep roll_step;
static KEEP const u8 *roll_text;        /* where its text goes on */
KEPT_LINK(roll_text);
static KEEP u16 roll_map[MAP_CELLS];
static KEEP int roll_line;              /* the cell where the present line begins, in the map's second column */
static KEEP u8 dots_moved;
static KEEP u8 frame_wait;              /* 1 in the frame between two moves */

void TextRollReset(void)
{
    roll_step = LOAD_DOTS;
}

static void send_map(void)
{
    video_map(MAP_TEXT, 0, 0, MAP_COLUMNS, MAP_ROWS, roll_map);
}

/*
 * @routine CC:0AA1 TextRollLoadDots
 * WHAT IT DOES: What the first order $7D after the text machine's start does: readies the wandering sprites and sends their
 * tiles, small ones of 4 colours.
 * HOW: Each tile of 16 colours has two of the small ones in its place and an empty tile behind it, and eight empty ones
 * follow. The text goes on two bytes further, and the next order $7D starts the staff roll.
 */
static void TextRollLoadDots(void)
{
    enum { FIRST_TILE = DOTS_FIRST_TILE, TILES = 8, ROW_BELOW = 16, TILE_BYTES = 32 };
    static const u8 empty[TILES][TILE_BYTES];
    u8 tiles[TILES][TILE_BYTES] = { 0 };

    EffectWanderersOpen();
    for (int i = 0; i < TILES / 2; i++) {
        for (int byte = 0; byte < TILE_BYTES; byte++)
            tiles[i * 2][byte] = data.dot_tiles[i * TILE_BYTES + byte];
    }
    video_tiles(TILES_SPRITES, FIRST_TILE, tiles, TILES);
    video_tiles(TILES_SPRITES, FIRST_TILE + ROW_BELOW, empty, TILES);
    g.text_pointer += 2;
    roll_step = LOAD;
}

/*
 * @routine CC:091D TextRollLoad
 * @routine CC:0B00 TextRollCopyText
 * WHAT IT DOES: First step of the staff roll: loads its letters and finds its text.
 * HOW: The text lies where the text machine is reading, up to the first $7E, behind which that goes on.
 */
static void TextRollLoad(void)
{
    enum { FIRST_TILE = 0x100, TILES = 64 };

    video_tiles(TILES_TEXT, FIRST_TILE, data_at(SET_STAFF_ROLL_LETTERS, 0), TILES);
    roll_line = FIRST_LINE;
    roll_text = g.text_pointer;
    while (*g.text_pointer != ROLL_TEXT_END)
        g.text_pointer++;
    g.text_pointer++;
    roll_step = CLEAR;
}

/*
 * @routine CC:095C TextRollClear
 * WHAT IT DOES: Second step of the staff roll: an empty screen, the scroll, and three colours, two white and a grey.
 */
static void TextRollClear(void)
{
    enum { SCROLL_FROM = 28, COLOURS = 3 };

    for (int cell = 0; cell < MAP_CELLS; cell++)
        roll_map[cell] = 0;
    send_map();
    g.text_scroll_x = 0;
    g.text_scroll_y = SCROLL_FROM;
    for (int i = 0; i < COLOURS; i++)
        g.screen_palettes[1 + i] = data_u16(&data.staff_roll_colors[i * 2]);
    roll_step = READ_LINE;
}

/*
 * @routine CC:0B4E TextRollEmptyLine
 * WHAT IT DOES: Empties the row of the map that the next line of the staff roll goes to.
 * HOW: A row's length from the second column on, so the first cell of the row below is cleared as well.
 */
static void TextRollEmptyLine(void)
{
    for (int i = 0; i < MAP_COLUMNS; i++)
        roll_map[roll_line + i] = 0;
}

/*
 * @routine CC:0B37 TextRollNextLine
 * WHAT IT DOES: Goes on to the next line of the staff roll's map, two rows on; behind the last comes the first again.
 */
static void TextRollNextLine(void)
{
    roll_line += LINE_CELLS;
    if (roll_line >= MAP_CELLS)
        roll_line = FIRST_LINE;
}

/*
 * @routine CC:09FA TextRollLetter
 * WHAT IT DOES: The map's word for a letter of the staff roll.
 * HOW: The text is in ASCII and has only capitals, the point and the space. Two tiles for each: first the empty one, then A
 * to Z and the point.
 */
static u16 TextRollLetter(u8 letter)
{
    enum { BEFORE_LETTER_A = 0x40, POINT = 27, IN_FRONT = 0x2100 };
    int number = letter == ' ' ? 0 : letter == '.' ? POINT : (u8)(letter - BEFORE_LETTER_A);

    return (u16)(IN_FRONT + number * 2);
}

/*
 * @routine CC:0997 TextRollReadLine
 * @routine CC:09CD TextRollColumn
 * @routine CC:09E2 TextRollCountAfresh
 * @routine CC:09E8 TextRollTextEnd
 * @routine CC:09F4 TextRollLineEnd
 * WHAT IT DOES: Writes the next line of the staff roll into the map.
 * HOW: $7C goes on at the column that follows, $7D counts the dots moved from 0 again, $7F ends the line, $7E the whole text:
 * then the roll only moves out from here. All others are letters.
 */
static void TextRollReadLine(void)
{
    int put_at = roll_line;

    TextRollEmptyLine();
    for (;;) {
        u8 code = *roll_text++;

        if (code == ROLL_COLUMN) {
            put_at = roll_line + *roll_text++;
        } else if (code == ROLL_COUNT_AFRESH) {
            dots_moved = 0;
        } else if (code == ROLL_TEXT_END) {
            dots_moved = 0;
            roll_step = MOVE_OUT;
            break;
        } else if (code == ROLL_LINE_END) {
            roll_step = MOVE_LINE;
            break;
        } else {
            roll_map[put_at++] = TextRollLetter(code);
        }
    }
    TextRollNextLine();
    send_map();
    frame_wait = 1;
}

/* Every second frame the text goes up by a dot. True in the frames that it does. */
static bool move_a_dot(void)
{
    frame_wait ^= 1;
    if (frame_wait != 0)
        return false;
    g.text_scroll_y = (u8)(g.text_scroll_y + 1);
    dots_moved++;
    return true;
}

/*
 * @routine CC:0A2B TextRollMoveLine
 * WHAT IT DOES: Moves the staff roll up until there is room for the next line.
 */
static void TextRollMoveLine(void)
{
    if (move_a_dot() && dots_moved % DOTS_A_LINE == 0)
        roll_step = READ_LINE;
}

/*
 * @routine CC:0A4D TextRollMoveOut
 * WHAT IT DOES: Moves the last lines of the staff roll up and out of the screen.
 * HOW: Every 16 dots the next line of the map is emptied. After 256 dots, when the count is back at 0, the roll goes on to
 * its end.
 */
static void TextRollMoveOut(void)
{
    if (!move_a_dot())
        return;
    if (dots_moved % DOTS_A_LINE == 0) {
        TextRollEmptyLine();
        TextRollNextLine();
        send_map();
    }
    if (dots_moved == 0)
        roll_step = END;
}

/*
 * @routine CC:0A85 TextRollEnd
 * WHAT IT DOES: Last step of the staff roll: gives the turn back to the text it was called from. The next roll would begin
 * at its first step.
 */
static void TextRollEnd(void)
{
    g.text_scroll_y = 0;
    roll_step = LOAD;
}

/*
 * @routine CC:0900 TextRollFrame
 * WHAT IT DOES: Does one frame's work of the staff roll.
 */
Progress TextRollFrame(void)
{
    switch (roll_step) {
    case LOAD_DOTS:
        TextRollLoadDots();
        return DONE;
    case LOAD:
        TextRollLoad();
        return WAITING;
    case CLEAR:
        TextRollClear();
        return WAITING;
    case READ_LINE:
        TextRollReadLine();
        return WAITING;
    case MOVE_LINE:
        TextRollMoveLine();
        return WAITING;
    case MOVE_OUT:
        TextRollMoveOut();
        return WAITING;
    case END:
        TextRollEnd();
        return DONE;
    }
    return DONE;
}
