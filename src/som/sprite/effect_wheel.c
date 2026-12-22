/* Spell effects: the pairs of bubbles that go round the target, effect number 4, spell $10.
 *
 * The record, $EE bytes:
 *     +0 eight pairs of $1C bytes: two figures of 12 bytes, each +0 its four sprites,
 *        +8 line, +10 place across; then +$18 frames to the next picture, +$1A the picture
 *     +$E0 the target's line   +$E2 its place across   +$E4 the angle of the next pair
 *     +$E6 what the angle grows by   +$E8 frames to the next pair   +$EA which pair is next
 *     +$EC how many rounds of eight the wheel has gone this way
 */
#include "som.h"

enum { WHEEL_STEP = 0x2EE7, WHEEL_END = 0x2EE2 };
enum { PICTURES_STEP = 0x3711, PICTURES_END = 0x345A };
enum { PAIRS = 8, PAIR_SIZE = 0x1C, FIGURES = 2, FIGURE_SIZE = 12, FIGURE_SPRITES = 4 };
enum { WHEEL_SIZE = 0xEE, TARGET_PLACE = 0xE0 };

/*
 * @routine D3:F228 EffectWheelOpenFar
 * WHAT IT DOES: Far door to the start of the wheel.
 * HOW: A call and a far return.
 * WAITS: as the start does.
 * Entry: the effect's record. Exit: nothing.
 */
void EffectWheelOpenFar(u16 effect)
{
    EffectWheelOpen(effect);
}

/*
 * @routine D3:F22C EffectWheelOpen
 * WHAT IT DOES: Starts the wheel: loads its pictures and sets it round the first target.
 * HOW: Only the first target of the effect's record gets one. The effect lasts $EB frames.
 * WAITS: until the pictures are loaded, over some vertical blanks.
 * Entry: the effect's record. Exit: nothing.
 */
void EffectWheelOpen(u16 effect)
{
    enum { PICTURES = 0xFC32, EFFECT_FRAMES = 0xEB };
    u16 pictures = EffectDoorPicturesOpen(PICTURES, effect);
    u16 who, wheel;

    wr16(effect_pictures + effect, pictures);
    wr16(effect_frames_most + effect, EFFECT_FRAMES);
    wr16(effect_pictures_step + effect, PICTURES_STEP);
    wr16(effect_pictures_end + effect, PICTURES_END);
    who = rd16(record_head + effect);
    wheel = EffectWheelMake(who, pictures);
    wr16(record_head + 2 + effect, wheel);
    wr16(record_head + 4 + effect, WHEEL_STEP);
    wr16(record_head + 6 + effect, WHEEL_END);
}

/*
 * @routine D3:F287 EffectWheelMake
 * WHAT IT DOES: Makes the record of the wheel.
 * HOW: Takes $EE cleared bytes, writes the target's place into them and takes four sprites for
 * each of the sixteen figures. Original bug: the palette of the pictures is put in the high
 * byte of A and at once overwritten, because the count is loaded with 16 bits; the sprites all
 * get palette 0.
 * WAITS: no.
 * Entry: the target's number in the low byte; the record of the pictures. Exit: the wheel's
 * record.
 */
u16 EffectWheelMake(u16 who, u16 pictures)
{
    enum { ANGLE_STEP = 0x10 };
    u16 wheel, pair, figure;

    (void)rd8(effect_colours_place + pictures);             /* the palette, lost */
    wheel = EffectDoorMemoryTake(0, WHEEL_SIZE);
    (void)EffectDoorActorPlace(LO(who), (u16)(wheel + TARGET_PLACE));
    pair = wheel;
    for (u16 pairs = PAIRS; pairs != 0; pairs--) {
        figure = pair;
        for (u16 left = FIGURES; left != 0; left--) {
            EffectDoorSpritesTake(FIGURE_SPRITES, figure);
            figure = (u16)(figure + FIGURE_SIZE);
        }
        pair = (u16)(pair + PAIR_SIZE);
    }
    wr16(wheel_pair_wait + wheel, 1);
    wr16(wheel_angle_step + wheel, ANGLE_STEP);
    return wheel;
}

/*
 * @routine D3:F306 EffectWheelCloseFar
 * WHAT IT DOES: Far door to the end of the wheel.
 * HOW: A call and a far return.
 * WAITS: no.
 * Entry: the wheel's record. Exit: nothing.
 */
void EffectWheelCloseFar(u16 wheel)
{
    EffectWheelClose(wheel);
}

/*
 * @routine D3:F30A EffectWheelClose
 * WHAT IT DOES: Gives back the sprites and the memory of the wheel.
 * HOW: Four sprites for each of the sixteen figures, then the record.
 * WAITS: no.
 * Entry: the wheel's record. Exit: nothing.
 */
void EffectWheelClose(u16 wheel)
{
    u16 pair = wheel;

    for (u16 pairs = PAIRS; pairs != 0; pairs--) {
        u16 figure = pair;

        for (u16 left = FIGURES; left != 0; left--) {
            EffectDoorSpritesGive(FIGURE_SPRITES, figure);
            figure = (u16)(figure + FIGURE_SIZE);
        }
        pair = (u16)(pair + PAIR_SIZE);
    }
    EffectDoorMemoryGive(wheel);
}

/*
 * @routine D3:F34F EffectWheelDrawFigure
 * WHAT IT DOES: Draws one figure of the wheel in one of its five pictures.
 * HOW: A picture is a row of 8 bytes at DC:FC42, two for each of the four sprites; the last
 * picture is empty. A picture past the fifth draws nothing.
 * WAITS: no.
 * Entry: the picture in A's low byte, the figure. Exit: nothing.
 */
void EffectWheelDrawFigure(u16 picture, u16 figure)
{
    enum { TABLES = 0xF800, WHEEL_SHAPES = 0xFC42, PICTURE_SIZE = 8, PICTURE_COUNT = 5 };
    u16 number = LO(picture);
    u16 shape, line, across, piece;

    if (number >= PICTURE_COUNT) {
        return;
    }
    shape = (u16)(number * PICTURE_SIZE + WHEEL_SHAPES - TABLES);
    line = rd16(record_head + 8 + figure);
    across = rd16(record_head + 10 + figure);
    piece = figure;
    for (u8 left = FIGURE_SPRITES; left != 0; left--) {
        shape = EffectDoorPieceDraw(shape, piece, across, line).x;
        piece = (u16)(piece + 2);
    }
}

/*
 * @routine D3:F398 EffectWheelNextPair
 * WHAT IT DOES: Sets the next pair of figures on the wheel, at two opposite points of a circle
 * round the target.
 * HOW: Every five frames, eight pairs to a round. For two rounds pairs appear, $10 of the full
 * turn of 256 further each time; in the third none do, and after it the wheel turns the other
 * way, with a sound heard from where the target is. The circle is $30 dots wide to each side.
 * WAITS: as the sound program's call does.
 * Entry: the wheel's record. Exit: nothing.
 */
void EffectWheelNextPair(u16 wheel)
{
    enum { PAIR_FRAMES = 5, ROUNDS = 3, ROUNDS_SHOWN = 2, DISTANCE = 0x30, SOUND_WHEEL = 0x49 };
    u16 number, next, rounds, step, angle, line, across, pair, opposite, away;

    wr16(wheel_pair_wait + wheel, PAIR_FRAMES);
    number = rd16(wheel_pair_next + wheel);
    next = (u16)(number + 1);
    if (next >= PAIRS) {
        rounds = (u16)(rd16(blank_wanted + wheel) + 1);
        if (rounds >= ROUNDS) {
            EffectDoorSound(W(rd8(wheel_target_across + wheel), SOUND_WHEEL));
            step = rd16(wheel_angle_step + wheel);
            wr16(wheel_angle_step + wheel, (u16)-step);
            rounds = 0;
        }
        wr16(blank_wanted + wheel, rounds);
        next = 0;
    }
    wr16(wheel_pair_next + wheel, next);
    if (rd16(blank_wanted + wheel) >= ROUNDS_SHOWN) {
        return;
    }
    angle = rd16(wheel_angle + wheel);
    step = rd16(wheel_angle_step + wheel);
    wr16(wheel_angle + wheel, (u16)(angle + step));
    line = rd16(wheel_target_line + wheel);
    across = rd16(wheel_target_across + wheel);

    wr16(WRMPYA, W(PAIR_SIZE, LO(number)));     /* the second byte starts it */
    pair = (u16)(rd16(RDMPYL) + wheel);
    opposite = (u16)(pair + FIGURE_SIZE);
    wr16(effect_colours_place + pair, 1);
    wr16(effect_pictures + pair, 0);
    away = EffectDoorLongSine(angle, DISTANCE);
    wr16(record_head + 8 + opposite, (u16)(line - away));
    wr16(record_head + 8 + pair, (u16)(line + away));
    away = EffectDoorLongCosine(angle, DISTANCE);
    wr16(record_head + 10 + opposite, (u16)(across - away));
    wr16(record_head + 10 + pair, (u16)(across + away));
}

/*
 * @routine D3:F47C EffectWheelDrawPair
 * WHAT IT DOES: Draws a pair of figures in its next picture.
 * HOW: Both figures in the same picture; the next is due in six frames.
 * WAITS: no.
 * Entry: the pair. Exit: nothing.
 */
void EffectWheelDrawPair(u16 pair)
{
    enum { PICTURE_FRAMES = 6 };
    u16 picture;

    EffectWheelDrawFigure(rd8(effect_pictures + pair), pair);
    picture = rd16(effect_pictures + pair);
    EffectWheelDrawFigure(LO(picture), (u16)(pair + FIGURE_SIZE));
    inc8(effect_pictures + pair);
    wr8(effect_colours_place + pair, PICTURE_FRAMES);
}

/*
 * @routine D3:F4AF EffectWheelStepFar
 * WHAT IT DOES: Far door to the step of the wheel.
 * HOW: A call and a far return.
 * WAITS: as the step does.
 * Entry: the wheel's record. Exit: as the step's.
 */
u16 EffectWheelStepFar(u16 wheel)
{
    return EffectWheelStep(wheel);
}

/*
 * @routine D3:F4B3 EffectWheelStep
 * WHAT IT DOES: Moves the wheel on by a frame.
 * HOW: Sets a new pair when it is due, then draws every pair whose picture has run out.
 * WAITS: as the sound program's call does.
 * Entry: the wheel's record. Exit: always $00FF: the effect's own time ends it.
 */
u16 EffectWheelStep(u16 wheel)
{
    enum { MORE = 0x00FF };
    u16 pair = wheel;

    if (dec16(wheel_pair_wait + wheel) == 0) {
        EffectWheelNextPair(wheel);
    }
    for (u16 left = PAIRS; left != 0; left--) {
        if (dec16(effect_colours_place + pair) == 0) {
            EffectWheelDrawPair(pair);
        }
        pair = (u16)(pair + PAIR_SIZE);
    }
    return MORE;
}
