/* A boss that holds a character lets him go. */
#include "som.h"

/*
 * @routine C2:EFBE EnemyHolderRelease
 * WHAT IT DOES: Lets the character go whom the boss holds, when the boss is beaten.
 * HOW: The character's number is the word $A9 of the boss's record. His record gets 1 at $01B4 and loses
 * bit 7 of $0E.
 * WAITS: no.
 * Entry: nothing. Exit: the boss's record.
 */
u16 EnemyHolderRelease(void)
{
    u16 self = rd16(actor_now);
    u16 number = rd16(map_scroll_x + 1 + self);
    u16 hero = (u16)((W(LO(number), HI(number)) << 1) + 0xE000);

    wr8(actor_held_time + hero, 1);
    clear8(scratch_o + hero, 0x80);
    return self;
}
