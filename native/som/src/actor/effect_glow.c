/* effect_glow.c: two actors that only change colours of the scenery: a glow and a run of colours. */
#include "actor/actor_colours.h"

#include "actor/actor.h"
#include "actor/boss_scripts.h"
#include "actor/color_sets.h"

typedef struct __attribute__((may_alias)) GlowOwn {
    int step;                           /* which of the glow's lists comes next */
} GlowOwn;
_Static_assert(sizeof(GlowOwn) <= sizeof(((Boss *)0)->own), "the view must fit into Boss.own");
static inline GlowOwn *glow_own(Actor *a) { return (GlowOwn *)&a->boss.own; }

/* Both stand at a fixed place, in the first line of the drawing order. */
static void set_up(Actor *a, s16 x, s16 y, int animation)
{
    set_whole(&a->boss.place_x, x);
    set_whole(&a->boss.place_y, y);
    a->boss.state = 1;
    boss_show(a, true);
    ActorSetAnimation(a, animation);
    a->screen_y = 0;
}

/*
 * @routine C2:8A91 EffectGlowUpdate
 * @routine C2:8A9D EffectGlowStart
 * @routine C2:8AC6 EffectGlowCycle
 * WHAT IT DOES: The glow: every second frame the next of six lists of colours, round and round, for set 14.
 */
bool EffectGlowUpdate(Actor *a)
{
    enum { STEPS = 6, GLOW_SET = 14 };
    GlowOwn *own = glow_own(a);

    if (a->boss.state == 0) {
        set_up(a, 192, 192, 0x173);
        own->step = 0;
        a->boss.flags = ACTOR_BEHIND;
    }
    if (a->boss.frames < 2)
        return false;
    EffectColorsSet(data.glow_palettes[own->step], GLOW_SET);
    a->boss.frames = 0;
    own->step = (own->step + 1) % STEPS;
    return false;
}

/*
 * @routine C2:986D EffectColourRunUpdate
 * @routine C2:9879 EffectColourRunStart
 * @routine C2:989C EffectColourRunGo
 * @routine C2:98A1 EffectColourRunTurn
 * WHAT IT DOES: Two rows of colours that run beside the flying boss: the last four of sets 13 and 14 go round, a place a
 * frame.
 */
bool EffectColourRunUpdate(Actor *a)
{
    if (a->boss.state == 0)
        set_up(a, 0x128, 0x190, 0x172);
    EffectColoursTurn(13, 12, 15);
    EffectColoursTurn(14, 12, 15);
    return false;
}
