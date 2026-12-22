/*
 * sky.h: the sky after the staff roll: bands of colour, blinking stars, a figure at the right, a picture that comes out of
 * the dark on layer 1, a panel with moving sprites on layer 3, and now and then a falling star. title_sky_plan (title.h)
 * is its first thread; it starts the others. None of them ends by itself but the falling star.
 */
#ifndef SOM_TITLE_SKY_H
#define SOM_TITLE_SKY_H

#include "title/title.h"
#include "title/title_data.h"

extern const TitlePlan title_picture_plan;          /* sky.c */
extern const TitlePlan title_panel_plan;            /* panel.c */
extern const TitlePlan title_faller_plan;           /* falling_sprite.c */

#endif
