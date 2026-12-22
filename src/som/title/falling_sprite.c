/* A thread with one small sprite that falls down and to the left, growing and shrinking. */
#include "som.h"

/* What the thread keeps: six bytes in bank 7F. */
#define FALLER_SPRITE title_record_head
#define FALLER_PHASE  (title_record_head + 2)
#define FALLER_HOLD   (title_record_head + 4)
enum { FALLER_BYTES = 6 };

/* It grows a tile a frame up to PHASE_HOLD, keeps its size for a while, and shrinks again to the end. */
enum { PHASE_HOLD = 7, PHASE_END = 15 };

/* A sprite's record. */
#define SPRITE_FLAGS   title_record_head
#define SPRITE_PALETTE (title_record_head + 1)
#define SPRITE_Y       (title_record_head + 2)
#define SPRITE_X       (title_record_head + 4)
#define SPRITE_TILE    (title_record_head + 6)
enum { SPRITE_KIND = 0x0B, FIRST_TILE = 0x20 };

/*
 * @routine E0:B312 TitleFallerThread
 * WHAT IT DOES: The thread of one falling sprite: makes it, lets it fall, gives it back.
 * HOW: One call after the other. Nothing found starts this thread.
 * WAITS: for frames, as many as the sprite lives.
 * Entry: X, not used. Exit: nothing.
 */
void TitleFallerThread(u16 x)
{
    u16 faller = TitleFallerInit();

    (void)x;
    TitleFallerFall(faller);
    TitleFallerGive(faller);
}

/*
 * @routine E0:B333 TitleFallerThreadEnd
 * WHAT IT DOES: What the falling sprite's thread does when it is ended: nothing.
 * HOW: The original only saves and restores registers.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void TitleFallerThreadEnd(void)
{
}

/*
 * @routine E0:B342 TitleFallerInit
 * WHAT IT DOES: Makes the falling sprite at a chance place.
 * HOW: It starts on one of the 48 lines from 56 on and one of the 112 columns from 128 on, with palette 0
 * and the tile's bit 8 clear. How long it keeps its full size, 1 to 16 frames, is up to chance too. The byte
 * 8 written for the palette has its low three bits 0. If the routine that takes a sprite drops its caller,
 * this one ends too.
 * WAITS: no.
 * Entry: nothing. Exit: the address of what the thread keeps, in bank 7F.
 */
u16 TitleFallerInit(void)
{
    u16 faller = TitleMemoryTakeFilled(0x0000, FALLER_BYTES), sprite;
    struct r_a16_x16_drop taken = TitleSpriteTake(SPRITE_KIND, faller);
    struct r_a16_x16 chance;

    if (taken.drop) {
        return taken.x;
    }
    sprite = taken.x;
    wr8(SPRITE_PALETTE + sprite, 8);
    wr8(SPRITE_FLAGS + sprite, 0);
    chance = TitleRandomBelow(W(HI(taken.a), 0x30), sprite);
    wr16(SPRITE_Y + sprite, (u16)(chance.a + 0x38));
    chance = TitleRandomBelow(0x70, sprite);
    wr16(SPRITE_X + sprite, (u16)(chance.a + 0x80));
    wr16(SPRITE_TILE + sprite, FIRST_TILE);
    wr16(FALLER_SPRITE + faller, sprite);
    chance = TitleRandomBelow(0x10, faller);
    wr16(FALLER_HOLD + faller, (u16)(chance.a + 1));
    return faller;
}

/*
 * @routine E0:B3A8 TitleFallerFall
 * WHAT IT DOES: Shows the sprite and moves it, frame by frame, until its last phase is over.
 * HOW: Draws it, waits a frame, takes a step.
 * WAITS: a frame each time round.
 * Entry: the address of what the thread keeps. Exit: nothing.
 */
void TitleFallerFall(u16 faller)
{
    do {
        u16 sprite = rd16(FALLER_SPRITE + faller);

        (void)TitleSpriteDraw(sprite);
        (void)TitleThreadWait(1);
        TitleFallerStep(faller);
    } while (rd8(FALLER_PHASE + faller) < PHASE_END);
}

/*
 * @routine E0:B3D3 TitleFallerStep
 * WHAT IT DOES: One frame of the falling sprite.
 * HOW: Up to phase 7 it goes a line down and a column to the left, a tile further each time. In phase 7 it
 * only moves, until the chance number of frames is over. After that it stands still and goes back through the
 * tiles. Only low bytes are counted.
 * WAITS: no.
 * Entry: the address of what the thread keeps. Exit: nothing.
 */
void TitleFallerStep(u16 faller)
{
    u8 phase = rd8(FALLER_PHASE + faller);
    u16 sprite;

    if (phase > PHASE_HOLD) {
        inc8(FALLER_PHASE + faller);
        sprite = rd16(FALLER_SPRITE + faller);
        dec8(SPRITE_TILE + sprite);
    } else if (phase < PHASE_HOLD) {
        inc8(FALLER_PHASE + faller);
        sprite = rd16(FALLER_SPRITE + faller);
        inc8(SPRITE_Y + sprite);
        dec8(SPRITE_X + sprite);
        inc8(SPRITE_TILE + sprite);
    } else {
        sprite = rd16(FALLER_SPRITE + faller);
        inc8(SPRITE_Y + sprite);
        dec8(SPRITE_X + sprite);
        if (dec8(FALLER_HOLD + faller) == 0) {
            inc8(FALLER_PHASE + faller);
        }
    }
}

/*
 * @routine E0:B416 TitleFallerGive
 * WHAT IT DOES: Gives back the falling sprite and the memory of what the thread keeps.
 * HOW: The sprite is hidden first.
 * WAITS: no.
 * Entry: the address of what the thread keeps. Exit: nothing.
 */
void TitleFallerGive(u16 faller)
{
    u16 sprite = rd16(FALLER_SPRITE + faller);

    (void)TitleSpriteGive(sprite);
    TitleMemoryGive(faller);
}
