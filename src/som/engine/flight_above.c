/* The flight: the creature seen from straight above, low over the ground. */
#include "som.h"

static bool from_front(void)
{
    return rd8(flight_facing_or_shake_y) == 4;
}

/* An offset moved to one side or the other while the creature turns. */
static u16 lean(u16 offset, u8 by)
{
    u8 turn = rd8(flight_turn);
    if (turn == 0) {
        return offset;
    }
    return (u16)(turn & 0x80 ? offset - by : offset + by);
}

/*
 * @routine C0:9F02 FlightDrawFromAbove
 * WHAT IT DOES: Draws the creature seen from straight above.
 * HOW: The turn at $7A chooses the row of pictures and the tilt of the wide ones, 1 or
 * minus 1. Half of the parts are drawn in even frames and half in odd ones, the
 * odd ones hiding the sprites left over.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FlightDrawFromAbove(void)
{
    wr8(work_c, 0);
    u8 view = 6;
    if (!(rd8(flight_facing_or_shake_y) & 4)) {
        u8 turn = rd8(flight_turn);
        if (turn == 0) {
            view = 0;
        } else if (turn & 0x80) {
            wr8(work_c, 0xFF);
            view = 2;
        } else {
            wr8(work_c, 1);
            view = 4;
        }
    }
    wr8(work_a, view);
    if (rd8(frame_counter) & 1) {
        FlightDrawSecondFromAbove();
        FlightDrawFirstFromAbove();
        FlightHideRestOfSprites();
        return;
    }
    wr8(sprite_next, 0);
    wr8(sprite_next + 1, 0);
    FlightDrawLastFromAbove();
    FlightDrawFifthFromAbove();
    FlightDrawFourthFromAbove();
    FlightDrawThirdFromAbove();
}

/*
 * @routine C0:9F4E FlightDrawFirstFromAbove
 * WHAT IT DOES: Draws part 0 of the creature, seen from above.
 * HOW: The part lies before the middle of the screen, or after it when the
 * creature comes towards the viewer.
 * WAITS: no.
 * Entry: the row of pictures in $10. Exit: nothing.
 */
void FlightDrawFirstFromAbove(void)
{
    wr16(scratch_i, from_front() ? 0x08F8 : 0xE0F8);
    u8 view = rd8(work_a);
    FlightDrawAbovePart(rd16(creature_first_part_above + view), 0);
}

/*
 * @routine C0:9F68 FlightDrawFourthFromAbove
 * WHAT IT DOES: Draws part 3 of the creature, seen from above.
 * HOW: As for part 0, on the other side of the middle.
 * WAITS: no.
 * Entry: the row of pictures in $10. Exit: nothing.
 */
void FlightDrawFourthFromAbove(void)
{
    wr16(scratch_i, from_front() ? 0xF0FC : 0x08FC);
    u8 view = rd8(work_a);
    FlightDrawAbovePart(rd16(creature_fourth_part_above + view), 3);
}

/*
 * @routine C0:9F81 FlightDrawFifthFromAbove
 * WHAT IT DOES: Draws part 4 of the creature, seen from above.
 * HOW: Next to part 3, moved by a dot to the side while the creature turns.
 * WAITS: no.
 * Entry: the row of pictures in $10. Exit: nothing.
 */
void FlightDrawFifthFromAbove(void)
{
    wr16(scratch_i, from_front() ? 0xECFC : lean(0x0CFC, 1));
    u8 view = rd8(work_a);
    FlightDrawAbovePart(rd16(creature_fifth_part_above + view), 4);
}

/*
 * @routine C0:9FA6 FlightDrawSecondFromAbove
 * WHAT IT DOES: Draws part 1 of the creature, seen from above.
 * HOW: Moved by a dot to the side while the creature turns. It has two pictures,
 * taken in turn for four frames each.
 * WAITS: no.
 * Entry: the row of pictures in $10. Exit: nothing.
 */
void FlightDrawSecondFromAbove(void)
{
    wr16(scratch_i, from_front() ? 0x00F0 : lean(0xF0F0, 1));
    u8 view = rd8(work_a);
    wr16(scratch_a, rd16(creature_second_part_above + view));
    FlightDrawAboveInTurn(LO(rd16(frame_counter) >> 2), 1);
}

/*
 * @routine C0:9FD3 FlightDrawThirdFromAbove
 * WHAT IT DOES: Draws part 2 of the creature, seen from above.
 * HOW: With up or down held it has two pictures, taken in turn for four frames
 * each, else the second one stays.
 * WAITS: no.
 * Entry: the row of pictures in $10. Exit: nothing.
 */
void FlightDrawThirdFromAbove(void)
{
    wr16(scratch_i, from_front() ? 0xF4F0 : 0xFCF0);
    u8 view = rd8(work_a);
    wr16(scratch_a, rd16(creature_third_part_above + view));
    if ((rd16(pads_held + 1) & 0x000C) == 0) {
        FlightDrawAbovePicture(2, 2);
        return;
    }
    FlightDrawAboveInTurn(LO(rd16(frame_counter) >> 2), 2);
}

/*
 * @routine C0:9FF8 FlightDrawAboveInTurn
 * WHAT IT DOES: Draws a part of the creature, seen from above, with one of two pictures.
 * HOW: Bit 1 of the count chooses.
 * WAITS: no.
 * Entry: a a count of frames, x the part, the list of the two pictures at $00.
 * Exit: nothing.
 */
void FlightDrawAboveInTurn(u8 a, u8 x)
{
    FlightDrawAbovePicture(x, a & 2);
}

/*
 * @routine C0:9FFC FlightDrawAbovePicture
 * WHAT IT DOES: Draws a part of the creature, seen from above, with a picture from a list.
 * HOW: Reads the picture's pointer from the list.
 * WAITS: no.
 * Entry: x the part, y the offset in the list at $00. Exit: nothing.
 */
void FlightDrawAbovePicture(u8 x, u8 y)
{
    FlightDrawAbovePart(rd16(AT(0x00, rd16(scratch_a)) + y), x);
}

/*
 * @routine C0:9FFF FlightDrawAbovePart
 * WHAT IT DOES: Draws a part of the creature at its place, seen from above.
 * HOW: Here the swing moves the part from side to side by a table of 16, the other
 * way round in one of the two turns. Its height on the screen is fixed.
 * WAITS: no.
 * Entry: a the picture in bank 0, y the part, its offset across and down in
 * $08 and $09, the tilt in $12. Exit: nothing.
 */
void FlightDrawAbovePart(u16 a, u8 y)
{
    wr16(scratch_a, a);
    u8 swing = rd8(creature_swings + y);
    u8 shift = rd8(creature_part_shifts + swing);
    if (!from_front() && rd8(flight_turn) & 0x80) {
        shift = (u8)-shift;
    }
    u8 across = (u8)(shift + rd8(creature_places + y));
    wr8(scratch_i, (u8)(across + rd8(scratch_i)));
    wr8(scratch_i + 1, (u8)(0x70 + rd8(scratch_i + 1)));
    FlightPutSprites();
}

/*
 * @routine C0:A02C FlightDrawLastFromAbove
 * WHAT IT DOES: Draws part 5 of the creature, seen from above.
 * HOW: It has three pictures, chosen by its own swing, and is moved by two dots to
 * the side while the creature turns.
 * WAITS: no.
 * Entry: the row of pictures in $10. Exit: nothing.
 */
void FlightDrawLastFromAbove(void)
{
    u8 view = rd8(work_a);
    wr16(scratch_a, rd16(creature_last_part_above + view));
    u8 swing = rd8(creature_swings + 5);
    u8 picture = (u8)(rd16(creature_last_frames_above + swing) << 1 & 7);
    wr16(scratch_i, from_front() ? 0xE8FC : lean(0x10FC, 2));
    FlightDrawAbovePart(rd16(AT(0x00, rd16(scratch_a)) + picture), 5);
}
