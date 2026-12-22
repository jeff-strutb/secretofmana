/* flight_load.h: what a flight shows: the ground, the creature, the colours and the horizon. */
#ifndef SOM_ENGINE_FLIGHT_LOAD_H
#define SOM_ENGINE_FLIGHT_LOAD_H

/* All pictures and colours of the flight of g.flight_kind, on the screen at once. */
void FlightLoadPictures(void);

/* The colours alone, into g.screen_palettes and g.sprite_palettes, and into g.map_colours the same without red. It does
   not send them, and it clears the top two bits of the frame counter's low byte and the lowest of its high byte. */
void FlightLoadColours(void);

/* The 16 tiles of the ground whose dots are g.flight_ground_shown, and the 16 that show the pictures of
   g.flight_moving_pictures in turn: their first numbers in TILES_GROUND. */
enum { GROUND_TILES_SHOWN = 160, GROUND_TILES_MOVING = 176 };

#endif
