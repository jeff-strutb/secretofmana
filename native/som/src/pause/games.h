/*
 * games.h: the page of the games that are hosted on the network: the way there is "Join Game" behind the title. It stands in the pause menu's
 * place, and tells how things are until the host's game is there. Also when he has left it for the title for a while.
 */
#ifndef SOM_PAUSE_GAMES_H
#define SOM_PAUSE_GAMES_H

#include "net/session.h"
#include "pause/canvas.h"

enum { GAMES_BACK = FOUND_MOST };       /* what can be chosen: the games downwards, then the button below them */

/* All that the picture depends on. */
typedef struct GamesLook {
    SessionState state;
    SessionWhy why;
    int percent;
    int chosen;
    int count;
    struct ShownGame { bool fits; HostedGame game; } games[FOUND_MOST];
} GamesLook;

void games_look(GamesLook *look, int chosen);
void games_draw(Canvas *c, const GamesLook *look);

int games_at(int x, int y, int chosen);         /* -1: nothing */
int games_beside(int chosen, u16 direction);    /* one BUTTON_ bit */

#endif
