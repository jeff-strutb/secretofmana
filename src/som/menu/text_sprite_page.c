/* Text without a window, made of sprites, and the steps by which any page of text goes on. */
#include "som.h"

enum {
    MODE_SPRITES = 7,
    STATE_LINE_FULL = 0x01, STATE_STOP = 0x80,
    COMMAND_READ = 0x53, COMMAND_CHOOSE = 0x5A,
    STEP_PAGE_FULL = VER(0x09, 0x0D)
};

/*
 * @routine C0:11B6 TextSpritesNextBlock
 * WHAT IT DOES: Makes the next block of a line of sprite text ready for the video RAM.
 * HOW: Clears the flag its owner waits on, copies the block, and asks for it to be
 * sent at the next blank.
 * WAITS: no.
 * Entry: nothing. Exit: the high byte of A, and Y.
 */
struct r_a16_y8 TextSpritesNextBlock(void)
{
    u16 done_flag = rd16(text_owner_flag);
    wr8(at_pointer + done_flag, 0);
    u8 y = TextSpritesCutBlock();
    u16 a = TextAskScreenUpdate(0x57);
    TextStepDone();
    return (struct r_a16_y8){ a, y };
}

/*
 * @routine C0:11CA TextStepDone
 * WHAT IT DOES: Nothing: the common end of the steps that show text.
 * HOW: Returns.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void TextStepDone(void)
{
}

/*
 * @routine C0:11CB TextSpritesCutBlock
 * WHAT IT DOES: Copies one of the four blocks of a line of sprite text to where it is
 * sent from, and says where it goes.
 * HOW: The upper tiles, then the lower ones. The outer blocks are 6 tiles wide, the
 * two between them 8. After the fourth the window's program goes two steps on.
 * WAITS: no.
 * Entry: nothing. Exit: Y.
 */
u8 TextSpritesCutBlock(void)
{
    u8 block = rd8(text_line_shown);
    u8 width = block == 0 || block == 3 ? 6 : 8;

    wr8(menu_count_rows, width);
    struct r_x16_y8 r = TextSpritesCopyTiles(0x9400, rd16(text_dots_from));
    u16 lower = (u16)(rd16(text_dots_from) + 0x10);
    wr8(menu_count_rows, width);
    r = TextSpritesCopyTiles(r.x, lower);
    TextSpritesReadOn();
    u16 index = (u16)((rd16(text_line_shown) & 0xFF) * 2);
    wr16(window_tiles_vram, rd16(text_sprite_vram + index));
    wr16(window_tiles_bytes, rd16(text_sprite_bytes + index));
    wr16(text_vram_row_step, 0x0100);
    inc8(text_line_shown);
    if (rd8(text_line_shown) == 4) {
        wr8(text_line_shown, 0);
        inc8(text_step);
        inc8(text_step);
    }
    return r.y;
}

/*
 * @routine C0:1235 TextSpritesCopyTiles
 * WHAT IT DOES: Copies every second tile of the drawn line and makes sprite tiles of them.
 * HOW: The text has two planes, a sprite four: 16 bytes are copied and 16 cleared
 * behind them. menu_count_rows has the number of tiles and is counted down.
 * WAITS: no.
 * Entry: X where to, Y where from. Exit: X behind the last tile, and Y.
 */
struct r_x16_y8 TextSpritesCopyTiles(u16 x, u16 y)
{
    do {
        for (u8 i = 0; i < 0x10; i++) {
            wr8(at_pointer + x, rd8(at_pointer + y));
            x++;
            y++;
        }
        x = TextClearTile(x);
        y += 0x10;
    } while (dec8(menu_count_rows) != 0);
    return (struct r_x16_y8){ x, (u8)y };
}

/*
 * @routine C0:1257 TextSpritesReadOn
 * WHAT IT DOES: Moves the reading place in the drawn line behind the block just copied.
 * HOW: A block's size in the line, two tiles of two planes a column, is the same
 * number as its bytes for one row of sprite tiles.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void TextSpritesReadOn(void)
{
    u16 index = (u16)((rd16(text_line_shown) & 0xFF) * 2);
    u16 size = rd16(text_sprite_bytes + index);
    wr16(text_dots_from, (u16)(size + rd16(text_dots_from)));
}

/*
 * @routine C0:126F TextNextStep
 * WHAT IT DOES: Decides, when a line is shown, whether another one follows or the page is over.
 * HOW: A stopped text goes to the page's end. A full line counts up the lines, and the
 * last line of the window goes to the end too. Else the program starts again
 * with the next line. Sprite text has one line a page: it goes to the end and
 * then reads on.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void TextNextStep(void)
{
    wr8(text_step, 0);
    wr8(window_work_byte, 0);
    wr16(text_dots_from, 0x9000);
    u8 state = rd8(text_state);
    if (state & STATE_STOP) {
        wr8(text_step, STEP_PAGE_FULL);
        return;
    }
    if (state & STATE_LINE_FULL) {
        clear8(text_state, STATE_LINE_FULL);
        u8 last_line = (u8)((rd8(window_rows) >> 1) - 1);
        if (last_line == rd8(text_line)) {
            wr8(text_line, last_line);
            wr8(text_step, STEP_PAGE_FULL);
            return;
        }
        inc8(text_line);
    }
    wr8(text_command, 0);
    if (rd8(text_mode) == MODE_SPRITES) {
        wr8(text_step, STEP_PAGE_FULL);
        wr8(text_command, COMMAND_READ);
    }
}

/*
 * @routine C0:12BE TextPageDone
 * WHAT IT DOES: Ends a page of text.
 * HOW: Where the text stopped for choices, the next thing done is the choosing; else
 * the window's program reads its next command from the text. Sprite text tells
 * its owner that it is there.
 * WAITS: no.
 * Entry: A and Y are handed on. Exit: the high byte of A, and Y.
 */
struct r_a16_y8 TextPageDone(u16 a, u8 y)
{
    struct r_a16_y8 r = { a, y };

    wr8(window_clear_step, 0);
    wr8(window_close_step, 0);
    set8(text_state, 0x50);
    if (rd8(text_state) & STATE_STOP) {
        clear8(text_state, 0xC0);
        wr8(text_command, COMMAND_CHOOSE);
        wr8(choice_step, 0);
    } else {
        wr8(text_command, 0);
        r = TextGoBackToPlace(W(HI(a), 0), y);
    }
    if (rd8(text_mode) == MODE_SPRITES) {
        r = TextSpritesReport(r.y);
    }
    wr8(text_step, 0);
    return r;
}

/*
 * @routine C0:12FF TextPageTurn
 * WHAT IT DOES: Runs the next step of clearing the page for new text.
 * HOW: Windows and sprite text have a table of steps each; sprite text notes in
 * window_clears_inside that this is why its steps run.
 * WAITS: no.
 * Entry: Y is handed on. Exit: the high byte of A, and Y.
 */
struct r_a16_y8 TextPageTurn(u16 y)
{
    if (rd8(text_mode) == MODE_SPRITES) {
        wr8(window_clears_inside, 1);
        u8 step = (u8)(rd8(window_open_step) << 1);
        return TextPageTurnFlightStepTable(step, step, (u8)y);
    }
    u8 step = (u8)(rd8(window_clear_step) << 1);
    return TextPageTurnStepTable(step, step, y);
}

/*
 * @routine C0:1322 TextSpritesReport
 * WHAT IT DOES: Shows the finished sprite text, or tells its owner that it is ready.
 * HOW: With text_caller set only the owner's flag is set; else the sprites are placed.
 * WAITS: no.
 * Entry: Y is handed on. Exit: the high byte of A, and Y.
 */
struct r_a16_y8 TextSpritesReport(u8 y)
{
    if (rd8(text_caller) == 0) {
        return TextSpritesPlace(y);
    }
    u16 done_flag = rd16(text_owner_flag);
    wr8(at_pointer + done_flag, 1);
    return (struct r_a16_y8){ W(HI(done_flag), 1), y };
}

/*
 * @routine C0:133C TextSpritesPlace
 * WHAT IT DOES: Places the eight sprites a line of sprite text is made of.
 * HOW: Only while the owner's flag is clear. The sprites' four bytes come from the list
 * at text_owner_sprites, from the byte behind its first on, and go to sprites 10 down to
 * 3 with 152 dots taken off the place across. All eight are made large.
 * WAITS: no.
 * Entry: Y is handed on. Exit: the high byte of A, and Y.
 */
struct r_a16_y8 TextSpritesPlace(u8 y)
{
    enum { SPRITES = 8, LAST_SPRITE = 10 * 4, MOVED_LEFT = 0x98 };

    u16 done_flag = rd16(text_owner_flag);
    u16 done = rd16(at_pointer + done_flag) & 0xFF;
    if (done != 0) {
        return (struct r_a16_y8){ done, y };
    }
    u16 from = rd16(text_owner_sprites);
    u8 look = 0;
    for (u8 i = 0; i < SPRITES; i++) {
        u16 to = (u16)(LAST_SPRITE - i * 4);
        u8 across = rd8(at_pointer + 1 + from);
        wr8(sprite_table + to, (u8)(across - MOVED_LEFT));
        wr8(sprite_table + 1 + to, rd8(at_pointer + 2 + from));
        wr8(sprite_table + 2 + to, rd8(at_pointer + 3 + from));
        look = rd8(at_pointer + 4 + from);
        wr8(sprite_table + 3 + to, look);
        from += 4;
    }
    set8(sprite_high_table, 0x80);
    wr8(sprite_high_table + 1, 0xAA);
    set8(sprite_high_table + 2, 0x2A);
    return (struct r_a16_y8){ W(look, 0), (u8)from };
}

/*
 * @routine C0:193F TextStartPage
 * WHAT IT DOES: Starts a page: the text goes on in the first line of an empty window.
 * HOW: Chooses where the tiles go in the video RAM and the first tile's number by the
 * kind of text and of window, then sets row and column to the window's first.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void TextStartPage(void)
{
    u16 to = 0x4910;
    if (rd8(text_mode) == MODE_SPRITES) {
        to = rd8(window_kind) == 1 ? 0x65A0 : 0x6590;
    }
    wr16(text_vram_next, to);
    u16 first_tile = 0x0122;
    if (rd8(window_kind) == 2) {
        first_tile = 0x01E0;
    }
    wr16(text_free_tile, first_tile);
    wr8(text_column, rd8(text_left_column));
    wr8(text_row, rd8(text_top_row));
    wr8(text_line, 0);
    wr8(text_step, 0);
    TextStartLine();
}

/*
 * @routine C0:197C TextStartLine
 * WHAT IT DOES: Starts a line: no character of it is shown yet.
 * HOW: Sets the reading place to the front of the drawn line, the columns left to the
 * window's width, and two counters to their start values.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void TextStartLine(void)
{
    wr8(text_line_shown, 0);
    wr8(window_strip_turn, 0);
    wr16(text_dots_from, 0x9000);
    wr8(text_columns_left, rd8(window_columns));
    wr8(skill_icon_sprite, 0x68);
    wr8(cursor_blink_wait, 0x48);
}
