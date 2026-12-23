/* save_slot.h: what one copy of a save slot holds, byte by byte. For src/save alone; the quick save shows its game through it. */
#ifndef SOM_SAVE_SLOT_H
#define SOM_SAVE_SLOT_H

#include "data/data.h"
#include "save/save.h"

/* Places in a copy: a mark, the sum, the game from SAVED_FIRST on, and behind it the numbers, a door and the last mark. */
enum { SAVED_SUM = 1, SAVED_FIRST = 3, SAVED_NUMBER = 695, SAVED_NEWEST = 696, SAVED_DOOR = 697, SAVED_LAST_MARK = 699 };
/* Behind that is ours, and the original never looks there: a mark, the language the names above are in, those of the other language, and a
   sum that ties them to these names. */
enum { OWN_FIRST = 704, OWN_NAMES = OWN_FIRST + 8, OWN_SUM = OWN_NAMES + HEROES * 12 };
/* And behind these, of a "New Game +" alone: a mark, what it keeps (plus/plus.h), and a sum of that and the names. */
enum { PLUS_FIRST = 752, PLUS_KEPT = PLUS_FIRST + 4, PLUS_SUM = 768 };

enum { SLOT_USED = PLUS_SUM + 2 };      /* the bytes of a slot that are written and read */
enum { SAVED_MARK_FIRST = 0xC5, SAVED_MARK_LAST = 0x3A };

void save_slot_write(u8 *copy);                         /* from g; not the marks, the sum and the two numbers */
void save_slot_load(const u8 *copy);                    /* into g */
void save_slot_look(const u8 *copy, SavedGame *shown);  /* what the lists show */
const u8 *save_slot_armour(const u8 *copy, int hero);

/* The game that runs, as the screens of the saved games show one. They ask whether a hero's state is 1, which it is wherever the game itself saves;
   in the middle of the game it can be another, and only 0 says that he is not in the party. */
SavedGame save_shown_now(void);

#endif
