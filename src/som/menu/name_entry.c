/* The screen where a character gets a name: letters, frame, the finished name. */
#include "som.h"

enum {
    SCREEN_ROW = 0x40,          /* bytes in a row of the screen map */
    NAME_BYTES = 12,            /* bytes kept for a name */
    REDRAW_MAP = 0x02,          /* what the interrupt is to send again */
    REDRAW_SPRITES = 0x04,
    FIRST_LETTER_TILE = VER(0x2058, 0x2050)
};

/* Twelve times a number; four times it is left in the scratch word. */
static u16 name_offset(u16 who)
{
    wr16(menu_scratch, (u16)(who << 2));
    return (u16)((u16)(who << 3) + rd16(menu_scratch));
}

/*
 * @routine C7:5000 NameEntryOpen
 * WHAT IT DOES: Opens the screen where a character's name is typed.
 * HOW: Finds the player who leads, sets the screen kind to 3, has the common menu code build the
 * screen, loads the sprite graphics, shows the character and the frame round the first letter,
 * and starts the name at column $12 of row 3 with no letters. The Japanese version also lays
 * out its larger table of letters.
 * WAITS: in the common menu code.
 * Entry: nothing. Exit: the last routine's Y.
 */
u16 NameEntryOpen(void)
{
    u16 y;

    MenuFindLeadingPlayer();
    wr8(help_text, 3);
    MenuDrawScreenFar();
    MenuLoadSpriteGraphics();
    (void)MenuSpritesHideAllFar();
    (void)MenuShowMember();
    wr16(menu_sprite_x, VER(0x6013, 0x4810));
    y = NameEntryPlaceFrame();
#if JP
    y = NameEntryLayLetters();
#endif
    MenuSendSpritesFar();
    MenuFinishOpenFar();
    wr8(window_put_column, 0x12);
    wr8(window_put_column + 1, 0);
    wr8(window_put_row, 3);
    wr8(window_kind, 0);
    wr8(name_length, 0);
    return y;
}

#if JP
/*
 * @routine_jp C7:5040 NameEntryLayLetters
 * WHAT IT DOES: Puts the table of letters on the screen map.
 * HOW: Every letter is two tiles high, so a cell takes two tile numbers, the upper one in its
 * row and the lower one in the row below. Eight lines of 21 letters with gaps after the 5th,
 * 10th, 15th and 20th letter (two cells wide after the 10th), then one line of 27 with no gap that
 * starts a cell further left. The tile numbers simply count up from the word at $7E:A1C7.
 * WAITS: no.
 * Entry: nothing. Exit: Y, the letters left to lay: 0.
 */
u16 NameEntryLayLetters(void)
{
    u16 at = 0x0246;
    u16 tile;
    u16 left;

    wr16(menu_scratch, 8);
    do {
        u16 line = at;

        tile = rd16(menu_next_tile);
        left = 21;
        do {
            wr16(menu_tilemap + at, tile);
            tile = (u16)(tile + 2);
            wr16(menu_tilemap + 64 + at, tile);
            tile = (u16)(tile + 2);
            at = (u16)(at + 2);
            left--;
            if (left == 16 || left == 6 || left == 1) {
                at = (u16)(at + 2);
            } else if (left == 11) {
                at = (u16)(at + 4);
            }
        } while (left != 0);
        wr16(menu_next_tile, tile);
        at = (u16)(line + 2 * SCREEN_ROW);
    } while (dec16(menu_scratch) != 0);

    tile = rd16(menu_next_tile);
    at = (u16)(at - 2);
    for (left = 27; left != 0; left--) {
        wr16(menu_tilemap + at, tile);
        tile = (u16)(tile + 2);
        wr16(menu_tilemap + 64 + at, tile);
        tile = (u16)(tile + 2);
        at = (u16)(at + 2);
    }
    MenuSendTileMapFar();
    return left;
}
#endif

/*
 * @routine C7:503D NameEntryPlaceFrame
 * WHAT IT DOES: Puts the four corners of the frame round the chosen place.
 * HOW: One corner tile, $21, as the first four sprites, turned over by its attribute byte: at the
 * chosen point, 14 pixels right of it, 8 lines below that, and back left. Asks for the sprites
 * to be sent.
 * WAITS: no.
 * Entry: nothing. Exit: Y, the last corner's tile and attributes: $3021.
 */
u16 NameEntryPlaceFrame(void)
{
    enum { FRAME_WIDE = 14, FRAME_HIGH = 8, LAST_CORNER = 0x3021 };
    u16 at;

    wr16(menu_scratch, rd16(menu_sprite_x));
    at = NameEntryPutSprite(0, 0xB021);
    wr8(menu_scratch, (u8)(rd8(menu_scratch) + FRAME_WIDE));
    at = NameEntryPutSprite(at, 0xF021);
    wr8(menu_scratch + 1, (u8)(rd8(menu_scratch + 1) + FRAME_HIGH));
    at = NameEntryPutSprite(at, 0x7021);
    wr8(menu_scratch, (u8)(rd8(menu_scratch) - FRAME_WIDE));
    (void)NameEntryPutSprite(at, LAST_CORNER);
    set8(menu_flags, REDRAW_SPRITES);
    return LAST_CORNER;
}

/*
 * @routine C7:507F NameEntryStoreName
 * WHAT IT DOES: Turns the letters on the screen into the character's stored name.
 * HOW: Clears the twelve bytes of the name, then reads the tiles of the name line, turns each
 * tile number into a letter's place in the table and stores the letter's code. In the Japanese
 * version the table is packed: a byte below $7E is a count (its low three bits plus one) of
 * letters that follow and take the page byte $60 before them, $7F is skipped, any other byte is a
 * letter by itself and $F3 is the last one. It is unpacked to $7E:9E20 first, and an empty tile
 * becomes the blank $FF. The length is counted down in place as 16 bits and put back. Last,
 * the character's name is handed to the field code.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void NameEntryStoreName(void)
{
    enum { NAME_LINE = 0x00D2 };
    u8 length = rd8(name_length);
    u16 name = name_offset(rd16(menu_member));
    u16 to = name;
    u16 at;

    for (at = 0; at < NAME_BYTES; at++) {
        wr8(names_and_pack + (u16)(name + at), 0);
    }
    wr8(letter_bytes_left, 0);

#if JP
    {
        enum { SKIP = 0x7F, FIRST_SINGLE = 0x7E, LAST_LETTER = 0xF3, PAGE = 0x60 };
        u16 packed = 0;
        u16 letter = 0;
        u8 code;

        do {
            code = rd8(name_letters_packed + packed);
            packed++;
            if (code < FIRST_SINGLE) {
                u8 count = (u8)((code & 7) + 1);

                do {
                    u8 paged = rd8(name_letters_packed + packed);

                    packed++;
                    wr8(window_map + 544 + letter, paged);
                    wr8(window_map + 545 + letter, PAGE);
                    letter = (u16)(letter + 2);
                    count--;
                } while (count != 0);
            } else if (code != SKIP) {
                wr8(window_map + 545 + letter, 0);
                wr8(window_map + 544 + letter, code);
                letter = (u16)(letter + 2);
            }
        } while (code != LAST_LETTER);
    }
#endif

    at = NAME_LINE;
    do {
        u16 tile = rd16(menu_tilemap + at);
#if JP
        u16 code;

        if (tile == 0) {
            code = 0x00FF;
        } else {
            code = rd16(window_map + 544 + (u16)((u16)(tile - FIRST_LETTER_TILE) >> 1));
        }
        wr16(names_and_pack + to, code);
        if (code >= 0x0100) {
            wr16(names_and_pack + to, W(LO(code), HI(code)));     /* the page byte goes first */
            to = (u16)(to + 1);
        }
#else
        u16 letter = (u16)((u16)(tile - FIRST_LETTER_TILE) >> 1);

        wr8(names_and_pack + to, rd8(name_letter_table + letter));
#endif
        to = (u16)(to + 1);
        at = (u16)(at + 2);
    } while (dec16(name_length) != 0);
    wr8(name_length, length);

    StatusDoorActorBuild((u16)((rd16(menu_member) & 0x00FF) << 9));
}

/*
 * @routine C7:50E0 NameEntryPickLetter
 * WHAT IT DOES: Finds the letter under the frame.
 * HOW: The frame's line, from $48 down in steps of 8, times 64, and its column, from $10 on, give
 * the place in the screen map. The upper tile is kept with the lower one, which is always two
 * further on.
 * WAITS: no.
 * Entry: nothing. Exit: true when the place is empty; else the two tiles are at $7E:A1A0.
 */
bool NameEntryPickLetter(void)
{
    u8 down = (u8)(rd8(menu_sprite_y) - 0x48) & 0xF8;
    u16 at;
    u16 tile;

    wr16(menu_scratch, (u16)(down << 3));
    at = (u16)((u16)((rd16(menu_sprite_x) & 0x00FF) - 0x10) & 0x00F8) >> 2;
    at = (u16)(at + rd16(menu_scratch));
    tile = rd16(menu_tilemap + 582 + at);
    if (tile == 0) {
        return true;
    }
    wr16(menu_second_work_word, tile);
    wr16(menu_third_work_word, (u16)(tile + 2));
    return false;
}

/*
 * @routine C7:5119 NameEntryEraseLetter
 * WHAT IT DOES: Takes the letter at the writing place off the screen.
 * HOW: Draws an empty letter there.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void NameEntryEraseLetter(void)
{
    wr16(menu_second_work_word, 0);
    wr16(menu_third_work_word, 0);
    NameEntryDrawLetter();
}

/*
 * @routine C7:5124 NameEntryDrawLetter
 * WHAT IT DOES: Draws the letter picked at the writing place.
 * HOW: Row times 64 plus the column's byte offset is the place in the screen map; the upper tile
 * goes there and the lower one a row below. Asks for the map to be sent.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void NameEntryDrawLetter(void)
{
    u16 at = (u16)((rd16(window_put_row) & 0x00FF) << 6);

    at = (u16)(at + rd16(window_put_column));
    wr16(menu_tilemap + at, rd16(menu_second_work_word));
    wr16(menu_tilemap + 64 + at, rd16(menu_third_work_word));
    set8(menu_flags, REDRAW_MAP);
}

/*
 * @routine C7:5148 NameEntryPutSprite
 * WHAT IT DOES: Writes one sprite of the frame.
 * HOW: Column and line from the scratch word, then tile and attributes.
 * WAITS: no.
 * Entry: the sprite's place in the list; tile (low) and attributes (high). Exit: the next place.
 */
u16 NameEntryPutSprite(u16 at, u16 tile_and_attributes)
{
    wr8(window_map + at, rd8(menu_scratch));
    at = (u16)(at + 1);
    wr8(window_map + at, rd8(menu_scratch + 1));
    at = (u16)(at + 1);
    wr8(window_map + at, LO(tile_and_attributes));
    at = (u16)(at + 1);
    wr8(window_map + at, HI(tile_and_attributes));
    return (u16)(at + 1);
}

/*
 * @routine C7:5162 NameEntryCheckUnique
 * WHAT IT DOES: Sees whether another character has the name just typed.
 * HOW: Compares with the characters 2, 1 and 0, leaving out the one being named, and stops at the
 * first that has the same name.
 * WAITS: no.
 * Entry: nothing. Exit: the byte at $7E:A171 is 0 when a name is the same, 1 when they differ.
 */
void NameEntryCheckUnique(void)
{
    wr8(menu_count_rows, 3);
    do {
        u8 other = (u8)(rd8(menu_count_rows) - 1);

        if (other != rd8(menu_member)) {
            wr8(menu_count_inner, 0);
            NameEntryCompareNames();
            if (rd8(menu_count_inner) == 0) {
                return;
            }
        }
    } while (dec8(menu_count_rows) != 0);
}

/*
 * @routine C7:5181 NameEntryCompareNames
 * WHAT IT DOES: Compares the name just typed with one other name.
 * HOW: All twelve bytes are looked at; each that differs sets the mark.
 * WAITS: no.
 * Entry: the other character plus one at $7E:A175. Exit: $7E:A171 is 1 when the names differ.
 */
void NameEntryCompareNames(void)
{
    u16 typed = name_offset(rd16(menu_member) & 0x00FF);
    u16 other = name_offset((u16)((rd16(menu_count_rows) & 0x00FF) - 1));

    wr8(text_shown_count, NAME_BYTES);
    do {
        u8 letter = rd8(names_and_pack + other);

        if (letter != rd8(names_and_pack + typed)) {
            wr8(menu_count_inner, 1);
        }
        typed = (u16)(typed + 1);
        other = (u16)(other + 1);
    } while (dec8(text_shown_count) != 0);
}
