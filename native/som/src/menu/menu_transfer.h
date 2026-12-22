/* menu_transfer.h: the pictures and colours of the big menus. Each is shown at once. */
#ifndef SOM_MENU_TRANSFER_H
#define SOM_MENU_TRANSFER_H

void MenuSendBackground(void);          /* the pattern behind the windows, with its colours 32 to 47 */
void MenuSendColors(int opened_for);    /* the menu's first 32 colours; in the American version two ways of opening it change some */
void MenuSendCursorTiles(void);         /* the two small tiles of the cursors, with their colours */

void MenuSendSprites(void);             /* g.menu_sprites */
void MenuSendTileMap(void);             /* g.menu_tilemap, all of it */

#endif
