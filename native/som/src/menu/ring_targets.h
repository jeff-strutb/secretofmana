/* ring_targets.h: whom a spell or an item goes to. */
#ifndef SOM_MENU_RING_TARGETS_H
#define SOM_MENU_RING_TARGETS_H

#include "menu/ring.h"

/* at whom a spell or an item can go */
enum {
    TARGET_ALL = 0x01,                  /* also at all of them at once */
    TARGET_ONE_KIND = 0x20,             /* of the special enemies only the kind $EA */
    TARGET_SWORD_BEARER = 0x40,         /* the boy alone, and only with the sword in his hand */
    TARGET_ENEMIES = 0x80               /* else the heroes */
};

/* What is asked for: two items and a spell are for those whom nothing else can reach. */
typedef enum TargetUse { FOR_THE_LIVING, FOR_THE_AILING, FOR_THE_FALLEN } TargetUse;

/* Makes ring.targets; false when nobody can be a target. */
bool RingListTargets(u8 targets, TargetUse use);

/* Lets the player choose one of ring.targets. */
typedef enum RingChoice { CHOICE_WAITING, CHOICE_MADE, CHOICE_CALLED_OFF } RingChoice;
RingChoice RingChooseTarget(void);

#endif
