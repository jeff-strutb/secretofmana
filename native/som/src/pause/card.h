/*
 * card.h: the quick save as the game's own screen shows a game before it is saved: the party with levels, HP and MP, the place, the money,
 * the number of the save and the Mana power, and below them a question or what has happened. It stands in the place of the pause menu.
 */
#ifndef SOM_PAUSE_CARD_H
#define SOM_PAUSE_CARD_H

#include "pause/canvas.h"
#include "save/save.h"

typedef enum Card {
    CARD_NONE,
    CARD_SAVE_OVER, CARD_LOAD,          /* these two ask: yes or no */
    CARD_SAVED, CARD_NOT_SAVED, CARD_FOREIGN, CARD_NOT_LOADED, CARD_NO_NETWORK           /* these only tell */
} Card;

typedef enum CardAnswer { ANSWER_NONE = -1, ANSWER_YES, ANSWER_NO } CardAnswer;

static inline bool card_asks(Card card) { return card == CARD_SAVE_OVER || card == CARD_LOAD; }

/* `chosen` is of a card that asks. `game` is NULL when there is no quick save. */
void card_draw(Canvas *c, Card card, CardAnswer chosen, const SavedGame *game);

/* Of a card that asks: the answer at this place of the original's screen. */
CardAnswer card_answer_at(int x, int y);

#endif
