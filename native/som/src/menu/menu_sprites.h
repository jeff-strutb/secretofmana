/*
 * menu_sprites.h: the sprites of the big menus, g.menu_sprites: the heroes' figures and the action grid's cursors.
 */
#ifndef SOM_MENU_SPRITES_H
#define SOM_MENU_SPRITES_H

#include "system/types.h"

void MenuSpritesHideAll(void);          /* in g.menu_sprites; the caller hands them to video_sprites() when it is ready */
void MenuCursorBlink(void);             /* once a frame: the action grid's cursor changes every ten frames */
void MenuCursorShow(void);              /* leaves the cursor in front before another one takes over */
void MenuCursorRestart(void);           /* the action grid opens: the ten frames begin */

/* ---- the figures: menu_portrait.c ---- */
typedef enum FigurePlace { FIGURE_NAMING = 0, FIGURE_SAVE = 4, FIGURE_STATUS = 8 } FigurePlace; /* data.menu_figure_place */

void MenuDrawFigure(FigurePlace place, int hero);   /* 0 to 2; on the action grid's screen at the square chosen */
void MenuShowMember(void);              /* g.menu_member, at the naming place or, on the action grid's screen, on its square */
void MenuLoadSpriteGraphics(void);      /* the figures' tiles and colours; on the status screen the Mana Seeds' too */
void MenuColoursOfSaved(int slot);      /* and those of the heroes in a saved game */
void SaveShowParty(int slot);           /* the heroes in the saved game of that slot, 0 to 3; none if it has no good copy */

#endif
