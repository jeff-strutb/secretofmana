/*
 * status_money.h: the party's money, sums that have a limit, and two small helpers of the fighting rules.
 */
#ifndef SOM_STATUS_MONEY_H
#define SOM_STATUS_MONEY_H

#include "system/state.h"

enum { STATUS_SUM_MOST = 9999999 };

u32 StatusCapSum(u32 sum);              /* money or experience: STATUS_SUM_MOST at most */
void StatusMoneyAdd(u16 amount);
bool StatusMoneyPay(u16 amount);        /* false: there is not enough, nothing is taken, and the event flag
                                           FLAG_PACK_OR_MONEY_REFUSAL is 1; it is left alone when it goes well */
void StatusPlaySound(u8 sound);         /* an effect, at full loudness */

#endif
