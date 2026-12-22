/* The staff roll: a text of its own kind that runs up the screen, called for by byte $7D of a text. */
#include "som.h"

/* What the roll is doing ($7E:A161). Every value is the number of its routine in the table. */
enum { ORDER_ROLL = 0x7D };                     /* $7E:A170 while the roll has the turn */
/* The roll's text: a byte of this or above is an order, all others are letters. */
enum { FIRST_ORDER = 0x7C, NOT_AN_ORDER = 4, TEXT_END = 0x7E };
/* The map of the text layer: 32 entries of 2 bytes a row, 32 rows; a line of text takes two rows. */
enum { MAP_BYTES = 0x0800, LINE_BYTES = 0x80, ROW_BYTES = 0x40, FIRST_LINE = 2 };
enum { DOTS_A_LINE = 16 };
/* What the next vertical blank is asked for in $7E:1D04. */
enum { SEND_TILES_AND_MAP = 0x07, SEND_MAP = 0x44, SEND_DOTS = 0x04 };

/*
 * @routine CC:0900 TextRollFrame
 * WHAT IT DOES: Does one frame's work of the staff roll.
 * HOW: Keeps the order $7D standing in $7E:A170, so that the text engine comes back here every frame, and
 * goes to the routine of the step the roll is at. The steps: 0 load, 1 empty the screen, 2 read a line,
 * 3 move up by a line, 4 move the last lines out, 5 end; 6 only loads the tiles of the dots, and is the
 * step the text engine starts out with.
 * WAITS: no.
 * Entry: Y, which some steps hand back. Exit: A (its high byte) and Y as the step leaves them.
 */
struct r_a16_y8 TextRollFrame(u8 kept)
{
    wr8(text_command, ORDER_ROLL);
    wr8(window_requests, 1);
    u8 index = (u8)(rd8(staff_roll_step) << 1);
    return TextRollStepTable(index, index, kept);
}

/*
 * @routine CC:091D TextRollLoad
 * WHAT IT DOES: First step of the staff roll: loads its letters and its text.
 * HOW: The letters are packed at C7:C1C0; they are unpacked to $7E:9400 and asked to be sent, $400 bytes,
 * to $4800 in the video memory. The whole map is to be sent from now on. The first line starts at the
 * second column of the map.
 * WAITS: no.
 * Entry: nothing. Exit: the place behind the text copied; Y its low byte.
 */
struct r_a16_y8 TextRollLoad(void)
{
    enum { LETTERS_BANK = 0xC7, LETTERS = 0xC1C0, LETTERS_VRAM = 0x4800, LETTERS_BYTES = 0x0400 };

    SpriteDoorBlockCopy(W(0x7E, LETTERS_BANK), LETTERS, PTR(window_tile_buffer));
    wr16(window_tiles_vram, LETTERS_VRAM);
    wr16(window_tiles_bytes, LETTERS_BYTES);
    wr16(window_map_bytes, MAP_BYTES);
    set8(text_status, SEND_TILES_AND_MAP);
    wr16(staff_roll_line, FIRST_LINE);
    struct r_a16_y8 copied = TextRollCopyText();
    inc8(staff_roll_step);
    return copied;
}

/*
 * @routine CC:095C TextRollClear
 * WHAT IT DOES: Second step of the staff roll: an empty screen, the scroll and the colors.
 * HOW: Clears the map from its last byte to its first and has it sent. The layer starts 28 lines down.
 * Three colors, two white and a grey, go into the copy of the palette.
 * WAITS: no.
 * Entry: nothing. Exit: A's high byte is the last byte of the colors; Y their length.
 */
struct r_a16_y8 TextRollClear(void)
{
    enum { COLOR_BYTES = 6, SCROLL_FROM = 0x1C };
    u8 part = 0;

    for (u16 left = MAP_BYTES; left != 0; left--) {
        wr8(menu_tilemap + 1023 + left, 0);
    }
    set8(text_status, SEND_MAP);
    wr16(text_layer_x, 0);
    wr16(text_layer_y, SCROLL_FROM);
    for (u16 i = 0; i < COLOR_BYTES; i++) {
        part = rd8(staff_roll_colors + i);
        wr8(staff_roll_palette + i, part);
    }
    inc8(staff_roll_step);
    return (struct r_a16_y8){ W(part, 0), COLOR_BYTES };
}

/*
 * @routine CC:0997 TextRollReadLine
 * WHAT IT DOES: Writes the next line of the staff roll into the map.
 * HOW: Empties the line, then takes byte after byte: $7C to $7F are orders with a routine each, all others
 * are letters. The routine tells whether the line is over. Then the map is sent and the roll goes on to
 * the next step; the order that ends the whole text has already gone on by one more.
 * WAITS: no.
 * Entry: nothing. Exit: A (its high byte) as the last order leaves it; the low byte of the place in the
 * text.
 */
struct r_a16_y8 TextRollReadLine(void)
{
    struct r_a16_y16_c done;

    TextRollEmptyLine();
    wr16(staff_roll_put_at, rd16(staff_roll_line));
    u16 at = rd16(menu_scratch);
    do {
        u8 code = rd8(menu_tilemap + at);
        u8 order = code >= FIRST_ORDER ? (u8)(code - FIRST_ORDER) : NOT_AN_ORDER;
        u8 index = (u8)(order << 1);
        done = TextRollOrderTable(index, index, at);
        at = done.y;
    } while (!done.c);
    wr16(menu_scratch, at);
    wr8(menu_blank_count, 3);
    set8(text_status, SEND_MAP);
    inc8(staff_roll_step);
    return (struct r_a16_y8){ done.a, LO(at) };
}

/*
 * @routine CC:09CD TextRollColumn
 * WHAT IT DOES: Order $7C of the staff roll: goes on writing at a given column.
 * HOW: The byte behind the order, times two, counts from the start of the line.
 * WAITS: no.
 * Entry: the order's place in the text. Exit: A (its high byte) the place in the map, the place behind the
 * order, and no carry: the line goes on.
 */
struct r_a16_y16_c TextRollColumn(u16 at)
{
    struct r_a16_y16_c out;
    u16 column = rd16(menu_tilemap + (u16)(at + 1)) & 0x00FF;

    out.c = false;
    out.a = add16((u16)(column << 1), rd16(staff_roll_line), &out.c);
    wr16(staff_roll_put_at, out.a);
    out.y = (u16)(at + 2);
    return out;
}

/*
 * @routine CC:09E2 TextRollCountAfresh
 * WHAT IT DOES: Order $7D of the staff roll: sets the count of dots moved back to 0.
 * HOW: One byte.
 * WAITS: no.
 * Entry: the order's place in the text. Exit: the place behind it, and no carry: the line goes on.
 */
struct r_y16_c TextRollCountAfresh(u16 at)
{
    wr8(menu_count_inner, 0);
    return (struct r_y16_c){ (u16)(at + 1), false };
}

/*
 * @routine CC:09E8 TextRollTextEnd
 * WHAT IT DOES: Order $7E of the staff roll: the last line is over.
 * HOW: Goes on by one step more than a line's end does, so that the roll only moves out from here, and
 * counts the dots moved from 0.
 * WAITS: no.
 * Entry: the order's place in the text. Exit: A (its high byte) the next line's place in the map, the place
 * behind the order, and carry: the line is over.
 */
struct r_a16_y16_c TextRollTextEnd(u16 at)
{
    inc8(staff_roll_step);
    wr8(menu_count_inner, 0);
    u16 line = TextRollNextLine();
    return (struct r_a16_y16_c){ line, (u16)(at + 1), true };
}

/*
 * @routine CC:09F4 TextRollLineEnd
 * WHAT IT DOES: Order $7F of the staff roll: the line is over.
 * HOW: Goes on to the next line of the map.
 * WAITS: no.
 * Entry: the order's place in the text. Exit: A (its high byte) the next line's place in the map, the place
 * behind the order, and carry: the line is over.
 */
struct r_a16_y16_c TextRollLineEnd(u16 at)
{
    u16 line = TextRollNextLine();
    return (struct r_a16_y16_c){ line, (u16)(at + 1), true };
}

/*
 * @routine CC:09FA TextRollLetter
 * WHAT IT DOES: Writes one letter of the staff roll into the map.
 * HOW: The text is in ASCII and has only capitals, the point and the space. The tiles count from $0100 on,
 * two for each letter: first the empty one, then A to Z and the point. The entry has the bit that puts it in
 * front.
 * WAITS: no.
 * Entry: the letter's place in the text. Exit: A (its high byte) the next place in the map, the place behind
 * the letter, and no carry: the line goes on.
 */
struct r_a16_y16_c TextRollLetter(u16 at)
{
    enum { TILE_POINT = 0x1B, BEFORE_LETTER_A = 0x40, IN_FRONT = 0x2100 };
    u16 to = rd16(staff_roll_put_at);
    u8 letter = rd8(menu_tilemap + at);
    u8 tile;

    if (letter == ' ') {
        tile = 0;
    } else if (letter == '.') {
        tile = TILE_POINT;
    } else {
        tile = (u8)(letter - BEFORE_LETTER_A);
    }
    wr16(window_tile_buffer + to, (u16)(tile * 2 + IN_FRONT));
    to = (u16)(to + 2);
    wr16(staff_roll_put_at, to);
    return (struct r_a16_y16_c){ to, (u16)(at + 1), false };
}

/* Every second frame the text goes up by a dot. True in the frames that it does. */
static bool move_a_dot(void)
{
    u8 rest = (u8)((rd8(menu_blank_count) - 1) & 1);

    wr8(menu_blank_count, rest);
    if (rest != 0) {
        return false;
    }
    inc8(text_layer_y);
    inc8(menu_count_inner);
    return true;
}

/*
 * @routine CC:0A2B TextRollMoveLine
 * WHAT IT DOES: Moves the staff roll up until there is room for the next line.
 * HOW: A dot every second frame; after 16 dots the step before this one, which reads a line, has the turn
 * again.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void TextRollMoveLine(void)
{
    if (move_a_dot() && rd8(menu_count_inner) % DOTS_A_LINE == 0) {
        dec8(staff_roll_step);
    }
    TextRollReturn();
}

/*
 * @routine CC:0A4C TextRollReturn
 * WHAT IT DOES: Nothing; the end the two moving steps share.
 * HOW: A return.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void TextRollReturn(void)
{
}

/*
 * @routine CC:0A4D TextRollMoveOut
 * WHAT IT DOES: Moves the last lines of the staff roll up and out of the screen.
 * HOW: A dot every second frame. Every 16 dots the next line of the map is emptied and sent. After 256 dots,
 * when the count is back at 0, the roll goes on to its end.
 * WAITS: no.
 * Entry: A (its high byte). Exit: the same, or the next line's place in the map if one was emptied.
 */
u16 TextRollMoveOut(u16 kept)
{
    if (!move_a_dot()) {
        return kept;
    }
    u8 moved = rd8(menu_count_inner);
    if (moved % DOTS_A_LINE == 0) {
        TextRollEmptyLine();
        kept = TextRollNextLine();
        set8(text_status, SEND_MAP);
    }
    if (moved != 0) {
        TextRollReturn();
        return kept;
    }
    inc8(staff_roll_step);
    return kept;
}

/*
 * @routine CC:0A85 TextRollEnd
 * WHAT IT DOES: Last step of the staff roll: gives the turn back to the text it was called from.
 * HOW: No order stands any more, the next roll would begin at its first step, the layer's scroll goes back to
 * 0, and as much of the map is sent as the windows need.
 * WAITS: no.
 * Entry: nothing. Exit: A (its high byte), the bytes of the map.
 */
u16 TextRollEnd(void)
{
    enum { WINDOW_MAP_BYTES = 0x0536 };

    wr8(text_command, 0);
    wr8(staff_roll_step, 0);
    wr8(window_requests, 0);
    wr8(text_layer_y, 0);
    wr16(window_map_bytes, WINDOW_MAP_BYTES);
    return WINDOW_MAP_BYTES;
}

/*
 * @routine CC:0AA1 TextRollLoadDots
 * WHAT IT DOES: What the first order $7D after the text engine's start does: readies an effect and loads
 * eight small tiles.
 * HOW: Calls the routine that sets up the effect kept at $7E:8436. The tiles at DC:FF80 are of two planes;
 * they go to $7E:9400 two at a time with 32 empty bytes behind each pair, and one more zero follows, from
 * which the sending fills the block after them. The text goes on two bytes further, and the next order $7D
 * starts the staff roll.
 * WAITS: no.
 * Entry: nothing. Exit: A (its high byte), where the text goes on; Y 0.
 */
struct r_a16_y8 TextRollLoadDots(void)
{
    enum { PAIRS = 4, PAIR_BYTES = 32 };
    u16 from = 0, to = 0;

    EffectDoorSetUp();
    wr8(staff_roll_step, 0);
    wr8(menu_count_rows, PAIRS);
    do {
        for (u8 left = PAIR_BYTES; left != 0; left--) {
            wr8(window_tile_buffer + to, rd8(dot_tiles + from));
            from++;
            to++;
        }
        for (u8 left = PAIR_BYTES; left != 0; left--) {
            wr8(window_tile_buffer + to, 0);
            to++;
        }
    } while (dec8(menu_count_rows) != 0);
    wr8(window_tile_buffer + to, 0);
    wr8(window_requests, 5);
    set8(text_status, SEND_DOTS);
    u16 text = (u16)(rd16(text_pointer) + 2);
    wr16(text_pointer, text);
    wr8(text_command, 0);
    wr8(window_requests, 4);
    return (struct r_a16_y8){ text, LO(to) };
}

/*
 * @routine CC:0B00 TextRollCopyText
 * WHAT IT DOES: Copies the text of the staff roll into work RAM.
 * HOW: From where the text engine is reading to the first $7E, which is copied too; a 0 is put behind it.
 * The text engine goes on behind the $7E.
 * WAITS: no.
 * Entry: nothing. Exit: where the text engine goes on; Y its low byte.
 */
struct r_a16_y8 TextRollCopyText(void)
{
    u16 to = 0;
    u8 code;

    wr16(menu_scratch, 0);
    u16 text = rd16(text_pointer);
    u8 bank = rd8(text_bank);
    do {
        code = rd8(AT(bank, 0) + text);
        wr8(menu_tilemap + to, code);
        to++;
        text++;
    } while (code != TEXT_END);
    wr8(menu_tilemap + to, 0);
    wr16(text_pointer, text);
    return (struct r_a16_y8){ text, LO(text) };
}

/*
 * @routine CC:0B37 TextRollNextLine
 * WHAT IT DOES: Goes on to the next line of the staff roll's map.
 * HOW: Two rows on; behind the last line comes the first again.
 * WAITS: no.
 * Entry: nothing. Exit: the line's place in the map.
 */
u16 TextRollNextLine(void)
{
    u16 line = (u16)(rd16(staff_roll_line) + LINE_BYTES);

    if (line >= MAP_BYTES) {
        line = FIRST_LINE;
    }
    wr16(staff_roll_line, line);
    return line;
}

/*
 * @routine CC:0B4E TextRollEmptyLine
 * WHAT IT DOES: Empties the row of the map that the next line of the staff roll goes to.
 * HOW: 64 bytes from the line's place on, which is the second column; so the first entry of the row below is
 * cleared as well.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void TextRollEmptyLine(void)
{
    u16 line = rd16(staff_roll_line);

    for (u8 left = ROW_BYTES; left != 0; left--) {
        wr8(window_tile_buffer + line, 0);
        line++;
    }
}
