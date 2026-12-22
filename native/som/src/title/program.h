/* program.h: what the title program's own parts (threads, pads, sprites, colours, random numbers) offer each other. The
   intro and the sky need title.h alone. */
#ifndef SOM_TITLE_PROGRAM_H
#define SOM_TITLE_PROGRAM_H

#include "title/title.h"

/* ---- threads.c ---- */
void TitleThreadInit(void);
void TitleTimersCount(void);            /* once a frame; a thread whose time is up is woken */
void TitleThreadBury(void);             /* once a frame; the place of one thread that is over can be used again */
bool TitleThreadRunAll(void);           /* every thread that is awake has its turn; false when none is left */
void TitleButtonSend(TitleThread *to);  /* a pressed button's message */

/* ---- pads.c, random.c, palettes.c, sprite_records.c ---- */
void TitlePadInit(void);
void TitlePadReadAll(void);             /* once a frame */
void TitleRandomSeed(u16 seed);
void TitlePaletteInit(void);
void TitleSpriteSend(void);             /* once a frame, after the threads */

#endif
