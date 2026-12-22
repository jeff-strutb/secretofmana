/* The money, and small services of the fighting rules: two actors' numbers, and a sound. */
#include "som.h"

enum {
    RECORDS = 0x1FFF,           /* an actor record's address without the work RAM's base */
    MOST_LOW = 0x967F,          /* 9,999,999 */
    MOST_HIGH = 0x98,
    ORDER_PAY = 0x37,
    SOUND_START = 0x02,
    SOUND_LOUD = 0x0F
};

/*
 * @routine C0:395E StatusTakePairFar
 * WHAT IT DOES: Puts two actors down as the ones the fighting rules work on; the far way in.
 * HOW: A call.
 * WAITS: no.
 * Entry: the two actor records. Exit: as StatusTakePair.
 */
struct r_a16_x16_y16 StatusTakePairFar(u16 first, u16 second)
{
    return StatusTakePair(first, second);
}

/*
 * @routine C0:3962 StatusTakePair
 * WHAT IT DOES: Puts two actors down as the ones the fighting rules work on.
 * HOW: Keeps the offset of each record from $E000 and from it, a record being $200 bytes, the actor's
 * number. The offsets are handed back the other way round.
 * WAITS: no.
 * Entry: the two actor records, as addresses or offsets. Exit: X the second's offset, Y the first's; only
 * the high byte of A means anything, the second's.
 */
struct r_a16_x16_y16 StatusTakePair(u16 first, u16 second)
{
    struct r_a16_x16_y16 pair;

    wr16(rules_first, first & RECORDS);
    wr16(rules_second, second & RECORDS);
    wr8(rules_first_number, rd8(rules_first + 1) >> 1);
    wr8(rules_second_number, rd8(rules_second + 1) >> 1);
    pair.a = W(HI(second & RECORDS), 0x7E);
    pair.x = rd16(rules_second);
    pair.y = rd16(rules_first);
    return pair;
}

/*
 * @routine C0:3989 StatusPlaySoundFar
 * WHAT IT DOES: Plays a sound effect; the far way in.
 * HOW: A call.
 * WAITS: as the sound code does.
 * Entry: the sound's number. Exit: nothing.
 */
void StatusPlaySoundFar(u8 sound)
{
    StatusPlaySound(sound);
}

/*
 * @routine C0:398D StatusPlaySound
 * WHAT IT DOES: Plays a sound effect in full loudness.
 * HOW: Fills the sound code's four request bytes: order 2, the sound, $0F and 0.
 * WAITS: as the sound code does.
 * Entry: the sound's number. Exit: nothing.
 */
void StatusPlaySound(u8 sound)
{
    wr8(sound_request_number, sound);
    wr8(sound_order, SOUND_START);
    wr8(sound_request_loudness, SOUND_LOUD);
    wr8(sound_request_side, 0);
    SoundOrderDoor();
}

/*
 * @routine C0:39A4 StatusCapSum
 * WHAT IT DOES: Keeps a sum of money or experience from going over 9,999,999.
 * HOW: Compares the high byte, then the low word, of the three bytes at $03D0.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void StatusCapSum(void)
{
    u8 high = rd8(rules_sum + 2);

    if (high < MOST_HIGH) {
        return;
    }
    if (high == MOST_HIGH) {
        if (rd16(rules_sum) > MOST_LOW) {
            wr16(rules_sum, MOST_LOW);
        }
        return;
    }
    wr8(rules_sum + 2, MOST_HIGH);
    wr16(rules_sum, MOST_LOW);
}

/*
 * @routine C0:39CF StatusMoneyChange
 * WHAT IT DOES: Adds to the party's money, or pays from it.
 * HOW: Money is three bytes. A sum is capped. When there is not enough to pay, nothing is taken and
 * $CF0F is set to 1.
 * WAITS: no.
 * Entry: the amount, and $37 to pay or anything else to add. Exit: nothing.
 */
void StatusMoneyChange(u16 amount, u8 order)
{
    bool carry;
    u16 low;
    u8 high;

    if (order != ORDER_PAY) {
        carry = false;
        wr16(rules_sum, add16(amount, rd16(party_money), &carry));
        wr8(rules_sum + 2, add8(0, rd8(party_money + 2), &carry));
        StatusCapSum();
        wr16(party_money, rd16(rules_sum));
        wr8(party_money + 2, rd8(rules_sum + 2));
        return;
    }
    wr16(rules_share, amount);
    carry = true;
    low = rd16(party_money);
    wr16(rules_scratch_second, sub16(low, amount, &carry));
    high = sub8(rd8(party_money + 2), 0, &carry);
    if (!carry) {
        wr8(pack_or_money_refusal, 1);
        return;
    }
    wr8(party_money + 2, high);
    wr8(party_money, rd8(rules_scratch_second));
    wr8(party_money + 1, rd8(rules_scratch_second + 1));
}
