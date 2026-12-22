/*
 * Spell effects: their colours. The effect has five of its own in the first sprite palette, colours the palettes of its
 * targets, and has a grey or a colour added to the first two layers of the picture, or taken from them.
 *
 * Palettes 0 to 7 are the layers', 8 to 15 the sprites'. What they held before is kept beside what they hold now.
 */
#include "sprite/effect_colours.h"

#include <string.h>

#include "video/video.h"

enum { COLOURS = 16, OWN_PALETTE = 8, OWN_COLOURS = 5, TARGET_COLOURS = 15 };
enum { FULL = 23, HALF_FULL = 11 };                 /* strengths the blending stops at */
enum { TARGETS_PAUSE = 2 };                         /* frames between two turns of the targets' colours */
enum { RED = 1, GREEN = 2, BLUE = 4, GREY = RED | GREEN | BLUE };

/* ---- palettes ---- */

/* The colour the screen shows for number 0 to 255 while no effect has changed it. */
static u16 screen_colour(int number)
{
    if (g.colour_shift.on)
        return g.moved_palettes[number];
    return number < 128 ? g.screen_palettes[number] : g.sprite_palettes[number - 128];
}

/*
 * @routine C1:41A5 EffectPaletteTake
 * @routine C1:4240 EffectPaletteFetch
 * @routine C1:43B6 EffectPaletteKeep
 * WHAT IT DOES: Adds a palette to those the effect changes, with the colours it has now, which are kept too. One the
 * effect has already is not taken again.
 */
static void take_palette(EffectColours *c, u8 number)
{
    EffectPalette *palette = &c->palettes[c->palette_count];

    for (int i = 0; i < c->palette_count; i++) {
        if (c->palettes[i].number == number)
            return;
    }
    palette->number = number;
    for (int i = 0; i < COLOURS; i++)
        palette->now[i] = palette->kept[i] = screen_colour(number * COLOURS + i);
    c->palette_count++;
}

/*
 * @routine C1:41F8 EffectPaletteSend
 * WHAT IT DOES: Shows a palette. Its first colour, which nothing is drawn in, becomes black.
 */
static void show_palette(EffectPalette *palette)
{
    palette->now[0] = 0;
    video_colours(palette->number * COLOURS, COLOURS, palette->now);
}

/*
 * @routine C1:4297 EffectPaletteCopyColours
 * WHAT IT DOES: Copies colours of the game's data into a palette, from its colour `first` on.
 */
static void copy_colours(EffectPalette *palette, int first, const u16le *colours, int count)
{
    for (int i = 0; i < count; i++)
        palette->now[first + i] = colours[i];
}

/*
 * @routine C1:433E EffectPaletteTurnUp
 * WHAT IT DOES: Turns the colours `first` to `last` of a palette by one place: each to the next, the last to the front.
 */
static void turn_colours(EffectPalette *palette, int first, int last)
{
    u16 end = palette->now[last];

    for (int i = last; i > first; i--)
        palette->now[i] = palette->now[i - 1];
    palette->now[first] = end;
}

/*
 * @routine C1:3113 EffectPalettesForBoss
 * WHAT IT DOES: Chooses the palettes for an effect on one of the big enemies: the effect's own and the up to four the
 * enemy is drawn with, which may be layers' as well.
 */
static void take_boss_palettes(EffectColours *c, const Actor *boss)
{
    for (int i = 0; i < COUNT(boss->boss.palettes); i++) {
        if (boss->boss.palettes[i] != 0)
            take_palette(c, boss->boss.palettes[i]);
    }
}

/*
 * @routine C1:31E4 EffectPalettesForTargets
 * WHAT IT DOES: Chooses the palettes for an effect on heroes or common enemies: the effect's own, and one for each target
 * that is an enemy. Those of the heroes are left alone.
 * HOW: Actors 3 to 5 have the sprites' palettes 5 to 7.
 */
static void take_target_palettes(EffectColours *c, const Effect *effect)
{
    enum { FIRST_ENEMY = 3, LAST_ENEMY = 5, ENEMY_PALETTES = OWN_PALETTE + 2 };

    for (int i = 0; i < effect->targets; i++) {
        int number = actor_number(effect->parts[i].target);

        if (number >= FIRST_ENEMY && number <= LAST_ENEMY)
            take_palette(c, (u8)(ENEMY_PALETTES + number));
    }
}

/*
 * @routine C1:3297 EffectPalettesChoose
 * WHAT IT DOES: Chooses an effect's palettes and keeps the colours they have now, to bring them back at the end.
 * HOW: What the first target is decides: kinds $57 to $7F are the big enemies with palettes of their own. The second
 * showing of an effect has the same palettes and finds them as the first has left them.
 */
static void take_palettes(EffectColours *c, const Effect *effect)
{
    enum { FIRST_BOSS = 0x57, BEHIND_BOSSES = 0x80 };
    const Actor *first = effect->parts[0].target;

    if (effect->once_more) {
        for (int i = 0; i < c->palette_count; i++)
            memcpy(c->palettes[i].kept, c->palettes[i].now, sizeof c->palettes[i].kept);
        return;
    }
    take_palette(c, OWN_PALETTE);
    if (first->kind >= FIRST_BOSS && first->kind < BEHIND_BOSSES)
        take_boss_palettes(c, first);
    else
        take_target_palettes(c, effect);
}

/* ---- the effect's own colours ---- */

/* The set of its five colours that is shown now. */
static void copy_own_colours(EffectColours *c)
{
    const u16le *set = &data.effect_colours[(c->look->colours + c->own_set) * OWN_COLOURS];

    copy_colours(&c->palettes[0], c->first, set, OWN_COLOURS);
}

/*
 * @routine C1:34E1 EffectColoursNextOfFive
 * @routine C1:3527 EffectColoursNextOfThree
 * WHAT IT DOES: Shows the next of five or three sets of the effect's own colours; the first again after the last.
 */
static void next_own_colours(EffectColours *c, int sets)
{
    c->own_set++;
    if (c->own_set >= sets)
        c->own_set = 0;
    copy_own_colours(c);
    show_palette(&c->palettes[0]);
}

/*
 * @routine C1:356D EffectColoursTurn
 * WHAT IT DOES: Turns the effect's own five colours round by one.
 * HOW: When actor 3 casts, nothing turns: an original slip takes 16 for his first colour, which lies behind the last.
 */
static void turn_own_colours(EffectColours *c)
{
    if (c->sprite_palette == 0)
        turn_colours(&c->palettes[0], c->first, c->first + OWN_COLOURS - 1);
    show_palette(&c->palettes[0]);
}

static void change_own_colours(EffectColours *c)
{
    switch ((EffectOwnWay)c->look->own_way) {
    case OWN_STAY:
        break;
    case OWN_NEXT_OF_FIVE:
        next_own_colours(c, 5);
        break;
    case OWN_TURN:
        turn_own_colours(c);
        break;
    case OWN_NEXT_OF_THREE:
        next_own_colours(c, 3);
        break;
    }
}

/* ---- the blending ---- */

/* Gives some of red, green and blue a strength; the others stay as they are. */
static void blend(EffectColours *c, int which, int strength)
{
    enum { ONE_COLOUR = 31, GREEN_AT = 5, BLUE_AT = 10 };
    int mask = 0;

    if (which & RED)
        mask |= ONE_COLOUR;
    if (which & GREEN)
        mask |= ONE_COLOUR << GREEN_AT;
    if (which & BLUE)
        mask |= ONE_COLOUR << BLUE_AT;
    c->strength = (u8)strength;
    picture.fixed_colour = (u16)((picture.fixed_colour & ~mask) |
                                 ((strength | strength << GREEN_AT | strength << BLUE_AT) & mask));
}

/*
 * @routine C1:3597 EffectBlendFlicker
 * WHAT IT DOES: Lets the red that is blended in swing between nothing and strength 20, in ten steps.
 */
static void blend_flicker(EffectColours *c)
{
    enum { STEPS = 10, MIDDLE = 5, A_STEP = 4 };

    c->flicker_step++;
    if (c->flicker_step >= STEPS)
        c->flicker_step = 0;
    blend(c, RED, A_STEP * (c->flicker_step >= MIDDLE ? c->flicker_step - MIDDLE : MIDDLE - c->flicker_step));
}

/*
 * @routine C1:3614 EffectBlendRise
 * @routine C1:366D EffectBlendRiseHalf
 * @routine C1:35CD EffectBlendRiseBlueGreen
 * WHAT IT DOES: Makes what is blended in one step stronger, up to `most`.
 */
static void blend_rise(EffectColours *c, int which, int most)
{
    if (c->strength < most)
        blend(c, which, c->strength + 1);
}

/*
 * @routine C1:35F2 EffectBlendFullBlueGreen
 * WHAT IT DOES: Blends in blue and green at strength 23 at once.
 */
static void blend_full_blue_green(EffectColours *c)
{
    if (c->strength < FULL)
        blend(c, BLUE | GREEN, FULL);
}

/*
 * @routine C1:3637 EffectBlendRiseThenFall
 * WHAT IT DOES: Makes the grey that is blended in one step stronger; once it is full, it waits 120 frames and then lets it
 * fade.
 */
static void blend_rise_then_fall(EffectColours *c)
{
    enum { HOLD = 120 };

    if (c->strength >= FULL) {
        c->blend_wait = HOLD;
        c->blend_way = BLEND_FALL;
    } else {
        blend(c, GREY, c->strength + 1);
    }
}

/*
 * @routine C1:3690 EffectBlendFall
 * WHAT IT DOES: Makes the grey that is blended in one step weaker, down to nothing.
 */
static void blend_fall(EffectColours *c)
{
    if (c->strength != 0)
        blend(c, GREY, c->strength - 1);
}

static void change_blending(EffectColours *c)
{
    switch (c->blend_way) {
    case BLEND_STAY:
        break;
    case BLEND_FLICKER:
        blend_flicker(c);
        break;
    case BLEND_RISE:
        blend_rise(c, GREY, FULL);
        break;
    case BLEND_FALL:
        blend_fall(c);
        break;
    case BLEND_RISE_HALF:
        blend_rise(c, GREY, HALF_FULL);
        break;
    case BLEND_RISE_THEN_FALL:
        blend_rise_then_fall(c);
        break;
    case BLEND_RISE_BLUE_GREEN:
        blend_rise(c, BLUE | GREEN, FULL);
        break;
    case BLEND_FULL_BLUE_GREEN:
        blend_full_blue_green(c);
        break;
    }
}

/* ---- the targets' colours ---- */

/*
 * @routine C1:36D4 EffectTargetColoursTurn
 * WHAT IT DOES: Turns the 15 colours of every palette but the effect's own round by one.
 */
static void turn_target_colours(EffectColours *c)
{
    for (int i = 1; i < c->palette_count; i++) {
        turn_colours(&c->palettes[i], 1, TARGET_COLOURS);
        show_palette(&c->palettes[i]);
    }
}

/* ---- the whole ---- */

/* The blending as the look begins with it. */
static void begin_blending(EffectColours *c)
{
    picture.add_sub_screen = false;
    picture.clip = picture.prevent = NOWHERE;
    picture.subtract = c->look->subtract;
    picture.half = c->look->half;
    picture.sum_layers = SHOW_1 | SHOW_2;
    blend(c, GREY, c->look->strength);
}

/* And the game's own again. */
static void end_blending(EffectColours *c)
{
    picture.add_sub_screen = true;
    picture.clip = picture.prevent = NOWHERE;
    video_sums(g.map_colour_sums);
    blend(c, GREY, 0);
}

/*
 * @routine C1:332C EffectColoursOpen
 * WHAT IT DOES: Sets up the colours of a spell effect: the blending of the screen, the effect's palettes and the colours in
 * them.
 * HOW: Heroes 0 to 2 as casters have their five colours from colour 1, 6 or 11 on in the effect's palette, as the tiles are
 * unpacked for them. An original slip: for actor 3 it is colour 0, which stays black, and his sprites are drawn with the
 * second palette, which holds none of these. The second showing of an effect goes on with the blending of the first. The
 * colours of the look go to as many palettes as there are targets, so of a big enemy's only to the first; they are not seen
 * before their first turn, which is when the others begin to turn too.
 */
void EffectColoursOpen(EffectLook look, Effect *effect)
{
    EffectColours *c = &effect->colours;
    int caster = actor_number(effect->caster) & 3;

    c->look = &data.effect_looks[look];
    c->first = caster == 3 ? 0 : (u8)(caster * OWN_COLOURS + 1);
    c->sprite_palette = caster == 3 ? 1 : 0;
    if (c->look->blends && !effect->once_more)
        begin_blending(c);
    take_palettes(c, effect);

    c->targets_wait = 0;
    if (c->look->target_colours != NO_TARGET_COLOURS) {
        const u16le *colours = &data.object_colour_sets[c->look->target_colours * TARGET_COLOURS];

        for (int i = 1; i < c->palette_count && i <= effect->targets; i++)
            copy_colours(&c->palettes[i], 1, colours, TARGET_COLOURS);
        c->targets_wait = TARGETS_PAUSE;
    }
    c->own_wait = c->look->own_pause;
    c->blend_way = (EffectBlendWay)c->look->blend_way;
    c->blend_wait = c->look->blend_pause;
    c->flicker_step = 0;
    c->own_set = 0;
    copy_own_colours(c);
    show_palette(&c->palettes[0]);
}

/* Counts a wait down; true when it is over. One that is 0 from the start never ends: the original's would go on for 65536
   frames, longer than any effect. */
static bool wait_over(u8 *wait)
{
    if (*wait == 0)
        return false;
    (*wait)--;
    return *wait == 0;
}

/*
 * @routine C1:3711 EffectColoursStep
 * WHAT IT DOES: Moves the colours of a spell effect on by a frame.
 * HOW: Three waits run down side by side: for the effect's own colours, the blending and the targets' colours.
 */
void EffectColoursStep(EffectColours *colours)
{
    if (wait_over(&colours->own_wait)) {
        colours->own_wait = colours->look->own_pause;
        change_own_colours(colours);
    }
    if (wait_over(&colours->blend_wait)) {
        colours->blend_wait = colours->look->blend_pause;
        change_blending(colours);
    }
    if (wait_over(&colours->targets_wait)) {
        colours->targets_wait = TARGETS_PAUSE;
        turn_target_colours(colours);
    }
}

/*
 * @routine C1:345A EffectColoursClose
 * @routine C1:43D3 EffectPaletteRestore
 * WHAT IT DOES: Ends the colours of a spell effect: brings back what the palettes held, and the game's own blending unless
 * the effect is to be shown a second time.
 * HOW: An original slip: only the first four palettes are brought back. The last of a big enemy's four keeps the colours it
 * has got to until the game shows it anew.
 */
void EffectColoursClose(Effect *effect)
{
    enum { BROUGHT_BACK = 4 };
    EffectColours *c = &effect->colours;

    for (int i = 0; i < c->palette_count && i < BROUGHT_BACK; i++) {
        memcpy(c->palettes[i].now, c->palettes[i].kept, sizeof c->palettes[i].now);
        show_palette(&c->palettes[i]);
    }
    if (c->look->blends && !effect->once_more)
        end_blending(c);
}
