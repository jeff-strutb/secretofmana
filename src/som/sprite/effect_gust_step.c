/* Spell effects: one frame of the pieces that fly past the target from the right. Their record
 * is described where it is made. */
#include "som.h"

enum { PIECES = 20, PIECE_SIZE = 16, NOT_UNDER_WAY = 0xFFFF };

/*
 * @routine D3:FE71 EffectGustMove
 * WHAT IT DOES: Moves and draws all pieces that are under way.
 * HOW: A piece shows its four pictures in turn, four frames each, from DC:FE82. Its place across
 * is a word with a fraction. One that is 8 dots past the left edge is taken out; its sprite stays
 * where it was drawn last, off the screen.
 * WAITS: no.
 * Entry: the record of the pieces. Exit: how many are under way.
 */
u16 EffectGustMove(u16 gust)
{
    enum { TABLES = 0xF800, GUST_SHAPES = 0xFE82, PICTURES = 4, PICTURE_FRAMES = 4, EDGE = 8 };
    u16 under_way = 0;
    u16 piece = gust;

    for (u16 left = PIECES; left != 0; left--) {
        u16 picture = rd16(record_head + 12 + piece);

        if (picture != NOT_UNDER_WAY) {
            u16 shape, line, across;
            u8 fraction;
            bool carry = false;

            if (dec16(record_head + 14 + piece) == 0) {
                picture = (u16)(picture + 1);
                wr16(record_head + 12 + piece, picture < PICTURES ? picture : 0);
                wr16(record_head + 14 + piece, PICTURE_FRAMES);
            }
            shape = (u16)(rd16(record_head + 12 + piece) * 2) & 0x00FF;
            shape = (u16)(shape + GUST_SHAPES - TABLES);
            line = rd16(record_head + 2 + piece);
            fraction = rd8(record_head + 10 + piece);
            fraction = add8(fraction, rd8(record_head + 6 + piece), &carry);
            wr8(record_head + 6 + piece, fraction);
            across = rd16(record_head + 4 + piece);
            across = add16(across, rd16(record_head + 8 + piece), &carry);
            wr16(record_head + 4 + piece, across);
            if (((u16)(across + EDGE) & 0x8000) != 0) {
                wr16(record_head + 12 + piece, NOT_UNDER_WAY);
            } else {
                under_way++;
                (void)EffectDoorPieceDraw(shape, piece, across, line);
            }
        }
        piece = (u16)(piece + PIECE_SIZE);
    }
    return under_way;
}

/*
 * @routine D3:FEFB EffectGustSend
 * WHAT IT DOES: Sends the next piece out from the right edge of the screen.
 * HOW: The pieces are used in turn; if the next is still under way nothing is sent. It starts 16
 * dots off the screen, up to 32 dots above or below the target, 1 to 2 dots a frame to the left.
 * The random number for the whole part of the speed has the limit 1, so it is always 0. The
 * next follows in 4 to 35 frames. The last of the 20 starts further off by a distance that is
 * 16 times as long for each target that comes to its last piece, and flies at 2 dots a frame.
 * WAITS: no.
 * Entry: the record of the pieces. Exit: the same record.
 */
u16 EffectGustSend(u16 gust)
{
    enum { START = 0x0110, SPREAD = 0x40, LONGEST_WAIT = 0x20, SHORTEST_WAIT = 4 };
    u16 number = (u16)(rd16(actor_script_pos + gust) + 1);
    u16 piece, chance;

    if (number >= PIECES) {
        number = 0;
    }
    wr16(actor_script_pos + gust, number);
    wr16(WRMPYA, W(LO(number), PIECE_SIZE));    /* the second byte starts it */
    piece = (u16)(rd16(RDMPYL) + gust);
    if (rd16(record_head + 12 + piece) != NOT_UNDER_WAY) {
        return gust;
    }

    wr16(record_head + 12 + piece, 0);
    wr16(record_head + 4 + piece, START);
    wr16(record_head + 14 + piece, 1);
    wr8(record_head + 10 + piece, LO(EffectDoorRandomBelow(0)));
    wr16(record_head + 8 + piece, (u16)~(EffectDoorRandomBelow(1) + 1));
    chance = (u16)(EffectDoorRandomBelow(SPREAD) - SPREAD / 2);
    wr16(record_head + 2 + piece, (u16)(chance + rd16(actor_order + gust)));
    wr16(actor_kept_x + gust, (u16)(EffectDoorRandomBelow(LONGEST_WAIT) + SHORTEST_WAIT));
    if (dec16(actor_script_counters + gust) == 0) {
        wr16(actor_kept_x + gust, 0);
        wr16(record_head + 4 + piece, (u16)(rd16(gust_last_distance) + START));
        wr16(gust_last_distance, (u16)(rd16(gust_last_distance) << 4));
        wr16(record_head + 10 + piece, 0);
    }
    return gust;
}

/*
 * @routine D3:FFB9 EffectGustStepFar
 * WHAT IT DOES: Far door to one frame of the pieces that fly past.
 * HOW: A call and a far return.
 * WAITS: no.
 * Entry: the record of the pieces. Exit: 0 when all is over, else $FFFF.
 */
u16 EffectGustStepFar(u16 gust)
{
    return EffectGustStep(gust);
}

/*
 * @routine D3:FFBD EffectGustStep
 * WHAT IT DOES: One frame of the pieces that fly past a target.
 * HOW: When the wait has run out the next one is sent; if it cannot be, that is tried again in the
 * next frame. Then all are moved. It is over when none is left to send and none is under way.
 * WAITS: no.
 * Entry: the record of the pieces. Exit: 0 when all is over, else $FFFF.
 */
u16 EffectGustStep(u16 gust)
{
    u16 left;

    if (dec16(actor_kept_x + gust) == 0) {
        wr16(actor_kept_x + gust, 1);
        gust = EffectGustSend(gust);
    }
    left = EffectGustMove(gust);
    left = (u16)(left + rd16(actor_script_counters + gust));
    return left == 0 ? 0 : 0xFFFF;
}
