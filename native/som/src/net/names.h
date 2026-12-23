/*
 * names.h: what lies where in this program, by name, for sending the state of the game to another machine.
 *
 * Another system's build of the same game has the same variables, functions and tables, but none of them at the same place, nor in the same
 * order. tools/net_names.py writes them into the program once it is built, each as a number made of its name. A program without that can only
 * play with its own kind.
 */
#ifndef SOM_NET_NAMES_H
#define SOM_NET_NAMES_H

#include "system/types.h"

typedef struct Name {
    u64 number;                         /* 40 bits of its name's hash */
    s32 at;                             /* bytes from names_table */
    u32 bytes;
} Name;

void names_open(u32 data);              /* once, when the program starts, with the print of the game's data */
u64 names_game(void);                   /* the same in every build of the same sources with the same data; without names this build's own number */
bool names_there(void);

/* What a place in the program is part of, and how many bytes behind its beginning. NULL: nothing that has a name. */
const Name *name_at(const void *place, u32 *behind);
const Name *name_of(u64 number);        /* NULL: this build has nothing of that name */
void *name_place(const Name *name);

/* The variables marked KEEP, by their numbers: in the same order on every machine. */
int names_kept(void);
const Name *name_kept(int i);

#endif
