/* Setting a map up: its header, the interrupts, the colours of its objects, its first event. */
#include "som.h"

/* The header of a map in bank C8: eight bytes, then the list of its objects. */
enum {
    HEADER_BANK = 0xC8,
    HEADER_BYTES = 8,
    OBJECT_BYTES = 8,
    TILES = 0,
    COLOURS = 1,
    BLOCKS = 2,
    EVENT_FIELDS = 3,
    PLACE_FLAGS = 4,
    LOOK_FLAGS = 5,
    LOOK_NUMBER = 6,
    OBJECT_COLOURS = 7
};

static u8 header_byte(u8 at)
{
    return rd8(rd24(work_n) + at);
}

/*
 * @routine C0:BC0B MapSetUp
 * WHAT IT DOES: Makes everything ready for a map that is entered.
 * HOW: Calls the setting up of each part in turn, empties the sprites and starts
 * the fade in at brightness 0. Then the first layer's scroll, the place of the
 * line interrupt (dot 184 of line 196) and the logo's state, which is the low two
 * bits of $E8, are set. Without a door number in $010E one more call follows.
 * WAITS: no.
 * Entry: the map's number in $DC, the place in $DE and $DF. Exit: nothing.
 */
void MapSetUp(void)
{
    enum { SPRITE_BYTES = 0x0200 };

    MapSetInterrupts();
    MapReadHeader();
    MapEnter();
    MapScreenSetUpFar();
    MapSetScreenModeFar();
    MapDriftSetUpFar();
    PartyEnterMap();
    ObjectPlacesStart();
    (void)ScreenHealthRebuildFar();
    (void)SpriteTableClear();
    wr16(sprites_before, SPRITE_BYTES);
    ScreenFadeFromTo(0x0F00, 0x0101);
    ScreenWindowColoursFar();
    wr8(text_status, 0);
    clear8(flight_kind, 0x0F);

    wr8(BG1HOFS, rd8(layer_1_shown_x));
    wr8(BG1HOFS, 0);
    wr8(BG1VOFS, rd8(layer_1_shown_y));
    wr8(BG1VOFS, 0);
    wr8(logo_stage, rd8(map_arrival_kind) & 0x03);
    wr8(HTIMEL, 184);
    wr8(HTIMEH, 0);
    wr8(VTIMEL, 196);
    wr8(VTIMEH, 0);

    u8 door = rd8(door_number);
    door |= rd8(door_number + 1);
    if (door == 0) {
        MapBandSetUp();
    }
    StatusDoorFightReset();
}

/*
 * @routine C0:BC85 MapSetInterrupts
 * WHAT IT DOES: Puts the two jumps to the map's interrupt routines in place.
 * HOW: Eight bytes from the ROM to $0100, where the interrupts lead: a far jump for
 * the vertical blank and one for the line interrupt.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MapSetInterrupts(void)
{
    for (int i = 7; i >= 0; i--) {
        wr8(vertical_blank_jump + (u32)i, rd8(map_interrupt_jumps + (u32)i));
    }
}

/*
 * @routine C0:BC9B MapClearVariables
 * WHAT IT DOES: Clears the variables of the map in the direct page, $02 to $CF.
 * HOW: Words from the end. $00 and $01 are not cleared.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MapClearVariables(void)
{
    for (u8 at = 0xCE; at != 0; at = (u8)(at - 2)) {
        wr16(DP(scratch_a, at), 0);
    }
}

/*
 * @routine C0:BEAA EventStartOnArrival
 * WHAT IT DOES: Starts the event that belongs to entering a map, if it has one.
 * HOW: While $CF00 is 0 a map with fights is made one without: bit 7 of $ED is
 * cleared, $EC82 gets the byte at $E882 and $EC83 a 4. $4D becomes the lowest number
 * of a field that has an event: 192 less the two low bits of $B8. Bit 2 of $B8 says
 * that the map has an event on arrival; it is the first of the map's list. It is
 * left out when $E8 has bit 7 or both its low bits, as after being taken back.
 * WAITS: no.
 * Entry: y only handed on. Exit: a and y as the event or the last look left them.
 */
struct r_a8_y8 EventStartOnArrival(u8 y)
{
    enum { FIGHTS_HERE = 0x80, HAS_ARRIVAL_EVENT = 0x04, FIELDS_END = 0xC0 };

    if (rd8(event_flags) == 0) {
        u8 kind = rd8(map_has_fights);
        if (kind & FIGHTS_HERE) {
            wr8(map_has_fights, kind & 0x7F);
            wr8(fourth_enemy_body_tile_bank, rd8(second_enemy_body_tile_bank));
            wr8(fourth_enemy_body_pieces, 4);
        }
    }
    u8 event_fields = rd8(map_header_marks) & 0x03;
    wr8(event_field_first, (u8)(FIELDS_END - event_fields));
    if (!(rd8(map_header_marks) & HAS_ARRIVAL_EVENT)) {
        return (struct r_a8_y8){ 0, y };
    }
    u8 arrival = rd8(map_arrival_kind);
    if (arrival & 0x80) {
        return (struct r_a8_y8){ arrival, y };
    }
    arrival &= 0x03;
    if (arrival == 3) {
        return (struct r_a8_y8){ arrival, y };
    }
    u16 map = (u16)(rd16(map_number) << 1);
    u16 list = rd16(map_event_lists + map);
    u16 event = rd16(layer_movements + list) & 0x0FFF;
    struct r_a16_y16_v left = EventStartFar(event, y, false);
    return (struct r_a8_y8){ LO(left.a), LO(left.y) };
}

/*
 * @routine C0:C45D MapNothingForFields
 * WHAT IT DOES: Nothing: an empty place for work on the header's fourth byte.
 * HOW: Returns at once.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MapNothingForFields(void)
{
}

/*
 * @routine C0:C45E MapLoadPictures
 * WHAT IT DOES: Loads the colours and the tiles of the map again.
 * HOW: Looks the header up by the map's number, puts its second byte at $1B and
 * its first at $1C and calls the loader.
 * WAITS: no.
 * Entry: the map's number in $DC. Exit: nothing.
 */
void MapLoadPictures(void)
{
    u16 map = (u16)(rd16(map_number) << 1);
    wr16(work_n, rd16(map_headers + map));
    wr8(work_p, HEADER_BANK);
    wr8(work_l, header_byte(COLOURS));
    wr8(work_m, header_byte(TILES));
    (void)MapLoadTilesAndColours();
}

/*
 * @routine C0:C481 MapReadHeader
 * WHAT IT DOES: Reads the header of a map and loads what it names.
 * HOW: The pointer to the header is kept at $1D. Its eight bytes go, one after the
 * other, to the routines and the variables they are for; when the top bits of the
 * sixth are 01, $99, with which the ring menu is called, becomes 8. The objects of the map
 * follow the header, eight bytes each; how many there are comes from where the
 * next map's header begins.
 * WAITS: no.
 * Entry: the map's number in $DC. Exit: nothing.
 */
void MapReadHeader(void)
{
    u16 map = (u16)(rd16(map_number) << 1);
    wr16(work_n, rd16(map_headers + map));
    u16 next_header = rd16(map_headers + 2 + map);
    wr8(work_p, HEADER_BANK);

    wr8(map_header_marks, header_byte(EVENT_FIELDS));
    wr8(work_l, header_byte(COLOURS));
    wr8(work_m, header_byte(TILES));
    u16 last = MapLoadTilesAndColours();
    last = MapPicturesSetUp(last);
    last = MapTilesSetUp(last);

    u8 value = header_byte(COLOURS);
    wr8(work_m, value);
    last = MapColourMotionBegin(W(HI(last), value));
    value = header_byte(BLOCKS);
    wr8(work_m, value);
    MapLoadTiles(W(HI(last), value));

    (void)header_byte(EVENT_FIELDS);
    MapNothingForFields();
    MapNoteWayBack(header_byte(PLACE_FLAGS));

    value = header_byte(LOOK_FLAGS);
    wr8(flight_sine, value);
    if ((value & 0xC0) == 0x40) {
        wr8(object_tiles_flip + 1, 0x08);
    }
    wr8(flight_mist_to, header_byte(LOOK_NUMBER));
    MapLoadObjectColours(header_byte(OBJECT_COLOURS));

    wr16(map_object_list, (u16)(rd16(work_n) + HEADER_BYTES));
    wr16(map_object_list + 2, rd16(work_p));
    u16 list_bytes = (u16)(next_header - rd16(map_object_list));
    wr16(object_count_or_ground, list_bytes / OBJECT_BYTES);
}

/*
 * @routine C0:C524 MapLoadObjectColours
 * WHAT IT DOES: Loads the four sprite palettes for the people or enemies of the map.
 * HOW: The number picks four palette numbers from a table; they go to the upper
 * four sprite palettes. The number $FF means a map with fights: bit 7 of $ED is
 * set then, and cleared for all others.
 * WAITS: no.
 * Entry: a the number. Exit: nothing.
 */
void MapLoadObjectColours(u8 a)
{
    enum { FIRST_PALETTE = 0x82, PALETTE_BYTES = 0x20 };

    wr8(map_has_fights, a == 0xFF ? 0x80 : 0);
    u32 numbers = object_palette_sets + (a & 0x7Fu) * 4;
    for (u16 i = 0; i < 4; i++) {
        MapLoadObjectPalette(rd8(numbers + i), (u16)(FIRST_PALETTE + i * PALETTE_BYTES));
    }
}

/*
 * @routine C0:C568 MapLoadObjectPalette
 * WHAT IT DOES: Copies one palette of 15 colours for objects into both sets of
 * sprite colours, the one shown and the one the colours are taken from.
 * HOW: The number times 30 is worked out by the hardware. When $98 is not 0 the
 * palette goes to the other half of the eight.
 * WAITS: no.
 * Entry: a the palette's number, y where it goes, as an offset in the sprite
 * colours. Exit: nothing.
 */
void MapLoadObjectPalette(u8 a, u16 y)
{
    enum { COLOURS = 15, OTHER_HALF = 0x80 };

    wr8(WRMPYA, a);
    wr8(WRMPYB, COLOURS * 2);
    wr8(scratch_a, COLOURS);
    wr8(scratch_b, 0);
    if (rd16(object_tiles_flip) != 0) {
        y ^= OTHER_HALF;
    }
    u16 from = rd16(RDMPYL);
    do {
        u16 colour = rd16(object_colour_sets + from);
        wr16(sprite_palettes + y, colour);
        wr16(sprite_palettes_plain + y, colour);
        y += 2;
        from += 2;
    } while (dec16(scratch_a) != 0);
}
