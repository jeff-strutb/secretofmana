/* touch_help.h: what the menus that fill the screen tell a player who plays by touch, or types a name. */
#ifndef SOM_MENU_TOUCH_HELP_H
#define SOM_MENU_TOUCH_HELP_H

#include "system/types.h"

/* The text for g.help_text = `number`, in the place of the game's own, which names buttons; NULL: that one tells of none, or the player has
   the buttons it names. It stays until the next is made. */
const u8 *TouchHelp(int number);

/* Words in UTF-8 as a text of the game's own, up to `most` codes; a line end for each \n. */
void MenuCodes(const char *s, u8 *codes, int most);

#endif
