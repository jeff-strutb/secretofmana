/* Spell effects: the pieces that fly past the target from the right, an effect without a number:
 * its start and its end. Effect code in bank DC starts it in place of its own, one time in 64.
 *
 * The record of the pieces at one target, $14A bytes: 20 pieces of 16 bytes:
 *     +0 its sprite   +2 line   +4 place across   +6 fraction of that
 *     +8 speed to the right, a word below 0   +10 fraction of the speed
 *     +12 its picture, 0 to 3; $FFFF: not under way   +14 frames until the next picture
 * then
 *     +$140 the target's line   +$142 its place across
 *     +$144 the piece that was sent last   +$146 how many are still to be sent
 *     +$148 frames until the next one
 */
#include "som.h"

enum { PIECES = 20, PIECE_SIZE = 16 };

/*
 * @routine D3:FD3F EffectGustOpenFar
 * WHAT IT DOES: Far door to the start of the pieces that fly past.
 * HOW: A call and a far return.
 * WAITS: as the start does.
 * Entry: the effect's record. Exit: nothing.
 */
void EffectGustOpenFar(u16 effect)
{
    EffectGustOpen(effect);
}

/*
 * @routine D3:FD43 EffectGustOpen
 * WHAT IT DOES: Starts the effect: loads its pictures and makes the pieces for every target.
 * HOW: The parts' records and the routines that move and end them go into the effect's record,
 * and so do those of the pictures. The distance the last pieces start further off begins
 * at 1. With 0 targets the loop would run 256 times.
 * WAITS: until the pictures are loaded, over some vertical blanks.
 * Entry: the effect's record. Exit: nothing.
 */
void EffectGustOpen(u16 effect)
{
    enum { PICTURES = 0xFE72, PICTURES_STEP = 0x3711, PICTURES_END = 0x345A };
    enum { TARGET_SIZE = 8, GUST_STEP = 0x481A, GUST_END = 0x4815 };
    u16 target = effect;
    u16 pictures, gust;
    u8 targets;

    wr16(gust_last_distance, 1);
    pictures = EffectDoorPicturesOpen(PICTURES, effect);
    wr16(effect_pictures + effect, pictures);
    wr16(effect_frames_most + effect, 0);
    wr16(effect_pictures_step + effect, PICTURES_STEP);
    wr16(effect_pictures_end + effect, PICTURES_END);
    targets = rd8(effect_target_count + effect);
    do {
        gust = EffectGustMake(rd8(record_head + target), pictures);
        wr16(record_head + 2 + target, gust);
        wr16(record_head + 4 + target, GUST_STEP);
        wr16(record_head + 6 + target, GUST_END);
        target = (u16)(target + TARGET_SIZE);
        targets--;
    } while (targets != 0);
}

/*
 * @routine D3:FDBD EffectGustMake
 * WHAT IT DOES: Makes the record of the pieces that fly past one target.
 * HOW: Takes $14A cleared bytes, reads where the target stands, and gives each of the 20 pieces a
 * sprite in the colours of the effect's pictures. None is under way; the first is due at once.
 * WAITS: no.
 * Entry: the target's number in A's low byte, the record of the pictures. Exit: the record.
 */
u16 EffectGustMake(u16 target, u16 pictures)
{
    enum { GUST_SIZE = 0x014A, LAYER = 0x0F, NOT_UNDER_WAY = 0xFFFF };
    u8 colours = (rd8(effect_colours_place + pictures) >> 4) & 7;
    u16 gust = EffectDoorMemoryTake(0, GUST_SIZE);
    u16 piece = gust;
    u16 sprite;

    (void)EffectDoorActorPlace(LO(target), (u16)(gust + PTR(actor_order)));
    for (u16 left = PIECES; left != 0; left--) {
        sprite = EffectDoorSpriteTake(LAYER, piece);
        wr16(record_head + 1 + sprite, colours);
        wr16(record_head + piece, sprite);
        wr16(record_head + 12 + piece, NOT_UNDER_WAY);
        piece = (u16)(piece + PIECE_SIZE);
    }
    wr16(actor_kept_x + gust, 1);
    wr16(actor_script_counters + gust, PIECES);
    return gust;
}

/*
 * @routine D3:FE39 EffectGustCloseFar
 * WHAT IT DOES: Far door to the end of the pieces that fly past.
 * HOW: A call and a far return.
 * WAITS: no.
 * Entry: the record of the pieces. Exit: nothing.
 */
void EffectGustCloseFar(u16 gust)
{
    EffectGustClose(gust);
}

/*
 * @routine D3:FE3D EffectGustClose
 * WHAT IT DOES: Gives back all that the pieces at one target had taken.
 * HOW: Their 20 sprites, then the record.
 * WAITS: no.
 * Entry: the record of the pieces. Exit: nothing.
 */
void EffectGustClose(u16 gust)
{
    u16 piece = gust;

    for (u16 left = PIECES; left != 0; left--) {
        EffectDoorSpriteGive(rd16(record_head + piece));
        piece = (u16)(piece + PIECE_SIZE);
    }
    EffectDoorMemoryGive(gust);
}
