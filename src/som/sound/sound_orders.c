/* The game's orders to the sound program: the doors of the sound bank and the plain commands. */
#include "som.h"

enum {
    ORDER_SONG = 0x01, ORDER_READY_SONG = 0x70, ORDER_CONTROL = 0x80,
    ORDER_STOP_ALL = 0xF0, ORDER_STOP_EFFECTS = 0xF2,
    NO_SONG = 0xFF
};

/*
 * @routine C3:0000 SoundStartDoor
 * WHAT IT DOES: Door to the loading of the sound program at the start of the game.
 * HOW: A jump, so that the caller's address does not depend on what follows.
 * WAITS: as the loading does.
 * Entry: nothing. Exit: nothing.
 */
void SoundStartDoor(void)
{
    SoundStart();
}

/*
 * @routine C3:0004 SoundOrderDoor
 * WHAT IT DOES: Door for every order to the sound program: the game puts four bytes at $1E00 and comes here.
 * HOW: A jump.
 * WAITS: as the order does.
 * Entry: the order at $1E00. Exit: nothing.
 */
void SoundOrderDoor(void)
{
    SoundOrder();
}

/*
 * @routine C3:0160 SoundOrder
 * WHAT IT DOES: Hands the order at $1E00 to the sound program.
 * HOW: Saves the caller's registers and widths, goes to data bank 0 and the direct page $1E00, and runs on
 * into SoundTakeOrder. The three saved registers are its parameters. They are only put back for the caller,
 * so the C gives zeros.
 * WAITS: as the order does.
 * Entry: the order at $1E00. Exit: nothing.
 */
void SoundOrder(void)
{
    SoundTakeOrder(0, 0, 0);
}

/*
 * @routine C3:0175 SoundTakeOrder
 * WHAT IT DOES: Takes the order at $1E00 and sends it the way its number asks for.
 * HOW: The number is taken out, so that an order is carried out once. 0 is no order, 1 starts a song, $70 to
 * $7F are short for one of sixteen ready made orders; all others go to the sound program as they stand.
 * WAITS: as the order does.
 * Entry: s1, s2, s3, the first caller's Y, X and A, saved. Exit: nothing.
 */
void SoundTakeOrder(u16 s1, u16 s2, u16 s3)
{
    u8 order = rd8(sound_order);

    wr8(sound_order, 0);
    if (order == 0) {
        SoundOrderEnd(s1, s2, s3);
    } else if (order == ORDER_SONG) {
        SoundPlaySong(order, s1, s2, s3);
    } else if (order >= ORDER_READY_SONG && order < ORDER_CONTROL) {
        SoundReadyOrder(order, s1, s2, s3);
    } else {
        SoundSendCommand(order, s1, s2, s3);
    }
}

/*
 * @routine C3:018D SoundOrderEnd
 * WHAT IT DOES: The common end of every way through the sound code.
 * HOW: Puts back the registers, widths, direct page and data bank saved at the door, and returns to the game.
 * Nothing of that is left in the C.
 * WAITS: no.
 * Entry: s1, s2, s3, the first caller's Y, X and A, saved. Exit: nothing.
 */
void SoundOrderEnd(u16 s1, u16 s2, u16 s3)
{
    (void)s1;
    (void)s2;
    (void)s3;
}

/*
 * @routine C3:059F SoundSendCommand
 * WHAT IT DOES: Sends an order that needs nothing more than its four bytes: an effect, a fade, a stop.
 * HOW: The parameters go to ports 3, 2 and 1, then the command to port 0, once the port no longer shows the
 * same command from before. When all sound ($F0) or the music ($F1) is stopped, the song is noted as the one
 * before and none as playing. The program answers with the command, and port 0 is cleared.
 * WAITS: for the sound program to be done with an equal command, and to answer this one.
 * Entry: command, the order's first byte; the rest at $1E01; s1, s2, s3, the first caller's Y, X and A.
 * Exit: nothing.
 */
void SoundSendCommand(u8 command, u16 s1, u16 s2, u16 s3)
{
    u8 parameter = rd8(sound_order + 3);

    wr8(APUIO3, parameter);
    parameter = rd8(sound_order + 2);
    wr8(APUIO2, parameter);
    parameter = rd8(sound_order + 1);
    wr8(APUIO1, parameter);
    while (rd8(APUIO0) == command) {
    }
    wr8(APUIO0, command);

    if (command >= ORDER_STOP_ALL && command < ORDER_STOP_EFFECTS) {
        u8 song = rd8(song_now);

        if (!(song & 0x80)) {
            wr8(song_before, song);
            wr16(song_before_how, rd16(song_now_echo));
        }
        wr8(song_now, NO_SONG);
    }

    while (rd8(APUIO0) != command) {
    }
    wr8(APUIO0, 0);
    SoundOrderEnd(s1, s2, s3);
}

/*
 * @routine C3:05F3 SoundReadyOrder
 * WHAT IT DOES: Carries out the orders $70 to $7F: each stands for a whole order from a table.
 * HOW: The number's lower half picks four bytes, which are put at $1E00 as if the game had written them, and
 * taken from there. In the ROM they start the songs 0 to 15.
 * WAITS: as the order does.
 * Entry: order, $70 to $7F; s1, s2, s3, the first caller's Y, X and A. Exit: nothing.
 */
void SoundReadyOrder(u8 order, u16 s1, u16 s2, u16 s3)
{
    u16 entry = (u16)((order & 0x0F) * 4);

    wr16(sound_order + 2, rd16(sound_ready_orders + 2 + entry));
    wr16(sound_order, rd16(sound_ready_orders + entry));
    SoundTakeOrder(s1, s2, s3);
}
