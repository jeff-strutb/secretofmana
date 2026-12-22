/* Spell effects: one frame of the spark of effect number 6. Its record is described where it is
 * made. */
#include "som.h"

enum { PIECES = 20, PIECE_SIZE = 16, TABLES = 0xF800 };
enum { NEAR = 0x10 };
enum { BLEND_LAYERS = 0x31, ADD_TO_BACKGROUND = 0x03, TAKE_FROM_BACKGROUND = 0x83 };

/* Moves the spark in one direction; true when it is then less than 16 dots from the target. */
static bool move(u32 place, u32 speed, u32 target)
{
    u16 reached = rd16(place);
    u16 goal, distance;

    reached = (u16)(reached + rd16(speed));
    wr16(place, reached);
    goal = rd16(target);
    distance = reached >= goal ? (u16)(reached - goal) : (u16)(goal - reached);
    return distance < NEAR;
}

/* Has the register that says which layers are blended changed in the next vertical blank. */
static void change_blend(u8 value)
{
    u16 change = EffectDoorRegisterTake(BLEND_LAYERS);

    wr8(record_head + 2 + change, value);
    EffectDoorRegisterAdd(change);
}

/* Goes on to what the spark does next, after so many frames. */
static void go_on(u16 spark, u8 frames)
{
    wr8(actor_script_stack + 2 + spark, frames);
    inc8(actor_script_stack + 4 + spark);
}

/*
 * @routine D3:F9B8 EffectSparkDrawTrail
 * WHAT IT DOES: Brings the pictures of the spark's trail on by a frame.
 * HOW: A piece whose wait has run out shows its next picture. Pictures follow each other every
 * frame, but with three left the piece waits 32 frames. After the last one it stays as it is.
 * The original counts the pieces it drew and hands the count back; nobody reads it.
 * WAITS: no.
 * Entry: the record of the spark. Exit: nothing.
 */
void EffectSparkDrawTrail(u16 spark)
{
    enum { LONG_WAIT_AT = 3, LONG_WAIT = 0x20 };
    u16 piece = spark;
    u16 shape, line, across;

    for (u16 left = PIECES; left != 0; left--) {
        if (dec16(record_head + 8 + piece) == 0) {
            shape = rd16(record_head + 6 + piece);
            line = rd16(record_head + 2 + piece);
            across = rd16(record_head + 4 + piece);
            wr16(record_head + 6 + piece, EffectDoorPieceDraw(shape, piece, across, line).x);
            if (dec16(record_head + 12 + piece) != 0) {
                wr16(record_head + 8 + piece, 1);
                if (rd16(record_head + 12 + piece) == LONG_WAIT_AT) {
                    wr16(record_head + 8 + piece, LONG_WAIT);
                }
            }
        }
        piece = (u16)(piece + PIECE_SIZE);
    }
}

/*
 * @routine D3:FBB6 EffectSparkArrive
 * WHAT IT DOES: Takes the last piece of the trail when the spark is at its target, and stops it.
 * HOW: One of two sets of four rows at DC:FE1A and DC:FE3A, four pictures for each direction: the
 * second while the target is still ahead, the first once it was passed. The speeds become 0, and
 * after 120 frames the flash follows.
 * WAITS: no.
 * Entry: the record of the spark. Exit: the piece.
 */
u16 EffectSparkArrive(u16 spark)
{
    enum { PAST_SHAPES = 0xFE1A, AHEAD_SHAPES = 0xFE3A, PICTURES = 4, ROW_SIZE = 8, REST = 0x78 };
    enum { DIRECTION = 3, VERTICAL = 1, BACKWARD = 2 };
    u16 way, target, number, piece, shape;
    bool before;

    if ((rd16(actor_script_flags + spark) & VERTICAL) != 0) {
        way = rd16(actor_script_pos + spark);
        target = rd16(actor_order + spark);
    } else {
        way = rd16(actor_script_counters + spark);
        target = rd16(actor_order_pose + spark);
    }
    way = (u16)(way - target);
    before = (way & 0x8000) != 0;
    shape = before != ((rd16(actor_script_flags + spark) & BACKWARD) != 0) ? AHEAD_SHAPES : PAST_SHAPES;
    shape = (u16)((rd16(actor_script_flags + spark) & DIRECTION) * ROW_SIZE + shape);

    number = (u16)(rd16(actor_script_stack + spark) + 1);
    if (number >= PIECES) {
        number = 0;
    }
    wr16(actor_script_stack + spark, number);
    piece = (u16)(number * PIECE_SIZE + spark);
    wr16(record_head + 10 + piece, rd16(actor_script_flags + spark));
    wr16(record_head + 6 + piece, (u16)(shape - TABLES));
    wr16(record_head + 12 + piece, PICTURES);
    wr16(actor_kept_line + spark, 0);
    wr16(actor_kept_x + spark, 0);
    wr16(actor_script_stack + 2 + spark, REST);
    inc16(actor_script_stack + 4 + spark);
    return piece;
}

/*
 * @routine D3:FC44 EffectSparkRun
 * WHAT IT DOES: Moves the spark one step on and leaves a piece of its trail there.
 * HOW: Adds the speeds. Less than 16 dots from the target both ways it has arrived and lays its
 * last piece, else the next one; the piece gets the place and is drawn in the same frame.
 * WAITS: no.
 * Entry: X, the jump's offset, not used; the record of the spark. Exit: the record.
 */
u16 EffectSparkRun(u16 unused, u16 spark)
{
    bool near_across = move(actor_script_counters + spark, actor_kept_line + spark, actor_order_pose + spark);
    bool near_down = move(actor_script_pos + spark, actor_kept_x + spark, actor_order + spark);
    u16 piece;

    (void)unused;
    if (near_down && near_across) {
        piece = EffectSparkArrive(spark);
    } else {
        piece = EffectSparkLayPiece(spark).y;
    }
    wr16(record_head + 4 + piece, rd16(actor_script_counters + spark));
    wr16(record_head + 2 + piece, rd16(actor_script_pos + spark));
    wr16(record_head + 8 + piece, 1);
    return spark;
}

/*
 * @routine D3:FCA7 EffectSparkFlash
 * WHAT IT DOES: Plays the sound of the hit and begins the flash.
 * HOW: Sound $C1; then the blending register is set to add to the first two backgrounds, for a
 * frame. Original bug: the sound's side is read with the jump's offset in place of the record, so
 * it comes from $7E:0144 and not from the target's place across.
 * WAITS: as the sound program's call does.
 * Entry: the jump's offset, the record of the spark. Exit: the record.
 */
u16 EffectSparkFlash(u16 offset, u16 spark)
{
    enum { HIT_SOUND = 0xC1 };

    EffectDoorSound(W(rd8(actor_order_pose + offset), HIT_SOUND));
    change_blend(ADD_TO_BACKGROUND);
    go_on(spark, 1);
    return spark;
}

/*
 * @routine D3:FCD3 EffectSparkFlashBack
 * WHAT IT DOES: Goes on with the flash: darkens where it had lightened.
 * HOW: The blending register is set to subtract from the first two backgrounds.
 * WAITS: no.
 * Entry: the record of the spark. Exit: the record.
 */
u16 EffectSparkFlashBack(u16 spark)
{
    change_blend(TAKE_FROM_BACKGROUND);
    go_on(spark, 1);
    return spark;
}

/*
 * @routine D3:FCF5 EffectSparkFinish
 * WHAT IT DOES: Marks the spark as over.
 * HOW: What it does becomes 4, which the step tells to its caller. A wait of 0 is 65536 frames.
 * WAITS: no.
 * Entry: the record of the spark. Exit: the record.
 */
u16 EffectSparkFinish(u16 spark)
{
    go_on(spark, 0);
    return spark;
}

/*
 * @routine D3:FD0D EffectSparkStepFar
 * WHAT IT DOES: Far door to one frame of a spark.
 * HOW: A call and a far return.
 * WAITS: as the step does.
 * Entry: the record of the spark. Exit: 0 when it is over, else $FFFF.
 */
u16 EffectSparkStepFar(u16 spark)
{
    return EffectSparkStep(spark);
}

/*
 * @routine D3:FD11 EffectSparkStep
 * WHAT IT DOES: One frame of a spark.
 * HOW: When its wait has run out, it does what it is at: run, flash, flash back or finish; a wait
 * of 2 frames is set first, which the others but the running change. The trail is drawn in every
 * frame.
 * WAITS: no, but for the sound of the hit.
 * Entry: the record of the spark. Exit: 0 when it is over, else $FFFF.
 */
u16 EffectSparkStep(u16 spark)
{
    enum { STEP_FRAMES = 2, OVER = 4 };
    u16 offset;

    if (dec16(actor_script_stack + 2 + spark) == 0) {
        wr16(actor_script_stack + 2 + spark, STEP_FRAMES);
        offset = (u16)(rd16(actor_script_stack + 4 + spark) * 2);
        spark = EffectSparkStepTable(offset, offset, spark);
    }
    EffectSparkDrawTrail(spark);
    return (rd16(actor_script_stack + 4 + spark) & OVER) != 0 ? 0 : 0xFFFF;
}
