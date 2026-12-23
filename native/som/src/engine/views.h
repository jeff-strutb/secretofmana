/*
 * views.h: where on a map each machine of a network game looks.
 *
 * The players of one machine share a picture, as all do in the original, and those of another have their own; so nobody is held by the edge of
 * somebody else's screen. The game itself goes by places on "the screen" in many of its rules: who can be a target, who goes to sleep, how far a
 * shot flies. Therefore whoever has his turn has it in his own view: ViewsTurnTo() puts the scroll of that view into g and every object to its
 * place there, and the rules stay as they are.
 *
 * On its own, or while an event has the party, the party leaves the map, or a boss is there, there is one view, and nothing here does anything.
 * All of it belongs to the game's state, but for what ViewsShow() does.
 */
#ifndef SOM_ENGINE_VIEWS_H
#define SOM_ENGINE_VIEWS_H

#include "system/state.h"

struct Seats;
void ViewsSeats(const struct Seats *seats, bool in_net_game);   /* before each step: who is at which machine */
void ViewsForget(void);                 /* a map begins: one view, the one in g */
void ViewsKeep(void);                   /* in each frame before anybody moves: whether there are several, and who belongs to which */

bool ViewsApart(void);
bool ViewsTogether(const Actor *one, const Actor *other);       /* these heroes are seen in one view */
void ViewsTurnTo(const Actor *a);       /* a hero's own, another's in which he is, or is nearest to; until the next call */
void ViewsTurnToMain(void);             /* the one the frame is drawn in: that of the hero the others follow, or whom an event is about */
void ViewsTurnRound(void);              /* each in turn, from frame to frame: for what looks for its place at the edges of a picture */
void ViewsLead(const Actor *a);         /* his becomes the main one, and is drawn: the game is about to wait for a menu or a show there */
const Actor *ViewsHero(void);           /* one whom the view in g goes with; NULL: there is only one view */
bool ViewsOthersSee(const Actor *a, int margin);        /* he is in the picture of a view that is not in g, or so many dots from it */
bool ViewsOthersSeeField(bool second_plane, u8 column, u8 row);
void ViewsEach(void (*what)(void));     /* once in each view */

/*
 * The state that was reached is made this machine's picture. It is changed by that, so it has to be put back afterwards (net/steps.h).
 * VIEW_WAITS: the game waits for something in another view, and this one has nothing new to show.
 */
typedef enum ViewShown { VIEW_IS_THERE, VIEW_MADE, VIEW_WAITS } ViewShown;
ViewShown ViewsShow(int machine);

void ViewsTakenBack(void);              /* that picture is no longer the state */

/* How far this machine's picture is from the main one, as ViewsShow() last found it: for the places of objects, while the state is not its
   picture. Else nothing. */
void ViewsOffset(int *across, int *down);

#endif
