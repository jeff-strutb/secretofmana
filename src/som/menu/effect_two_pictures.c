/* Spell effects: number 2, spell $24, a large picture at each target that changes between two frames. */
#include "som.h"

/* What the record of a running effect holds, for each target and for the pictures as a whole:
   the part's own record, the routine that moves it and the one that ends it. */
enum { TARGET_SIZE = 8, PICTURE_STEP = 0x2C01, PICTURE_END = 0x2BFC };
enum { PICTURES_STEP = 0x3711, PICTURES_END = 0x345A };

/* The record of the picture at one target: the addresses of its sprites, then the target's place. */
enum { PIECES = 16, PLACE = 0x20, RECORD_SIZE = 0x26 };

/*
 * @routine DC:F927 EffectKind2OpenFar
 * WHAT IT DOES: Far door to the start of effect number 2.
 * HOW: A call and a far return.
 * WAITS: as the start does.
 * Entry: the effect's record. Exit: nothing.
 */
void EffectKind2OpenFar(u16 effect)
{
    EffectKind2Open(effect);
}

/*
 * @routine DC:F92B EffectKind2Open
 * WHAT IT DOES: Starts effect number 2: loads its pictures and sets one up at every target.
 * HOW: Once in 64 times, by chance, another effect that has no number is started instead. Else the effect
 * lasts 270 frames; the pictures and every target get their records and the routines that move and end them.
 * With 0 targets the loop would run 256 times.
 * WAITS: until the pictures are loaded, over some vertical blanks.
 * Entry: the effect's record. Exit: nothing.
 */
void EffectKind2Open(u16 effect)
{
    enum { ONE_IN = 64, PICTURES = 0xF8D7, EFFECT_FRAMES = 270 };

    if (EffectDoorRandomBelow(ONE_IN) == 0) {
        EffectGustOpenFar(effect);
        return;
    }
    u16 pictures = EffectDoorPicturesOpen(PICTURES, effect);
    wr16(effect_pictures + effect, pictures);
    wr16(effect_frames_most + effect, EFFECT_FRAMES);
    wr16(effect_pictures_step + effect, PICTURES_STEP);
    wr16(effect_pictures_end + effect, PICTURES_END);
    u8 targets = rd8(effect_target_count + effect);
    u16 target = effect;
    do {
        u8 who = rd8(record_head + target);
        wr16(record_head + 2 + target, EffectKind2Make(who, pictures));
        wr16(record_head + 4 + target, PICTURE_STEP);
        wr16(record_head + 6 + target, PICTURE_END);
        target = (u16)(target + TARGET_SIZE);
        targets--;
    } while (targets != 0);
}

/*
 * @routine DC:F9B1 EffectKind2Make
 * WHAT IT DOES: Makes the record of the picture at one target.
 * HOW: Takes cleared work RAM, writes the target's place into it and takes 16 sprites. Targets with an odd
 * number begin with the second frame, so that neighbours do not change together.
 * WAITS: no.
 * Entry: the target's number in the low byte; the record of the pictures, whose palette the sprites get.
 * Exit: the picture's record.
 */
u16 EffectKind2Make(u16 who, u16 pictures)
{
    u8 palette = (rd8(effect_colours_place + pictures) >> 4) & 0x07;
    u16 picture = EffectDoorMemoryTake(0, RECORD_SIZE);

    (void)EffectDoorActorPlace(LO(who), (u16)(picture + PLACE));
    wr8(effect_heading + picture, LO(who) & 1);
    EffectDoorSpritesTake(W(palette, PIECES), picture);
    return picture;
}

/*
 * @routine DC:FA04 EffectKind2CloseFar
 * WHAT IT DOES: Far door to the end of effect number 2 at one target.
 * HOW: A call and a far return.
 * WAITS: no.
 * Entry: the picture's record. Exit: nothing.
 */
void EffectKind2CloseFar(u16 picture)
{
    EffectKind2Close(picture);
}

/*
 * @routine DC:FA08 EffectKind2Close
 * WHAT IT DOES: Gives back the sprites and the memory of the picture at one target.
 * HOW: The 16 sprites first, then the record that lists them.
 * WAITS: no.
 * Entry: the picture's record. Exit: nothing.
 */
void EffectKind2Close(u16 picture)
{
    EffectDoorSpritesGive(PIECES, picture);
    EffectDoorMemoryGive(picture);
}

/*
 * @routine DC:FA25 EffectKind2Draw
 * WHAT IT DOES: Draws the picture at one target in the frame it is at.
 * HOW: A frame is a row of 32 bytes at DC:F8E7, two for each of the 16 sprites. The table is reached by its
 * distance from DC:F800.
 * WAITS: no.
 * Entry: the picture's record. Exit: only A's high byte, as the last sprite's call leaves it.
 */
u16 EffectKind2Draw(u16 picture)
{
    enum { TABLES = 0xF800, SHAPES = 0xF8E7 };
    u8 row = (u8)(rd8(effect_heading + picture) << 5);
    u16 down = rd16(actor_x + picture);
    u16 across = rd16(actor_y + picture);
    struct r_a16_x16 drawn = { 0, (u16)(row + SHAPES - TABLES) };
    u16 piece = picture;

    for (u8 left = PIECES; left != 0; left--) {
        drawn = EffectDoorPieceDraw(drawn.x, piece, across, down);
        piece = (u16)(piece + 2);
    }
    return drawn.a;
}

/*
 * @routine DC:FA6A EffectKind2StepFar
 * WHAT IT DOES: Far door to one step of effect number 2 at one target.
 * HOW: A call and a far return.
 * WAITS: no.
 * Entry: the picture's record. Exit: as the step's.
 */
u16 EffectKind2StepFar(u16 picture)
{
    return EffectKind2Step(picture);
}

/*
 * @routine DC:FA6E EffectKind2Step
 * WHAT IT DOES: Does one step of the picture at one target: draws it and goes on to the other frame.
 * HOW: Two frames in turn. It never ends by itself.
 * WAITS: no.
 * Entry: the picture's record. Exit: a low byte of $FF: the picture goes on.
 */
u16 EffectKind2Step(u16 picture)
{
    enum { FRAMES = 2, GOES_ON = 0xFF };
    u16 drawn = EffectKind2Draw(picture);
    u8 frame = (u8)(rd8(effect_heading + picture) + 1);

    if (frame >= FRAMES) {
        frame = 0;
    }
    wr8(effect_heading + picture, frame);
    return W(HI(drawn), GOES_ON);
}
