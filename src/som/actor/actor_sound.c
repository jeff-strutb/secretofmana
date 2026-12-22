/* What the actors ask of the sound program. */
#include "som.h"

enum { ORDER_ONE = 0x01, ORDER_TWO = 0x02, ORDER_EIGHTY = 0x80 };

/*
 * @routine C2:30C2 SoundActorOrderOne
 * WHAT IT DOES: Gives the sound program order 1 with a number.
 * HOW: The order's four bytes are 1, the number, 4 and 15.
 * WAITS: as the handing over does.
 * Entry: number. Exit: nothing.
 */
void SoundActorOrderOne(u8 number)
{
    wr8(sound_order, ORDER_ONE);
    wr8(sound_order + 1, number);
    wr8(sound_order + 2, 0x04);
    wr8(sound_order + 3, 0x0F);
    SoundOrderDoor();
}

/*
 * @routine C2:30E3 SoundActorEffect
 * WHAT IT DOES: Plays one of the sounds the actors make.
 * HOW: Order 2, the number of the sound, then the two bytes given with it.
 * WAITS: as the handing over does.
 * Entry: sound, its number; how, the order's last two bytes. Exit: nothing.
 */
void SoundActorEffect(u8 sound, u16 how)
{
    wr8(sound_order, ORDER_TWO);
    wr8(sound_order + 1, sound);
    wr16(sound_order + 2, how);
    SoundOrderDoor();
}

/*
 * @routine C2:30FD SoundActorOrderPlain
 * WHAT IT DOES: Gives the sound program an order that has no numbers with it.
 * HOW: Only the first of the four bytes is written. Nothing is known to call this.
 * WAITS: as the handing over does.
 * Entry: order. Exit: nothing.
 */
void SoundActorOrderPlain(u8 order)
{
    wr8(sound_order, order);
    SoundOrderDoor();
}

/*
 * @routine C2:310A SoundActorOrderEighty
 * WHAT IT DOES: Gives the sound program order $80 with a number.
 * HOW: The number goes in before the order.
 * WAITS: as the handing over does.
 * Entry: number. Exit: nothing.
 */
void SoundActorOrderEighty(u8 number)
{
    wr8(sound_order + 1, number);
    wr8(sound_order, ORDER_EIGHTY);
    SoundOrderDoor();
}
