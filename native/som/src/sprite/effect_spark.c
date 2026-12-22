/* Spell effects: the spark that runs in right angles to its target and leaves a trail, effect number 6, spell $28. */
#include "sprite/effect_kinds.h"
#include "sprite/effects.h"

#include <stdlib.h>

#include "data/data.h"
#include "video/video.h"
#include "video/view.h"

enum { STRIDE = 16 };                   /* dots a step; less than that both ways is at the target */
enum { MOST_STEPS = 4, FEWEST_STEPS = 2 };      /* of a straight run: 2 to 5 */

/* How far apart two places are. As in the original the numbers are compared without their sign, so one left of or above the
   screen's edge and one on the other side of it are never near each other. */
static int distance(s16 one, s16 other)
{
    return abs((u16)one - (u16)other);
}

static void set_speed(EffectSpark *spark)
{
    spark->speed_x = spark->way == SPARK_RIGHT ? STRIDE : spark->way == SPARK_LEFT ? -STRIDE : 0;
    spark->speed_y = spark->way == SPARK_DOWN ? STRIDE : spark->way == SPARK_UP ? -STRIDE : 0;
}

/* The next piece of the trail; the 20 are used in turn. */
static EffectTrailPiece *next_piece(EffectSpark *spark)
{
    spark->piece_last = (u8)((spark->piece_last + 1) % EFFECT_TRAIL_PIECES);
    return &spark->trail[spark->piece_last];
}

/* Goes on to what the spark does next, after so many frames. */
static void go_on(EffectSpark *spark, u8 frames)
{
    spark->wait = frames;
    spark->state++;
}

/*
 * @routine D3:FA1D EffectSparkTurn
 * WHAT IT DOES: Turns the spark a quarter, to the side its target is on: from up or down to left or right, and the other way
 * round.
 */
static void turn(EffectSpark *spark)
{
    if (spark->way == SPARK_DOWN || spark->way == SPARK_UP) {
        spark->way = spark->target.x < spark->x ? SPARK_LEFT : SPARK_RIGHT;
    } else {
        spark->way = spark->target.y < spark->y ? SPARK_UP : SPARK_DOWN;
    }
}

/*
 * @routine D3:FA6F EffectSparkSetSpeed
 * WHAT IT DOES: Sets speed and length of the spark's next straight run.
 * HOW: 16 dots a step in the new direction, for 2 to 5 steps by chance. One more if the first step ends 16 to 31 dots past
 * the target, one less if it ends as far before it.
 */
static void begin_run(EffectSpark *spark)
{
    bool down_or_up = spark->way == SPARK_DOWN || spark->way == SPARK_UP;
    bool forward = spark->way == SPARK_RIGHT || spark->way == SPARK_DOWN;
    s16 reached, goal;
    int off;

    spark->steps_left = (u8)(EffectRandomBelow(MOST_STEPS) + FEWEST_STEPS);
    set_speed(spark);
    reached = (s16)(down_or_up ? spark->y + spark->speed_y : spark->x + spark->speed_x);
    goal = down_or_up ? spark->target.y : spark->target.x;
    off = distance(reached, goal);
    if (off < STRIDE || off >= 2 * STRIDE) {
        return;
    }
    if ((reached >= goal) == forward) {
        spark->steps_left++;
    } else {
        spark->steps_left--;
    }
}

/*
 * @routine D3:FB3F EffectSparkLayPiece
 * WHAT IT DOES: Takes the next piece of the trail for the place the spark has reached, and turns the spark when its straight
 * run is over.
 * HOW: The old and the new direction together choose one of 16 rows of six pictures, a bend or a straight; the piece goes
 * through the row.
 */
static EffectTrailPiece *lay_piece(EffectSpark *spark)
{
    enum { WAYS = 4 };
    EffectTrailPiece *piece = next_piece(spark);
    SparkWay old = spark->way;

    spark->steps_left--;
    if (spark->steps_left == 0) {
        turn(spark);
        begin_run(spark);
    }
    piece->shape = data.spark_run_shapes[old * WAYS + spark->way];
    piece->pictures_left = COUNT(data.spark_run_shapes[0]);
    return piece;
}

/*
 * @routine D3:FBB6 EffectSparkArrive
 * WHAT IT DOES: Takes the last piece of the trail when the spark is at its target, and stops it; after 120 frames the flash
 * follows.
 * HOW: Four pictures for each direction, one set for a target that is still ahead and one for a target it has passed.
 */
static EffectTrailPiece *arrive(EffectSpark *spark)
{
    enum { REST = 120 };
    EffectTrailPiece *piece = next_piece(spark);
    bool down_or_up = spark->way == SPARK_DOWN || spark->way == SPARK_UP;
    bool backward = spark->way == SPARK_LEFT || spark->way == SPARK_UP;
    bool before = down_or_up ? spark->y < spark->target.y : spark->x < spark->target.x;

    piece->shape = before != backward ? data.spark_ahead_shapes[spark->way] : data.spark_past_shapes[spark->way];
    piece->pictures_left = COUNT(data.spark_ahead_shapes[0]);
    spark->speed_x = 0;
    spark->speed_y = 0;
    go_on(spark, REST);
    return piece;
}

/*
 * @routine D3:FC44 EffectSparkRun
 * WHAT IT DOES: Moves the spark one step on and leaves a piece of its trail there, which is drawn in the same frame.
 * HOW: Less than 16 dots from the target both ways it has arrived and lays its last piece, else the next one.
 */
static void run(EffectSpark *spark)
{
    EffectTrailPiece *piece;

    spark->x = (s16)(spark->x + spark->speed_x);
    spark->y = (s16)(spark->y + spark->speed_y);
    if (distance(spark->x, spark->target.x) < STRIDE && distance(spark->y, spark->target.y) < STRIDE) {
        piece = arrive(spark);
    } else {
        piece = lay_piece(spark);
    }
    piece->x = spark->x;
    piece->y = spark->y;
    piece->wait = 1;
}

/*
 * @routine D3:FCA7 EffectSparkFlash
 * WHAT IT DOES: Plays the sound of the hit and begins the flash: a frame with the colour sum added to the first two layers.
 * HOW: Original bug: the side the sound is heard from is not the target's; it is read from $7E:0144, which is no variable.
 * That byte is in the stack's page, 187 below its start, so it holds what a deep call has left there, or what the memory
 * held when the console was switched on. Reading cannot tell the value; the middle is taken here.
 */
static void flash(EffectSpark *spark)
{
    enum { HIT_SOUND = 0xC1, MIDDLE = 0x80, ADD_TO_LAYERS = SHOW_1 | SHOW_2 };

    EffectSoundPlay(HIT_SOUND, MIDDLE);
    video_sums(ADD_TO_LAYERS);
    go_on(spark, 1);
}

/*
 * @routine D3:FCD3 EffectSparkFlashBack
 * WHAT IT DOES: Goes on with the flash: for a frame it darkens where it had lightened.
 */
static void flash_back(EffectSpark *spark)
{
    enum { TAKE_FROM_LAYERS = 0x80 | SHOW_1 | SHOW_2 };

    video_sums(TAKE_FROM_LAYERS);
    go_on(spark, 1);
}

/*
 * @routine D3:F9B8 EffectSparkDrawTrail
 * WHAT IT DOES: Brings the pictures of the spark's trail on by a frame.
 * HOW: A piece whose wait has run out shows its next picture. Pictures follow each other every frame, but with three left the
 * piece waits 32 frames. After the last one it stays as it is.
 */
static void draw_trail(EffectSpark *spark)
{
    enum { LONG_WAIT_AT = 3, LONG_WAIT = 32 };

    for (int i = 0; i < EFFECT_TRAIL_PIECES; i++) {
        EffectTrailPiece *piece = &spark->trail[i];

        if (piece->wait == 0 || --piece->wait != 0) {
            continue;
        }
        EffectSpritePieceDraw(piece->sprite, *piece->shape, piece->x, piece->y);
        piece->shape++;
        piece->pictures_left--;
        if (piece->pictures_left != 0) {
            piece->wait = piece->pictures_left == LONG_WAIT_AT ? LONG_WAIT : 1;
        }
    }
}

/*
 * @routine D3:FD11 EffectSparkStep
 * @routine D3:FD0D EffectSparkStepFar
 * @routine D3:FCF5 EffectSparkFinish
 * WHAT IT DOES: One frame of a spark.
 * HOW: When its wait has run out, it does what it is at: run, a step every two frames, flash, flash back or end. The trail is
 * drawn in every frame.
 */
static bool spark_step(EffectPart *part)
{
    enum { STEP_FRAMES = 2 };
    EffectSpark *spark = &part->own.spark;

    if (spark->wait != 0 && --spark->wait == 0) {
        switch (spark->state) {
        case SPARK_RUNS:
            spark->wait = STEP_FRAMES;
            run(spark);
            break;
        case SPARK_FLASHES:
            flash(spark);
            break;
        case SPARK_FLASHES_BACK:
            flash_back(spark);
            break;
        case SPARK_ENDS:
            go_on(spark, 0);
            break;
        case SPARK_OVER:                /* its wait stays 0 */
            break;
        }
    }
    draw_trail(spark);
    return spark->state != SPARK_OVER;
}

/*
 * @routine D3:F983 EffectSparkClose
 * @routine D3:F97F EffectSparkCloseFar
 * WHAT IT DOES: Gives back the sprites of a spark's 20 pieces.
 */
static void spark_end(EffectPart *part)
{
    for (int i = 0; i < EFFECT_TRAIL_PIECES; i++) {
        EffectSpriteFree(part->own.spark.trail[i].sprite);
    }
}

/*
 * @routine D3:F8C2 EffectSparkMake
 * WHAT IT DOES: Makes a spark that sets out from where the effect starts for a target.
 * HOW: The angle's upper two bits are the first direction; the first turn comes after 2 to 5 steps. Of the place it starts
 * from only the low eight bits are used in a view of the original's size, so one off the screen's left or upper edge begins at the other side.
 */
static void make_spark(EffectSpark *spark, const Actor *target, int palette, u8 angle, const Effect *effect)
{
    spark->target = EffectActorPlace(target);
    spark->x = (s16)view_byte_across(effect->x);
    spark->y = (s16)view_byte_down(effect->y);
    spark->wait = 1;
    spark->state = SPARK_RUNS;
    spark->steps_left = (u8)(EffectRandomBelow(MOST_STEPS) + FEWEST_STEPS);
    spark->way = (SparkWay)(angle >> 6);
    set_speed(spark);
    for (int i = 0; i < EFFECT_TRAIL_PIECES; i++) {
        EffectSpritesTake(&spark->trail[i].sprite, 1, palette);
    }
}

/*
 * @routine D3:F835 EffectKind6Open
 * @routine D3:F831 EffectKind6OpenFar
 * WHAT IT DOES: Starts effect number 6: loads its pictures and makes a spark for every target.
 * HOW: Each sets out at an angle a quarter turn further than the one before; the first is a quarter turn on from the way the
 * caster looks.
 */
void EffectKind6Open(Effect *effect)
{
    enum { QUARTER = 0x40 };
    int palette = EffectPicturesOpen(LOOK_SPARK, effect);
    u8 angle = effect->heading;

    effect->frames_most = 0;
    for (int i = 0; i < effect->targets; i++) {
        EffectPart *part = &effect->parts[i];

        angle = (u8)(angle + QUARTER);
        make_spark(&part->own.spark, part->target, palette, angle, effect);
        part->step = spark_step;
        part->end = spark_end;
    }
}
