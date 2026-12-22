/* A help for the game's makers: the boy's place on the map, shown in digits while a ring is open. */
#include "som.h"

/*
 * @routine D0:DE29 MenuShowPlace
 * WHAT IT DOES: Shows where on the map the boy stands, if the flag at $CFF5 asks for it.
 * HOW: One large sprite, the table's last, is made of four digits: above the column, below the line, each
 * two hexadecimal digits counted in squares of 16 dots.
 * WAITS: for the vertical blank, if there is something to show.
 * Entry: nothing. Exit: nothing.
 */
void MenuShowPlace(void)
{
    if ((rd16(show_place_flag) & 0xFF) == 0) {
        return;
    }
    wr16(sprite_table + 508, 0xB010);
    wr16(sprite_table + 510, 0x3350);

    struct r_a8_y8 digits = MenuPlaceDigits(rd16(object_x));
    wr8(ring_icon_list, digits.a);
    wr8(ring_icon_list + 1, digits.y);
    digits = MenuPlaceDigits(rd16(object_y));
    wr8(ring_icon_list + 2, digits.a);
    wr8(ring_icon_list + 3, digits.y);

    struct r_a16_x16 next = MenuSendDigit(0x7500, 0);
    next = MenuSendDigit(0x7510, next.x);
    next = MenuSendDigit(0x7600, next.x);
    next = MenuSendDigit(0x7610, next.x);
    (void)RingWaitFrameFar_a16x16(next.a);
}

/*
 * @routine D0:DE82 MenuSendDigit
 * WHAT IT DOES: Makes the tile of one digit and sends it to video memory.
 * HOW: The digit's eight rows lie at D9:FF08. In the tile the ground has color 1 and the digit color 15. A
 * transfer through channel 5 follows at once; the screen is not waited for.
 * WAITS: no.
 * Entry: the tile's place in video memory, which of the digits at $1880. Exit: a word of no meaning, the
 * next digit.
 */
struct r_a16_x16 MenuSendDigit(u16 tile, u16 which)
{
    enum { TILE_AT = 0x8100, TILE_SIZE = 0x20, CHANNEL_5 = 0x20 };

    u16 picture = (u16)((rd16(ring_icon_list + which) & 0x0F) << 3);
    for (u16 row = 0; row < 16; row += 2) {
        u8 dots = rd8(place_digit_pictures + picture);
        wr8(ring_colors_kept + 1 + row, dots);
        wr8(ring_colors_kept + 16 + row, dots);
        wr8(ring_colors_kept + 17 + row, dots);
        wr8(ring_colors_kept + row, 0xFF);
        picture++;
    }

    wr16(VMADDL, tile);
    wr8(DMAP5, 0x01);
    wr8(BBAD5, 0x18);
    wr16(A1T5L, TILE_AT);
    wr8(A1B5, 0x7E);
    wr16(DAS5L, TILE_SIZE);
    wr8(MDMAEN, CHANNEL_5);
    return (struct r_a16_x16){ TILE_SIZE, (u16)(which + 1) };
}

/*
 * @routine D0:DEE1 MenuPlaceDigits
 * WHAT IT DOES: Takes the two digits that count squares of 16 dots out of a place on the map.
 * HOW: The high byte, and the word divided by 16; who uses them looks at the lower four bits.
 * WAITS: no.
 * Entry: the place. Exit: the first digit, the second digit.
 */
struct r_a8_y8 MenuPlaceDigits(u16 place)
{
    return (struct r_a8_y8){ HI(place), LO(place >> 4) };
}

#if JP
/*
 * @routine_jp D0:DEE9 MenuPlaceDigitsRest
 * WHAT IT DOES: Nothing that is used: what is left of an older copy of MenuPlaceDigits.
 * HOW: The original shifts a value, pulls the one that its lost beginning had pushed, and returns. Nothing
 * calls it; called, it would take its return address for that value.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuPlaceDigitsRest(void)
{
}

/*
 * @routine_jp D0:DEF0 MenuPlaceDigitsScrap
 * WHAT IT DOES: Nothing that is used: a still shorter end of an older copy of MenuPlaceDigits.
 * HOW: As MenuPlaceDigitsRest, with one shift left of it.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuPlaceDigitsScrap(void)
{
}
#endif
