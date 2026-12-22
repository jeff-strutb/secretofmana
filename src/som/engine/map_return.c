/* The way back to a map: where the screen and the objects stood when it was left. */
#include "som.h"

/* What is kept: four scroll values, the map's number, the plane, and three
   bytes for each entry of the map's object list. */
enum { KEPT_BYTES = 0x100, LIST_ENTRY = 0x10, KEPT_LIST_BYTES = 0x90 };

static void copy_kept(u32 to, u32 from)
{
    for (int i = KEPT_BYTES - 2; i >= 0; i -= 2) {
        wr16(to + (u32)i, rd16(from + (u32)i));
    }
}

/*
 * @routine C1:CBCB MapNoteReturnFar
 * WHAT IT DOES: Notes how the map stands now, for another bank.
 * HOW: A near call and a far return.
 * WAITS: no.
 * Entry: nothing. Exit: what MapNoteReturn leaves.
 */
struct r_a16_y16_v MapNoteReturnFar(void)
{
    return MapNoteReturn();
}

/*
 * @routine C1:CBCF MapNoteReturnAndKeep
 * WHAT IT DOES: Notes how the map stands now and keeps a second copy, for a way back later.
 * HOW: 256 bytes from $7E:CD00 to $7E:CE00, from the end.
 * WAITS: no.
 * Entry: nothing. Exit: Y and overflow from MapNoteReturn.
 */
struct r_y16_v MapNoteReturnAndKeep(void)
{
    struct r_a16_y16_v noted = MapNoteReturn();
    copy_kept(kept_return, return_scroll_x);
    return (struct r_y16_v){ noted.y, noted.v };
}

/* The way the hero is off the middle of the screen, or 0 for a layer that does
   not go along with him in this direction. */
static void drop_way_if_fixed(u32 movement, u32 way)
{
    if ((rd16(movement) & 0x000F) == 0) {
        wr16(way, 0);
    }
}

/* Where a layer would stand with the hero in the middle, inside its size. */
static void note_scroll(u32 scroll, u32 way, u32 size, u32 noted)
{
    u16 at = rd16(scroll);
    at += rd16(way);
    if (at & 0x8000) {
        at += rd16(size);
    }
    if (at >= rd16(size)) {
        at -= rd16(size);
    }
    wr16(noted, at);
}

/*
 * @routine C1:CBEA MapNoteReturn
 * WHAT IT DOES: Notes how the map stands now: the scrolling, its number, the
 * hero's plane and the objects' places.
 * HOW: The scroll values are those that would bring the led hero to 128, 112 on
 * the screen, wrapped at the layers' sizes. A layer whose movement in one
 * direction is 0 stays as it is. Then 48 entries of the object list are
 * brought up to date where an object stands behind them, and three bytes of
 * each are kept.
 * WAITS: no.
 * Entry: nothing. Exit: A and Y as the last loop leaves them ($0300 and $0090),
 * no overflow.
 */
struct r_a16_y16_v MapNoteReturn(void)
{
    u16 hero = rd16(led_hero);
    u16 way = (u16)(rd16(object_screen_x + hero) - 0x80);
    wr16(scratch_a, way);
    wr16(scratch_e, way);
    way = (u16)(rd16(object_screen_y + hero) - 0x70);
    wr16(scratch_c, way);
    wr16(scratch_g, way);

    drop_way_if_fixed(layer_follow_way, scratch_a);
    drop_way_if_fixed(layer_1_follow_way_y, scratch_c);
    drop_way_if_fixed(layer_2_follow_way_x, scratch_e);
    drop_way_if_fixed(layer_2_follow_way_y, scratch_g);
    note_scroll(map_scroll_x, scratch_a, map_wrap_width, return_scroll_x);
    note_scroll(map_scroll_y, scratch_c, map_wrap_height, return_scroll_y);
    note_scroll(map_second_scroll_x, scratch_e, map_second_wrap_width, return_second_scroll_x);
    note_scroll(map_second_scroll_y, scratch_g, second_wrap_or_hover_drift, return_second_scroll_y);
    wr16(return_map_number, rd16(map_number));
    wr8(return_plane, rd8(object_plane + hero));

    u16 entry = 0;
    u16 kept = 0;
    while (kept < KEPT_LIST_BYTES) {
        if (rd8(place_table + entry) & 0x80) {
            MapNoteObjectPlace(entry);
        }
        wr8(return_places + 2 + kept, rd8(place_looks + entry));
        wr16(return_places + kept, rd16(place_table + 10 + entry));
        entry += LIST_ENTRY;
        kept += 3;
    }
    return (struct r_a16_y16_v){ entry, kept, false };
}

/*
 * @routine C1:CCBA MapNoteObjectPlace
 * WHAT IT DOES: Writes where an object stands now into its entry of the map's object list.
 * HOW: Its place in units of 16 dots, seven bits across and seven down, and its
 * plane as bit 3 of the entry's flags.
 * WAITS: no.
 * Entry: the entry's offset in the list. Exit: nothing.
 */
void MapNoteObjectPlace(u16 entry)
{
    u16 object = rd16(place_record + entry);
    wr16(scratch_a, rd16(object_x + object) >> 4 & 0x7F);
    u16 place = (u16)((rd16(object_y + object) >> 4 & 0x7F) << 8);
    place |= rd16(scratch_a);
    wr16(place_table + 10 + entry, place);

    wr8(scratch_a, (rd8(object_plane + object) & 0x80) >> 4);
    u8 flags = rd8(place_looks + entry) & 0xF7;
    flags |= rd8(scratch_a);
    wr8(place_looks + entry, flags);
}

/*
 * @routine C1:CCF5 MapRecallReturn
 * WHAT IT DOES: Takes the kept way back as the map to go to.
 * HOW: Copies the 256 bytes back from $7E:CE00 and takes the map's number from
 * them; the place given with a map is 0.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MapRecallReturn(void)
{
    copy_kept(return_scroll_x, kept_return);
    wr16(map_number, rd16(return_map_number));
    wr16(map_next_y, 0);
}

/* A scroll value, and the same at the start of its tile. */
static void take_scroll(u32 noted, u32 scroll, u32 tile_edge)
{
    u16 at = rd16(noted);
    wr16(scroll, at);
    wr16(tile_edge, at & 0xFFF0);
}

/*
 * @routine C1:CD17 MapScrollAsNoted
 * WHAT IT DOES: Sets both layers of a map to the scroll values noted when it was left.
 * HOW: Four values, each also rounded down to 16 dots.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MapScrollAsNoted(void)
{
    take_scroll(return_scroll_x, map_scroll_x, map_x_tile_or_show_way_y);
    take_scroll(return_scroll_y, map_scroll_y, map_y_tile_or_show_part_y);
    take_scroll(return_second_scroll_x, map_second_scroll_x, second_x_tile_or_flight_show);
    take_scroll(return_second_scroll_y, map_second_scroll_y, second_y_tile_or_show_frames);
}
