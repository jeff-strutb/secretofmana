/* The sprite table of a frame: beginning it and hiding what is left over. */
#include "som.h"

enum { HIGH_TABLE = 0x0200, HIGH_TABLE_BYTES = 0x20 };

/*
 * @routine C0:BCAB SpriteHideLeftOver
 * WHAT IT DOES: Hides the sprites that the frame before used and this one does not.
 * HOW: From the first free sprite on each gets the place 255, 224, below the
 * picture, up to where the last frame ended or the table does, and that one too.
 * Then the end is noted for the next frame.
 * WAITS: no.
 * Entry: the first free sprite in $7C. Exit: nothing.
 */
void SpriteHideLeftOver(void)
{
    enum { BELOW_PICTURE = 0xE0FF, LAST_SPRITE = 0x01FC, SPRITE_BYTES = 4 };

    u16 at = rd16(sprite_next);
    do {
        if (at >= rd16(sprites_before)) {
            break;
        }
        wr16(sprite_table + at, BELOW_PICTURE);
        at += SPRITE_BYTES;
    } while (at < LAST_SPRITE);
    wr16(sprite_table + at, BELOW_PICTURE);
    wr16(sprites_before, rd16(sprite_next));
}

/*
 * @routine C0:BCCC SpriteBeginFrame
 * WHAT IT DOES: Begins the sprites of a new frame.
 * HOW: Sets the counters to the first sprite and clears the table of the ninth x
 * bits. While $CFF7 is not 0 another call puts its sprites in first.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void SpriteBeginFrame(void)
{
    wr16(sprite_high_bit, 1);
    wr16(sprite_high_byte, 0);
    wr16(sprite_next, 0);
    wr16(sprite_next + 1, 0);
    for (u16 at = 0; at < HIGH_TABLE_BYTES; at += 2) {
        wr16(sprite_table + HIGH_TABLE + at, 0);
    }
    if (rd8(event_flags + 247) != 0) {
        EffectDoorUpdate();
    }
}
