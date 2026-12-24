/*
 * intro.h: the intro: the presenter's name, the logo with the makers' names, the prologue over the scenery, the flyers.
 * Its thread waits only through TitleIntroWait, which takes in what the other threads and the buttons have to say.
 */
#ifndef SOM_TITLE_INTRO_H
#define SOM_TITLE_INTRO_H

#include "title/title.h"
#include "title/title_data.h"
#include "video/painting.h"

/* title_intro_plan is in title.h; these it starts itself */
extern const TitlePlan title_makers_plan;           /* the names of the game's makers, line after line, below the logo */
extern const TitlePlan title_prologue_plan;         /* the prologue, rolling up */
extern const TitlePlan title_flyer_plan;            /* one flyer, right to left across the scenery */
extern const TitlePlan title_skip_plan;             /* a button was pressed: shows the logo if need be and fades out */

typedef enum IntroScreen { INTRO_LOGO, INTRO_PRESENTER } IntroScreen;

enum { INTRO_FLYERS = 20 };

/* What the intro's thread knows. */
typedef struct TitleIntro {
    TitleThread *scenery;       /* the threads it has started; NULL: none, or no longer of interest */
    TitleThread *text;          /* the makers' names or the prologue */
    TitleThread *skip;
    TitleThread *sound;
    TitleThread *flyers[INTRO_FLYERS];
    bool sound_ready;           /* buttons count from then on */
    bool logo_shown;
    bool scenery_loaded;        /* it has said so and not been answered yet */
    bool broken_off;            /* how the last wait ended: a button has ended the intro */
} TitleIntro;
extern TitleIntro title_intro;

/* The scenery is there in all its height, the painting or the Japanese cartridge's: it scrolls longer. */
static inline bool TitleSceneryIsWhole(void) { return painting_is_there() || data_full_title(); }

/* ---- waiting (intro_messages.c) ---- */
Progress TitleIntroWait(TitleThread *t, int frames);        /* when DONE, look at title_intro.broken_off */
void TitleIntroStartSprites(TitleThread *t);                /* ten flyers more */

/* ---- the band in which the scenery shows (intro_band.c). Each may be broken off, as the wait ---- */
Progress TitleIntroBandOpen(TitleThread *t);                /* starts the prologue and opens the band to 64 lines */
Progress TitleIntroScroll(TitleThread *t);                  /* moves the picture to its last place */
Progress TitleIntroBandWiden(TitleThread *t);               /* to nearly the whole screen */

/* ---- the text on layer 2 (intro_screens.c). What is written is seen once it is sent ---- */
void TitleIntroScreenInit(void);                            /* letters, colours, flyers' colours and tiles, the kind of screen */
void TitleIntroShowScreen(IntroScreen screen);
void TitleTextSend(void);
void TitleTextRowsUp(int first, int rows);                  /* `rows` rows from `first` on get what stands a row below them */
void TitleTextBlankLine(int row);
/* Writes a line of a text set: the number of blanks before it, the letters, a 0. Gives the next line, NULL at the
   text's end, where nothing is written. */
const u8 *TitleTextWriteLine(const u8 *text, int row);

#endif
