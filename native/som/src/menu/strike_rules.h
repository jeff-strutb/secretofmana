/*
 * strike_rules.h: the blows an actor has been dealt.
 */
#ifndef SOM_STRIKE_RULES_H
#define SOM_STRIKE_RULES_H

#include "system/state.h"

void StatusBlowsTaken(Actor *struck);   /* works out every blow since its last turn: hit or miss, damage, ailments */

#endif
