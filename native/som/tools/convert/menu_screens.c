/* menu_screens.c: the letters of the staff roll: SET_STAFF_ROLL_LETTERS. */
#include "convert.h"

#define LETTERS ((Place)0xC7C1C0)               /* packed, at the same place in both versions */
enum { LETTERS_BYTES = 64 * 16 };               /* tiles of 4 colours */

void walk_menu_screens(const Source *rom)
{
    Bytes letters = unpack(LETTERS);

    (void)rom;
    if (letters.count != LETTERS_BYTES)
        stop("%06llX: the letters of the staff roll have %zX bytes", (unsigned long long)LETTERS, letters.count);
    set_add(out_set("STAFF_ROLL_LETTERS", NULL), letters.data, letters.count, NOWHERE);
}
