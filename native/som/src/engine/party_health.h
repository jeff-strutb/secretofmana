/* party_health.h: the heroes' hit points in the status line at the foot of the screen. */
#ifndef SOM_PARTY_HEALTH_H
#define SOM_PARTY_HEALTH_H

#include "system/state.h"

void ScreenHealthClearLine(void);
void ScreenHealthResetGauges(void);                     /* g.gauges afresh; no hero has a place in the line */
void ScreenHealthWrite(void);                           /* each hero's who has a place; also ScreenHealthShow */

#endif
