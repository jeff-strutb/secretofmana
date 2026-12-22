/* effect_two_pictures.c: spell effect number 2, spell $24: a large picture at each target that changes between two frames. */
#include "menu/effect_two_pictures.h"

#include "data/data.h"
#include "sprite/effects.h"

/*
 * @routine DC:FA25 EffectKind2Draw
 * WHAT IT DOES: Draws the picture at one target in the frame it is at.
 */
static void EffectKind2Draw(const EffectTwoPictures *picture)
{
    for (int i = 0; i < EFFECT_TWO_PICTURES_PIECES; i++) {
        EffectSpritePieceDraw(picture->sprites[i], data.big_picture_shapes[picture->second][i],
                              picture->target.x, picture->target.y);
    }
}

/*
 * @routine DC:FA6E EffectKind2Step
 * @routine DC:FA6A EffectKind2StepFar
 * WHAT IT DOES: Does one step of the picture at one target: draws it and goes on to the other frame. It never ends by
 * itself.
 */
static bool EffectKind2Step(EffectPart *part)
{
    EffectKind2Draw(&part->own.two_pictures);
    part->own.two_pictures.second = !part->own.two_pictures.second;
    return true;
}

/*
 * @routine DC:FA08 EffectKind2Close
 * @routine DC:FA04 EffectKind2CloseFar
 * WHAT IT DOES: Gives back the sprites of the picture at one target.
 */
static void EffectKind2Close(EffectPart *part)
{
    EffectSpritesGive(part->own.two_pictures.sprites, EFFECT_TWO_PICTURES_PIECES);
}

/*
 * @routine DC:F9B1 EffectKind2Make
 * WHAT IT DOES: Makes the picture at one target.
 * HOW: Targets with an odd number begin with the second frame, so that neighbours do not change together.
 */
static void EffectKind2Make(EffectTwoPictures *picture, const Actor *target, int palette)
{
    picture->target = EffectActorPlace(target);
    picture->second = actor_number(target) % 2 != 0;
    EffectSpritesTake(picture->sprites, EFFECT_TWO_PICTURES_PIECES, palette);
}

/*
 * @routine DC:F92B EffectKind2Open
 * @routine DC:F927 EffectKind2OpenFar
 * WHAT IT DOES: Starts effect number 2: loads its pictures and sets one up at every target.
 * HOW: Once in 64 times, by chance, another effect that has no number is started instead.
 */
void EffectKind2Open(Effect *effect)
{
    enum { ONE_IN = 64, EFFECT_FRAMES = 270 };
    int palette;

    if (EffectRandomBelow(ONE_IN) == 0) {
        EffectGustOpen(effect);
        return;
    }
    palette = EffectPicturesOpen(LOOK_TWO_PICTURES, effect);
    effect->frames_most = EFFECT_FRAMES;
    for (int i = 0; i < effect->targets; i++) {
        EffectPart *part = &effect->parts[i];

        EffectKind2Make(&part->own.two_pictures, part->target, palette);
        part->step = EffectKind2Step;
        part->end = EffectKind2Close;
    }
}
