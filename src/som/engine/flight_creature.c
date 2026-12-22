/* The flight: the flying creature, put together from sprites frame by frame. */
#include "som.h"

/* The creature's parts, each with a swing of 0 to 15 at $0A40 and a place at $0A46. */
enum { PARTS = 6 };

/* Rows of the tables of pictures, by the direction of the flight. */
enum { AHEAD = 0, TURNING_BACK = 2, TURNING_ON = 4, FROM_FRONT = 6 };

enum { SPRITE_HIDDEN = 0xE0FF };    /* a place below the screen */

static bool from_front(void)
{
    return rd8(flight_facing_or_shake_y) == 4;
}

static void start_sprites(void)
{
    wr8(sprite_next, 0);
    wr8(sprite_next + 1, 0);
}

/*
 * @routine C0:9A91 FlightSendSprites
 * WHAT IT DOES: Sends the table of all sprites to the screen hardware.
 * HOW: Channel 7, $0220 bytes from $0800.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FlightSendSprites(void)
{
    wr16(OAMADDL, 0);
    wr16(A1T7L, PTR(sprite_table));
    wr16(DMAP7, 0x0400);
    wr8(A1B7, 0);
    wr16(DAS7L, 0x0220);
    wr8(MDMAEN, 0x80);
}

/*
 * @routine C0:9AB8 FlightDrawFlyer
 * WHAT IT DOES: Draws whoever flies: the creature, or the heroes without it.
 * HOW: The six parts of the creature move after their goals each frame, and the
 * goals change with the turn at $7A. Half of the parts are drawn in even
 * frames and half in odd ones; the frame that starts sets the count of sprites
 * to 0 and the other hides those left over. Seen from the front the halves and
 * the order are turned round.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FlightDrawFlyer(void)
{
    if (rd8(second_x_tile_or_flight_show) != 0) {
        u8 kind = rd8(flight_kind);
        if (!(kind & 6)) {
            if (!(kind & 1)) {
                FlightDrawHeroes();
            }
            return;
        }
    }
    if (rd8(arrival_plane_or_entering) != 0) {
        wr8(sprite_next, 0);
        FlightHideRestOfSprites();
        return;
    }
    u8 turn = rd8(flight_turn);
    if (turn != rd8(flight_turn_before)) {
        wr8(flight_turn_before, turn);
        FlightAimParts();
    } else {
        FlightMoveParts();
    }
    if (rd8(flight_view) & 0x80) {
        FlightDrawFromAbove();
        return;
    }

    if (rd8(flight_facing_or_shake_y) & 4) {
        wr8(work_a, FROM_FRONT);
        if (rd8(frame_counter) & 1) {
            start_sprites();
            FlightDrawPartFirst();
            FlightDrawPartSecond();
        } else {
            FlightDrawPartThird();
            FlightDrawPartFourth();
            FlightDrawPartFifth();
            FlightDrawPartLast();
            FlightHideRestOfSprites();
        }
        return;
    }
    turn = rd8(flight_turn);
    wr8(work_a, turn == 0 ? AHEAD : turn & 0x80 ? TURNING_BACK : TURNING_ON);
    if (rd8(frame_counter) & 1) {
        FlightDrawPartSecond();
        FlightDrawPartFirst();
        FlightHideRestOfSprites();
    } else {
        start_sprites();
        FlightDrawPartLast();
        FlightDrawPartFifth();
        FlightDrawPartFourth();
        FlightDrawPartThird();
    }
}

/*
 * @routine C0:9B4B FlightDrawPartFirst
 * WHAT IT DOES: Draws part 0 of the creature, seen along its flight.
 * HOW: Gives its offset from the part's place and the picture for the direction.
 * WAITS: no.
 * Entry: the row of pictures in $10. Exit: nothing.
 */
void FlightDrawPartFirst(void)
{
    wr16(scratch_i, 0xF0F4);
    u8 view = rd8(work_a);
    FlightDrawPart(rd16(creature_first_part_views + view), 0);
}

/*
 * @routine C0:9B5B FlightDrawPartFourth
 * WHAT IT DOES: Draws part 3 of the creature, seen along its flight.
 * HOW: As for part 0.
 * WAITS: no.
 * Entry: the row of pictures in $10. Exit: nothing.
 */
void FlightDrawPartFourth(void)
{
    wr16(scratch_i, 0xF8F8);
    u8 view = rd8(work_a);
    FlightDrawPart(rd16(creature_fourth_part_views + view), 3);
}

/*
 * @routine C0:9B6B FlightDrawPartFifth
 * WHAT IT DOES: Draws part 4 of the creature, seen along its flight.
 * HOW: As for part 0.
 * WAITS: no.
 * Entry: the row of pictures in $10. Exit: nothing.
 */
void FlightDrawPartFifth(void)
{
    wr16(scratch_i, 0xF8F8);
    u8 view = rd8(work_a);
    FlightDrawPart(rd16(creature_fifth_part_views + view), 4);
}

/*
 * @routine C0:9B7B FlightDrawPartSecond
 * WHAT IT DOES: Draws part 1 of the creature, seen along its flight.
 * HOW: It has two pictures, taken in turn for four frames each. From the front
 * it is a little higher.
 * WAITS: no.
 * Entry: the row of pictures in $10. Exit: nothing.
 */
void FlightDrawPartSecond(void)
{
    wr16(scratch_i, from_front() ? 0xF0F0 : 0xF6F0);
    u8 view = rd8(work_a);
    wr16(scratch_a, rd16(creature_second_part_views + view));
    FlightDrawPartInTurn(LO(rd16(frame_counter) >> 2), 1);
}

/*
 * @routine C0:9B9A FlightDrawPartThird
 * WHAT IT DOES: Draws part 2 of the creature, seen along its flight.
 * HOW: With up or down held it has two pictures, taken in turn for four frames
 * each, else the second one stays.
 * WAITS: no.
 * Entry: the row of pictures in $10. Exit: nothing.
 */
void FlightDrawPartThird(void)
{
    wr16(scratch_i, 0xF0F0);
    u8 view = rd8(work_a);
    wr16(scratch_a, rd16(creature_third_part_views + view));
    if ((rd16(pads_held + 1) & 0x000C) == 0) {
        FlightDrawPartPicture(2, 2);
        return;
    }
    FlightDrawPartInTurn(LO(rd16(frame_counter) >> 2), 2);
}

/*
 * @routine C0:9BB6 FlightDrawPartInTurn
 * WHAT IT DOES: Draws a part of the creature with one of two pictures.
 * HOW: Bit 1 of the count chooses.
 * WAITS: no.
 * Entry: a a count of frames, x the part, the list of the two pictures at $00.
 * Exit: nothing.
 */
void FlightDrawPartInTurn(u8 a, u8 x)
{
    FlightDrawPartPicture(x, a & 2);
}

/*
 * @routine C0:9BBA FlightDrawPartPicture
 * WHAT IT DOES: Draws a part of the creature with a picture from a list.
 * HOW: Reads the picture's pointer from the list.
 * WAITS: no.
 * Entry: x the part, y the offset in the list at $00. Exit: nothing.
 */
void FlightDrawPartPicture(u8 x, u8 y)
{
    FlightDrawPart(rd16(AT(0x00, rd16(scratch_a)) + y), x);
}

/*
 * @routine C0:9BBD FlightDrawPart
 * WHAT IT DOES: Draws a part of the creature at its place, seen along the flight.
 * HOW: The part's swing gives the height by a table of 16; the lift at $CF is taken
 * off. The part's place across is used as it is, or, from the front, at half
 * its distance from the middle.
 * WAITS: no.
 * Entry: a the picture in bank 0, y the part, its offset across and down in
 * $08 and $09. Exit: nothing.
 */
void FlightDrawPart(u16 a, u8 y)
{
    wr16(scratch_a, a);
    u8 swing = rd8(creature_swings + y);
    u8 down = (u8)(rd8(creature_part_heights + swing) + 0x50);
    down = (u8)(down - rd8(flight_creature_lift));
    wr8(scratch_i + 1, (u8)(down + rd8(scratch_i + 1)));

    u8 across = rd8(creature_places + y);
    if (from_front()) {
        u8 off_middle = (u8)(across - 0x80);
        off_middle = off_middle >> 1 | (off_middle & 0x80);
        across = (u8)(off_middle + 0x80);
    }
    wr8(scratch_i, (u8)(across + rd8(scratch_i)));
    wr8(work_c, 0);
    FlightPutSprites();
}

/* Which of three pictures the last part shows, by its swing; as an offset. */
static u8 last_part_picture(u32 table)
{
    u8 swing = rd8(creature_swings + 5);
    return (u8)(rd16(table + swing) << 1 & 7);
}

/*
 * @routine C0:9BEE FlightDrawPartLast
 * WHAT IT DOES: Draws part 5 of the creature, seen along its flight.
 * HOW: It has three pictures, chosen by its own swing; the first is held higher and
 * the other two at the same place.
 * WAITS: no.
 * Entry: the row of pictures in $10. Exit: nothing.
 */
void FlightDrawPartLast(void)
{
    u8 view = rd8(work_a);
    wr16(scratch_a, rd16(creature_last_part_views + view));
    u8 picture = last_part_picture(creature_last_part_frames);
    wr16(scratch_i, picture == 0 ? 0xF4FC : 0xFCFC);
    FlightDrawPart(rd16(AT(0x00, rd16(scratch_a)) + picture), 5);
}

/*
 * @routine C0:9C2B FlightPutSprites
 * WHAT IT DOES: Adds a picture made of small sprites to the table of sprites.
 * HOW: The first byte is the size, rows in the high digit and columns in the low
 * one; a word of tile and look for each sprite follows, row by row, 8 dots
 * apart. A picture of four columns is tilted by the number in $12: each column
 * is that much lower than the one before, the last but one step counting twice,
 * and the whole starts twice the number higher.
 * WAITS: no.
 * Entry: the picture's pointer in $00, its place in $08 and $09, the tilt in $12.
 * Exit: nothing.
 */
void FlightPutSprites(void)
{
    wr8(work_d, 0);
    wr8(scratch_n, rd8(scratch_i));
    wr8(scratch_o, rd8(scratch_i + 1));
    u8 size = rd8(AT(0x00, rd16(scratch_a)));
    u8 columns = size & 0x0F;
    wr8(scratch_k, columns);
    wr8(scratch_m, columns);
    if (columns == 4) {
        u8 tilt = rd8(work_c);
        wr8(work_d, tilt);
        u8 top = (u8)(rd8(scratch_i + 1) - tilt * 2);
        wr8(scratch_i + 1, top);
        wr8(scratch_o, top);
    }
    wr8(scratch_k + 1, size >> 4);

    u8 from = 1;
    u8 to = rd8(sprite_next);
    do {
        do {
            wr16(sprite_table + to, rd16(scratch_i));
            wr16(sprite_table + 2 + to, rd16(AT(0x00, rd16(scratch_a)) + from));
            to += 4;
            from += 2;
            wr8(scratch_i, (u8)(rd8(scratch_i) + 8));
            u8 tilt = rd8(work_d);
            if (tilt != 0) {
                wr8(scratch_i + 1, (u8)(tilt + rd8(scratch_i + 1)));
                if (rd8(scratch_m) == 3) {
                    tilt = rd8(work_d);
                    wr8(scratch_i + 1, (u8)(tilt + rd8(scratch_i + 1)));
                }
            }
        } while (dec8(scratch_m) != 0);
        wr8(scratch_i, rd8(scratch_n));
        wr8(scratch_m, rd8(scratch_k));
        u8 next_row = (u8)(rd8(scratch_o) + 8);
        wr8(scratch_o, next_row);
        wr8(scratch_i + 1, next_row);
    } while (dec8(scratch_k + 1) != 0);
    wr8(sprite_next, to);
}

/*
 * @routine C0:9CAB FlightClearSprites
 * WHAT IT DOES: Hides all sprites, sends that to the screen, and puts the creature's
 * parts straight to their places.
 * HOW: All 128 sprites go below the screen and their high bits are cleared, with
 * the 32 bytes after them.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FlightClearSprites(void)
{
    for (u32 at = 0; at < 0x200; at += 4) {
        wr16(sprite_table + at, SPRITE_HIDDEN);
    }
    for (int i = 0x3F; i >= 0; i--) {
        wr8(sprite_high_table + (u32)i, 0);
    }
    FlightSendSprites();
    start_sprites();
    FlightPlaceParts();
}

/*
 * @routine C0:9CEF FlightCreatureSetUp
 * WHAT IT DOES: Makes the creature ready at the start of a flight.
 * HOW: Hides the sprites, gives the six parts their swings, one after the other so
 * that a wave runs through the body, and says that it flies straight on.
 * WAITS: no.
 * Entry: nothing. Exit: a 0.
 */
u16 FlightCreatureSetUp(void)
{
    FlightClearSprites();
    for (u8 i = 0; i < PARTS; i += 2) {
        wr16(creature_swings + i, rd16(creature_first_swings + i));
    }
    wr16(flight_turn, 0);
    return 0;
}

/*
 * @routine C0:9D0A FlightMoveParts
 * WHAT IT DOES: Moves the creature's parts towards their goals and lets them swing.
 * HOW: Each place at $0A46 goes at most 2 dots a frame to its goal at $0A4C. The
 * swings go on every fourth frame with up or down held, else every sixth, which
 * the hardware's division finds while the parts move: the first part's swing
 * counts up, the others' down, all of them 0 to 15.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FlightMoveParts(void)
{
    wr8(WRDIVL, rd8(frame_counter));
    wr8(WRDIVH, 0);
    wr8(WRDIVB, rd8(pads_held + 1) & 0x0C ? 4 : 6);

    for (int part = PARTS - 1; part >= 0; part--) {
        u32 goal = creature_goals + (u32)part;
        u8 place = rd8(creature_places + (u32)part);
        u8 wanted = rd8(goal);
        if (place == wanted) {
            continue;
        }
        if (place > wanted) {
            place -= 2;
            if (place < rd8(goal)) {
                place = rd8(goal);
            }
        } else {
            place += 2;
            if (place >= rd8(goal)) {
                place = rd8(goal);
            }
        }
        wr8(creature_places + (u32)part, place);
    }

    if (rd8(RDMPYL) != 0) {
        return;
    }
    wr8(creature_swings, (u8)(rd8(creature_swings) + 1) & 0x0F);
    for (u8 part = PARTS - 1; part != 0; part--) {
        wr8(creature_swings + part, (u8)(rd8(creature_swings + part) - 1) & 0x0F);
    }
}

/*
 * @routine C0:9D67 FlightPlaceParts
 * WHAT IT DOES: Puts the creature's parts at their goals at once.
 * HOW: Looks the goals up and copies them.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FlightPlaceParts(void)
{
    FlightAimParts();
    for (int part = PARTS - 1; part >= 0; part--) {
        wr8(creature_places + (u32)part, rd8(creature_goals + (u32)part));
    }
}

/*
 * @routine C0:9D78 FlightAimParts
 * WHAT IT DOES: Sets the goals of the creature's parts for the turn it makes.
 * HOW: A table has six places each for straight on, for one turn and for the
 * other, and the same three again for the view from above, where the parts go
 * there at once. Seen from the front the two turns change places.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FlightAimParts(void)
{
    enum { ROW_FROM_ABOVE = 3 };
    u8 turn = rd8(flight_turn_before);
    u8 row = 0;
    if (turn != 0) {
        if (rd8(flight_facing_or_shake_y) & 4) {
            turn ^= 0xFE;
        }
        row = turn & 0x80 ? 2 : 1;
    }
    if (rd8(flight_view) & 0x80) {
        row += ROW_FROM_ABOVE;
    }
    for (int part = PARTS - 1; part >= 0; part--) {
        u8 goal = rd8(creature_part_goals + (u32)(row * PARTS + part));
        wr8(creature_goals + (u32)part, goal);
        if (rd8(flight_view) & 0x80) {
            wr8(creature_places + (u32)part, goal);
        }
    }
}

/*
 * @routine C0:9DE9 FlightHideRestOfSprites
 * WHAT IT DOES: Hides the sprites that were not used this time.
 * HOW: From the count at $7C up to the 64th sprite, which is as far as the flight
 * uses the table. With a count of 0 it hides all 64.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FlightHideRestOfSprites(void)
{
    u8 at = rd8(sprite_next);
    do {
        wr16(sprite_table + at, SPRITE_HIDDEN);
        at += 4;
    } while (at != 0);
}
