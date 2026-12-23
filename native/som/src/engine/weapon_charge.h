/* weapon_charge.h: striking, charging the weapon for a stronger blow, and the gauge that shows it (g.gauges). */
#ifndef SOM_WEAPON_CHARGE_H
#define SOM_WEAPON_CHARGE_H

#include "system/state.h"

enum { CHARGE_STEPS = 0x2C };                           /* steps of the gauge to a level of the charge */

void WeaponStrike(Actor *a);                            /* the plain blow, when he is free; the charge begins, unless he recharges */
void WeaponStrikeCharged(Actor *a, bool target_known);  /* the charged one, when he is free */
void WeaponCharge(Actor *hero);                         /* one frame with the button held, or of a hero whom no player leads */
void WeaponLetGo(Actor *hero);                          /* the button is not held: he strikes with the level reached, or drops the charge */

/* Where a hero's gauge has its colours: two entries, in the map's own palettes while a window is open. */
u16 *gauge_colours(const Actor *hero);

/* How much of the recharging is done, in hundredths, when `left` of it is to come. */
int WeaponRechargeDone(const Actor *hero, u8 left);

/* What a gauge is to show of a hero, `part` of `whole`, by pairs of data.recharge_colours: the first pair is for recharging, then comes
   one for each level. False: nothing. */
typedef struct GaugeShown { int part, whole, filled, below; } GaugeShown;       /* below: of the level that is reached, -1 when none is */
bool WeaponGaugeShown(const Actor *hero, GaugeShown *gauge);

/* Shows how far the weapon has recharged: `left` is a->recharge, counted down already. At 0 it holds the full figure a while. */
void StatusRechargeStep(Actor *hero, u8 left);

#endif
