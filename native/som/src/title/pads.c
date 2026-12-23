/* The title program's pads: which buttons were pressed, and the thread that wants to hear of them. */
#include "title/program.h"

#include "input/controls.h"

static KEEP_HERE u16 held[PLAYERS];  /* in the last frame */
static KEEP_HERE TitleThread *listener;   /* NULL: none */
static KEEP_HERE u16 wanted;         /* the buttons it wants to hear of */

/*
 * @routine E0:A2EB TitlePadInit
 */
void TitlePadInit(void)
{
    for (int player = 0; player < PLAYERS; player++)
        held[player] = 0;
    listener = NULL;
    wanted = 0;
}

/*
 * @routine E0:A351 TitlePadTake
 * @routine E0:A3FC TitlePadWantPressed
 */
void TitlePadTake(TitleThread *t, u16 buttons)
{
    listener = t;
    wanted = buttons;
}

/*
 * @routine E0:A3A5 TitlePadGive
 */
void TitlePadGive(TitleThread *t)
{
    if (listener == t)
        listener = NULL;
}

/*
 * @routine E0:A6FF TitlePadReadAll
 * WHAT IT DOES: Finds what was pressed since the last frame and tells the thread, once for each pad.
 */
void TitlePadReadAll(void)
{
    for (int player = 0; player < PLAYERS; player++) {
        u16 now = controls_held(player);
        u16 pressed = now & (u16)~held[player];

        held[player] = now;
        if (listener != NULL && (pressed & wanted) != 0)
            TitleButtonSend(listener);
    }
}
