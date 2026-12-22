/*
 * status_screen.h: the status screen: the character's numbers with their gauges, the lines beside them, the Mana Seeds.
 */
#ifndef SOM_STATUS_SCREEN_H
#define SOM_STATUS_SCREEN_H

#include "menu/text_lines.h"

void MenuSetupStatus(void);             /* opens the screen for g.menu_character */
bool MenuIsMemberThere(int hero);       /* he is in the party */

/* ---- status_text.c ---- */
void StatusDrawLines(void);
void TextPutText(MenuText *text, const u8 *codes);  /* adds a text of the data, up to its 0 */
u16 StatusGetAilments(void);            /* g.menu_character's, those that have a name */

#endif
