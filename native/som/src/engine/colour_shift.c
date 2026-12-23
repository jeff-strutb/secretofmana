/* All colours of the picture moved together towards lighter, darker or tinted. */
#include "engine/screen_colours.h"

#include "data/data.h"

enum { PALETTE = 16, LAYER_COLOURS = 128, ALL_COLOURS = 256 };
enum { PART = 31, GREEN_AT = 5, BLUE_AT = 10 };

/* A colour of the picture by its number, the layers' first and then the sprites'. */
static u16 *plain_colour(int number)
{
    return number < LAYER_COLOURS ? &g.screen_palettes[number] : &g.sprite_palettes[number - LAYER_COLOURS];
}

/*
 * @routine C2:C7DD ScreenColoursExchange
 * WHAT IT DOES: Exchanges the moved palettes with the plain ones, while a movement is on.
 */
void ScreenColoursExchange(void)
{
    if (!g.colour_shift.on)
        return;
    for (int i = 0; i < ALL_COLOURS; i++) {
        u16 *plain = plain_colour(i);
        u16 moved = g.moved_palettes[i];

        g.moved_palettes[i] = *plain;
        *plain = moved;
    }
}

/*
 * @routine C2:C806 ScreenColoursKeep
 * WHAT IT DOES: Gets the palettes ready for a movement of all colours, and says how it goes.
 * HOW: The colour behind everything is put in the first place of the second palette, so that it moves with the others.
 */
void ScreenColoursBegin(bool on, bool sprites_too, u16 end)
{
    enum { TAKES_AWAY = 0x8000 };

    for (int i = 0; i < ALL_COLOURS; i++)
        g.moved_palettes[i] = *plain_colour(i);
    g.screen_palettes[PALETTE] = g.screen_palettes[0];

    g.colour_shift = (ColourShift){
        .on = on,
        .sprites_too = sprites_too,
        .takes_away = (end & TAKES_AWAY) != 0,
        .end = { end & PART, end >> GREEN_AT & PART, end >> BLUE_AT & PART }
    };
}

/* One part of a colour with the shift, held between 0 and the highest. */
static u16 shifted(int part, int by)
{
    part += g.colour_shift.takes_away ? -by : by;
    return (u16)(part < 0 ? 0 : part > PART ? PART : part);
}

static u16 moved_colour(u16 colour)
{
    u16 red = shifted(colour & PART, g.colour_shift.now.red);
    u16 green = shifted(colour >> GREEN_AT & PART, g.colour_shift.now.green);
    u16 blue = shifted(colour >> BLUE_AT & PART, g.colour_shift.now.blue);

    return (u16)(red | green << GREEN_AT | blue << BLUE_AT);
}

u16 ScreenShadowColour(void)
{
    enum { BOY_SET = 0x80, OBJECT_COLOURS = 15 };
    u16 colour = data.object_colour_sets[BOY_SET * OBJECT_COLOURS];

    return g.colour_shift.on && g.colour_shift.sprites_too ? moved_colour(colour) : colour;
}

static void step_on(u8 *now, u8 end)
{
    if (end != 0 && *now != end)
        (*now)++;
}

static void step_back(u8 *now)
{
    if (*now != 0)
        (*now)--;
}

/*
 * @routine C2:C820 ScreenColoursStep
 * WHAT IT DOES: One frame of a movement of all colours: works out the palettes and moves the shift one step.
 * HOW: The first palette, the text's, is only copied, and the colour behind everything comes from the second one's first
 * place. Then each part of the shift goes up by one until it is at its end, or down to 0. One frame after all are at 0 the
 * movement is over.
 */
void ScreenColoursStep(void)
{
    ColourShift *shift = &g.colour_shift;
    int colours = shift->sprites_too ? ALL_COLOURS : LAYER_COLOURS;

    for (int i = PALETTE; i < colours; i++)
        g.moved_palettes[i] = moved_colour(*plain_colour(i));
    for (int i = 1; i < PALETTE; i++)
        g.moved_palettes[i] = g.screen_palettes[i];
    g.moved_palettes[0] = g.moved_palettes[PALETTE];

    if (!shift->goes_back) {
        step_on(&shift->now.red, shift->end.red);
        step_on(&shift->now.green, shift->end.green);
        step_on(&shift->now.blue, shift->end.blue);
        return;
    }
    if (shift->now.red == 0 && shift->now.green == 0 && shift->now.blue == 0)
        shift->on = false;
    step_back(&shift->now.red);
    step_back(&shift->now.green);
    step_back(&shift->now.blue);
}
