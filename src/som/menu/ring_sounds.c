/* The sounds of the ring menu. */
#include "som.h"

/* Numbers of the sounds. */
enum {
    SOUND_TARGET = 0x0C, SOUND_REFUSE = 0x0D, SOUND_ACCEPT = 0x0E, SOUND_END_OUT = 0x28, SOUND_TURN = 0x29,
    SOUND_OPEN = 0x2A, SOUND_COME_IN = 0x2B, SOUND_TRADE = 0x2C, SOUND_END_IN = 0x4B, SOUND_MARK_ENEMY = 0xA3
};

/*
 * @routine D0:CEDF RingSoundPlay
 * WHAT IT DOES: Plays a sound of the ring menu.
 * HOW: Writes the order for the sound program: 2, play an effect; the number; $0F; 0. The accumulator that
 * the jumping routine had saved comes back at the end, which changes nothing here.
 * WAITS: as the sound program's door does.
 * Entry: the sound's number, the saved low byte of A. Exit: nothing.
 */
void RingSoundPlay(u8 sound, u8 saved)
{
    enum { PLAY_EFFECT = 2 };

    (void)saved;
    wr8(sound_request_number, sound);
    wr8(sound_order, PLAY_EFFECT);
    wr8(sound_request_loudness, 0x0F);
    wr8(sound_request_side, 0);
    SoundOrderDoor();
}

/*
 * @routine D0:CEF8 RingSoundTarget
 * WHAT IT DOES: Plays the sound of moving on to another target.
 * HOW: Sound $0C.
 * WAITS: as the sound program's door does.
 * Entry: nothing. Exit: nothing.
 */
void RingSoundTarget(void)
{
    RingSoundPlay(SOUND_TARGET, 0);
}

/*
 * @routine D0:CF00 RingSoundRefuse
 * WHAT IT DOES: Plays the sound of a choice that is refused.
 * HOW: Sound $0D. The other width does the same.
 * WAITS: as the sound program's door does.
 * Entry: nothing. Exit: nothing.
 */
void RingSoundRefuse(void)
{
    RingSoundPlay(SOUND_REFUSE, 0);
}

void RingSoundRefuse_a16(void)
{
    RingSoundPlay(SOUND_REFUSE, 0);
}

/*
 * @routine D0:CF08 RingSoundAccept
 * WHAT IT DOES: Plays the sound of a choice that is taken.
 * HOW: Sound $0E. The other width does the same.
 * WAITS: as the sound program's door does.
 * Entry: nothing. Exit: nothing.
 */
void RingSoundAccept(void)
{
    RingSoundPlay(SOUND_ACCEPT, 0);
}

void RingSoundAccept_a16x16(void)
{
    RingSoundPlay(SOUND_ACCEPT, 0);
}

/*
 * @routine D0:CF10 RingSoundTurn
 * WHAT IT DOES: Plays the sound of the ring turning on to another entry.
 * HOW: Sound $29.
 * WAITS: as the sound program's door does.
 * Entry: nothing. Exit: nothing.
 */
void RingSoundTurn(void)
{
    RingSoundPlay(SOUND_TURN, 0);
}

/*
 * @routine D0:CF18 RingSoundOpen
 * WHAT IT DOES: Plays the sound of the ring opening or closing.
 * HOW: Sound $2A. The other width does the same.
 * WAITS: as the sound program's door does.
 * Entry: nothing. Exit: nothing.
 */
void RingSoundOpen(void)
{
    RingSoundPlay(SOUND_OPEN, 0);
}

void RingSoundOpen_a16(void)
{
    RingSoundPlay(SOUND_OPEN, 0);
}

/*
 * @routine D0:CF20 RingSoundComeIn
 * WHAT IT DOES: Plays the sound of the ring coming in from outside the screen.
 * HOW: Sound $2B.
 * WAITS: as the sound program's door does.
 * Entry: nothing. Exit: nothing.
 */
void RingSoundComeIn(void)
{
    RingSoundPlay(SOUND_COME_IN, 0);
}

/*
 * @routine D0:CF28 ShopRingSoundTrade
 * WHAT IT DOES: Plays the sound of a trade in a shop.
 * HOW: Sound $2C. The other width does the same.
 * WAITS: as the sound program's door does.
 * Entry: nothing. Exit: nothing.
 */
void ShopRingSoundTrade(void)
{
    RingSoundPlay(SOUND_TRADE, 0);
}

void ShopRingSoundTrade_a16(void)
{
    RingSoundPlay(SOUND_TRADE, 0);
}

/*
 * @routine D0:CF30 RingSoundEndIn
 * WHAT IT DOES: Plays the sound of the two numbers that can be shown at the end of the menu coming up.
 * HOW: Sound $4B.
 * WAITS: as the sound program's door does.
 * Entry: nothing. Exit: nothing.
 */
void RingSoundEndIn(void)
{
    RingSoundPlay(SOUND_END_IN, 0);
}

/*
 * @routine D0:CF38 RingSoundEndOut
 * WHAT IT DOES: Plays the sound of those two numbers going away again.
 * HOW: Sound $28.
 * WAITS: as the sound program's door does.
 * Entry: nothing. Exit: nothing.
 */
void RingSoundEndOut(void)
{
    RingSoundPlay(SOUND_END_OUT, 0);
}

/*
 * @routine D0:CF40 RingSoundEnemyMarked
 * WHAT IT DOES: Plays the sound of an enemy marked for a character to go for.
 * HOW: Sound $A3.
 * WAITS: as the sound program's door does.
 * Entry: nothing. Exit: nothing.
 */
void RingSoundEnemyMarked(void)
{
    RingSoundPlay(SOUND_MARK_ENEMY, 0);
}
