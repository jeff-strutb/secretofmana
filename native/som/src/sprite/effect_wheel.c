/* Spell effects: the pairs of bubbles that go round the first target, effect number 4, spell $10. */
#include "sprite/effect_angles.h"
#include "sprite/effect_kinds.h"
#include "sprite/effects.h"

#include "data/data.h"
#include "video/view.h"

/*
 * @routine D3:F34F EffectWheelDrawFigure
 * WHAT IT DOES: Draws one figure of the wheel in one of its five pictures, four sprites each; the last picture is empty,
 * and a picture past it draws nothing.
 */
static void draw_figure(int picture, const EffectFigure *figure)
{
    enum { PICTURES = 5 };

    if (picture >= PICTURES) {
        return;
    }
    for (int i = 0; i < EFFECT_FIGURE_SPRITES; i++) {
        EffectSpritePieceDraw(figure->sprites[i], data.wheel_shapes[picture][i], figure->x, figure->y);
    }
}

/*
 * @routine D3:F47C EffectWheelDrawPair
 * WHAT IT DOES: Draws a pair of figures in its next picture; the one after that is due in six frames.
 */
static void draw_pair(EffectWheelPair *pair)
{
    enum { PICTURE_FRAMES = 6 };

    draw_figure(pair->picture, &pair->figures[0]);
    draw_figure(pair->picture, &pair->figures[1]);
    pair->picture++;
    pair->wait = PICTURE_FRAMES;
}

/*
 * @routine D3:F398 EffectWheelNextPair
 * WHAT IT DOES: Sets the next pair of figures on the wheel, at two opposite points of a circle round the target.
 * HOW: Every five frames, eight pairs to a round. For two rounds pairs appear, a sixteenth of the full turn further each
 * time; in the third none do, and after it the wheel turns the other way, with a sound heard from where the target is.
 */
static void set_next_pair(EffectWheel *wheel)
{
    enum { PAIR_FRAMES = 5, ROUNDS = 3, ROUNDS_SHOWN = 2, DISTANCE = 0x30, SOUND_WHEEL = 0x49 };
    EffectWheelPair *pair = &wheel->pairs[wheel->pair_next];
    int away;

    wheel->pair_wait = PAIR_FRAMES;
    wheel->pair_next++;
    if (wheel->pair_next >= EFFECT_WHEEL_PAIRS) {
        wheel->pair_next = 0;
        wheel->rounds++;
        if (wheel->rounds >= ROUNDS) {
            EffectSoundPlay(SOUND_WHEEL, view_side_of(wheel->target.x));
            wheel->angle_step = (s8)-wheel->angle_step;
            wheel->rounds = 0;
        }
    }
    if (wheel->rounds >= ROUNDS_SHOWN) {
        return;
    }
    pair->wait = 1;
    pair->picture = 0;
    away = EffectSineTimesLong(wheel->angle, DISTANCE);
    pair->figures[0].y = (s16)(wheel->target.y + away);
    pair->figures[1].y = (s16)(wheel->target.y - away);
    away = EffectCosineTimesLong(wheel->angle, DISTANCE);
    pair->figures[0].x = (s16)(wheel->target.x + away);
    pair->figures[1].x = (s16)(wheel->target.x - away);
    wheel->angle = (u8)(wheel->angle + wheel->angle_step);
}

/*
 * @routine D3:F4B3 EffectWheelStep
 * @routine D3:F4AF EffectWheelStepFar
 * WHAT IT DOES: Moves the wheel on by a frame: sets a new pair when it is due, then draws every pair whose picture has run
 * out. The effect's own time ends it.
 */
static bool wheel_step(EffectPart *part)
{
    EffectWheel *wheel = &part->own.wheel;

    if (--wheel->pair_wait == 0) {
        set_next_pair(wheel);
    }
    for (int i = 0; i < EFFECT_WHEEL_PAIRS; i++) {
        EffectWheelPair *pair = &wheel->pairs[i];

        if (pair->wait != 0 && --pair->wait == 0) {
            draw_pair(pair);
        }
    }
    return true;
}

/*
 * @routine D3:F30A EffectWheelClose
 * @routine D3:F306 EffectWheelCloseFar
 * WHAT IT DOES: Gives back the sprites of the wheel.
 */
static void wheel_end(EffectPart *part)
{
    for (int i = 0; i < EFFECT_WHEEL_PAIRS; i++) {
        EffectWheelPair *pair = &part->own.wheel.pairs[i];

        EffectSpritesGive(pair->figures[0].sprites, EFFECT_FIGURE_SPRITES);
        EffectSpritesGive(pair->figures[1].sprites, EFFECT_FIGURE_SPRITES);
    }
}

/*
 * @routine D3:F287 EffectWheelMake
 * WHAT IT DOES: Makes the wheel round a target, with four sprites for each of the sixteen figures.
 * HOW: Original bug: the palette of the pictures is lost on the way to the sprites; they all get palette 0.
 */
static void make_wheel(EffectWheel *wheel, const Actor *target)
{
    enum { ANGLE_STEP = 0x10, PALETTE = 0 };

    wheel->target = EffectActorPlace(target);
    for (int i = 0; i < EFFECT_WHEEL_PAIRS; i++) {
        EffectSpritesTake(wheel->pairs[i].figures[0].sprites, EFFECT_FIGURE_SPRITES, PALETTE);
        EffectSpritesTake(wheel->pairs[i].figures[1].sprites, EFFECT_FIGURE_SPRITES, PALETTE);
    }
    wheel->pair_wait = 1;
    wheel->angle_step = ANGLE_STEP;
}

/*
 * @routine D3:F22C EffectWheelOpen
 * @routine D3:F228 EffectWheelOpenFar
 * WHAT IT DOES: Starts the wheel: loads its pictures and sets it round the first target; the others get none.
 */
void EffectWheelOpen(Effect *effect)
{
    enum { EFFECT_FRAMES = 235 };
    EffectPart *part = &effect->parts[0];

    (void)EffectPicturesOpen(LOOK_WHEEL, effect);       /* the palette, lost */
    effect->frames_most = EFFECT_FRAMES;
    make_wheel(&part->own.wheel, part->target);
    part->step = wheel_step;
    part->end = wheel_end;
}
