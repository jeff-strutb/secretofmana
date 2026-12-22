/* The compass at the top of the screen during a flight. */
#include "som.h"

/*
 * @routine C1:FDB8 FlightCompassLoad
 * WHAT IT DOES: Loads the five tiles of the compass.
 * HOW: $A0 bytes from C7:FB00 go to $7000 of video memory, sprite tiles $100 to $104.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FlightCompassLoad(void)
{
    wr8(VMAIN, 0x80);
    wr16(VMADDL, 0x7000);
    wr16(DMAP7, 0x1801);
    wr16(A1T7L, 0xFB00);
    wr8(A1B7, 0xC7);
    wr16(DAS7L, 0x00A0);
    wr8(MDMAEN, 0x80);
}

/*
 * @routine C1:FDE4 FlightCompassDraw
 * WHAT IT DOES: Draws the parts of the compass that are in sight, the hovering thing behind them, and puts
 * the rest of the flight's sprites out of sight.
 * HOW: Eight marks stand round a circle of 1024 steps, 128 apart; the table at C1:FEE2 says where each
 * one's list is. The way from the heading to a mark is taken the shorter way round, and marks less than
 * 128 steps to either side are drawn. Sprites 64 to 83 are used. Nothing but the last step is done in
 * a flight that goes by itself or while bit 15 of $F1 is set. If all twenty sprites were in use, the
 * count of the rest would be 0 and the loop would go round 65536 times.
 * WAITS: as the hovering thing does when it is entered.
 * Entry: the heading in $F6. Exit: nothing.
 */
void FlightCompassDraw(void)
{
    enum {
        FIRST_SPRITE = 0x0100, END_SPRITE = 0x0150, OUT_OF_SIGHT = 0xE0FF,
        TABLE_END = 0x10, CIRCLE = 0x0400, HALF = 0x0200, IN_SIGHT = 0x80, LISTS_BANK = 0xC1
    };

    u16 sprite = FIRST_SPRITE;
    if (!(rd16(hold_marks) & 0x8000) && rd16(second_x_tile_or_flight_show) == 0) {
        wr16(work_a, 0);
        wr16(work_c, 0);
        wr16(sprite_high_table + 16, 0);
        wr16(sprite_high_table + 18, 0);
        u16 entry = rd16(work_c);
        do {
            u16 mark = rd16(compass_marks + entry);
            u16 stands_at = rd16(AT(LISTS_BANK, mark));
            wr16(scratch_a, stands_at);
            u16 heading = rd16(flight_heading);
            u16 away = (u16)(stands_at - heading);
            if (stands_at >= heading) {
                if (away >= HALF) {
                    away -= CIRCLE;
                }
            } else if (away < (u16)-HALF) {
                away += CIRCLE;
            }
            if (away < IN_SIGHT || away >= (u16)-IN_SIGHT) {
                sprite = FlightCompassDrawMark(away, mark, sprite);
            }
            entry = (u16)(rd16(work_c) + 2);
            wr16(work_c, entry);
        } while (entry < TABLE_END);
        sprite = FlightHoverUpdate(sprite);
    }

    u16 left = (u16)(END_SPRITE - sprite) >> 2;
    do {
        wr16(sprite_table + sprite, OUT_OF_SIGHT);
        sprite += 4;
    } while (--left != 0);
}

/*
 * @routine C1:FE58 FlightCompassDrawMark
 * WHAT IT DOES: Draws one mark of the compass, three or four sprites beside each other.
 * HOW: The middle of the mark is one and a half dots a step away from the middle of the screen, on line 16.
 * Marks between two main directions (bit 7 of their place) have four sprites, the others three. A
 * sprite across the left edge gets its ninth bit in the table at $0A00; one that is quite outside is left
 * out.
 * WAITS: no.
 * Entry: a the way from the heading to the mark, x its list, whose first word is at $00 already, y the
 * next free sprite as an offset. Exit: the next free sprite.
 */
u16 FlightCompassDrawMark(u16 away, u16 mark, u16 sprite)
{
    enum { MIDDLE = 0x80, BETWEEN = 0x80, LINE_16 = 0x1000, SPRITE_WIDTH = 8 };
    enum { LISTS_BANK = 0x01 };      /* its upper half shows the same ROM as that of bank C1 */

    mark += 2;
    wr16(scratch_c, away);
    u16 half = (u16)(away >> 1 | (away & 0x8000));
    half += rd16(scratch_c);
    wr16(scratch_c, (u16)(MIDDLE - half));

    u16 step;
    if (rd16(scratch_a) & BETWEEN) {
        wr16(scratch_e, 4);
        step = (u16)-16;
    } else {
        wr16(scratch_e, 3);
        step = (u16)-12;
    }
    do {
        u16 across = (u16)(step + rd16(scratch_c));
        wr16(scratch_c, across);
        bool over_edge = across >= (u16)-SPRITE_WIDTH;
        if (across < 0x0100 || over_edge) {
            if (over_edge) {
                u32 four_sprites = sprite_high_table + (sprite >> 4);
                u8 ninth_bit = (u8)(1 << ((sprite & 0x0C) >> 1));
                wr8(four_sprites, rd8(four_sprites) | ninth_bit);
            }
            wr16(sprite_table + sprite, (across & 0x00FF) | LINE_16);
            wr16(sprite_table + 2 + sprite, rd16(AT(LISTS_BANK, mark)));
            sprite += 4;
        }
        mark += 2;
        step = SPRITE_WIDTH;
    } while (dec16(scratch_e) != 0);
    return sprite;
}
