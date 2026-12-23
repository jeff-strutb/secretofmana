/* screen_colours.h: colours that move: all of the picture's together, rows of a map's palette, an object's own. */
#ifndef SOM_SCREEN_COLOURS_H
#define SOM_SCREEN_COLOURS_H

#include "system/state.h"

/* ---- all colours together, g.colour_shift: colour_shift.c ---- */
/* Begins a movement towards `end`, a colour that is added to each, or taken away when its bit 15 is set. It is over once
   g.colour_shift.goes_back has been set and nothing of it is left. With on false only the palettes are made ready. */
void ScreenColoursBegin(bool on, bool sprites_too, u16 end);
void ScreenColoursStep(void);           /* one frame of it: call while g.colour_shift.on */
/* For a menu that opens meanwhile: exchanges the moved colours with the plain ones, if a movement is on; a second call
   changes them back. */
void ScreenColoursExchange(void);
u16 ScreenShadowColour(void);           /* of the shadows under the objects, moved with the others */

/* ---- the sprites' colours, kept over a menu: kept_tables.c ---- */
void ScreenSpriteColoursKeep(void);
void ScreenSpriteColoursKeepSome(int first, int count);       /* those that have changed since */
void ScreenSpriteColoursBack(void);

/* ---- rows of a map's colours: map_colour_motion.c ---- */
/* A map begins: `motions` is the byte of its header; bit 7 says that there are some, the rest is their list in
   data.colour_motion_lists. With some, g.map_colours and g.sprite_palettes_plain are taken from the palettes. */
void MapColourMotionBegin(u8 motions);
void MapColourMotionStep(void);         /* one frame; they move in every other one */

/* ---- an object's: palette_cycle.c ---- */
/* Call each only while bit 7 of its flags is set, once a frame. */
void EffectCyclePalette(Actor *a);      /* the whole palette, by a->palette_cycle, every fourth frame */
void EffectCyclePart(Actor *a);         /* five colours of it, by a->part_cycle, at the pace of a->colour_pace */

#endif
