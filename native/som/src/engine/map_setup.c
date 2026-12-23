/* Setting a map up: its header, the colours of its objects, its first event. */
#include "engine/map_setup.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "engine/events.h"
#include "engine/health_frames.h"
#include "engine/map_parts.h"
#include "engine/map_screen.h"
#include "engine/map_view.h"
#include "engine/object_appear.h"
#include "engine/object_draw.h"
#include "engine/party_walk.h"
#include "engine/screen_colours.h"
#include "engine/screen_fades.h"
#include "input/controls.h"
#include "menu/battle_messages.h"
#include "plus/plus.h"

/* The header of the map g.map_number. Some numbers have none, and no door that anything leads through goes to them. */
static const MapHeader *header_of_map(void)
{
    const MapHeader *header = &data.map_headers[g.map_number];

    if (header->tiles == NO_SUCH_MAP) {
        fprintf(stderr, "map %d is not there; it was entered by door %d\n", g.map_number, g.door_number);
        exit(EXIT_FAILURE);
    }
    return header;
}

/*
 * @routine C0:C568 MapLoadObjectPalette
 * WHAT IT DOES: Copies one palette of 15 colours for objects into both sets of sprite colours, the one shown and the one
 * the colours are taken from.
 * HOW: When the map's objects have their palettes in the other half of the eight, it goes there.
 */
static void load_object_palette(int number, int palette)
{
    enum { COLOURS = 15, PALETTE = 16, OTHER_HALF = 4 };

    if (g.object_palettes_swapped)
        palette ^= OTHER_HALF;
    for (int i = 0; i < COLOURS; i++) {
        u16 colour = data.object_colour_sets[number * COLOURS + i];
        g.sprite_palettes[palette * PALETTE + 1 + i] = colour;
        g.sprite_palettes_plain[palette * PALETTE + 1 + i] = colour;
    }
}

/*
 * @routine C0:C524 MapLoadObjectColours
 * WHAT IT DOES: Loads the four sprite palettes for the people or enemies of the map.
 * HOW: The number picks four palette numbers from a table; they go to the upper four sprite palettes. The number 0xFF means
 * a map with fights.
 */
static void load_object_colours(u8 number)
{
    enum { WITH_FIGHTS = 0xFF, PALETTES = 4, FIRST_PALETTE = 4 };

    g.map_has_fights = number == WITH_FIGHTS;
    const u8 *numbers = &data.object_palette_sets[(number & 0x7F) * PALETTES];
    for (int i = 0; i < PALETTES; i++)
        load_object_palette(numbers[i], FIRST_PALETTE + i);
}

/*
 * @routine C0:C481 MapReadHeader
 * WHAT IT DOES: Reads the header of a map and loads what it names.
 * HOW: Its eight bytes go, one after the other, to the routines and the variables they are for. The byte `look_number` went
 * where a flight keeps a number of its own, and nothing on a map reads it. The objects of the map are SET_MAP_OBJECTS.
 */
static void read_header(void)
{
    enum { LOOK_TOP = 0xC0, PALETTES_SWAPPED = 0x40 };
    const MapHeader *header = header_of_map();

    g.map_header_marks = header->marks;
    MapLoadTilesAndColours(header->tiles, header->colours);
    MapPicturesSetUp(header->tiles);
    MapTilesSetUp(header->tiles);
    MapColourMotionBegin(header->colours);
    MapLoadTiles(header->blocks);
    MapNoteWayBack(header->place_flags);

    g.map_screen_setting = header->look_flags;
    if ((header->look_flags & LOOK_TOP) == PALETTES_SWAPPED)
        g.object_palettes_swapped = true;
    load_object_colours(header->object_colours);
}

/*
 * @routine C0:BC0B MapSetUp
 * WHAT IT DOES: Makes everything ready for a map that is entered.
 * HOW: Calls the setting up of each part in turn, empties the sprites and starts the fade in at brightness 0. The logo's state
 * is the low two bits of the kind of arrival. Without a door's number one more call follows.
 */
void MapSetUp(void)
{
    enum { FLIGHT_KIND_KEPT = 0xF0 };

    read_header();
    MapEnter();
    MapScreenSetUp();
    MapSetScreenMode();
    MapDriftSetUp();
    PartyEnterMap();
    MapViewForget();                    /* only now is all there that it goes by */
    ObjectPlacesStart();
    ScreenHealthRebuild();
    SpriteTableClear();
    g.sprites_before = SPRITES;
    ScreenFadeFromTo(0, 15, 1, 1);
    ScreenWindowColours();
    g.text_status = (TextStatus){ 0 };
    g.flight_kind &= FLIGHT_KIND_KEPT;
    g.logo_stage = (LogoStage)(g.map_arrival_kind & ARRIVAL_SCENE);
    if (g.door_number == 0)
        MapBandSetUp();
    TextQueueReset();
}

/*
 * @routine C0:BC9B MapClearVariables
 * WHAT IT DOES: Clears the variables of the map.
 * HOW: The original cleared one stretch of its memory. What of it belongs to the objects and to the events is theirs to clear;
 * what a flight kept in the same places, FlightRun clears or sets itself.
 */
void MapClearVariables(void)
{
    g.map_mosaic = 0;
    g.map_main_screens = 0;
    g.map_sub_screens = 0;
    g.map_colour_sums = 0;
    g.map_back_colour = 0;
    g.map_screen_mode = 0;
    g.map_screen_setting = 0;
    g.colour_shift.on = false;
    g.colour_shift.sprites_too = false;
    g.colour_shift.goes_back = false;
    g.secret_presses = 0;

    memset(g.pads_held, 0, sizeof g.pads_held);
    for (int player = 0; player < PLAYERS; player++)
        g.pads_pressed[player] &= plus(PLUS_RUN_AFTER_AREA_CHANGE) ? BUTTON_A : 0;

    g.text_scroll_x = 0;
    g.text_scroll_y = 0;
    g.logo_stage = LOGO_OFF;
    g.screen_shake = 0;
    g.map_shake_x = 0;
    g.map_shake_y = 0;
    g.frame_turn = 0;
    g.sprite_next = 0;
    g.object_sound = 0;

    g.event_field_first = 0;
    g.party_gathering = 0;
    g.leader_record = &g.actors[0];
    g.hero_change_turn = 0;
    g.arrival_second_plane = false;

    g.layer_movement = 0;
    g.changed_field_layer = 0;
    g.changed_field_line = 0;
    g.scroll_step_x = 0;
    g.scroll_step_y = 0;
    g.map_header_marks = 0;
    g.layer_2_scrolls = 0;
    for (int i = 0; i < LAYERS; i++) {
        MapLayer layer = MapLayerOf(i);
        *layer.tiles_x = *layer.tiles_y = 0;
        *layer.wrap_width = *layer.wrap_height = 0;
        *layer.scroll_x = *layer.scroll_y = 0;
        *layer.edge_x = *layer.edge_y = 0;
        *layer.shown_x = *layer.shown_y = 0;
    }

    ObjectsForgetMap();
    EventsForgetMap();
}

/*
 * @routine C0:BEAA EventStartOnArrival
 * WHAT IT DOES: Starts the event that belongs to entering a map, if it has one.
 * HOW: While event flag 0 is 0, before the story has begun, a map with fights is made one without. The enemies' pictures have been made ready
 * for a map with fights by then, where the second enemy's go to the place that on other maps is the fourth object's: so the
 * fourth is given its first four pieces to send. A field has an event from tile 192 less the marks' number on. The event on arrival
 * is the first of the map's list. It is left out when all are put where they were noted, and behind a scene.
 */
void EventStartOnArrival(void)
{
    enum { TILES_END = 192, SECOND_ENEMY = HEROES + 1, FOURTH_ENEMY = HEROES + 3, PIECES = 4, TILES_A_PIECE = 4, NUMBER = 0x0FFF };

    if (g.event_flags[0] == 0 && g.map_has_fights) {
        g.map_has_fights = false;
        memcpy(g.actors[FOURTH_ENEMY].body_tiles, g.actors[SECOND_ENEMY].body_tiles, PIECES * TILES_A_PIECE * sizeof(TileRef));
        g.actors[FOURTH_ENEMY].body_pieces = PIECES;
    }
    g.event_field_first = (u8)(TILES_END - (g.map_header_marks & MAP_EVENT_FIELDS));

    if (!(g.map_header_marks & MAP_HAS_ARRIVAL_EVENT))
        return;
    if (g.map_arrival_kind & ARRIVAL_AS_NOTED)
        return;
    if ((g.map_arrival_kind & ARRIVAL_SCENE) == ARRIVAL_SCENE)
        return;
    EventStart(data_u16(data_at(SET_MAP_EVENTS, data.map_event_lists[g.map_number])) & NUMBER);
}

/*
 * @routine C0:C45E MapLoadPictures
 * WHAT IT DOES: Loads the colours and the tiles of the map again.
 */
void MapLoadPictures(void)
{
    const MapHeader *header = header_of_map();

    MapLoadTilesAndColours(header->tiles, header->colours);
}
