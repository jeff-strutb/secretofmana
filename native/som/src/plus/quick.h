/*
 * quick.h: "New Game +": spells and items without the ring menu. A button opens the quick menu over the player's hero, the directions
 * walk through it, and the game goes on meanwhile; or a finger takes the thing from a panel.
 */
#ifndef SOM_PLUS_QUICK_H
#define SOM_PLUS_QUICK_H

#include "menu/ring.h"

typedef enum QuickStage { QUICK_CLOSED, QUICK_CHOOSES, QUICK_AIMS } QuickStage;

/* What a choice stands for: the spells by their numbers, then these. */
enum {
    QUICK_ELEMENTS = 0x2A,              /* the eight elements */
    QUICK_NOTHING = 0x32,               /* nobody has what is there */
    QUICK_PAIRS = 0x33,                 /* two elements, by a further direction one of them: four of these */
    QUICK_BAGS = 0x37,                  /* some items likewise: four */
    QUICK_ITEMS = 0x40,                 /* the items */
    QUICK_NONE = 0xFF                   /* nothing is chosen yet */
};

typedef struct Quick {
    QuickStage stage;
    int whose;                          /* the girl's spells, the sprite child's, or as the boy's the items */
    u8 shown;                           /* what is chosen */
    u8 row;                             /* how far the directions have led */
    u8 way;                             /* the last of them */
    RingTargets targets;                /* while it aims */
} Quick;

const Quick *plus_quick(int player);    /* NULL: it is closed */
void plus_quick_step(bool may);         /* each frame, before the buttons do anything else; not may: it closes */
bool plus_quick_offered(const Actor *hero);     /* there is something in it for him */

bool plus_quick_opens(int whose);        /* in it: he has spells, or the boy, there are items */

bool plus_quick_has(int whose, u8 choice);      /* it is there to be chosen */
bool plus_quick_ready(const Actor *hero, int whose, u8 choice);     /* and he, or for the player's hero who casts, can do it now */

int plus_quick_stands_for(u8 choice, u8 to[4]); /* the elements of a pair, the items of a bag, or itself; how many */

int plus_quick_icon(u8 choice);                 /* its number in data.ring_icons: a spell, an element or an item */
bool plus_quick_row_open(const Quick *q, u8 choice);    /* it is the element whose spells are shown */

/* The panel for a finger: a player's choices, row by row; QUICK_NONE where nothing is. For the two who cast the elements, and below
   them the spells of the one that is chosen. */
enum { QUICK_ACROSS = 4, QUICK_DOWN = 3, QUICK_CELLS = QUICK_ACROSS * QUICK_DOWN };
void plus_quick_panel(int player, u8 cells[QUICK_CELLS]);

/* quick_draw.c: what is chosen, over the hero, and the marks at the targets; in every picture. */
void plus_quick_draw(bool hidden);

#endif
