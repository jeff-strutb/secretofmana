/* status_random.c: the fighting rules' random numbers, and the clearing of their variables. */
#include "menu/status_random.h"

#include "menu/battle_messages.h"
#include "system/state.h"

enum { NUMBERS = 15 };

static KEEP u8 numbers[NUMBERS];        /* a ring */
static KEEP int turn;                   /* which of them is next */

/*
 * @routine C0:38A0 StatusRandom
 * @routine C0:3872 StatusRandomFar
 * @routine C0:389C StatusRandomByteFar
 * WHAT IT DOES: The random number generator of the fighting rules.
 * HOW: Fifteen bytes in a ring. The one whose turn it is gets added to the one before it, which keeps the sum and is the
 * number; then the next has its turn.
 */
u8 StatusRandom(void)
{
    int before = turn == 0 ? NUMBERS - 1 : turn - 1;

    numbers[before] = (u8)(numbers[before] + numbers[turn]);
    turn = turn == NUMBERS - 1 ? 0 : turn + 1;
    return numbers[before];
}

/*
 * @routine C0:3888 StatusRandomBelow
 * @routine C0:3884 StatusRandomBelowFar
 * WHAT IT DOES: Gives a random number below a limit.
 */
u8 StatusRandomBelow(u8 limit)
{
    return (u8)(limit * StatusRandom() >> 8);
}

/* Fills the ring from a shift register, whose new top bit is the exclusive or of bits 0 and 14. For each number it is
   shifted until its low bit is set, and the eight bits above that are the number. Returns the register. */
static u16 fill_ring(u16 seed)
{
    for (int i = 0; i < NUMBERS; i++) {
        do {
            u16 top = (u16)((seed ^ seed >> 14) & 1);

            /* the original sets bit 15 before the shift, so the new bit comes in as bit 14 */
            seed = top ? (u16)((seed | 0x8000) >> 1) : (u16)(seed >> 1);
        } while (!(seed & 1));
        numbers[i] = (u8)(seed >> 1);
    }
    return seed;
}

static bool every_bit_occurs(void)
{
    u8 together = 0;

    for (int i = 0; i < NUMBERS; i++)
        together |= numbers[i];
    return together == 0xFF;
}

/*
 * @routine C0:38CE StatusVariablesClear
 * WHAT IT DOES: Clears the fighting rules' variables and the messages that wait, and starts the random numbers.
 * HOW: The fifteen numbers are made all over again until each bit is set in one of them.
 */
void StatusVariablesClear(u16 seed)
{
    enum { PLAIN_SEED = 0x7524 };       /* in place of 0, which would never change */

    g.party_changed = false;
    g.fight_over = false;
    g.rules_ailments_begun = 0;
    g.rules_ailments_given = 0;
    g.rules_strength = 0;
    g.magic_element_factor = 0;
    g.magic_level = 0;
    TextQueueStartMap();

    if (seed == 0)
        seed = PLAIN_SEED;
    do
        seed = fill_ring(seed);
    while (!every_bit_occurs());
    turn = 0;
}
