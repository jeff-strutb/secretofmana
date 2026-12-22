/* The way back to a map: where the picture and the objects stood when it was left. */
#include "engine/map_return.h"

#include "engine/object_appear.h"

/* Where a layer would stand with the led hero in the middle of the screen: `off_middle` further, and round at the layer's size. One
   that does not follow in this direction stays. */
static u16 scroll_for_hero(u16 scroll, int off_middle, FollowWay follows, u16 size)
{
    u16 at = (u16)(scroll + (follows == FOLLOWS_NOT ? 0 : off_middle));

    if ((s16)at < 0)
        at += size;
    if (at >= size)
        at -= size;
    return at;
}

/*
 * @routine C1:CBEA MapNoteReturn
 * @routine C1:CBCB MapNoteReturnFar
 * WHAT IT DOES: Notes how the map stands now: the scrolling, its number, the led hero's plane and the objects' places.
 */
void MapNoteReturn(void)
{
    enum { MIDDLE_X = 128, MIDDLE_Y = 112 };
    MapReturn *note = &g.way_back;
    int across = g.led_hero->screen_x - MIDDLE_X;
    int down = g.led_hero->screen_y - MIDDLE_Y;

    note->scroll_x = scroll_for_hero(g.map_scroll_x, across, g.layer_motion[FIRST_LAYER][ACROSS].follows, g.map_wrap_width);
    note->scroll_y = scroll_for_hero(g.map_scroll_y, down, g.layer_motion[FIRST_LAYER][DOWN].follows, g.map_wrap_height);
    note->second_scroll_x = scroll_for_hero(g.map_second_scroll_x, across, g.layer_motion[SECOND_LAYER][ACROSS].follows,
                                            g.map_second_wrap_width);
    note->second_scroll_y = scroll_for_hero(g.map_second_scroll_y, down, g.layer_motion[SECOND_LAYER][DOWN].follows,
                                            g.map_second_wrap_height);
    note->map = g.map_number;
    g.return_plane = g.led_hero->plane;

    for (int i = 0; i < PLACES; i++) {
        Place *place = &g.places[i];

        if (place->state == PLACE_IN_PLAY)
            ObjectWritePlace(place->actor, place);
        note->places[i].x = place->tile_x;
        note->places[i].y = place->tile_y;
        note->places[i].second_plane = place->second_plane;
    }
}

/*
 * @routine C1:CBCF MapNoteReturnAndKeep
 * WHAT IT DOES: Notes how the map stands now and keeps a second copy, for a way back later.
 */
void MapNoteReturnAndKeep(void)
{
    MapNoteReturn();
    g.kept_way_back = g.way_back;
    g.kept_return_plane = g.return_plane;
}

/*
 * @routine C1:CCF5 MapRecallReturn
 * WHAT IT DOES: Takes the kept way back as the map to go to.
 */
void MapRecallReturn(void)
{
    g.way_back = g.kept_way_back;
    g.return_plane = g.kept_return_plane;
    g.map_number = g.way_back.map;
    g.map_next_y = 0;
}

/*
 * @routine C1:CD17 MapScrollAsNoted
 * WHAT IT DOES: Sets both layers of a map to the scroll values noted when it was left.
 */
void MapScrollAsNoted(void)
{
    enum { TILE_EDGE = 0xFFF0 };

    g.map_scroll_x = g.way_back.scroll_x;
    g.map_x_tile = g.map_scroll_x & TILE_EDGE;
    g.map_scroll_y = g.way_back.scroll_y;
    g.map_y_tile = g.map_scroll_y & TILE_EDGE;
    g.map_second_scroll_x = g.way_back.second_scroll_x;
    g.map_second_x_tile = g.map_second_scroll_x & TILE_EDGE;
    g.map_second_scroll_y = g.way_back.second_scroll_y;
    g.map_second_y_tile = g.map_second_scroll_y & TILE_EDGE;
}
