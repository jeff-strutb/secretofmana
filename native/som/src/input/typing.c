/* typing.c: see typing.h. */
#include "input/typing.h"

#include <string.h>

#include "nshvc/nshvc.h"
#include "system/kept.h"
#include "system/language.h"

static KEEP_HERE bool wanted_before;
static KEEP_HERE char waiting[16];
static KEEP_HERE int count;

void typing_update(bool wanted)
{
    /* The phone's keyboard hides the table of letters. It has all of the American one; the Japanese is mostly kana, which it has not. */
    if (wanted != wanted_before)
        typing_show_keyboard(wanted && !japanese);
    wanted_before = wanted;
    count += (int)nshvc_text_read(waiting + count, (u32)(COUNT(waiting) - count));
    if (!wanted)
        count = 0;
}

bool typing_now(void) { return wanted_before; }

bool typing_next(char *key)
{
    if (count == 0)
        return false;
    *key = waiting[0];
    memmove(waiting, waiting + 1, (size_t)--count);
    return true;
}

void typing_show_keyboard(bool shown) { nshvc_text_input(shown); }
