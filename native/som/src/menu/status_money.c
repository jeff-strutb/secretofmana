/* status_money.c: the party's money, and small services of the fighting rules: two actors' numbers, and a sound. */
#include "menu/status_money.h"

#include "audio/orders.h"

/*
 * @routine C0:398D StatusPlaySound
 * @routine C0:3989 StatusPlaySoundFar
 * WHAT IT DOES: Plays a sound effect in full loudness.
 */
void StatusPlaySound(u8 sound)
{
    SoundPlayEffect(sound, true, 0);
}

/*
 * @routine C0:39A4 StatusCapSum
 * WHAT IT DOES: Keeps a sum of money or experience from going over 9,999,999.
 */
u32 StatusCapSum(u32 sum)
{
    return sum > STATUS_SUM_MOST ? STATUS_SUM_MOST : sum;
}

/*
 * @routine C0:39CF StatusMoneyChange
 * WHAT IT DOES: Adds to the party's money.
 */
void StatusMoneyAdd(u16 amount)
{
    g.party_money = StatusCapSum(g.party_money + amount);
}

/* The other half of StatusMoneyChange: pays, if there is enough. */
bool StatusMoneyPay(u16 amount)
{
    if (g.party_money < amount) {
        g.event_flags[FLAG_PACK_OR_MONEY_REFUSAL] = 1;
        return false;
    }
    g.party_money -= amount;
    return true;
}
