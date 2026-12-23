/*
 * status_line.h: "New Game +": the status line. The original has the hit points beside a hero's icon and one place under them, a frame with
 * the gauge, the levels or the weapon's percentage in it. Here all of it is to be seen at any time, in small figures and two rows: the
 * hit points on the left and in light blue the magic points on the right; under them the level of the charge, the hero's skill with his
 * weapon, and a gauge for the charge and for the weapon's recharging. The icon's frame is as high as both rows, so that the whole face is
 * in it, with the player's number in its left upper corner. It is a picture of our own, in colours that the original's palettes have no
 * room for (video_status).
 */
#ifndef SOM_PLUS_STATUS_LINE_H
#define SOM_PLUS_STATUS_LINE_H

#include "system/state.h"

void plus_status_hit_points(int hero);  /* shows those of now: like the original's figures they change when they are written */
void plus_status_draw(void);            /* the three heroes' pictures and their colours, once a frame */
void plus_status_sprite(int hero);      /* adds a hero's to g.sprites, before that of his icon, which lies behind the frame */

#endif
