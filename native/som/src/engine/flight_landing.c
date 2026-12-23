/* The flight's landings: whether the ground allows one, and which map lies there. */
#include "engine/flight_parts.h"

#include "data/data.h"
#include "engine/flight_map.h"
#include "engine/flight_shows.h"
#include "engine/map_run.h"
#include "plus/world.h"

/*
 * @routine C0:8223 FlightChooseMap
 * WHAT IT DOES: Notes the map and the place in it for a square of the world.
 */
static void choose_map(int square)
{
    enum { MAP_BITS = 0x1FF, DOOR_IS_A_MAP = 0x8000, FACES_LEFT_ON_ARRIVAL = 3 };
    const WorldSquare *there = &data.world_maps[square];

    g.map_number = there->map_and_column & MAP_BITS;
    g.door_number = g.map_number | DOOR_IS_A_MAP;
    g.map_next_x = (u8)(there->map_and_column >> 9);
    g.map_next_y = there->row;
    g.leave_way = 0;
    g.arrive_facing = FACES_LEFT_ON_ARRIVAL;
}

/*
 * @routine C0:81ED FlightFindMapBelow
 * WHAT IT DOES: Chooses the map that lies below the flyer.
 * HOW: The world is 16 by 16 squares of 256 dots. They are numbered in blocks of 4 by 4, block after block.
 */
static void find_map_below(void)
{
    int across = g.world_x >> 8 & 0x0F;
    int down = g.world_y >> 8 & 0x0F;
    int block = (down >> 2) * 4 + (across >> 2);
    choose_map(block * 16 + (down & 3) * 4 + (across & 3));
}

/*
 * @routine C0:8159 FlightTryToLand
 * WHAT IT DOES: Tries to land where the flight is, and begins to if the ground is good for it.
 * HOW: The tiles 0xA0 to 0xAE of the world are the sunken land, which counts only when it is up, and 0xAF only when
 * the hovering thing is in the sky. For each of 4 by 4 parts of the world a table has a bit for each tile, set where
 * no landing is possible. While the view still changes its button counts as pressed anew, and the landing has to be tried
 * again. The view is the one from above already.
 */
void FlightTryToLand(void)
{
    enum { LAND_FIRST = 0xA0, LAND_LAST = 0xAF, PART_BYTES = 24 };

    u8 tile = plus_usual_field(FlightFieldAt(g.world_x, g.world_y));
    if (tile == LAND_LAST) {
        if (!(g.flight_kind & FLIGHT_HOVERING))
            return;
    } else if (tile >= LAND_FIRST && tile < LAND_LAST) {
        if (!(g.flight_kind & FLIGHT_LAND_UP))
            return;
    }

    int part = (g.world_y >> 10 & 3) * 4 + (g.world_x >> 10 & 3);
    if (data.landing_forbidden[part * PART_BYTES + (tile >> 3)] >> (tile & 7) & 1)
        return;

    if (g.flight_fade != VIEW_STAYS) {
        FlightPressView();
        return;
    }
    g.flight_spin = SPIN_DOWN;
    g.flight_spin_count = 0;
    find_map_below();
    g.map_arrival_kind = ARRIVAL_LANDING;
}

/*
 * @routine C0:824E FlightLandByItself
 * WHAT IT DOES: Ends a flight that goes by itself: the heroes come down on the map below, as if by a door.
 */
void FlightLandByItself(void)
{
    find_map_below();
    g.map_arrival_kind = 0;
    FlightEnterMap();
}

/*
 * @routine C0:8255 FlightEnterMap
 * WHAT IT DOES: Leaves the flight for the map that was chosen.
 */
void FlightEnterMap(void)
{
    flow_leave_for(MapRun);
}

/*
 * @routine C0:8260 FlightEnterSquare
 * WHAT IT DOES: Leaves the flight for the map of a given square of the world.
 */
void FlightEnterSquare(int square)
{
    choose_map(square);
    FlightEnterMap();
}
