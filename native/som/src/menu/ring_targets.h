/* ring_targets.h: whom a spell or an item goes to. */
#ifndef SOM_MENU_RING_TARGETS_H
#define SOM_MENU_RING_TARGETS_H

#include "menu/ring.h"

/* at whom a spell or an item can go */
enum {
    TARGET_ALL = 0x01,                  /* also at all of them at once */
    TARGET_ONE_KIND = 0x20,             /* of the special enemies only the kind $EA */
    TARGET_SWORD_BEARER = 0x40,         /* alone: the boy, and only with the sword in his hand */
    TARGET_OTHER_SIDE = 0x10,           /* "New Game +": the other side, if there is nobody on the one */
    TARGET_THROUGH_WALL = 0x40,         /* "New Game +", with other bits: the wall around the target does not throw it back */
    TARGET_ENEMIES = 0x80               /* else the heroes */
};

/* What is asked for: two items and a spell are for those whom nothing else can reach, and in a "New Game +" two
   are not for the boy. */
typedef enum TargetUse { FOR_THE_LIVING, FOR_THE_AILING, FOR_THE_FALLEN, FOR_CASTERS } TargetUse;

/* Makes a list, where at_enemies tells which side they are on; false when nobody can be a target. The ring's is ring.targets. */
bool TargetsList(RingTargets *list, u8 targets, TargetUse use);
bool RingListTargets(u8 targets, TargetUse use);

/* For whom something is. */
TargetUse TargetUseOfItem(int item);
TargetUse TargetUseOfSpell(int spell);

/* What was chosen (ring_choice.c): the spell and its targets are noted in the caster's record; an item is one less. */
void SpellOrderWrite(Actor *hero, int spell, int spirit, const RingTargets *targets);
void PackTakeOne(int slot);

/* Lets the player choose one of ring.targets. */
typedef enum RingChoice { CHOICE_WAITING, CHOICE_MADE, CHOICE_CALLED_OFF } RingChoice;
RingChoice RingChooseTarget(void);

#endif
