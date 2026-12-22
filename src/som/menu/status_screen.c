/* The status screen: its set-up, its tile map, the Mana Seeds, and the numbers with their gauges. */
#include "som.h"

enum {
    HELP_STATUS = 8,
    GAUGES = 10, STATS = 5,
    TEN_SIXTEENTHS = 5,                 /* the number whose gauge is a product */
    NEXT_ROW = 0x40, TWO_ROWS = 0x80
};

/*
 * @routine C7:633C MenuSetupStatus
 * WHAT IT DOES: Sets up the status screen.
 * HOW: Sends the gauges' tiles, draws the screen, loads the figures, lays the text's tiles into the map,
 * then writes the numbers and the lines. Last come the sprites: the character and the Mana Seeds.
 * WAITS: in the sending of the tiles.
 * Entry: nothing. Exit: Y as the sprites' routines leave it.
 */
u16 MenuSetupStatus(void)
{
    wr8(help_text, HELP_STATUS);
    StatusMakeGaugeTiles();
    MenuDrawScreenFar();
    MenuLoadSpriteGraphics();
    StatusLayText();
    StatusDrawNumbers();
    StatusDrawLines();
    (void)MenuSpritesHideAllFar();
    u16 left = StatusShowFigure();
    left = StatusShowSeeds(left);
    MenuSendSpritesFar();
    MenuFinishOpenFar();
    return left;
}

/*
 * @routine C7:6367 StatusShowSeeds
 * WHAT IT DOES: Shows the Mana Seeds as sprites, twelve dots apart.
 * HOW: Only for a character without ailments, whose names would be in the way. State 1 and state 2 of a
 * seed have different tiles; any other shows nothing.
 * WAITS: no.
 * Entry: Y, handed through. Exit: Y: 8, or as it came.
 */
u16 StatusShowSeeds(u16 y)
{
    enum { SEEDS = 8, LINE = 0x90, FIRST_COLUMN = 0x10, COLUMNS_APART = 0x0C, FIRST_SPRITE = 0x0100 };
    enum { LIT = 1, DARK = 2, LIT_TILES = 0, DARK_TILES = 8 };

    if (!StatusGetAilments().z) {
        return y;
    }
    wr8(menu_sprite_y, LINE);
    wr8(menu_sprite_x, FIRST_COLUMN);
    u16 sprite = FIRST_SPRITE;
    for (y = 0; y != SEEDS; y++) {
        u8 state = rd8(mana_seeds + y);
        if (state == LIT) {
            wr8(text_free_tile, LIT_TILES);
            sprite = StatusPutSeed(sprite, (u8)y);
        } else if (state == DARK) {
            wr8(text_free_tile, DARK_TILES);
            sprite = StatusPutSeed(sprite, (u8)y);
        }
        wr8(menu_sprite_x, (u8)(rd8(menu_sprite_x) + COLUMNS_APART));
    }
    return y;
}

/*
 * @routine C7:63AD StatusPutSeed
 * WHAT IT DOES: Chooses the tiles and colors for one Mana Seed and makes its sprites.
 * HOW: Two seeds share a palette, whose number is in the attributes; the odd one of the two has its tiles
 * four further on.
 * WAITS: no.
 * Entry: the place in the sprite list, the seed's number. Exit: the place for the next one.
 */
u16 StatusPutSeed(u16 sprite, u8 seed)
{
    wr8(text_free_tile + 1, seed & 0x0E);
    u8 odd = (seed & 1) ? 4 : 0;
    wr8(text_free_tile, (u8)(odd + rd8(text_free_tile)));
    return StatusPutSeedSprites(sprite);
}

/*
 * @routine C7:63C5 StatusPutSeedSprites
 * WHAT IT DOES: Makes the four sprites of one Mana Seed, a square of 16 by 16 dots.
 * HOW: Four tiles in a row from the one at $7E:A17E, at the place in $A159; upper two, then lower two.
 * The list is filled from its back: the next seed's sprites go 16 bytes before these.
 * WAITS: no.
 * Entry: the place in the sprite list. Exit: the place for the next one.
 */
u16 StatusPutSeedSprites(u16 sprite)
{
    enum { TILE_AND_COLOR = 0x1848, RIGHT = 0x0008, DOWN = 0x0800 };
    u16 tile = (u16)(rd16(text_free_tile) + TILE_AND_COLOR);

    wr16(window_map + 2 + sprite, tile);
    tile++;
    wr16(window_map + 6 + sprite, tile);
    tile++;
    wr16(window_map + 10 + sprite, tile);
    tile++;
    wr16(window_map + 14 + sprite, tile);

    u16 place = rd16(menu_sprite_x);
    wr16(window_map + sprite, place);
    place += RIGHT;
    wr16(window_map + 4 + sprite, place);
    place += DOWN;
    wr16(window_map + 12 + sprite, place);
    place -= RIGHT;
    wr16(window_map + 8 + sprite, place);
    return (u16)(sprite - 0x0010);
}

/*
 * @routine C7:66E1 StatusDrawNumbers
 * WHAT IT DOES: Draws the character's numbers, with a gauge for each of the first ten.
 * HOW: Collects ten numbers from the record as words at $7E:A1E0: five of a byte from $E188, two from $E197,
 * one from $E1A4, two words from $E1A5 and $E1A8. They are written in three lines of five; the last line
 * is made of the five words after them, which this routine does not set. In the American version the
 * third and the fourth number get two letters, ON and CE, over the blanks before them, which look like the
 * ends of labels too long for their place; the Japanese one puts one letter before the third.
 * WAITS: in the sending of the tiles.
 * Entry: nothing. Exit: nothing.
 */
void StatusDrawNumbers(void)
{
    enum { FIRST_GAUGE_VRAM = 0x5898, LINES = 3, NUMBERS_A_LINE = 5 };
    enum { LETTERS_ON = 0xA8A9, LETTERS_CE = 0x9F9D, LABEL_END_JP = 0x91 };
    struct r_x16_y16 at;

    wr16(menu_next_tile, FIRST_GAUGE_VRAM);
    at.x = 0;
    at.y = (u16)(StatusFindRecord() + 0x0008);
    wr8(save_member_shown, STATS);
    do {
        at = StatusTakeByteNumber(at.x, at.y);
    } while (dec8(save_member_shown) != 0);
    at.y += 0x000A;
    at = StatusTakeByteNumber(at.x, at.y);
    at = StatusTakeByteNumber(at.x, at.y);
    at.y = W(HI(at.y), LO(at.y) + 0x0B);
    at = StatusTakeByteNumber(at.x, at.y);
    at = StatusTakeWordNumber(at.x, at.y);
    at.y++;
    (void)StatusTakeWordNumber(at.x, at.y);
    StatusSwapNumbers();

    u16 text = 0;
    u16 from = 0;
    wr8(menu_work_word, LINES);
    wr8(menu_count_rows, 0);
    do {
        wr8(save_member_shown, NUMBERS_A_LINE);
        do {
            u8 high = rd8(choice_windows + 1 + from);
            u16 number = W(high, rd8(choice_windows + from));
            from += 2;
            StatusDrawGaugeOfNumber(number, number);
            TextMakeNumber(number);
#if JP
            text = TextPutThreeDigits(text);
            if (rd8(menu_count_rows) == 2) {
                wr8(text_buffer_back_four + text, LABEL_END_JP);
            }
#else
            text = TextPutBlank(text);
            text = TextPutThreeDigits(text);
            u16 index = rd16(menu_count_rows) & 0x00FF;
            if (index == 2) {
                wr16(text_buffer_back_four + text, LETTERS_ON);
            } else if (index == 3) {
                wr16(text_buffer_back_four + text, LETTERS_CE);
            }
#endif
            inc8(menu_count_rows);
        } while (dec8(save_member_shown) != 0);
        text = TextPutLineEnd(text);
    } while (dec8(menu_work_word) != 0);

    wr16(text_vram_next, VER(0x68C0, 0x6780));
    wr16(menu_dma_bytes, VER(0x0280, 0x03C0));
    wr16(text_draw_step, VER(0x0140, 0x01E0));
    wr8(menu_count_inner, LINES);
    TextDrawLines(text);
}

/*
 * @routine C7:67A6 StatusSwapNumbers
 * WHAT IT DOES: Puts the last numbers in the order in which the screen shows them.
 * HOW: Exchanges the sixth with the seventh and the eighth with the ninth.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void StatusSwapNumbers(void)
{
    u16 first = rd16(choice_windows + 10);
    u16 second = rd16(choice_windows + 12);
    wr16(choice_windows + 12, first);
    wr16(choice_windows + 10, second);
    first = rd16(choice_windows + 14);
    second = rd16(choice_windows + 16);
    wr16(choice_windows + 16, first);
    wr16(choice_windows + 14, second);
}

/*
 * @routine C7:67BF StatusTakeByteNumber
 * WHAT IT DOES: Takes a number of one byte out of the character's record.
 * HOW: Stores it as a word at $7E:A1E0 plus the place.
 * WAITS: no.
 * Entry: X the place, Y the offset from $7E:E180. Exit: both moved on.
 */
struct r_x16_y16 StatusTakeByteNumber(u16 to, u16 from)
{
    wr8(choice_windows + to, rd8(member_kind + from));
    to++;
    wr8(choice_windows + to, 0);
    to++;
    return (struct r_x16_y16){ to, (u16)(from + 1) };
}

/*
 * @routine C7:67CC StatusTakeWordNumber
 * WHAT IT DOES: Takes a number of two bytes out of the character's record.
 * HOW: Calls the routine for one byte and then runs on into it.
 * WAITS: no.
 * Entry: X the place, Y the offset from $7E:E180. Exit: both moved on.
 */
struct r_x16_y16 StatusTakeWordNumber(u16 to, u16 from)
{
    struct r_x16_y16 at = StatusTakeByte(to, from);

    return StatusTakeByte(at.x, at.y);
}

/*
 * @routine C7:67CF StatusTakeByte
 * WHAT IT DOES: Takes one byte out of the character's record.
 * HOW: To $7E:A1E0 plus the place.
 * WAITS: no.
 * Entry: X the place, Y the offset from $7E:E180. Exit: both moved on.
 */
struct r_x16_y16 StatusTakeByte(u16 to, u16 from)
{
    wr8(choice_windows + to, rd8(member_kind + from));
    return (struct r_x16_y16){ (u16)(to + 1), (u16)(from + 1) };
}

/*
 * @routine C7:67D8 StatusDrawGaugeOfNumber
 * WHAT IT DOES: Draws the gauge for one of the first ten numbers.
 * HOW: Turns the number into a length, then draws it. The numbers after the tenth have no gauge.
 * WAITS: no.
 * Entry: the number twice, of the first only the high byte; which one it is at $7E:A175. Exit: nothing.
 */
void StatusDrawGaugeOfNumber(u16 number_high, u16 number)
{
    u8 index = rd8(menu_count_rows);

    if (index < GAUGES) {
        StatusDrawGauge(StatusScaleNumber(W(HI(number_high), index), number));
    }
}

/* The colors of the character's gauges, as they stand in a tile map entry. */
static u16 gauge_colors(void)
{
    u16 set = (u16)((rd16(menu_character) & 0x00FF) + 3);

    return (u16)(W(LO(set), HI(set)) << 2);
}

/*
 * @routine C7:67E6 StatusDrawGauge
 * WHAT IT DOES: Draws one gauge straight into the tile map in video memory.
 * HOW: The hardware divides the length by 16: so many full tiles, and one more for the rest. The place at
 * $7E:A1C7 moves on to the next row.
 * WAITS: no.
 * Entry: the length in dots. Exit: nothing.
 */
void StatusDrawGauge(u16 length)
{
    enum { DOTS_A_TILE = 16, FULL_TILE = 0x204E };
    u16 full = StatusDivide(DOTS_A_TILE, length);
    u16 place = rd16(menu_next_tile);

    wr16(VMADDL, place);
    u16 tile = (u16)(gauge_colors() + FULL_TILE);
    StatusSendGaugeTiles(rd16(RDMPYL), tile, full);
    wr16(menu_next_tile, (u16)(place + NEXT_ROW));
}

/*
 * @routine C7:681F StatusSendGaugeTiles
 * WHAT IT DOES: Writes a gauge's tiles into video memory.
 * HOW: The full ones, then, if anything is left over, the one that is filled so far; those are two tile
 * numbers apart.
 * WAITS: no.
 * Entry: the rest in dots, the full tile's map entry, how many of them. Exit: nothing.
 */
void StatusSendGaugeTiles(u16 rest, u16 full_tile, u16 count)
{
    enum { PART_TILES = 0x2030 };

    while (count != 0) {
        wr16(VMDATAL, full_tile);
        count--;
    }
    if (rest != 0) {
        wr16(menu_scratch, (u16)(rest * 2));
        u16 tile = gauge_colors();
        tile = (u16)(tile + rd16(menu_scratch));
        wr16(VMDATAL, (u16)(tile + PART_TILES));
    }
}

/*
 * @routine C7:684D StatusScaleNumber
 * WHAT IT DOES: Turns a number into the length of its gauge.
 * HOW: Most count a dot for each point. The eighth and the tenth are made an eighth as long, less one
 * point first. The sixth is multiplied by ten sixteenths with the hardware, as a signed number.
 * WAITS: no.
 * Entry: the number's high byte in A, the number; which one it is at $7E:A175. Exit: the length.
 */
u16 StatusScaleNumber(u16 number_high, u16 number)
{
    switch (rd8(menu_count_rows)) {
    case TEN_SIXTEENTHS:
        wr8(M7A, LO(number));
        wr8(M7A, HI(number_high));
        wr8(M7B, 10);
        number = rd16(MPYL);
        wr8(M7B, 16);
        return StatusDivide(16, number);
    case 7:
    case 9:
        return (u16)(number - 1) >> 3;
    default:
        return number;
    }
}

/*
 * @routine C7:6AD2 StatusShowFigure
 * WHAT IT DOES: Shows the character the status screen is about.
 * HOW: Goes through a table of three routines by the character's number.
 * WAITS: no.
 * Entry: nothing. Exit: Y, the place after the last sprite.
 */
u16 StatusShowFigure(void)
{
    return StatusFigureTable((u8)(rd8(menu_character) << 1));
}

/*
 * @routine C7:6ADF StatusLayText
 * WHAT IT DOES: Lays the tiles of the status screen's text into the tile map and sends the map.
 * HOW: Two blocks of ten rows of letters, whose tile numbers run on. With ailments a
 * third block of four rows takes on from the tile that is in the map already, in other colors, and a
 * frame tile goes to both ends of two rows, mirrored at the right.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void StatusLayText(void)
{
    enum { FIRST_TILE = 0x2050, AILMENTS_AT = 0x0402, EDGE = 0x2022, MIRRORED = 0x4000 };
    u16 tile = StatusLayTenRows(FIRST_TILE, 0x00E2, VER(5, 4));

    (void)StatusLayTenRows(tile, VER(0x00EC, 0x00EA), VER(2, 3));
    if (!StatusGetAilments().z) {
        StatusLayFourRows(rd16(menu_tilemap + AILMENTS_AT) | 0x1400, AILMENTS_AT, 14);
        wr16(window_tile_buffer + 256, EDGE);
        wr16(window_tile_buffer + 320, EDGE);
        wr16(window_tile_buffer + 286, EDGE | MIRRORED);
        wr16(window_tile_buffer + 350, EDGE | MIRRORED);
    }
    MenuSendTileMapFar();
}

/*
 * @routine C7:6B23 StatusLayFourRows
 * WHAT IT DOES: Lays a block of four rows of letters into the tile map.
 * HOW: Sets the width and the height for the shared routine.
 * WAITS: no.
 * Entry: the first tile, the place in the map, the width. Exit: nothing.
 */
void StatusLayFourRows(u16 tile, u16 at, u16 width)
{
    wr16(menu_scratch, width);
    (void)StatusLayRows(tile, at, 4);
}

/*
 * @routine C7:6B2B StatusLayTenRows
 * WHAT IT DOES: Lays a block of ten rows of letters into the tile map.
 * HOW: Sets the width and the height for the shared routine.
 * WAITS: no.
 * Entry: the first tile, the place in the map, the width. Exit: the next tile.
 */
u16 StatusLayTenRows(u16 tile, u16 at, u16 width)
{
    wr16(menu_scratch, width);
    return StatusLayRows(tile, at, 10);
}

/*
 * @routine C7:6B31 StatusLayRows
 * WHAT IT DOES: Lays rows of letters into the tile map, tile numbers running on.
 * HOW: A letter is two cells, one over the other, with tiles two apart; the next letter is four on. A row
 * of letters takes two rows of the map.
 * WAITS: no.
 * Entry: the first tile, the place in the map, the rows; the width at $7E:A173. Exit: the next tile.
 */
u16 StatusLayRows(u16 tile, u16 at, u16 rows)
{
    wr16(menu_count_inner, rows);
    do {
        u16 left = rd16(menu_scratch);
        u16 cell = at;
        do {
            wr16(menu_tilemap + cell, tile);
            tile += 2;
            wr16(menu_tilemap + 64 + cell, tile);
            cell += 2;
            tile += 2;
            left--;
        } while (left != 0);
        at += TWO_ROWS;
    } while (dec16(menu_count_inner) != 0);
    return tile;
}

/*
 * @routine C7:6B55 StatusMakeGaugeTiles
 * WHAT IT DOES: Makes the 16 tiles of a gauge, from one dot filled to all, and sends them.
 * HOW: A pattern of 16 dots gets one dot more from the left each time. Each is a pair of tiles, for the 512
 * dot picture: eight bytes of the row's left or right half, then eight of nothing. They go to $7E:9400
 * and from there to $6180 in video memory.
 * WAITS: in the sending of the tiles.
 * Entry: nothing. Exit: nothing.
 */
void StatusMakeGaugeTiles(void)
{
    enum { WIDTHS = 16, BYTES = 0x0200, GAUGE_VRAM = 0x6180 };
    u16 to = 0;

    wr8(menu_count_rows, WIDTHS);
    wr16(menu_next_tile, 0x0080);
    do {
        to = StatusFillHalfTile(rd8(menu_next_tile), to);
        to = StatusFillHalfTile(0, to);
        to = StatusFillHalfTile(rd8(menu_next_tile + 1), to);
        to = StatusFillHalfTile(0, to);
        u8 left = rd8(menu_next_tile);
        wr8(menu_next_tile, left >> 1 | 0x80);
        u8 right = rd8(menu_next_tile + 1);
        wr8(menu_next_tile + 1, (u8)(right >> 1 | (left & 1) << 7));
    } while (dec8(menu_count_rows) != 0);
    wr16(menu_dma_bytes, BYTES);
    wr16(text_vram_next, GAUGE_VRAM);
    TextSendMenuLineFar();
}

/*
 * @routine C7:6B96 StatusFillHalfTile
 * WHAT IT DOES: Writes one byte eight times into the tiles being made.
 * HOW: Four rows of two bit planes at $7E:9400 plus the place.
 * WAITS: no.
 * Entry: the byte, the place. Exit: the next place.
 */
u16 StatusFillHalfTile(u8 dots, u16 to)
{
    for (int n = 0; n < 8; n++) {
        wr8(window_tile_buffer + to, dots);
        to++;
    }
    return to;
}

/*
 * @routine C7:6BA5 StatusDivide
 * WHAT IT DOES: Divides with the hardware.
 * HOW: Writes both numbers, lets the 16 cycles pass and reads the quotient; the rest can be read after it.
 * WAITS: 16 cycles.
 * Entry: the divisor, the number. Exit: the quotient.
 */
u16 StatusDivide(u8 divisor, u16 number)
{
    wr16(WRDIVL, number);
    wr8(WRDIVB, divisor);
    return rd16(RDDIVL);
}

/*
 * @routine C7:6BB7 MenuIsMemberThere
 * WHAT IT DOES: Tells whether a character is in the party.
 * HOW: The first byte of the character's record is 1.
 * WAITS: no.
 * Entry: the character's number. Exit: true if so.
 */
bool MenuIsMemberThere(u8 member)
{
    return rd8(member_in_use + (u16)(member << 9)) == 1;
}

/*
 * @routine C7:6BC7 MenuNextMember
 * WHAT IT DOES: Goes on to the next of the three characters.
 * HOW: After the last comes the first.
 * WAITS: no.
 * Entry: a character's number. Exit: the next one's.
 */
u8 MenuNextMember(u8 member)
{
    u8 next = (u8)(member + 1);

    return next == 3 ? 0 : next;
}
