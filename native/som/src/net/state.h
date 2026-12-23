/*
 * state.h: the whole state of the game: what is marked KEEP (system/kept.h), the count of the rounds (system/flow.h) and the file of the saved
 * games as it stands. What a machine has of its own beside that, its controls, its view and the title, is not in it.
 */
#ifndef SOM_NET_STATE_H
#define SOM_NET_STATE_H

#include "system/types.h"

/* A copy for this run of the program. */
size_t state_bytes(void);
void state_take(u8 *to);
void state_put(const u8 *from);

/* The same for another machine, squeezed: in memory of its own, for free(). NULL: something in it has no name (names.h). */
u8 *state_pack(size_t *bytes);
bool state_unpack(const u8 *from, size_t bytes);        /* puts it in place; false: it is not of this game, and nothing has changed */

size_t state_row_bytes(void);           /* what is squeezed: first of each kept variable its number, its size and itself */

/* A number of what matters most in it, to compare with the other machines'. */
u32 state_print(void);

#endif
