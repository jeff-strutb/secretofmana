/* map_setup.h: entering a map: its header, its tiles and colours, its layers. */
#ifndef SOM_ENGINE_MAP_SETUP_H
#define SOM_ENGINE_MAP_SETUP_H

/* Sets up the map g.map_number, entered as g.map_arrival_kind, g.map_next_x and g.map_next_y say, with everything in
   it, and draws it; the screen stays dark. Of the header it leaves g.map_header_marks, g.map_screen_setting,
   g.map_has_fights and g.object_palettes_swapped. */
void MapSetUp(void);

/* What belongs to one map alone, back to nothing; the first thing done for a new one. It calls ObjectsForgetMap and
   EventsForgetMap for what is theirs. */
void MapClearVariables(void);

/* Starts the event that belongs to entering the map, if it has one, and works out g.event_field_first. */
void EventStartOnArrival(void);

/* The colours and the tiles of the map g.map_number once more, after a menu has used their place. */
void MapLoadPictures(void);

#endif
