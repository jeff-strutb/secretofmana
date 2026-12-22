/* flammie_parts.h: what the files of Flammie's show use of each other. */
#ifndef SOM_MODE7_FLAMMIE_PARTS_H
#define SOM_MODE7_FLAMMIE_PARTS_H

#include "system/types.h"

/* The pictures and colours; gives back the colour of the sky. */
u16 FlightFlammieLoadPictures(void);
/* The sun and the clouds where the view has got to, `climbed` lines up from the bottom of the sky. */
void FlightFlammieDrawSky(int climbed);
/* The sky's colour on the lines climbed, black below. With none climbed the whole screen has the sky's colour. */
void FlightFlammieSkyLines(int climbed, u16 sky);

/* The sprites of the frame being made: `x` up to 255, in the order they are added. */
void FlightFlammieSpritesBegin(void);
void FlightFlammieAddSprite(u8 x, u8 y, u8 tile, bool large);
void FlightFlammieSendSprites(void);

/* Turns Flammie's picture by `angle` steps of 5 degrees, 0 to 71, and makes it as large as `size`, 1 for a dot. */
void FlightFlammieSetMatrix(int angle, u16 size);

#endif
