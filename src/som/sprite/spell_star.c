/* Spell effects: the stars that flash up round a target, for spells $0D and $1F. */
#include "som.h"

/* What the record of a running effect holds, for each target and for the pictures as a whole:
   the part's own record, the routine that moves it and the one that ends it. */
enum { TARGET_SIZE = 8, STAR_STEP = 0x2C10, STAR_END = 0x2C0B };
enum { PICTURES_STEP = 0x3711, PICTURES_END = 0x345A };

/* The record of the stars at one target: two stars, then the target's place. */
enum { STARS_SIZE = 0x3A, STAR_SIZE = 0x1A, TARGET_PLACE = 0x34 };
enum { STAR_PIECES = 10, STAR_FRAMES = 10, STAR_FLASHES = 20, STAR_OVER = 0x80 };

/*
 * @routine C1:2C15 EffectStarOpenFar
 * WHAT IT DOES: Far door to the start of the stars.
 * HOW: A call and a far return.
 * WAITS: as the start does.
 * Entry: the effect's record. Exit: nothing.
 */
void EffectStarOpenFar(u16 effect)
{
    EffectStarOpen(effect);
}

/*
 * @routine C1:2C19 EffectStarOpen
 * WHAT IT DOES: Starts the stars: loads their pictures and sets a pair of stars at every
 * target.
 * HOW: Effect number 5 is shown twice, in other colours: the first time at the actor who cast
 * the spell, whatever the targets are, and a flag asks for the second time, at the targets.
 * Every target of the effect's record gets the stars' record and the routines that move and
 * end them; so do the pictures. With 0 targets the loop would run 256 times.
 * WAITS: until the pictures are loaded, over some vertical blanks.
 * Entry: the effect's record. Exit: nothing.
 */
void EffectStarOpen(u16 effect)
{
    enum { PICTURES_PLAIN = 0xFAFD, PICTURES_3 = 0xFB0D, PICTURES_CASTER = 0xFB1D, PICTURES_AGAIN = 0xFB2D };
    enum { AT_THE_TARGET = 0xFF };
    u8 once_more = 0, caster = AT_THE_TARGET;
    u8 number = rd8(effect_number + effect);
    u8 targets, who;
    u16 pictures, colours, target;

    if (number == 1) {
        pictures = PICTURES_PLAIN;
    } else if (number == 3) {
        pictures = PICTURES_3;
    } else if (rd8(effect_once_more + effect) != 0) {
        pictures = PICTURES_AGAIN;
    } else {
        once_more = 1;
        caster = (rd8(effect_caster + 1 + effect) & 0x1E) >> 1;
        pictures = PICTURES_CASTER;
    }
    colours = EffectDoorPicturesOpen(pictures, effect);
    wr8(effect_once_more + effect, once_more);
    wr16(effect_pictures + effect, colours);
    wr16(effect_frames_most + effect, 0);
    wr16(effect_pictures_step + effect, PICTURES_STEP);
    wr16(effect_pictures_end + effect, PICTURES_END);
    targets = rd8(effect_target_count + effect);
    target = effect;
    do {
        who = caster;
        if (who == AT_THE_TARGET) {
            who = rd8(record_head + target);
        }
        wr16(record_head + 2 + target, EffectStarMake(who, colours));
        wr16(record_head + 4 + target, STAR_STEP);
        wr16(record_head + 6 + target, STAR_END);
        target = (u16)(target + TARGET_SIZE);
        targets--;
    } while (targets != 0);
}

/*
 * @routine C1:2CC7 EffectStarMake
 * WHAT IT DOES: Makes the record of the two stars at one target.
 * HOW: Takes $3A cleared bytes, writes the target's place into them, sets both stars to a
 * frame past the last, so that they start with a new place, and takes ten sprites for each.
 * WAITS: no.
 * Entry: the target's number in the low byte; the record of the pictures, whose palette the
 * sprites get. Exit: the stars' record.
 */
u16 EffectStarMake(u16 who, u16 pictures)
{
    u8 palette = (rd8(effect_colours_place + pictures) >> 4) & 0x07;
    u16 stars = EffectDoorMemoryTake(0, STARS_SIZE);

    (void)EffectDoorActorPlace(LO(who), (u16)(stars + TARGET_PLACE));
    wr8(stars_flashes_left + stars, STAR_FLASHES);
    wr8(effect_colours_place + stars, STAR_FRAMES);
    wr8(shadow_blend_colour + stars, STAR_FRAMES);
    EffectDoorSpritesTake(W(palette, STAR_PIECES), stars);
    EffectDoorSpritesTake(W(palette, STAR_PIECES), (u16)(stars + STAR_SIZE));
    return stars;
}

/*
 * @routine C1:2D34 EffectStarCloseFar
 * WHAT IT DOES: Far door to the end of the stars.
 * HOW: A call and a far return.
 * WAITS: no.
 * Entry: the stars' record. Exit: nothing.
 */
void EffectStarCloseFar(u16 stars)
{
    EffectStarClose(stars);
}

/*
 * @routine C1:2D38 EffectStarClose
 * WHAT IT DOES: Gives back the sprites and the memory of the two stars at a target.
 * HOW: Ten sprites for each star, then the record.
 * WAITS: no.
 * Entry: the stars' record. Exit: nothing.
 */
void EffectStarClose(u16 stars)
{
    EffectDoorSpritesGive(STAR_PIECES, stars);
    EffectDoorSpritesGive(STAR_PIECES, (u16)(stars + STAR_SIZE));
    EffectDoorMemoryGive(stars);
}

/*
 * @routine C1:2D63 EffectStarDraw
 * WHAT IT DOES: Draws one star in the frame it is at.
 * HOW: A frame is a row of 20 bytes at DC:FB3D, two for each of the ten sprites.
 * WAITS: no.
 * Entry: the star's record. Exit: only A's high byte, as the last sprite's call leaves it.
 */
u16 EffectStarDraw(u16 star)
{
    enum { TABLES = 0xF800, STAR_SHAPES = 0xFB3D, FRAME_SIZE = 20 };
    u8 row = LO(rd8(effect_colours_place + star) * FRAME_SIZE);
    u16 shape = (u16)(row + STAR_SHAPES - TABLES);
    u16 down = rd16(effect_colours_pause + star);
    u16 across = rd16(effect_colours_set + star);
    u16 piece = star;
    u8 high = 0;

    for (u8 left = STAR_PIECES; left != 0; left--) {
        struct r_a16_x16 drawn = EffectDoorPieceDraw(shape, piece, across, down);

        high = HI(drawn.a);
        shape = drawn.x;
        piece = (u16)(piece + 2);
    }
    return W(high, 0);
}

/*
 * @routine C1:2DB0 EffectStarPlace
 * WHAT IT DOES: Gives a star a new place near its target.
 * HOW: Up to 32 dots to either side of the target's place, across and down, by chance. The
 * star's frame is set to between 0 and minus 3, so that it waits a little before it shows.
 * WAITS: no.
 * Entry: the star's record, the target's place in it. Exit: only A's high byte, as the last
 * random number leaves it.
 */
u16 EffectStarPlace(u16 star, u16 target)
{
    enum { SPREAD = 0x40, LONGEST_WAIT = 4 };
    u16 chance = EffectDoorRandomBelow(SPREAD);

    wr16(effect_colours_set + star, (u16)(chance - SPREAD / 2 + rd16(record_head + 2 + target)));
    chance = EffectDoorRandomBelow(SPREAD);
    wr16(effect_colours_pause + star, (u16)(chance - SPREAD / 2 + rd16(record_head + target)));
    chance = EffectDoorRandomBelow(LONGEST_WAIT);
    wr8(effect_colours_place + star, LO(-LO(chance)));
    return W(HI(chance), HI(target));
}

/*
 * @routine C1:2E02 EffectStarStepFar
 * WHAT IT DOES: Far door to the step of the stars.
 * HOW: A call and a far return.
 * WAITS: no.
 * Entry: the stars' record. Exit: as the step's.
 */
u16 EffectStarStepFar(u16 stars)
{
    return EffectStarStep(stars);
}

/*
 * @routine C1:2E06 EffectStarStep
 * WHAT IT DOES: Moves the stars at one target on by a frame.
 * HOW: The two stars take turns, one a call. A star past its last frame gets a new place, as
 * long as the count of flashes allows; after that it is marked as over. A frame below 0 only
 * waits.
 * WAITS: no.
 * Entry: the stars' record. Exit: the low byte is $FF while there is more to come, 0 at the
 * end; the high byte is left over from the work and masked by the caller.
 */
u16 EffectStarStep(u16 stars)
{
    u8 high = 0;
    u8 second, frame, flashes;
    u16 star = stars;

    if (rd8(stars_flashes_left + stars) == 0) {
        return 0;
    }
    second = rd8(stars_turn + stars) ^ 0xFF;
    wr8(stars_turn + stars, second);
    if (second != 0) {
        star = (u16)(stars + STAR_SIZE);
        high = HI(star);
    }
    for (;;) {
        frame = rd8(effect_colours_place + star);
        if ((frame & 0x80) != 0) {
            break;
        }
        if (frame < STAR_FRAMES) {
            high = HI(EffectStarDraw(star));
            break;
        }
        flashes = dec8(stars_flashes_left + stars);
        if (flashes < 2) {
            wr8(effect_colours_place + star, STAR_OVER);
            break;
        }
        high = HI(EffectStarPlace(star, (u16)(stars + TARGET_PLACE)));
    }
    inc8(effect_colours_place + star);
    flashes = rd8(stars_flashes_left + stars);
    return W(high, flashes != 0 ? 0xFF : 0);
}
