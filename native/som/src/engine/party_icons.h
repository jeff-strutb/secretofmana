/* party_icons.h: the little icon beside each hero's hit points. */
#ifndef SOM_PARTY_ICONS_H
#define SOM_PARTY_ICONS_H

#include "system/state.h"

void ScreenIconsDraw(void);     /* puts the icons' sprites into g.sprites, from g.sprite_next on, for each hero who has a place in the status line */
void ScreenIconsSend(void);     /* the icons' tiles, by the kind of each hero's body; ScreenIconsRefresh is this too */

#endif
