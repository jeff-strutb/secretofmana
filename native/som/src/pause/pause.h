/*
 * pause.h: the pause menu. It holds the game, and in it the players set what their keys and buttons do, choose between full screen
 * and a window, and leave. docs/som/native/PAUSE.md has the rules.
 */
#ifndef SOM_PAUSE_H
#define SOM_PAUSE_H

#include "input/touch.h"
#include "nshvc/nshvc.h"
#include "system/types.h"

typedef enum PauseSays {
    PAUSE_GAME_RUNS,
    PAUSE_GAME_HELD,            /* nothing of the game goes on in this update */
    PAUSE_TO_TITLE              /* the menu has shut, and the game begins again at the title */
} PauseSays;

/* In every update, after controls_read(). */
PauseSays pause_update(const nshvc_input *in, bool on_title, bool on_map);
bool pause_is_open(void);
void pause_open_games(void);             /* the page of the games that can be joined (games.h); what it shows is session.h's */
/* In every picture, after the game's own. */
void pause_draw(void);

/* What lies over the picture: the engine's numbers, the higher ones on top. */
enum { OVERLAY_QUICK, OVERLAY_TOUCH = OVERLAY_QUICK + 12, OVERLAY_NOTICE = NSHVC_OVERLAYS - 2, OVERLAY_MENU };

#endif
