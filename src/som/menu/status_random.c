/* The fighting rules' random numbers, and the clearing of their variables. */
#include "som.h"

enum {
    NUMBERS = 15,               /* bytes the generator keeps */
    SEED_TAPS = 0x4001,         /* the two bits of the seed that make its new top bit */
    PLAIN_SEED = 0x7524,
    MESSAGES = 0xFE00,          /* the message queue, in bank 7E */
    MESSAGE_WORDS = 99
};

/*
 * @routine C0:3872 StatusRandomFar
 * WHAT IT DOES: Gives a random number to callers outside the fighting rules.
 * HOW: Goes over to the rules' direct page for the call.
 * WAITS: no.
 * Entry: nothing. Exit: the number in the low byte; the high byte is always $0F.
 */
u16 StatusRandomFar(void)
{
    return StatusRandom();
}

/*
 * @routine C0:3884 StatusRandomBelowFar
 * WHAT IT DOES: Gives a random number below a limit; the far way in.
 * HOW: A call.
 * WAITS: no.
 * Entry: the limit. Exit: 0 to the limit less one.
 */
u8 StatusRandomBelowFar(u8 limit)
{
    return StatusRandomBelow(limit);
}

/*
 * @routine C0:3888 StatusRandomBelow
 * WHAT IT DOES: Gives a random number below a limit.
 * HOW: The high byte of the limit times a random byte.
 * WAITS: no.
 * Entry: the limit. Exit: 0 to the limit less one.
 */
u8 StatusRandomBelow(u8 limit)
{
    wr8(WRMPYA, limit);
    wr8(WRMPYB, LO(StatusRandom()));
    return rd8(RDMPYH);
}

/*
 * @routine C0:389C StatusRandomByteFar
 * WHAT IT DOES: Gives a random byte; the far way in for code that is on the rules' direct page.
 * HOW: A call.
 * WAITS: no.
 * Entry: nothing. Exit: the number.
 */
u8 StatusRandomByteFar(void)
{
    return LO(StatusRandom());
}

/*
 * @routine C0:38A0 StatusRandom
 * WHAT IT DOES: The random number generator of the fighting rules.
 * HOW: Fifteen bytes in a ring. The one whose turn it is gets added to the one before it, which keeps
 * the sum and is the number; then the next has its turn.
 * WAITS: no.
 * Entry: nothing. Exit: the number in the low byte; the high byte is always $0F.
 */
u16 StatusRandom(void)
{
    u8 turn = rd8(random_turn);
    u8 number;

    wr8(rules_product, rd8(random_numbers + turn));
    turn--;
    if (turn & 0x80) {
        turn = NUMBERS - 1;
    }
    number = rd8(random_numbers + turn);
    number = (u8)(number + rd8(rules_product));
    wr8(random_numbers + turn, number);
    (void)inc8(random_turn);
    if (rd8(random_turn) == NUMBERS) {
        wr8(random_turn, 0);
    }
    return W(NUMBERS, number);
}

/*
 * @routine C0:38CE StatusVariablesClear
 * WHAT IT DOES: Clears the fighting rules' variables and the message queue and starts the random numbers.
 * HOW: Clears $0380 to $03FF and 198 bytes of the queue. The seed is a shift register: its new top bit is
 * the exclusive or of bits 0 and 14. For each of the fifteen numbers it is shifted until its low bit is
 * set, and the eight bits above that are the number. If there is a bit that none of the fifteen has set,
 * it makes them all over again. A seed of 0 is replaced, since it would never leave 0.
 * WAITS: no.
 * Entry: the seed, or 0. Exit: nothing.
 */
void StatusVariablesClear(u16 seed)
{
    u8 together;

    for (u16 i = 0; i < 0x20; i += 2) {
        wr16(rules_flags + i, 0);
        wr16(message_wait + i, 0);
        wr16(weapon_pointer + i, 0);
        wr16(rules_unread_words + i, 0);
    }
    for (u16 i = 0; i < MESSAGE_WORDS * 2; i += 2) {
        wr16(at_pointer + MESSAGES + i, 0);
    }
    wr16(rules_seed, seed);
    if (seed == 0) {
        seed = PLAIN_SEED;
    }
    wr16(rules_seed, seed);

    do {
        wr8(rules_count, NUMBERS);
        for (u16 i = 0; i < NUMBERS; i++) {
            do {
                u16 taps = rd16(rules_seed) & SEED_TAPS;

                seed = rd16(rules_seed);
                if (taps != 0 && taps != SEED_TAPS) {
                    seed = (u16)((seed | 0x8000) >> 1);
                } else {
                    seed >>= 1;
                }
                wr16(rules_seed, seed);
            } while (!(seed & 1));
            wr8(random_numbers + i, (u8)(seed >> 1));
            (void)dec8(rules_count);
        }
        wr8(rules_count, NUMBERS);
        together = 0;
        for (u16 i = 0; i < NUMBERS; i++) {
            together |= rd8(random_numbers + i);
            (void)dec8(rules_count);
        }
    } while (together != 0xFF);
    wr8(random_turn, 0);
}
