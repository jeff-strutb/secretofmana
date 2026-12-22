/*
 * bindings.h: which key and which button of a controller stand for each of the game's twelve buttons.
 *
 * The keyboard is the first player's. Each of the three players has buttons of his own on his controller. Every one of the
 * twelve always has one key and one button: taking one that another has gives that one the old one in return. The left stick
 * steers whatever is bound, and the controller's menu button and a few keys are never bound (pause/pause.h uses them).
 */
#ifndef SOM_BINDINGS_H
#define SOM_BINDINGS_H

#include "input/controls.h"
#include "system/types.h"

enum { BUTTONS = 12 };
extern const u16 all_buttons[BUTTONS];          /* the BUTTON_ bits, in the order the settings keep them */

/* By the Windows number of a key and the NSHVC_CTL_ bit of a controller's button. */
u8 binding_key(u16 button);
u16 binding_on_controller(int player, u16 button);
void binding_take_key(u16 button, int key);
void binding_take_on_controller(int player, u16 button, u16 on_controller);
void bindings_set_defaults(int player);         /* the first player's keys too */

bool binding_key_allowed(int key);
bool binding_on_controller_allowed(u16 on_controller);

/* As the settings file keeps them. bindings_take() leaves everything as it is, and says so, unless all of it can stand. */
typedef struct Bindings {
    u8 keys[BUTTONS];
    u16 on_controller[PLAYERS][BUTTONS];
} Bindings;
const Bindings *bindings_now(void);
bool bindings_take(const Bindings *b);

/* As the player sees them, in capitals: the key's name, or what that player's controller calls the button; without a
   controller what an Xbox controller calls it. */
void binding_name_key(u16 button, char *name, size_t size);
void binding_name_on_controller(int player, u16 button, char *name, size_t size);
void on_controller_name(int player, u16 on_controller, char *name, size_t size);

#endif
