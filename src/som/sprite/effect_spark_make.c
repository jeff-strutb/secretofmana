/* Spell effects: the spark that runs in right angles to its target, effect number 6, spell $28:
 * its record made and given back.
 *
 * The record of one spark, $156 bytes: 20 pieces of 16 bytes, the trail, used in turn:
 *     +0 its sprite   +2 line   +4 place across   +6 its next picture, counted from DC:F800
 *     +8 frames until then   +10 the turn it was drawn for   +12 how many pictures are left
 * then
 *     +$140 the target's line   +$142 its place across
 *     +$144 the spark's line   +$146 its place across
 *     +$148 dots a step down   +$14A dots a step to the right
 *     +$14C direction in bits 0 and 1: 0 right, 1 down, 2 left, 3 up; bits 2 and 3 the last one
 *     +$14E steps until the next turn   +$150 the piece that was laid last
 *     +$152 frames until the next step   +$154 what the spark does: 0 runs, 1 to 3 the flash
 *        at the target, 4 is over
 */
#include "som.h"

enum { PIECES = 20, PIECE_SIZE = 16 };

/*
 * @routine D3:F8C2 EffectSparkMake
 * WHAT IT DOES: Makes a spark that sets out from a given place for a target.
 * HOW: Takes $156 cleared bytes and reads where the target stands. The angle's upper two bits are
 * the first direction, 16 dots a step; the first turn comes after 2 to 5 steps. Each of the 20
 * pieces gets a sprite in the colours of the effect's pictures. The direction is written behind
 * the colours, into the sprite's line, where it does no harm.
 * WAITS: no.
 * Entry: the angle and the target's number, high and low; the record of the pictures; line and
 * place across to start from, high and low. Exit: the record of the spark.
 */
u16 EffectSparkMake(u16 angle_and_target, u16 pictures, u16 start)
{
    enum { SPARK_SIZE = 0x0156, LAYER = 0x0F, STRIDE = 0x10, MOST_STEPS = 4, FEWEST_STEPS = 2 };
    enum { RIGHT, DOWN, LEFT, UP };
    u8 who = LO(angle_and_target);
    u8 direction = HI(angle_and_target) >> 6;
    u8 colours = (rd8(effect_colours_place + pictures) >> 4) & 7;
    u16 spark = EffectDoorMemoryTake(0, SPARK_SIZE);
    u16 piece, sprite;

    (void)EffectDoorActorPlace(who, (u16)(spark + PTR(actor_order)));
    wr8(actor_script_counters + spark, LO(start));
    wr8(actor_script_pos + spark, HI(start));
    wr8(actor_script_stack + 2 + spark, 1);
    wr8(spark_steps_left + spark, (u8)(LO(EffectDoorRandomBelow(MOST_STEPS)) + FEWEST_STEPS));
    wr8(actor_script_flags + spark, direction);
    switch (direction) {
    case RIGHT:
        wr16(actor_kept_line + spark, STRIDE);
        break;
    case DOWN:
        wr16(actor_kept_x + spark, STRIDE);
        break;
    case LEFT:
        wr16(actor_kept_line + spark, (u16)-STRIDE);
        break;
    default:
        wr16(actor_kept_x + spark, (u16)-STRIDE);
        break;
    }

    piece = spark;
    for (u16 left = PIECES; left != 0; left--) {
        sprite = EffectDoorSpriteTake(LAYER, piece);
        wr16(record_head + 1 + sprite, W(direction, colours));
        wr16(record_head + piece, sprite);
        piece = (u16)(piece + PIECE_SIZE);
    }
    return spark;
}

/*
 * @routine D3:F97F EffectSparkCloseFar
 * WHAT IT DOES: Far door to the end of a spark.
 * HOW: A call and a far return.
 * WAITS: no.
 * Entry: the record of the spark. Exit: nothing.
 */
void EffectSparkCloseFar(u16 spark)
{
    EffectSparkClose(spark);
}

/*
 * @routine D3:F983 EffectSparkClose
 * WHAT IT DOES: Gives back all that a spark had taken.
 * HOW: The sprites of its 20 pieces, then the record.
 * WAITS: no.
 * Entry: the record of the spark. Exit: nothing.
 */
void EffectSparkClose(u16 spark)
{
    u16 piece = spark;

    for (u16 left = PIECES; left != 0; left--) {
        EffectDoorSpriteGive(rd16(record_head + piece));
        piece = (u16)(piece + PIECE_SIZE);
    }
    EffectDoorMemoryGive(spark);
}
