/* plus.c: which game is played, and what holds in it. */
#include "plus/plus.h"

#include <string.h>

#include "data/data.h"
#include "plus/plus_data.h"
#include "plus/second_weapon.h"
#include "system/kept.h"

enum { WORD = 32 };

/* A line of features.inc. */
typedef struct Line { PlusFeature feature; bool always, needs_art; } Line;
static const Line lines[] = {
#define PLUS_ALWAYS(name) { .feature = PLUS_##name, .always = true },
#define PLUS_FIXED(name) { .feature = PLUS_##name },
#define PLUS_ART(name) { .feature = PLUS_##name, .needs_art = true },
#include "plus/features.inc"
#undef PLUS_ALWAYS
#undef PLUS_FIXED
#undef PLUS_ART
};

static KEEP bool changed_game;
static KEEP u32 holds[PLUS_WORDS];

bool plus(PlusFeature feature) { return holds[feature / WORD] >> feature % WORD & 1; }
bool plus_game(void) { return changed_game; }
const u32 *plus_held(void) { return holds; }

void plus_begin(bool with_changes)
{
    changed_game = with_changes;
    plus_forget_second_weapons();
    memset(holds, 0, sizeof holds);
    for (int i = 0; i < COUNT(lines); i++)
        if ((with_changes || lines[i].always) && (!lines[i].needs_art || data_art(&(u32){ 0 }) != NULL))
            holds[lines[i].feature / WORD] |= 1u << lines[i].feature % WORD;
    plus_data_update();
}

/* The style of the windows a game begins with. */
void plus_choose_window(void)
{
    enum { CURVED = 3 };

    if (plus(PLUS_BETTER_DEFAULT_TEXT_BOXES))
        g.window_skin = CURVED;
}

/* ---- in a saved game: whether it is one, and four bits for each hero's second weapon, 0 for none ---- */

/* Between the two version 1.0 had what its players had chosen, which nobody does any more. */
enum { WEAPONS_AT = 7 };

void plus_write(u8 to[PLUS_BYTES])
{
    memset(to, 0, PLUS_BYTES);
    to[0] = changed_game;
    for (int i = 0; i < HEROES; i++) {
        const u8 kind = plus_second_weapon(&g.actors[i]);

        to[WEAPONS_AT + i / 2] |= (u8)((kind == NO_SECOND ? 0 : kind + 1) << i % 2 * 4);
    }
}

void plus_read(const u8 from[PLUS_BYTES])
{
    plus_begin(from[0] == 1);
    for (int i = 0; i < HEROES && changed_game; i++)
        plus_set_second_weapon(&g.actors[i], (u8)((from[WEAPONS_AT + i / 2] >> i % 2 * 4 & 0xF) - 1));
}
