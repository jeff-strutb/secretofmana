/*
 * title.h: the ground the title program stands on: its threads, what they tell each other, its pads, sprites, colours
 * and random numbers. The intro, the prologue, the scenery and the sky (intro.h, scenery.h, sky.h) are built on it.
 *
 * A thread is a record with a routine that is called again and again, as flow.h has it: it returns WAITING when it has
 * gone to sleep with one of the waits below, DONE when it is over. Once a frame the program counts the threads' timers,
 * reads the pads, and then runs every thread that is awake, the lowest number of `priority` first and among equals the one
 * that was woken first, until all sleep. A thread woken by another one's message so runs in the same frame.
 */
#ifndef SOM_TITLE_H
#define SOM_TITLE_H

#include "system/flow.h"
#include "system/types.h"

/* ---- the program: two parts of the game (flow.h) ---- */
Progress TitleProgramIntro(void);       /* the intro, until a button ends it; the menu of the title follows */
Progress TitleProgramSky(void);         /* the sky, which an event leads to; it goes on until the game is started again */

/* ---- threads ---- */
typedef struct TitleThread TitleThread;
typedef Progress (*TitleRoutine)(TitleThread *t);

/* What a thread is made from. `end` is run in place of `run`, from its beginning, once the thread is told to end early;
   it may wait too. NULL where nothing ever ends the thread, or there is nothing to do. */
typedef struct TitlePlan {
    TitleRoutine run, end;
    u8 priority;
} TitlePlan;

/* The two the program begins with (owner title-2). The original's priorities: intro 0x70, sound 0x72, skip 0x74,
   prologue and makers 0x78, flyer 0x80, scenery 0x90; sky 0x80, panel 0x70, picture 0x80, falling sprite 0x80. */
extern const TitlePlan title_intro_plan;
extern const TitlePlan title_sky_plan;

/* What a message says. The original has numbers that mean something else for each sender. */
typedef enum TitleWord {
    TITLE_EMPTY,                /* only wakes, or answers */
    TITLE_TEXT_READY,           /* the prologue's or the makers' thread: may I begin? */
    TITLE_TEXT_DONE,            /* the same: all lines were shown */
    TITLE_SCENERY_LOADED,       /* the scenery's thread: its colours are there */
    TITLE_SCENERY_DONE          /* the same: the whole picture is there */
} TitleWord;

typedef enum TitleWoken { TITLE_TIME_UP, TITLE_MESSAGE, TITLE_BUTTON } TitleWoken;

/* The original has room for 20 threads and keeps one for itself. The intro does run out of them, and then goes without
   some of its flyers. */
enum { TITLE_THREADS = 19 };
enum { TITLE_INBOX = 64 };      /* more than all threads, a timer and the pads can send before the reader's turn */

typedef struct TitleMessage {
    TitleWoken kind;
    TitleWord word;             /* of a TITLE_MESSAGE */
    TitleThread *from;          /* of a TITLE_MESSAGE: to be compared, and answered while the sender lives */
} TitleMessage;

struct TitleThread {
    /* for the thread's own routine */
    int number;                 /* 0 to 18: its place among what a routine keeps for each thread that runs it */
    TitleThread *parent;        /* who started it, NULL for the program's first */
    Step step;                  /* of `run` or `end`; a routine that several threads run keeps no static Step */
    TitleMessage got;           /* how the last wait ended */

    /* for title/threads.c */
    const TitlePlan *plan;
    enum { TITLE_FREE, TITLE_AWAKE, TITLE_ASLEEP, TITLE_ENDED } state;
    bool ending;                /* runs plan->end */
    bool in_wait;               /* its routine is inside one of the waits */
    bool counting;              /* its timer goes */
    u16 frames_left;
    u32 awake_since;            /* a count of wakings, for the order among equals */
    TitleMessage inbox[TITLE_INBOX];
    int waiting_messages;
};

/* Starts a thread; its first turn comes in this frame. NULL if all are in use, and nothing is started. */
TitleThread *TitleThreadStart(TitleThread *parent, const TitlePlan *plan);

/* Has a thread go on with its `end` when its turn comes, wherever it was. NULL, or one that is over, is passed over. */
void TitleThreadEnd(TitleThread *t);

/* ---- a thread's waits: `if (TitleThreadWait(t, 4) == WAITING) return WAITING;`, then t->got tells how it ended ----
   Each ends with the next message, if there is one before the time is up. */
Progress TitleThreadWait(TitleThread *t, int frames);   /* 0: only lets the others that are awake have their turn */
Progress TitleThreadWaitRest(TitleThread *t);           /* what the wait before had left, or for ever if nothing */
Progress TitleMessageWait(TitleThread *t);              /* for a message or a button, however long */

/* A message to a thread that is over, or to NULL, is lost. */
void TitleMessageSend(TitleThread *from, TitleThread *to, TitleWord word);

/* ---- the pads ----
   The thread is told (TITLE_BUTTON) when one of `buttons` (BUTTON_, controls.h) is pressed on any pad. */
void TitlePadTake(TitleThread *t, u16 buttons);
void TitlePadGive(TitleThread *t);

/* ---- random numbers: the title program's own generator ---- */
int TitleRandomBelow(int limit);        /* 0 to limit - 1; limit 1 to 256. For 1 no number is drawn */

/* ---- sprites, all of 8 by 8 dots; they are shown at the end of the frame ---- */
typedef struct TitleSprite {
    s16 x, y;
    u16 tile;                   /* in TILES_SPRITES, 0 to 511 */
    u8 palette;                 /* 0 to 7 */
    bool flip_x, flip_y;
    bool hidden;                /* keeps its place but is not shown */
    /* for title/sprite_records.c */
    u8 kind;                    /* the low two bits are the priority on the screen */
    bool used;
} TitleSprite;

void TitleSpriteInit(u8 kind);          /* all are free. The intro's kind is 0x0F, the sky's 0x0B */

/* Takes a free sprite, the last that had this kind before if there is one: of two sprites the lower number lies in front.
   It keeps the settings of its last use. NULL if all 128 are in use, which some flyers of the intro can meet. */
TitleSprite *TitleSpriteTake(u8 kind);

/* Shows a sprite as it is now set; until then a change is not seen. To draw or give back NULL hides the sprite number 0
   until it is drawn again, as the original does. */
void TitleSpriteDraw(TitleSprite *s);
void TitleSpriteGive(TitleSprite *s);

/* ---- colours: sixteen palettes of 16, 0 to 7 the layers', 8 to 15 the sprites' ---- */
int TitlePaletteTake(int first);        /* the first free one of the eight from `first` (0 or 8) on; -1 if none */
void TitlePaletteLoad(int palette, int first, int count, const u16le *colours);  /* seen once it is sent */
void TitlePaletteSend(int palette);                     /* all 16 */
void TitlePaletteSendPart(int palette, int first, int count);
#if JP
void TitlePaletteTurnUp(int palette, int first, int last);   /* each colour to the next higher place, the last to the first */
#endif

/* ---- what has no counterpart here, and what takes its place ----
 * memory          a static struct, or one for each thread: `static Flyer flyers[TITLE_THREADS]`, by t->number
 * registers       `picture` (video.h), at once. The program starts with everything off, mode 1 with the text in front,
 *                 no colour sums, brightness 0
 * transfers       video_tiles, video_map, video_colours; those line by line: video_lines, video_line_colour
 * tile groups     TILES_TITLE_1 to _3 for layers 1 to 3, TILES_SPRITES; tiles count from 0 in each
 * tilemaps        MAP_TITLE_1 to _3; to open one sets its layer's scroll to 0
 * pad adapters    there are none to be on the wrong port: no pause, no line about it
 *
 * The original hides the nine tiles of the flyers behind the last lines of the two tilemaps. Here they are a set of data
 * of their own, sent to TILES_SPRITES as tiles 0 to 8, in the order of a flyer's sprites.
 *
 * News of the scenery ends whatever wait of the intro it meets. The original's scenery takes many seconds to unpack,
 * here it is there at once: TITLE_SCENERY_LOADED would be used up by the fading in before the wait for it, which is of
 * 32767 frames, and TITLE_SCENERY_DONE would cut the 270 frames of the presenter's name to nothing. The intro has to
 * remember both instead of ending a wait with them.
 */

#endif
