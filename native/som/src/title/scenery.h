/*
 * scenery.h: the picture of 232 colours behind the prologue. Its thread reads the colours, tells the intro, unpacks the
 * picture (picture.h) into layer 1, tells the intro again, and is over when that has been answered.
 */
#ifndef SOM_TITLE_SCENERY_H
#define SOM_TITLE_SCENERY_H

#include "title/picture.h"
#include "title/title.h"
#include "title/title_data.h"

extern const TitlePlan title_scenery_plan;

/* The number in the screen's palette, 15 to 246, of the scenery's colour for a dot, each part 0 to 31. It is found by the
   upper four bits of each part, so dots a little apart get the same; 0 if no colour is near. */
u8 TitleColorNumber(u8 red, u8 green, u8 blue);

/* The picture's next tile, in the order of picture.h: a colour number for each dot, line by line. */
void TitleSceneryAddTile(const u8 dots[64]);

/* ---- scenery_colors.c for scenery.c ---- */
void TitleSceneryReadColors(TitleBits *reader);     /* unpacks the 232 colours */
void TitleColorCubeFill(void);                      /* the numbers of all colours, and around them those of the nearest */
void TitleScenerySendColors(void);

#endif
