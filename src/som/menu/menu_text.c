/* A menu screen's texts: the letters of its lines, their tiles, and the labels on the map. */
#include "som.h"

enum {
    /* menu flags, $A20A */
    LETTER_GRID = 0x10,
    /* menu state, $A212 */
    TEXT_ENDED = 0x01, SHOW_FILES = 0x02,
    /* screens */
    NAME_ENTRY = 3, WINDOW_EDIT = 5, STATUS = 7, WEAPON_SKILL = 9,
    NO_HELP_TEXT = 0xFF,
    LINE_BYTES = 0x0400, TEXT_VRAM = 0x6000
};

/* A tile byte turned right twice, each time with the same dot coming in at the left. */
static void push_dot_twice(u32 tile_row, u8 dot)
{
    for (int i = 0; i < 2; i++) {
        u8 row = rd8(tile_row);
        wr8(tile_row, (u8)(row >> 1 | dot << 7));
    }
}

/*
 * @routine C0:2169 TextWidenFrameTiles
 * WHAT IT DOES: Makes the window frame's tiles twice as wide, for the 512 dot picture.
 * HOW: 28 tiles of 16 bytes at $7E:9000 become 28 pairs of tiles at $7E:9400.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void TextWidenFrameTiles(void)
{
    struct r_x16_y16 at = { 0, 0 };
    wr8(menu_count_outer, 28);
    do {
        wr8(menu_count_inner, 16);
        do {
            at = TextWidenByte(at.x, at.y);
        } while (dec8(menu_count_inner) != 0);
        at.x += 0x0010;                 /* over the right tile of the pair */
    } while (dec8(menu_count_outer) != 0);
}

/*
 * @routine C0:2191 TextWidenByte
 * WHAT IT DOES: Makes a row of eight dots into two rows of eight, every dot twice.
 * HOW: The lower four dots go to the right tile, 16 bytes on, the upper four to the left.
 * WAITS: no.
 * Entry: X where in $7E:9400 it goes, Y where in $7E:9000 it comes from. Exit: both one on.
 */
struct r_x16_y16 TextWidenByte(u16 to, u16 from)
{
    wr8(window_tile_buffer + to, 0);
    wr8(window_tile_buffer + 16 + to, 0);
    u8 dots = rd8(menu_tilemap + from);
    for (u8 n = 4; n != 0; n--) {
        push_dot_twice(window_tile_buffer + 16 + to, dots & 1);
        dots >>= 1;
    }
    for (u8 n = 4; n != 0; n--) {
        push_dot_twice(window_tile_buffer + to, dots & 1);
        dots >>= 1;
    }
    return (struct r_x16_y16){ (u16)(to + 1), (u16)(from + 1) };
}

/*
 * @routine C0:21BE TextLoadFrameTiles
 * WHAT IT DOES: Fetches the window frame's tiles from ROM.
 * HOW: 28 tiles of 16 bytes from D2:D880 to $7E:9000.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void TextLoadFrameTiles(void)
{
    u16 at = 0;
    wr8(menu_count_inner, 28);
    do {
        for (u8 n = 16; n != 0; n--) {
            wr8(menu_tilemap + at, rd8(window_frame_tiles + at));
            at++;
        }
    } while (dec8(menu_count_inner) != 0);
}

/*
 * @routine C0:21DB MenuDrawScreen
 * WHAT IT DOES: Draws a whole menu screen: its title, its help text, then windows and labels.
 * HOW: The letters are made into tiles first, the map after them. The Japanese name
 * screen has its letters laid out in two halves. A screen that lists the files has
 * their lines made here too.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuDrawScreen(void)
{
    wr8(piece_attributes, 0);
    TextMakeLabels();
    if (rd8(menu_screen) == NAME_ENTRY && JP) {
        set8(menu_flags, LETTER_GRID);
    }
    TextMakeHelp();
    if (rd8(menu_state) & SHOW_FILES) {
        clear8(menu_state, SHOW_FILES);
        SaveDrawList();
    }
    (void)MenuDrawMap();
}

/*
 * @routine C0:21F9 MenuDrawMap
 * WHAT IT DOES: Builds the tile map of a menu screen and sends it.
 * HOW: Labels first, then the windows, whose insides take the help text's tiles in
 * the order they were made; the first is tile $50. The status screen starts at $184.
 * The window edit screen's sample is drawn under it all.
 * WAITS: no.
 * Entry: nothing. Exit: Y as the last step leaves it.
 */
u16 MenuDrawMap(void)
{
    MenuClearBuffers();
    if (rd8(menu_screen) == WINDOW_EDIT) {
        MenuDrawWindowSample();
    }
    wr16(menu_next_tile, 0x2050);
    TextPlaceLabels();
    if (rd8(menu_screen) == STATUS) {
        wr16(menu_next_tile, 0x2184);
    }
    u16 at = WindowDrawList();
    at = TextHideMagicLabel(at);
    MenuSendTileMap();
    return at;
}

/*
 * @routine C0:2227 TextMakeLabels
 * WHAT IT DOES: Makes the tiles for a screen's title and labels and sends them.
 * HOW: The text is the first word of the screen's record. A line at a time is read,
 * drawn and sent to VRAM $6000 plus eight words a tile; each starts where the letters
 * of the one before end, two tiles a letter, four in the Japanese version.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void TextMakeLabels(void)
{
    enum { TILES_A_LETTER = VER(2, 4) };

    wr8(text_line_shown, 0);
    wr8(text_bank, 0xC7);
    wr16(text_vram_tile, 0x0050);
    u16 record = rd16(menu_record);
    u16 last_a = rd16(window_data_bank + record);
    wr16(text_pointer, last_a);
    wr8(text_font_page, 0);
    clear8(menu_state, TEXT_ENDED);
    do {
        wr8(text_state, 0);
#if JP
        (void)last_a;
        TextMakeMenuLine();
#else
        TextMakeMenuLineUs((u16)(last_a & 0xFF00));
#endif
        u16 tile = rd16(text_vram_tile);
        wr16(text_vram_next, (u16)(tile * 8 + TEXT_VRAM));
        wr16(menu_scratch, rd16(text_line_count) & 0x007F);
        bool carry = false;
        for (int n = 0; n < TILES_A_LETTER; n++) {
            tile = add16(tile, rd16(menu_scratch), &carry);
        }
        wr16(text_vram_tile, tile);
        wr16(menu_dma_bytes, LINE_BYTES);
        last_a = TextSendMenuLine();
    } while (!(rd8(menu_state) & TEXT_ENDED));
}

/*
 * @routine C0:2293 TextMakeHelp
 * WHAT IT DOES: Makes the tiles for a screen's help text and sends them.
 * HOW: $A20F is the text's number in a table of pointers, 24-bit ones in the American
 * version, 16-bit ones into bank C7 in the Japanese; $FF is no text. Each line takes
 * $38 tiles, and every other one eight more. The Japanese letter grid goes by $40 and
 * $14 in turns for its first sixteen lines.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void TextMakeHelp(void)
{
    wr8(window_rows_left, 0);
    wr8(text_bank, VER(0xC0, 0xC7));
    wr16(menu_second_work_word, 0);
    u16 text = rd16(help_text) & 0x00FF;
    if (text == NO_HELP_TEXT) {
        return;
    }
#if JP
    u16 last_a = rd16(help_text_pointers + text * 2u);
#else
    wr16(menu_scratch, text);
    u16 entry = (u16)(text * 2);
    entry = (u16)(entry + rd16(menu_scratch));
    wr16(text_pointer + 1, rd16(help_text_pointers + 1 + entry));
    u16 last_a = rd16(help_text_pointers + entry);
#endif
    wr16(text_pointer, last_a);
    wr8(text_font_page, 0);
    clear8(menu_state, TEXT_ENDED);
    do {
        wr8(text_state, 0);
#if JP
        (void)last_a;
        TextMakeMenuLine();
#else
        TextMakeMenuLineUs((u16)(last_a & 0xFF00));
#endif
        u16 tile = rd16(text_vram_tile);
        wr16(text_vram_next, (u16)(tile * 8 + TEXT_VRAM));
        if (rd16(menu_flags) & LETTER_GRID) {
            wr16(text_vram_tile, (u16)(tile + 0x0040));
            if (!(inc16(menu_second_work_word) & 1)) {
                wr16(text_vram_tile, (u16)(tile + 0x0014));
            }
        } else {
            wr16(text_vram_tile, (u16)(tile + 0x0038));
            if (inc16(menu_second_work_word) & 1) {
                wr16(text_vram_tile, (u16)(rd16(text_vram_tile) + 0x0008));
            }
        }
        wr16(menu_dma_bytes, LINE_BYTES);
        last_a = TextSendMenuLine();
        inc8(window_rows_left);
        if (rd8(window_rows_left) == 16) {
            clear8(menu_flags, LETTER_GRID);
        }
    } while (!(rd8(menu_state) & TEXT_ENDED));
}

#if JP
/*
 * @routine_jp C0:266E TextMakeMenuLine
 * WHAT IT DOES: Reads the next line of a menu text, up to 16 letters, and makes its tiles.
 * HOW: Reads the letters, fetches their pictures of 12 dots, spreads them and lays
 * them out as tiles for the 512 dot picture.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void TextMakeMenuLine(void)
{
    wr8(window_line_chars, 16);
    struct r_a16_y8 read = TextReadLineKana();
    (void)TextDrawLine(read.y);
    (void)TextUnpackRows();
    TextLettersToTiles();
}
#endif

#if !JP
/*
 * @routine C0:2354 TextMakeMenuLineUs
 * WHAT IT DOES: Reads the next line of a menu text, up to 32 letters, and makes its tiles.
 * HOW: Reads the letters, fetches their pictures and lays them out as tiles for the
 * 512 dot picture. A step the Japanese version needs is an empty routine here.
 * WAITS: no.
 * Entry: A's high byte, which the reader passes on. Exit: nothing.
 */
void TextMakeMenuLineUs(u16 high)
{
    wr8(window_line_chars, 32);
    struct r_a16_y8 read = TextReadLine(W(HI(high), 32));
    (void)TextDrawLine(read.y);
    TextUnpackNothing();
    TextLettersToTiles();
}
#endif

/*
 * @routine C0:2366 TextLettersToTiles
 * WHAT IT DOES: Lays a line's letters out as tiles, at $7E:9400.
 * HOW: 32 pairs of the narrow American letters, twice what a line holds, or 16 of the
 * Japanese ones, which the two routines after this one do in turns.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void TextLettersToTiles(void)
{
#if JP
    wr8(menu_count_outer, 16);
    TextLetterToFourTiles(0, 0);
#else
    struct r_x16_y16 at = { 0, 0 };
    wr8(menu_count_outer, 32);
    do {
        at = TextLetterToTiles(at.x, at.y);
        at = TextLetterToTiles(at.x, at.y);
        at.x += 0x0020;
    } while (dec8(menu_count_outer) != 0);
#endif
}

#if JP
/* Six rows of a letter, two bytes each: the left tile's and the right one's, 16 bytes on. */
static struct r_x16_y16 six_rows(u16 to, u16 from)
{
    for (u8 n = 6; n != 0; n--) {
        u8 left = rd8(menu_tilemap + from);
        from++;
        wr8(window_tile_buffer + to, left);
        wr8(window_tile_buffer + 1 + to, left);
        u8 right = rd8(menu_tilemap + from);
        from++;
        wr8(window_tile_buffer + 16 + to, right);
        wr8(window_tile_buffer + 17 + to, right);
        to += 2;
    }
    return (struct r_x16_y16){ to, from };
}

/*
 * @routine_jp C0:268B TextLetterToFourTiles
 * WHAT IT DOES: Makes one letter of twelve rows into four tiles.
 * HOW: Two empty rows, six rows, over to the lower pair of tiles, six rows; the last
 * two empty ones are done by the routine it runs on into, which comes back here while
 * there are letters left. Every row goes to both bit planes.
 * WAITS: no.
 * Entry: X where in $7E:9400 it goes, Y where in $7E:9000 it comes from. Exit: nothing.
 */
void TextLetterToFourTiles(u16 to, u16 from)
{
    for (u8 n = 4; n != 0; n--) {
        wr8(window_tile_buffer + to, 0);
        wr8(window_tile_buffer + 16 + to, 0);
        to++;
    }
    struct r_x16_y16 at = six_rows(to, from);
    at = six_rows((u16)(at.x + 0x0010), at.y);
    (void)TextLetterMargins(at.x, at.y);
}
#endif

#if !JP
/*
 * @routine C0:2387 TextLetterToTiles
 * WHAT IT DOES: Makes one letter of twelve rows into two tiles, one over the other.
 * HOW: Two empty rows, then six rows for the upper tile and six for the lower one,
 * whose last two rows are the other empty ones. Every row goes to both bit planes.
 * WAITS: no.
 * Entry: X where in $7E:9400 it goes, Y where in $7E:9000 it comes from.
 * Exit: X 16 on, at the next tile; Y at the next letter.
 */
struct r_x16_y16 TextLetterToTiles(u16 to, u16 from)
{
    to = TextLetterMargins(to, from);
    for (u8 n = 6; n != 0; n--) {
        u8 upper = rd8(menu_tilemap + from);
        wr8(window_tile_buffer + to, upper);
        wr8(window_tile_buffer + 1 + to, upper);
        u8 lower = rd8(menu_tilemap + VER(6, 0) + from);
        from++;
        wr8(window_tile_buffer + VER(28, 60) + to, lower);
        wr8(window_tile_buffer + VER(29, 17) + to, lower);
        to += 2;
    }
    return (struct r_x16_y16){ to, (u16)(from + 6) };
}
#endif

/*
 * @routine C0:23AD TextLetterMargins
 * WHAT IT DOES: Makes the empty rows above and below a letter.
 * HOW: Four bytes are two rows. The American version clears the first two of the upper
 * tile and the last two of the lower. The Japanese one is at the end of a letter: it
 * clears the last two of both lower tiles, counts the letter and goes back for the next.
 * WAITS: no.
 * Entry: X where in $7E:9400, Y where the letters are read. Exit: X after the rows; in the
 * Japanese version after those of the last letter, each of which takes 64 bytes.
 */
u16 TextLetterMargins(u16 to, u16 from)
{
    for (u8 n = 4; n != 0; n--) {
        wr8(window_tile_buffer + to, 0);
        wr8(window_tile_buffer + VER(44, 16) + to, 0);
        to++;
    }
#if JP
    to += 0x0010;
    u8 letters_left = dec8(menu_count_outer);
    if (letters_left != 0) {
        TextLetterToFourTiles(to, from);
        to += letters_left * 64;
    }
#else
    (void)from;
#endif
    return to;
}

/*
 * @routine C0:23CF TextPlaceLabels
 * WHAT IT DOES: Puts the title's and the labels' tiles into the tile map.
 * HOW: The third word of the screen's record points at two lists, each ended by a zero:
 * single letters as tile and place, then runs as number, first tile and place. A letter
 * is two tiles, one over the other, so the next one's is four on. $A1C7 is left at the
 * tile after the last run, which the windows' insides go on from; the tile $20, or no
 * run at all, stands for $50.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void TextPlaceLabels(void)
{
    enum { IN_FRONT = 0x20 };

    u16 record = (u16)(rd16(menu_record) + 4);
    u16 list = rd16(window_data_bank + record);
    for (;;) {
        u8 tile = rd8(window_data_bank + list);
        if (tile == 0) {
            break;
        }
        list++;
        u16 at = rd16(window_data_bank + list);
        list += 2;
        wr8(menu_tilemap + at, tile);
        wr8(menu_tilemap + 64 + at, (u8)(tile + 2));
        wr8(menu_tilemap + 1 + at, IN_FRONT);
        wr8(menu_tilemap + 65 + at, IN_FRONT);
    }
    list++;

    u8 tile = 0x20;
    for (;;) {
        u8 letters = rd8(window_data_bank + list);
        if (letters == 0) {
            break;
        }
        list++;
        tile = rd8(window_data_bank + list);
        list++;
        u16 at = rd16(window_data_bank + list);
        list += 2;
        do {
            wr8(menu_tilemap + at, tile);
            wr8(menu_tilemap + 64 + at, (u8)(tile + 2));
            tile += 4;
            wr8(menu_tilemap + 1 + at, IN_FRONT);
            wr8(menu_tilemap + 65 + at, IN_FRONT);
            at += 2;
            letters--;
        } while (letters != 0);
    }
    if (tile == 0x20) {
        tile = 0x50;
    }
    wr16(menu_next_tile, W(IN_FRONT, tile));
}

/*
 * @routine C0:2985 TextHideMagicLabel
 * WHAT IT DOES: On the hero's weapon skill screen, removes the label that leads to the magic skills.
 * HOW: He has no magic. The label's cells on two rows are overwritten with the byte $14.
 * WAITS: no.
 * Entry: Y of the caller. Exit: the same, or 0 when the label was removed.
 */
u16 TextHideMagicLabel(u16 kept)
{
    enum { LABEL = VER(0x0068, 0x006A), LABEL_BYTES = VER(0x0014, 0x0012) };

    if (rd8(menu_screen) != WEAPON_SKILL) {
        return kept;
    }
    if (rd8(menu_character) != 0) {
        return kept;
    }
    for (u16 at = LABEL; at != LABEL + LABEL_BYTES; at++) {
        wr8(menu_tilemap + at, 0x14);
        wr8(menu_tilemap + 64 + at, 0x14);
    }
    return 0;
}

/*
 * @routine C0:29A5 TextMakeMemberName
 * WHAT IT DOES: Makes the tiles for a character's name on the skill screens and sends them.
 * HOW: Writes the text code for a name, $57 and the character's number, as a text of
 * one line and has it drawn at VRAM $6360 ($6340 in the Japanese version).
 * WAITS: for a vertical blank, before the tiles are sent.
 * Entry: nothing. Exit: nothing.
 */
void TextMakeMemberName(void)
{
    enum { NAME_OF = 0x57 };

    wr8(window_map, NAME_OF);
    wr8(window_map + 1, rd8(menu_character));
    wr16(text_vram_next, VER(0x6360, 0x6340));
    wr16(menu_dma_bytes, 0x0180);
    wr16(text_draw_step, 0x00C0);
    wr8(menu_count_inner, 1);
    TextDrawLinesFar(2);
}
