/* Spell effects: the colours while the effect runs. The effect's own colours change or turn,
 * the blending of the screen fades or flickers, and the targets' colours turn.
 *
 * Each step gets the record of the effect's colours, or takes the colour now blended in from
 * the copy the effects keep of the picture registers. In that colour the low five bits are
 * the strength and bits 7 to 5 say for blue, green and red whether they get it.
 */
#include "som.h"

enum { BLEND_COLOUR = 0x32, STRENGTH = 0x1F };
enum { ONLY_RED = 0x20, BLUE_AND_GREEN = 0xC0, ALL_THREE = 0xE0 };
enum { FULL = 0x17, HALF_FULL = 0x0B };

/* The colour now blended in. */
static u8 blend_colour(void)
{
    u16 registers = EffectRegistersShadow();

    return rd8(shadow_blend_colour + registers);
}

/* Has another colour blended in from the next vertical blank on. */
static void set_blend_colour(u8 colour)
{
    u16 change = EffectRegisterTake(BLEND_COLOUR);

    wr8(record_head + 2 + change, colour);
    EffectRegisterAdd(change);
}

/* Puts the next of `pictures` sets of five colours in the effect's own palette. */
static void next_colours(u16 record, u16 pictures)
{
    enum { FIVE_FROM_D1 = 0xD104, SET_BYTES = 10 };
    u16 picture = (u16)(rd16(effect_colours_set + record) + 1);
    u16 colours, palette;

    if (picture >= pictures) {
        picture = 0;
    }
    wr16(effect_colours_set + record, picture);
    colours = (u16)(picture * SET_BYTES + rd16(effect_pictures + record));
    palette = (u16)((rd16(effect_colours_place + record) & 0x000F) << 1);
    palette = (u16)(palette + rd16(record_head + record));
    EffectPaletteCopyColours(FIVE_FROM_D1, palette, colours);
    EffectPaletteSend(rd16(record_head + record));
}

/*
 * @routine C1:34E1 EffectColoursNextOfFive
 * WHAT IT DOES: Shows the next of five sets of the effect's own colours.
 * HOW: Counts the set up, back to 0 after the fifth, and copies its five colours from bank D1
 * to the place in the palette that belongs to the caster.
 * WAITS: no.
 * Entry: X, of which nothing is used; the record of the colours. Exit: nothing.
 */
void EffectColoursNextOfFive(u16 index, u16 record)
{
    (void)index;
    next_colours(record, 5);
}

/*
 * @routine C1:3527 EffectColoursNextOfThree
 * WHAT IT DOES: Shows the next of three sets of the effect's own colours.
 * HOW: As with five, but back to 0 after the third.
 * WAITS: no.
 * Entry: X, of which nothing is used; the record of the colours. Exit: nothing.
 */
void EffectColoursNextOfThree(u16 index, u16 record)
{
    (void)index;
    next_colours(record, 3);
}

/*
 * @routine C1:356D EffectColoursTurn
 * WHAT IT DOES: Turns the effect's own five colours round by one.
 * HOW: From the first colour, the low half of the number that belongs to the caster, to the
 * fourth after it. The whole byte goes along as the first colour, so with the number's bit 6
 * set the first would lie behind the last and nothing would turn.
 * WAITS: no.
 * Entry: X, of which nothing is used; the record of the colours. Exit: nothing.
 */
void EffectColoursTurn(u16 index, u16 record)
{
    u8 last = (u8)((rd8(effect_colours_place + record) & 0x0F) + 4);
    u8 first = rd8(effect_colours_place + record);

    (void)index;
    EffectPaletteTurnUp(W(last, first), rd16(record_head + record));
    EffectPaletteSend(rd16(record_head + record));
}

/*
 * @routine C1:3597 EffectBlendFlicker
 * WHAT IT DOES: Lets the red that is blended in swing between nothing and strength 20.
 * HOW: Ten steps; the strength is four times the distance from the fifth.
 * WAITS: no.
 * Entry: X, of which nothing is used; the record of the colours. Exit: nothing.
 */
void EffectBlendFlicker(u16 index, u16 record)
{
    enum { STEPS = 10, MIDDLE = 5 };
    u16 change = EffectRegisterTake(BLEND_COLOUR);
    u8 step = (u8)(rd8(actor_y + record) + 1);
    u8 distance;

    (void)index;
    if (step >= STEPS) {
        step = 0;
    }
    wr8(actor_y + record, step);
    distance = step >= MIDDLE ? step - MIDDLE : MIDDLE - step;
    wr8(record_head + 2 + change, (u8)(distance << 2) | ONLY_RED);
    EffectRegisterAdd(change);
}

/*
 * @routine C1:35CD EffectBlendRiseBlueGreen
 * WHAT IT DOES: Makes the blue and green that are blended in one step stronger.
 * HOW: Up to strength 23, then nothing more.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EffectBlendRiseBlueGreen(void)
{
    u8 strength = blend_colour() & STRENGTH;

    if (strength < FULL) {
        set_blend_colour((u8)(strength + 1) | BLUE_AND_GREEN);
    }
}

/*
 * @routine C1:35F2 EffectBlendFullBlueGreen
 * WHAT IT DOES: Blends in blue and green at strength 23 at once.
 * HOW: Only if the strength is below that now.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EffectBlendFullBlueGreen(void)
{
    if ((blend_colour() & STRENGTH) < FULL) {
        set_blend_colour(BLUE_AND_GREEN | FULL);
    }
}

/*
 * @routine C1:3614 EffectBlendRise
 * WHAT IT DOES: Makes the grey that is blended in one step stronger.
 * HOW: All three colours, up to strength 23.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EffectBlendRise(void)
{
    u8 colour = blend_colour() | ALL_THREE;

    if (colour < (ALL_THREE | FULL)) {
        set_blend_colour((u8)(colour + 1));
    }
}

/*
 * @routine C1:3637 EffectBlendRiseThenFall
 * WHAT IT DOES: Makes the grey that is blended in one step stronger, and once it is full lets
 * it fade.
 * HOW: At strength 23 it waits 120 frames and changes the way of blending in the record to
 * number 3, which goes down.
 * WAITS: no.
 * Entry: the record of the colours. Exit: nothing.
 */
void EffectBlendRiseThenFall(u16 record)
{
    enum { HOLD = 120, OWN_WAY = 0x0F, FALLING = 0x30 };
    u8 colour = blend_colour() | ALL_THREE;

    if (colour >= (ALL_THREE | FULL)) {
        wr8(effect_pictures_end + record, HOLD);
        wr8(actor_facing + record, (rd8(actor_facing + record) & OWN_WAY) | FALLING);
    } else {
        set_blend_colour((u8)(colour + 1));
    }
}

/*
 * @routine C1:366D EffectBlendRiseHalf
 * WHAT IT DOES: Makes the grey that is blended in one step stronger, but not above half.
 * HOW: All three colours, up to strength 11.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EffectBlendRiseHalf(void)
{
    u8 colour = blend_colour() | ALL_THREE;

    if (colour < (ALL_THREE | HALF_FULL)) {
        set_blend_colour((u8)(colour + 1));
    }
}

/*
 * @routine C1:3690 EffectBlendFall
 * WHAT IT DOES: Makes the grey that is blended in one step weaker.
 * HOW: All three colours, down to strength 0.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EffectBlendFall(void)
{
    u8 colour = blend_colour() | ALL_THREE;

    if (colour != ALL_THREE) {
        set_blend_colour((u8)(colour - 1));
    }
}

/*
 * @routine C1:36B3 EffectColoursStay
 * WHAT IT DOES: Nothing: the step for colours, or a blending, that do not change.
 * HOW: Returns.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EffectColoursStay(void)
{
}

/*
 * @routine C1:36D4 EffectTargetColoursTurn
 * WHAT IT DOES: Turns the 15 colours of every target's palette round by one.
 * HOW: Goes through the palettes behind the effect's own up to the first missing one, at most
 * seven, and sends each. Next time in two frames.
 * WAITS: no.
 * Entry: the record of the colours. Exit: nothing.
 */
void EffectTargetColoursTurn(u16 record)
{
    enum { PAUSE = 2, PALETTES = 7, COLOURS_1_TO_15 = 0x0F01 };
    u16 at = record;
    u16 palette;

    wr16(effect_palette_flag + record, PAUSE);
    for (u16 left = PALETTES; left != 0; left--) {
        at = (u16)(at + 2);
        palette = rd16(record_head + at);
        if (palette == 0) {
            break;
        }
        EffectPaletteTurnUp(COLOURS_1_TO_15, palette);
        EffectPaletteSend(rd16(record_head + at));
    }
}

/*
 * @routine C1:3711 EffectColoursStep
 * WHAT IT DOES: Moves the colours of a spell effect on by a frame.
 * HOW: Three counts run down side by side: one for the effect's own colours and one for the
 * blending, each with its way of changing in a half of the byte at +16, and one for the
 * targets' colours. Without colours for the targets that last count starts from 0 and would
 * need 65536 frames. It is reached only through its address in the effect's record. What the
 * loop over the effect's parts takes for its answer is the high byte of the record's address,
 * left in A by the end of the routine; as that is never $FF or a bar to the others, the
 * effect ends when its other parts are over.
 * WAITS: no.
 * Entry: the record of the colours. Exit: the high byte of its address, not meant.
 */
u16 EffectColoursStep(u16 record)
{
    u16 index;

    if (dec16(effect_colours_wait + record) == 0) {
        wr16(effect_colours_wait + record, rd16(effect_colours_pause + record));
        index = (u16)((rd16(actor_facing + record) & 0x000F) << 1);
        EffectColoursChangeTable(index, index, record);
    }
    if (dec16(effect_pictures_end + record) == 0) {
        wr16(effect_pictures_end + record, rd16(actor_x + record));
        index = (rd16(actor_facing + record) & 0x00F0) >> 3;
        EffectBlendChangeTable(index, index, record);
    }
    if (dec16(effect_palette_flag + record) == 0) {
        EffectTargetColoursTurn(record);
    }
    return HI(record);
}
