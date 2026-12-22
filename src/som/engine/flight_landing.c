/* The flight's landings: whether the ground allows one, and which map lies there. */
#include "som.h"

/*
 * @routine C0:8159 FlightTryToLand
 * WHAT IT DOES: Tries to land where the flight is, and begins to if the ground is good for it.
 * HOW: The tile of the world map under the flyer is looked up. Tiles $A0 to $AF
 * are the ground that comes out of the mist: $A0 to $AE only count when bit 7
 * of $E3 is set, $AF when bit 6 is, else no landing. For every sixteenth of the
 * world, 1024 dots square, a table has a bit for each tile, set where no landing is
 * possible. While the view still fades the press of R is made up, and the
 * landing has to be tried again. A landing goes to the view from above and
 * starts the spin down at $FE.
 * WAITS: no.
 * Entry: a not used. Exit: nothing.
 */
void FlightTryToLand(u16 a)
{
    enum { MIST_FIRST = 0xA0, MIST_LAST = 0xAF };

    (void)a;
    wr8(scratch_a, rd8(world_y + 1) & 0x0C);
    u8 part = rd8(world_x + 1) >> 2 & 3;
    part = (u8)((part | rd8(scratch_a)) << 3);
    wr8(scratch_a, part);
    u8 twice = (u8)(part << 1);
    wr16(scratch_a, (u16)(twice + rd8(scratch_a)));       /* 24 bytes for each part of the world */

    wr16(scratch_c, rd16(world_x) >> 3 & 0x1FF);
    u16 at = (u16)((rd16(world_y) >> 2 & 0xFE) << 8);
    at |= rd16(scratch_c);
    u16 tile = rd16(map_fields + at) & 0xFF;
    if (tile == MIST_LAST) {
        if (!(rd16(screen_effects) & 0x4000)) {
            return;
        }
    } else if (tile >= MIST_FIRST && tile < MIST_LAST) {
        if (!(rd16(screen_effects) & 0x8000)) {
            return;
        }
    }

    wr16(scratch_c, tile);
    u16 group = (u16)((tile >> 3) + rd16(scratch_a));
    wr8(scratch_a, rd8(landing_forbidden + group));
    u8 bit = rd8(scratch_c) & 7;
    if (rd8(scratch_a) >> bit & 1) {
        return;
    }

    if (rd8(flight_view) & 3) {
        set8(pads_pressed, 0x10);
        return;
    }
    u8 view = rd8(flight_view);
    if (!(view & 0x80)) {
        wr8(flight_view, view | 1);
    }
    wr8(flight_spin, 0x80);
    FlightFindMapBelow();
}

/*
 * @routine C0:81ED FlightFindMapBelow
 * WHAT IT DOES: Chooses the map that lies below the flyer, and how it is entered.
 * HOW: The world is 16 by 16 squares of 256 dots; the square's number is the row
 * times 16 plus the column. $E8 is set to 1, a sign for the map that is
 * entered.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FlightFindMapBelow(void)
{
    wr8(map_arrival_kind, 1);
    wr8(scratch_a, rd8(world_y + 1) & 0x0C);
    u8 square = (rd8(world_x + 1) & 0x0C) >> 2;
    square = (u8)((square | rd8(scratch_a)) << 4);
    wr8(scratch_a, square);
    wr8(scratch_b, 0);
    wr8(scratch_c, (u8)((rd8(world_y + 1) & 3) << 2));
    square = rd8(world_x + 1) & 3;
    square |= rd8(scratch_c);
    FlightChooseMap((u16)(square + rd16(scratch_a)));
}

/*
 * @routine C0:8223 FlightChooseMap
 * WHAT IT DOES: Notes the map and the place in it for a square of the world.
 * HOW: Three bytes for each square: nine bits of the map's number, for $DC and, with
 * bit 15 set, for $010E; the column in the upper seven bits of the second byte;
 * the row in the third. $E0 at $E0 is the way the heroes come in.
 * WAITS: no.
 * Entry: a the number of the square. Exit: nothing.
 */
void FlightChooseMap(u16 a)
{
    wr16(scratch_a, a);
    u16 square = rd16(scratch_a);
    bool carry = square >> 15;
    u16 entry = add16((u16)(square << 1), rd16(scratch_a), &carry);
    u16 map = rd16(world_maps + entry) & 0x1FF;
    wr16(map_number, map);
    wr16(door_number, map | 0x8000);
    wr8(map_next_x, rd8(world_maps + 1 + entry) >> 1);
    wr8(map_next_y, rd8(world_maps + 2 + entry));
    wr8(leave_way_and_facing, 0xE0);
}

/*
 * @routine C0:824E FlightLandByItself
 * WHAT IT DOES: Ends a flight without the creature: the heroes come down on the map below.
 * HOW: As a landing, but without the sign at $E8.
 * WAITS: as the main loop of the map does.
 * Entry: nothing. Exit: does not return.
 */
void FlightLandByItself(void)
{
    FlightFindMapBelow();
    wr8(map_arrival_kind, 0);
    FlightEnterMap();
}

/*
 * @routine C0:8255 FlightEnterMap
 * WHAT IT DOES: Leaves the flight for the map that was chosen.
 * HOW: The stack starts afresh and the map's main loop takes over.
 * WAITS: as the main loop of the map does.
 * Entry: nothing. Exit: does not return.
 */
void FlightEnterMap(void)
{
    stack_switch(0x01FF);
    MapRun();
}

/*
 * @routine C0:8260 FlightEnterSquare
 * WHAT IT DOES: Leaves the flight for the map of a given square of the world.
 * HOW: Looks the map up and goes to it.
 * WAITS: as the main loop of the map does.
 * Entry: a the number of the square. Exit: does not return.
 */
void FlightEnterSquare(u16 a)
{
    FlightChooseMap(a);
    MapRun();
}
