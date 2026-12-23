/* Spell effects: a whole effect from its start to its end. */
#include "sprite/effects.h"

#include <string.h>

#include "engine/objects.h"
#include "engine/views.h"
#include "engine/spells.h"
#include "plus/plus.h"
#include "sprite/effect_colours.h"
#include "sprite/transfer_queue.h"

enum { EFFECT_KINDS = 7 };

/*
 * @routine C1:397D EffectDirection
 * WHAT IT DOES: Gives an effect the direction its caster looks in.
 */
static u8 direction_of(const Actor *actor)
{
    enum { UPWARD = 0xC0, DOWNWARD = 0x40, RIGHTWARD = 0x00, LEFTWARD = 0x80 };

    switch (actor->facing) {
    case FACING_UP:
        return UPWARD;
    case FACING_DOWN:
        return DOWNWARD;
    case FACING_RIGHT:
        return RIGHTWARD;
    default:
        return LEFTWARD;
    }
}

enum { EFFECT_BURSTS = 1, EFFECT_GATE = 2, EFFECT_WHEEL = 4 };

/* The same in a "New Game +", for the spells that are others there; -2 for the rest. */
static int effect_of_changed_spell(u8 spell)
{
    switch (spell) {
    case SPELL_GATE_OF_ENEMIES:
        return EFFECT_GATE;
    case 0x04:
        return plus(PLUS_DUST_FLARE_REPLACES_FIRE_BOUQUET) ? EFFECT_WHEEL : -2;
    case 0x0D:
        return plus(PLUS_HELLFIRE_REPLACES_EXPLODER) ? EFFECT_GATE : plus(PLUS_BLACK_HEX_REPLACES_EVIL_GATE) ? -1 : -2;
    case 0x10:
        return plus(PLUS_DUST_FLARE_REPLACES_FIRE_BOUQUET) ? -1 : -2;
    case 0x24:
        return plus(PLUS_SHADOW_SABER_REPLACES_EVIL_GATE) ? -1 : -2;
    case SPELL_TAKES_MAGIC_OFF:
        return plus(PLUS_BLACK_HEX_REPLACES_EVIL_GATE) ? EFFECT_GATE : -2;
    default:
        return -2;
    }
}

/* Which effect a spell has, 0 to 6; -1 for none. */
static int effect_of_spell(u8 spell)
{
    static const u8 spells[EFFECT_KINDS] = { 0x0C, 0x0D, 0x24, 0x25, 0x10, 0x1F, 0x28 };
    int changed = plus_game() ? effect_of_changed_spell(spell) : -2;

    if (changed != -2)
        return changed;
    for (int i = 0; i < EFFECT_KINDS; i++) {
        if (spells[i] == spell)
            return i;
    }
    return -1;
}

/* Up to three targets are taken over, to the first that is missing; whoever casts has one at least. The other parts name
   the boy. */
static void find_targets(Effect *effect)
{
    for (int i = 0; i < EFFECT_PARTS; i++)
        effect->parts[i].target = &g.actors[BOY];
    for (int i = 0; i < EFFECT_PARTS && effect->caster->spell_targets[i] != 0; i++) {
        effect->parts[i].target = &g.actors[effect->caster->spell_targets[i] - 1];
        effect->targets++;
    }
}

/*
 * @routine C1:39CD EffectOpen
 * WHAT IT DOES: Gets everything ready for a spell effect; false if the spell has none.
 * HOW: The effect starts 20 dots in front of the caster.
 */
static bool effect_open(Effect *effect, Actor *caster)
{
    enum { IN_FRONT = 20 };
    int number = effect_of_spell(caster->spell);

    if (number < 0)
        return false;
    ViewsLead(caster);
    memset(effect, 0, sizeof *effect);
    effect->number = (u8)number;
    effect->caster = caster;
    effect->heading = direction_of(caster);
    find_targets(effect);
    effect->x = caster->screen_x;
    effect->y = caster->screen_y;
    switch (caster->facing) {
    case FACING_UP:
        effect->y -= IN_FRONT;
        break;
    case FACING_DOWN:
        effect->y += IN_FRONT;
        break;
    case FACING_RIGHT:
        effect->x += IN_FRONT;
        break;
    default:
        effect->x -= IN_FRONT;
        break;
    }
    EffectBlankTake();
    return true;
}

/* Starts a showing: the kind's own routine makes the parts. */
static void begin_showing(Effect *effect)
{
    static void (*const openings[EFFECT_KINDS])(Effect *effect) = {
        EffectChaserOpen, EffectStarOpen, EffectKind2Open, EffectGatherOpen, EffectWheelOpen, EffectStarOpen, EffectKind6Open
    };

    for (int i = 0; i < EFFECT_PARTS; i++)
        memset(&effect->parts[i].own, 0, sizeof effect->parts[i].own);
    openings[effect->number](effect);
}

/* Moves every part and the colours on by a frame; whether a part has more to show. */
static bool step_parts(Effect *effect)
{
    bool more = false;

    for (int i = 0; i < EFFECT_PARTS; i++) {
        EffectPart *part = &effect->parts[i];

        if (part->step != NULL && part->step(part))
            more = true;
    }
    EffectColoursStep(&effect->colours);
    return more;
}

/*
 * @routine C1:3AC5 EffectClose
 * WHAT IT DOES: Ends a showing of a spell effect, and the effect with it unless it is to be shown once more, which it
 * tells.
 */
static bool end_showing(Effect *effect)
{
    for (int i = 0; i < EFFECT_PARTS; i++) {
        EffectPart *part = &effect->parts[i];

        if (part->end != NULL)
            part->end(part);
        part->step = NULL;
        part->end = NULL;
    }
    EffectColoursClose(effect);
    if (effect->once_more)
        return true;
    EffectBlankGive();
    return false;
}

/*
 * @routine C1:3B3C EffectRun
 * WHAT IT DOES: Shows a whole spell effect, from the opening to the end; the game stands still meanwhile.
 * HOW: The kind's own opening makes the parts. Each frame they are moved on. It ends when all are over, or after as many
 * frames as the opening asked for. One that asks for it is shown once more.
 */
Progress EffectRun(Actor *caster)
{
    enum { BEGIN, SHOWS };
    static KEEP Step step;
    static KEEP Effect effect;
    KEPT_LINK(effect.caster);
    KEPT_LINK(effect.colours.look);
    KEPT_LINKS(effect.parts, target);
    KEPT_LINKS(effect.parts, step);
    KEPT_LINKS(effect.parts, end);
    KEPT_VIEWS(effect.parts, own);
    static KEEP int frames;
    static KEEP bool more;

    switch (step_at(&step)) {
    case BEGIN:
        if (!effect_open(&effect, caster))
            return step_end(&step);
        begin_showing(&effect);
        frames = 0;
        step_to(&step, SHOWS);
        break;
    case SHOWS:
        frames++;
        if (!more || frames == effect.frames_most) {
            if (!end_showing(&effect))
                return step_end(&step);
            begin_showing(&effect);
            frames = 0;
        }
        break;
    }
    more = step_parts(&effect);
    return WAITING;
}
