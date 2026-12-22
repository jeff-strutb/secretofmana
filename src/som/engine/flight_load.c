/* Loading what a flight shows: the ground, the creature, the colours and the horizon. */
#include "som.h"

/* Bits of $E3 while $8C says that the flight goes by itself; with none of them the heroes fly without
   the creature. In a flight by the pad the top two bits choose the look of the sunken land. */
enum { SHOW_WITH_CREATURE = 0x0F };

enum { STEP_AFTER_HIGH = 0x80, WORDS_TO_VIDEO = 0x1801, CHANNEL_7 = 0x80 };

/* Is this the flight in which the heroes are thrown through the air? */
static bool heroes_alone(void)
{
    if (rd8(second_x_tile_or_flight_show) == 0) {
        return false;
    }
    return (rd8(flight_kind) & SHOW_WITH_CREATURE) == 0;
}

/*
 * @routine C1:F828 FlightLoadPictures
 * WHAT IT DOES: Loads all pictures and colours of a flight.
 * HOW: The ground, the creature or the heroes, the colours, the hovering thing, then the colours go to
 * the screen and the horizon's layers are laid out.
 * WAITS: no.
 * Entry: the kind of flight in $8C and $E3. Exit: nothing.
 */
void FlightLoadPictures(void)
{
    FlightLoadGround();
    FlightLoadFlyer();
    FlightLoadColours();
    FlightHoverLoad();
    FlightSendAllColours();
    FlightLoadHorizon();
}

/*
 * @routine C1:F83C FlightLoadGround
 * WHAT IT DOES: Loads the 256 tiles of the ground seen from the air.
 * HOW: In ROM a dot has only its low four bits, two dots a byte, 32 bytes a tile from C6:0000 on. The high
 * four are the same for a whole tile: the table at C6:7D80 has them, half a byte a tile, spread out to
 * a byte each at $0600 first. The dots go into the high bytes of video memory from $0000 on. Then the
 * moving pictures are kept.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FlightLoadGround(void)
{
    enum { TILE_BYTES = 0x20, GROUND_BANK = 0xC6, PAGES = 0x20 };

    u8 pair = 0;
    u8 tile = 0;
    do {
        u8 rows = rd8(flight_tile_rows + pair);
        wr8(screen_palettes + tile, (u8)(rows << 4));
        tile++;
        wr8(screen_palettes + tile, rows & 0xF0);
        pair++;
        tile++;
    } while (tile != 0);

    wr8(scratch_e, rd8(screen_palettes));
    wr8(scratch_d, 0);
    wr8(scratch_a, 0);
    wr8(scratch_b, 0);
    wr8(VMADDL, 0);
    wr8(VMADDH, 0);
    wr8(scratch_c, GROUND_BANK);
    wr8(VMAIN, STEP_AFTER_HIGH);

    u8 left = TILE_BYTES;
    u8 at = 0;
    do {
        do {
            u8 dots = rd8(rd24(scratch_a) + at);
            wr8(VMDATAH, (dots & 0x0F) | rd8(scratch_e));
            wr8(VMDATAH, dots >> 4 | rd8(scratch_e));
            if (--left == 0) {
                u8 next = inc8(scratch_d);
                wr8(scratch_e, rd8(screen_palettes + next));
                left = TILE_BYTES;
            }
            at++;
        } while (at != 0);
        inc8(scratch_b);
    } while (rd8(scratch_b) < PAGES);
    FlightKeepGroundPictures();
}

/*
 * @routine C1:F8A7 FlightLoadFlyer
 * WHAT IT DOES: Loads the sprite tiles of the creature that carries the heroes, or of the heroes alone.
 * HOW: The registers of the DMA channel come from a table at C1:F8DE: $1000 bytes from C6:3000. In the
 * flight without the creature the heroes' own pictures are made instead.
 * WAITS: no.
 * Entry: the kind of flight in $8C and $E3. Exit: nothing.
 */
void FlightLoadFlyer(void)
{
    enum { SPRITES_AT_6000_BIGGER = 0x03, SPRITE_TILES_HIGH = 0x60, CHANNEL_REGISTERS = 7 };

    wr8(OBSEL, SPRITES_AT_6000_BIGGER);
    if (heroes_alone()) {
        FlightLoadHeroes();
        return;
    }
    wr8(VMAIN, STEP_AFTER_HIGH);
    wr8(VMADDL, 0);
    wr8(VMADDH, SPRITE_TILES_HIGH);
    for (int i = 0; i < CHANNEL_REGISTERS; i++) {
        wr8(DMAP7 + i, rd8(flight_creature_dma + i));
    }
    wr8(MDMAEN, CHANNEL_7);
}

/*
 * @routine C1:F8E5 FlightLoadColoursFar
 * WHAT IT DOES: Door for other banks to the loading of a flight's colours.
 * HOW: A near call and a far return.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FlightLoadColoursFar(void)
{
    FlightLoadColours();
}

/*
 * @routine C1:F8E9 FlightLoadColours
 * WHAT IT DOES: Loads the colours of a flight into work RAM.
 * HOW: 15 rows of 15 colours from C6:7E00, or from C6:4840 when bit 6 of $E3 is set. A copy without red
 * goes to $7E:DE00. Bit 0 of $F5 and the top two bits of $F4 are cleared. For the heroes alone their
 * own colours follow.
 * WAITS: no.
 * Entry: the kind of flight in $8C and $E3. Exit: nothing.
 */
void FlightLoadColours(void)
{
    enum { COLOURS = 15, USUAL = 0x7E00, OTHER = 0x4840, OTHER_LOOK = 0x4000, NO_RED = 0xFFE0, END = 0x01E0 };

    wr16(scratch_a, COLOURS);
    u16 from = rd16(screen_effects) & OTHER_LOOK ? OTHER : USUAL;
    wr16(screen_palettes, 0);
    wr16(map_colours, 0);
    u16 to = 2;
    do {
        u16 colour = rd16(flight_ground_tiles + from);
        wr16(screen_palettes + to, colour);
        wr16(map_colours + to, colour & NO_RED);
        to += 2;
        if (dec16(scratch_a) == 0) {
            to += 2;
            wr16(scratch_a, COLOURS);
        }
        from += 2;
    } while (to < END);
    clear8(frame_counter + 1, 0x01);
    clear8(frame_counter, 0xC0);
    if (heroes_alone()) {
        FlightLoadHeroColours();
    }
}

/*
 * @routine C1:F944 FlightSendAllColours
 * WHAT IT DOES: Sends all 256 colours from work RAM to the screen.
 * HOW: DMA of $200 bytes from $0600.
 * WAITS: no; the screen must be off.
 * Entry: nothing. Exit: nothing.
 */
void FlightSendAllColours(void)
{
    enum { BYTES_TO_COLOURS = 0x2200, ALL_COLOURS = 0x0200 };

    wr8(CGADD, 0);
    wr16(A1T7L, PTR(screen_palettes));
    wr16(DMAP7, BYTES_TO_COLOURS);
    wr8(A1B7, 0);
    wr16(DAS7L, ALL_COLOURS);
    wr8(MDMAEN, CHANNEL_7);
}

/*
 * @routine C1:F96A FlightLoadHorizon
 * WHAT IT DOES: Empties the maps of the two horizon layers, gives their rows colours and loads their tiles.
 * HOW: $1000 zeros go to $5000. Then the high bytes of six strips of the maps at $5800 and $5C00 are
 * filled with one value each, by a list at C1:F9F2 of five bytes: value, place, count. $1000 bytes of
 * tiles go from C6:2000 to $4000.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FlightLoadHorizon(void)
{
    enum {
        SAME_WORD = 0x1809, SAME_HIGH_BYTE = 0x1908, MAPS = 0x5000,
        STRIP = 5, LIST_END = 0x1E,
        TILES_BANK = 0xC6, TILES_FROM = 0x2000, TILES_TO = 0x4000, TILES_BYTES = 0x1000
    };

    wr8(VMAIN, STEP_AFTER_HIGH);
    wr8(A1B7, 0);
    wr16(A1T7L, PTR(scratch_a));
    wr16(DMAP7, SAME_WORD);
    wr16(scratch_a, 0);
    wr16(VMADDL, MAPS);
    wr16(DAS7L, 0x1000);
    wr8(MDMAEN, CHANNEL_7);

    wr16(DMAP7, SAME_HIGH_BYTE);
    for (u8 strip = 0; strip < LIST_END; strip += STRIP) {
        wr16(scratch_a, rd16(flight_horizon_strips + strip));
        wr16(VMADDL, rd16(flight_horizon_strips + 1 + strip));
        wr16(DAS7L, rd16(flight_horizon_strips + 3 + strip));
        wr8(MDMAEN, CHANNEL_7);
    }

    wr8(VMAIN, STEP_AFTER_HIGH);
    wr8(A1B7, TILES_BANK);
    wr16(VMADDL, TILES_TO);
    FlightSendByDma(WORDS_TO_VIDEO, TILES_FROM, TILES_BYTES);
}

/*
 * @routine C1:F9E1 FlightSendByDma
 * WHAT IT DOES: Sends bytes by DMA channel 7.
 * HOW: Sets the way, the address and the count, and starts the channel.
 * WAITS: no.
 * Entry: a the way and the register, x the address, y the count; the bank is set already. Exit: nothing.
 */
void FlightSendByDma(u16 way, u16 from, u16 bytes)
{
    wr16(DMAP7, way);
    wr16(A1T7L, from);
    wr16(DAS7L, bytes);
    wr8(MDMAEN, CHANNEL_7);
}

/* Fetches the high bytes from a place in video memory. The register gives what was read before, so it
   is read once for nothing. */
static void fetch_from(u16 from)
{
    wr16(VMADDL, from);
    (void)rd8(RDVRAMH);
    wr8(MDMAEN, CHANNEL_7);
}

/*
 * @routine C1:FA10 FlightKeepGroundPictures
 * WHAT IT DOES: Takes the tiles of the ground that change during a flight back from video memory.
 * HOW: 64 tiles from $2C00, the moving pictures, go to $7E:F000. Two groups of 16 tiles, $3C00 and $2800,
 * the sunken land and what lies over it, go to $7E:E800 and $7E:EC00; with bit 7 of $E3 set the other
 * way round. Their last tiles are put right, and the group at $7E:EC00 is sent to $2800.
 * WAITS: no.
 * Entry: the kind of flight in $E3. Exit: nothing.
 */
void FlightKeepGroundPictures(void)
{
    enum {
        KEEP_BANK = 0x7E, HIGH_BYTES_BACK = 0x3A80, HIGH_BYTES_TO_VIDEO = 0x1900,
        MOVING = 0x2C00, MOVING_KEPT = 0xF000, MOVING_BYTES = 0x1000,
        GROUP_FIRST = 0x3C00, GROUP_SECOND = 0x2800, FIRST_KEPT = 0xE800, SECOND_KEPT = 0xEC00,
        GROUP_BYTES = 0x0400, TURNED_ROUND = 0x8000
    };

    wr8(VMAIN, STEP_AFTER_HIGH);
    wr8(A1B7, KEEP_BANK);
    wr16(DMAP7, HIGH_BYTES_BACK);
    wr16(DAS7L, MOVING_BYTES);
    wr16(A1T7L, MOVING_KEPT);
    fetch_from(MOVING);

    wr16(DAS7L, GROUP_BYTES);
    wr16(A1T7L, FIRST_KEPT);
    fetch_from(rd16(screen_effects) & TURNED_ROUND ? GROUP_SECOND : GROUP_FIRST);

    wr16(DAS7L, GROUP_BYTES);
    wr16(A1T7L, SECOND_KEPT);
    fetch_from(rd16(screen_effects) & TURNED_ROUND ? GROUP_FIRST : GROUP_SECOND);

    FlightSettleLastTile();
    wr16(DMAP7, HIGH_BYTES_TO_VIDEO);
    wr16(DAS7L, GROUP_BYTES);
    wr16(A1T7L, SECOND_KEPT);
    wr16(VMADDL, GROUP_SECOND);
    wr8(MDMAEN, CHANNEL_7);
}

/*
 * @routine C1:FAAF FlightSettleLastTile
 * WHAT IT DOES: Puts the last tile of the two kept groups of ground right for the kind of flight.
 * HOW: By the whole of $E3: for $80 and $40 the second group gets the first one's tile, for $02 the first
 * gets the second one's, for $84 they change places. Else nothing. 64 bytes, from the end down.
 * WAITS: no.
 * Entry: the kind of flight in $E3. Exit: nothing.
 */
void FlightSettleLastTile(void)
{
    enum { LAST_WORD = 0x3E };

    switch (rd8(flight_kind)) {
    case 0x80:
    case 0x40:
        for (int at = LAST_WORD; at >= 0; at -= 2) {
            wr16(band_window_edges + 64 + at, rd16(object_count_or_ground + 960 + at));
        }
        break;
    case 0x02:
        for (int at = LAST_WORD; at >= 0; at -= 2) {
            wr16(object_count_or_ground + 960 + at, rd16(band_window_edges + 64 + at));
        }
        break;
    case 0x84:
        for (int at = LAST_WORD; at >= 0; at -= 2) {
            u16 second = rd16(band_window_edges + 64 + at);
            wr16(band_window_edges + 64 + at, rd16(object_count_or_ground + 960 + at));
            wr16(object_count_or_ground + 960 + at, second);
        }
        break;
    default:
        break;
    }
}
