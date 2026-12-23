/* language.c: see language.h. */
#include "system/language.h"

#include "data/data.h"
#include "engine/events.h"
#include "menu/battle_messages.h"
#include "menu/hero_names.h"
#include "menu/ring_menu.h"
#include "menu/text.h"
#include "system/kept.h"

bool japanese;

static bool wanted;                     /* what the player chose */
static KEEP bool games;                 /* what the running game's texts are in: behind an open pause menu `japanese` runs ahead of it */

static void speak(bool in_japanese)
{
    if (japanese == in_japanese)
        return;
    japanese = in_japanese;
    data_use_japanese(in_japanese);
}

void language_open(bool to_japanese)
{
    wanted = games = to_japanese && data_has_japanese();
    speak(wanted);
}

bool language_offered(void) { return data_has_japanese(); }
bool language_wanted(void) { return wanted; }
void language_want(bool to_japanese) { wanted = to_japanese && data_has_japanese(); }
bool language_of_game(void) { return games; }

void language_turn(bool to_japanese)
{
    if (games != to_japanese) {
        games = to_japanese;
        speak(to_japanese);
        HeroNamesTurn(to_japanese);
    }
}

void language_update(bool to_japanese)
{
    speak(games);
    if (games == to_japanese || RingIsOpen() || !TextQueueEmpty() || !TextCanTurnLanguage() || !EventCanTurnLanguage())
        return;
    EventTurnLanguage();
    TextTurnLanguage();
    language_turn(to_japanese);
}

void language_show(void) { speak(wanted); }

void language_loaded(bool was_japanese)
{
    games = was_japanese && data_has_japanese();
    speak(games);
}
