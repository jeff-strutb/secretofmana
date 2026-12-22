/* Tables copied whole: the colours of the sprites kept for later, and the steps of events' walks. */
#include "som.h"

enum { SPRITE_COLOURS_LAST = 0xFE };

/*
 * @routine C2:AB30 ScreenSpriteColoursBack
 * WHAT IT DOES: Brings the kept colours of the sprites back.
 * HOW: Copies 128 colours, the last one first.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void ScreenSpriteColoursBack(void)
{
    for (int at = SPRITE_COLOURS_LAST; at >= 0; at -= 2) {
        wr16(sprite_palettes + (u32)at, rd16(sprite_palettes_kept + (u32)at));
    }
}

/*
 * @routine C2:AB42 ScreenSpriteColoursKeep
 * WHAT IT DOES: Keeps the colours of the sprites.
 * HOW: Copies 128 colours, the last one first.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void ScreenSpriteColoursKeep(void)
{
    for (int at = SPRITE_COLOURS_LAST; at >= 0; at -= 2) {
        wr16(sprite_palettes_kept + (u32)at, rd16(sprite_palettes + (u32)at));
    }
}

/*
 * @routine C2:AEF4 ObjectStepTableCopy
 * WHAT IT DOES: Copies the speeds that go with the animation numbers from $8F on to work RAM.
 * HOW: 28 entries of four bytes, from $C2:AF05 to $7E:C700: speed ahead, speed down, speed
 * upwards; $80 leaves a speed as it is.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void ObjectStepTableCopy(void)
{
    enum { SPEEDS = 0xC2AF05, SPEEDS_COPY = 0x7EC700, SPEEDS_SIZE = 0x70 };
    move_up(SPEEDS_COPY, SPEEDS, SPEEDS_SIZE);
}
