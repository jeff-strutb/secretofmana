/* number_show.c: numbers over the heads of objects: their digits, their tiles and their colours. */
#include "engine/number_show.h"

#include "engine/effect_pictures.h"
#include "engine/object_tiles.h"
#include "engine/party_health.h"
#include "plus/plus.h"

enum { DIGITS = 3, NO_DIGIT = -1 };

/*
 * @routine C1:852B EffectTilesEmpty
 * WHAT IT DOES: Fills the start of an object's list of tiles for held things and effects with empty tiles.
 */
void EffectTilesEmpty(Actor *a)
{
    enum { EMPTIED = 16 };

    for (int i = 0; i < EMPTIED; i++)
        a->held_tiles[i] = NULL;
}

/*
 * @routine C1:84C9 EffectNumberDigits
 * @routine C1:8516 EffectNumberOneDigit
 * @routine C1:8522 EffectNumberTwoDigits
 * WHAT IT DOES: Takes a number apart into up to three digits, hundreds first.
 * HOW: One digit alone goes to the middle place, and two are moved half a digit to the left. A number over 999 has a wrong first digit.
 */
static void EffectNumberDigits(Actor *a, u16 number, int digits[DIGITS])
{
    u8 tens = (u8)(number / 10);

    digits[0] = digits[1] = digits[2] = NO_DIGIT;
    if (tens == 0) {
        digits[1] = number % 10;
        return;
    }
    digits[2] = number % 10;
    digits[1] = tens % 10;
    if (tens < 10)
        a->free_x = -4;
    else
        digits[0] = tens / 10;
}

/*
 * @routine C1:8425 EffectNumberList
 * WHAT IT DOES: Lists the tiles of a number that are to be sent.
 * HOW: There are three sets of digits: tall ones of two tiles for 200 and more, others for 50 to 199, and small ones of one tile below 50.
 */
static void EffectNumberList(Actor *a, u16 number)
{
    enum { SMALL_BELOW = 50, HIGH_FROM = 200, HIGH_SET = ROOM_SECOND_HALF, MIDDLE_SET = HIGH_SET + 20, SMALL_SET = HIGH_SET + 40 };
    int digits[DIGITS];
    bool tall = number >= SMALL_BELOW;
    int set = !tall ? SMALL_SET : number < HIGH_FROM ? MIDDLE_SET : HIGH_SET;

    EffectNumberDigits(a, number, digits);
    EffectTilesEmpty(a);
    for (int i = 0; i < DIGITS; i++) {
        if (digits[i] == NO_DIGIT)
            continue;
        if (tall) {
            a->held_tiles[4 * i] = ObjectTile(a, set + 2 * digits[i]);
            a->held_tiles[4 * i + 2] = ObjectTile(a, set + 2 * digits[i] + 1);
        } else
            a->held_tiles[4 * i] = ObjectTile(a, set + digits[i]);
    }
}

/* Three pieces beside each other, as far in front as the body. */
static void place_pieces(Actor *a)
{
    enum { PRIORITY = 0x3000 };
    static const s8 across[DIGITS] = { -12, -4, 4 };
    u16 tile = (piece_look(a->body_list_made[0]) & PRIORITY) | a->held_tile;

    for (int i = 0; i < DIGITS; i++) {
        a->held_list_made[i] = (Piece){ across[i], 0, (u8)tile, (u8)(tile >> 8) };
        tile += 2;
        if (i == 1 && (tile & 0x10))
            tile += 0x10;               /* past the lower halves of the row before */
    }
    a->held_pieces = DIGITS;
}

/*
 * @routine C1:810E EffectNumberStart
 * WHAT IT DOES: Puts a number over an object's head and starts its swing. Nothing while anything but another number is on the object.
 * HOW: The tiles of the digits are unpacked only when no number was there before.
 */
void EffectNumberStart(Actor *a, u16 number)
{
    enum { HEIGHT_BITS = 0x7F, PACE = 8, SWING = 0x28, QUICK_PACE = 16, LOW_SWING = 0x14 };

    if (a->effect != EFFECT_NONE && a->effect != EFFECT_NUMBER)
        return;
    if (a->effect == EFFECT_NONE)
        EffectPictureDigits(a);
    EffectColoursOfEffect(a);
    a->effect = EFFECT_NUMBER;
    place_pieces(a);

    a->free_x = 0;
    a->free_y = a->height & HEIGHT_BITS;
    a->number_swing.pace = plus(PLUS_QUICK_NUMBERS) ? QUICK_PACE : PACE;
    a->number_swing.height = plus(PLUS_QUICK_NUMBERS) ? LOW_SWING : SWING;
    a->number_swing.phase = 0;
    a->number_swing.time_left = 0;

    EffectNumberList(a, number);
    if (actor_is_hero(a))
        ScreenHealthWrite();
}

/*
 * @routine C1:8564 EffectNumberColours
 * WHAT IT DOES: Picks this frame's colours of a number.
 * HOW: Each kind of number has eight rows. In the first, slowest swings it is row 0 as a swing sets out, row 1 in the middle and row 2 in
 * its second half; later it is row 1. At rest it is row 1 as well until the time left is under 160, then rows 3 to 7 follow.
 */
void EffectNumberColours(Actor *a)
{
    enum { FIRST_PACE = 8, SECOND_HALF = 0x80, SETS_OUT = 0x30, FIRST_FADING = 3 };
    u8 time = a->number_swing.time_left;
    u8 phase = a->number_swing.phase;
    int row = 1;

    if (time != 0) {
        int late = 7 - time / 32;
        if (late >= FIRST_FADING)
            row = late;
    } else if (a->number_swing.pace == FIRST_PACE) {
        if (phase >= SECOND_HALF)
            row = 2;
        else if (phase < SETS_OUT)
            row = 0;
    }
    EffectColoursLoad(a, (u8)(row | a->effect_colours));
}
