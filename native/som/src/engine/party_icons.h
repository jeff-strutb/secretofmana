/* party_icons.h: the little icon beside each hero's hit points. */
#ifndef SOM_PARTY_ICONS_H
#define SOM_PARTY_ICONS_H

#include "system/state.h"

void ScreenIconsDraw(void);     /* puts the icons' sprites into g.sprites, from g.sprite_next on, for each hero who has a place in the status line */
void ScreenIconsSend(void);     /* the icons' tiles, by the kind of each hero's body; ScreenIconsRefresh is this too */
/* on the icon that begins in this column of the text's map: who leads the hero, 0: nobody */
void ScreenPlayerMark(int column, int player);
void ScreenIconsForRing(void);  /* "New Game +": while a ring is open: those of the heroes whose ring it is not are grey */
/* What the icon is made of: four tiles of 16 colours, the upper two first, and which of the sprites' palettes. */
const u8 *ScreenIconTiles(const Actor *hero);
int ScreenIconPalette(const Actor *hero);

#endif
