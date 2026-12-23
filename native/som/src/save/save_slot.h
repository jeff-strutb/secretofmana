/* save_slot.h: what one copy of a save slot holds, byte by byte. For src/save alone; the quick save shows its game through it. */
#ifndef SOM_SAVE_SLOT_H
#define SOM_SAVE_SLOT_H

#include "data/data.h"
#include "save/save.h"

/* Places in a copy: a mark, the sum, the game from SAVED_FIRST on, and behind it the numbers, a door and the last mark. */
enum { SAVED_SUM = 1, SAVED_FIRST = 3, SAVED_NUMBER = 695, SAVED_NEWEST = 696, SAVED_DOOR = 697, SAVED_LAST_MARK = 699 };
enum { SAVED_MARK_FIRST = 0xC5, SAVED_MARK_LAST = 0x3A };

void save_slot_write(u8 *copy);                         /* from g; not the marks, the sum and the two numbers */
void save_slot_load(const u8 *copy);                    /* into g */
void save_slot_look(const u8 *copy, SavedGame *shown);  /* what the lists show */

/* The game that runs, as the screens of the saved games show one. They ask whether a hero's state is 1, which it is wherever the game itself saves;
   in the middle of the game it can be another, and only 0 says that he is not in the party. */
SavedGame save_shown_now(void);

#endif
