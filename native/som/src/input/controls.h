/* controls.h: the three players' controls, from keyboard, controllers and the touch screen, as the game's twelve buttons. */
#ifndef SOM_CONTROLS_H
#define SOM_CONTROLS_H

#include "system/types.h"

struct nshvc_input;

enum { PLAYERS = 3 };
enum {
    BUTTON_R = 0x0010, BUTTON_L = 0x0020, BUTTON_X = 0x0040, BUTTON_A = 0x0080, BUTTON_RIGHT = 0x0100, BUTTON_LEFT = 0x0200,
    BUTTON_DOWN = 0x0400, BUTTON_UP = 0x0800, BUTTON_START = 0x1000, BUTTON_SELECT = 0x2000, BUTTON_Y = 0x4000, BUTTON_B = 0x8000
};
void controls_read(const struct nshvc_input *in);   /* once an update */
u16 controls_held(int player);                      /* BUTTON_ bits; never two opposite directions, as no pad of the console gave both: the one pressed last */
bool controls_direction_returns(int player);         /* a direction held all along counts again, as its opposite was let go: no new press */
bool controls_connected(int player);
bool controls_can_be_set(int player);               /* he has buttons or keys to see and change; on a phone or tablet: a controller */

/* ---- for the pause menu (pause/pause.c), which sees the devices themselves ---- */
int controls_controller(int player);                /* which of the engine's controllers he has; -1: none */
u16 controls_on_controller(int player);             /* its buttons held, NSHVC_CTL_ bits, the left stick as the directions among them */
u16 controls_pressed_on_controller(int player);     /* its buttons that went down since the last update, without the stick */
bool controls_last_by_keyboard(void);               /* whether the first player last used the keyboard, not his controller */
void controls_let_go_first(void);                   /* what is held now counts for nothing in the game until it is let go */
void controls_start_while_held(int player);         /* the menu button he holds is Start in the game until he lets it go */

#endif
