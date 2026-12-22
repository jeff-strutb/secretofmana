/*
 * party_records.h: the heroes' records: built when one joins, cleared when a map starts, their weapons, their money.
 */
#ifndef SOM_PARTY_RECORDS_H
#define SOM_PARTY_RECORDS_H

#include "system/state.h"

void StatusPartyClear(void);            /* clears what waits in the heroes' records and works out all their values */
void StatusPartyWeapons(void);          /* each gets the party's weapon of the kind he uses, as it is forged now */
void StatusHeroBuild(Actor *hero);      /* one who joins, with what he brings along */
void StatusRecordClear(Actor *who);     /* the part of a record that belongs to the fighting rules */
void StatusMoneyFromEnemy(const Actor *enemy);

#endif
