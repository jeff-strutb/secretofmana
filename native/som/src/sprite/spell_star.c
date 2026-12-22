/* Spell effects: the stars that flash up round a target, for spells $0D and $1F and the second showing of number 3. */
#include "sprite/effect_kinds.h"
#include "sprite/effects.h"

#include "data/data.h"

enum { STAR_FRAMES = 10, STAR_FLASHES = 20, STAR_OVER = -128 };

/*
 * @routine C1:2D63 EffectStarDraw
 * WHAT IT DOES: Draws one star in the frame it is at, ten sprites.
 */
static void draw_star(const EffectStar *star)
{
    for (int i = 0; i < EFFECT_STAR_PIECES; i++) {
        EffectSpritePieceDraw(star->sprites[i], data.star_shapes[star->frame][i], star->x, star->y);
    }
}

/*
 * @routine C1:2DB0 EffectStarPlace
 * WHAT IT DOES: Gives a star a new place near its target, up to 32 dots to either side, across and down, by chance.
 * HOW: The star's frame is set to between 0 and minus 3, so that it waits a little before it shows.
 */
static void place_star(EffectStar *star, EffectPlace target)
{
    enum { SPREAD = 64, LONGEST_WAIT = 4 };

    star->x = (s16)(target.x + EffectRandomBelow(SPREAD) - SPREAD / 2);
    star->y = (s16)(target.y + EffectRandomBelow(SPREAD) - SPREAD / 2);
    star->frame = (s8)-EffectRandomBelow(LONGEST_WAIT);
}

/*
 * @routine C1:2E06 EffectStarStep
 * @routine C1:2E02 EffectStarStepFar
 * WHAT IT DOES: Moves the stars at one target on by a frame.
 * HOW: The two stars take turns, one a call. A star past its last frame gets a new place, as long as the count of flashes
 * allows; after that it is marked as over. A frame below 0 only waits.
 */
static bool stars_step(EffectPart *part)
{
    EffectStars *stars = &part->own.stars;
    EffectStar *star;

    if (stars->flashes_left == 0) {
        return false;
    }
    stars->second = !stars->second;
    star = &stars->stars[stars->second ? 1 : 0];
    if (star->frame >= STAR_FRAMES) {
        stars->flashes_left--;
        if (stars->flashes_left < 2) {
            star->frame = STAR_OVER;
        } else {
            place_star(star, stars->target);
        }
    }
    if (star->frame >= 0) {
        draw_star(star);
    }
    star->frame++;
    return stars->flashes_left != 0;
}

/*
 * @routine C1:2D38 EffectStarClose
 * @routine C1:2D34 EffectStarCloseFar
 * WHAT IT DOES: Gives back the sprites of the two stars at a target.
 */
static void stars_end(EffectPart *part)
{
    EffectSpritesGive(part->own.stars.stars[0].sprites, EFFECT_STAR_PIECES);
    EffectSpritesGive(part->own.stars.stars[1].sprites, EFFECT_STAR_PIECES);
}

/*
 * @routine C1:2CC7 EffectStarMake
 * WHAT IT DOES: Makes the two stars at one actor.
 * HOW: Both begin at a frame past the last, so that they start with a new place.
 */
static void make_stars(EffectStars *stars, const Actor *at, int palette)
{
    stars->target = EffectActorPlace(at);
    stars->flashes_left = STAR_FLASHES;
    for (int i = 0; i < COUNT(stars->stars); i++) {
        stars->stars[i].frame = STAR_FRAMES;
        EffectSpritesTake(stars->stars[i].sprites, EFFECT_STAR_PIECES, palette);
    }
}

/*
 * @routine C1:2C19 EffectStarOpen
 * @routine C1:2C15 EffectStarOpenFar
 * WHAT IT DOES: Starts the stars: loads their pictures and sets a pair of stars at every target.
 * HOW: Effect number 5 is shown twice, in other colours: the first time at the actor who cast the spell, one pair for each
 * target, and a flag asks for the second time, at the targets.
 */
void EffectStarOpen(Effect *effect)
{
    bool at_caster = false;
    EffectLook look;
    int palette;

    if (effect->number == 1) {
        look = LOOK_STAR_PLAIN;
    } else if (effect->number == 3) {
        look = LOOK_STAR_LIGHTS;
    } else if (effect->once_more) {
        look = LOOK_STAR_AGAIN;
    } else {
        look = LOOK_STAR_CASTER;
        at_caster = true;
    }
    palette = EffectPicturesOpen(look, effect);
    effect->once_more = at_caster;
    effect->frames_most = 0;
    for (int i = 0; i < effect->targets; i++) {
        EffectPart *part = &effect->parts[i];

        make_stars(&part->own.stars, at_caster ? effect->caster : part->target, palette);
        part->step = stars_step;
        part->end = stars_end;
    }
}
