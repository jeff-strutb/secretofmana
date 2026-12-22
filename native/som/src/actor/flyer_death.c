/* flyer_death.c: the end of the flying boss, and the numbers its turning picture is drawn with. */
#include "actor/flyer_parts.h"

#include "actor/actor_colours.h"
#include "actor/actor_defeat.h"
#include "actor/actor_math.h"
#include "actor/actor_tiles.h"
#include "actor/color_sets.h"
#include "actor/enemy_script.h"
#include "audio/orders.h"
#include "menu/actor_death.h"
#include "sprite/script_run.h"

enum { ENDLESS = 0x1000 };                  /* a size from which on nothing is left to see of that axis */
enum { TILES_OF_BLASTS = 39 };              /* data.actor_tile_loads */

/* A sine or cosine, in 256ths, times a size, in whole numbers. */
static s16 scaled(int factor, s16 size)
{
    return (s16)((factor * size) >> 8);
}

/*
 * @routine C2:979F FlyerPictureTurn
 * WHAT IT DOES: Works out how the turning layer shows the boss, from one size and one angle.
 */
void FlyerPictureTurn(Actor *a)
{
    const FlyerOwn *own = flyer_own(a);
    int sine = ActorSine(own->angle), cosine = ActorCosine(own->angle);

    g.turn.a = scaled(cosine, own->size);
    g.turn.b = scaled(sine, own->size);
    g.turn.c = scaled(-sine, own->size);
    g.turn.d = g.turn.a;
    walk_on_mark_word((u32)(-sine * own->size));        /* can be the last before a script's test */
}

/*
 * @routine C2:97FD FlyerPictureStretch
 * WHAT IT DOES: The same with a size of its own for each axis.
 */
static void picture_stretch(Actor *a)
{
    const FlyerOwn *own = flyer_own(a);
    int sine = ActorSine(own->angle), cosine = ActorCosine(own->angle);

    g.turn.a = scaled(cosine, own->size);
    g.turn.b = scaled(sine, own->size);
    g.turn.c = scaled(-sine, own->size_down);
    g.turn.d = scaled(cosine, own->size_down);
    walk_on_mark_word((u32)(cosine * own->size_down));  /* can be the last before a script's test */
}

/* The first half of its vanishing: it slowly gets broader, and ever faster flatter until it is a line. */
static void flatten(FlyerOwn *own)
{
    own->width_speed = 1;
    own->size = own->size > own->width_speed ? (s16)(own->size - own->width_speed) : 0;
    own->height_speed += 3;
    own->size_down += own->height_speed;
    if (own->size_down >= ENDLESS) {
        own->width_grows = true;
        own->from_front = true;             /* the original keeps both in one place */
        own->width_speed = 0;
        own->size_down = INT16_MIN;
    }
}

/* The second half: the line gets shorter, ever faster; true when nothing is left. */
static bool shorten(FlyerOwn *own)
{
    own->width_speed += 3;
    own->size += own->width_speed;
    if (own->size < ENDLESS)
        return false;
    own->size = INT16_MIN;
    return true;
}

/*
 * @routine C2:95BD FlyerShrinkAway
 * WHAT IT DOES: The beaten boss's picture spins faster and faster, is drawn out to a line and vanishes. At its end the
 * closing event starts.
 */
bool FlyerShrinkAway(Actor *a)
{
    enum { TOP_SPIN = 32 };
    FlyerOwn *own = flyer_own(a);
    bool gone = false;

    own->spin = own->spin + 3 < TOP_SPIN ? (u16)(own->spin + 3) : TOP_SPIN;
    own->angle += own->spin;
    if (!own->width_grows)
        flatten(own);
    else
        gone = shorten(own);
    if (gone)
        EnemyStartEvent(a->boss.end_event);
    picture_stretch(a);
    return gone;
}

/*
 * @routine C2:96BD FlyerDeathStart
 * WHAT IT DOES: Prepares the boss's end: its colours, the tiles of the blasts and the colours of the picture.
 */
static void death_start(Actor *a)
{
    a->effect = EFFECT_GATHERS;
    a->boss.frames = 0;
    for (int i = 0; i < 4 && a->boss.palettes[i] != 0; i++)
        EffectColorsSet(0x87, a->boss.palettes[i]);
    ActorTilesLoad(TILES_OF_BLASTS);
    ActorAskForMessage(0x8B, 0);
}

/*
 * @routine C2:96A5 FlyerDeathWait
 * WHAT IT DOES: Waits until nothing is shown over the boss any more, then starts its end; the music fades out.
 */
void FlyerDeathWait(Actor *a)
{
    if (a->effect != EFFECT_NONE)
        return;
    a->boss.state = FLYER_DEATH_BLASTS;
    death_start(a);
    SoundFadeMusic(15, 0);
}

/* What it vanishes from: the size of the fight, both ways, not turned yet. */
static void begin_vanishing(FlyerOwn *own)
{
    own->size = 0x80;
    own->size_down = 0x80;
    own->angle = 0;
    own->width_grows = false;
    own->from_front = false;                /* the original keeps both in one place */
    own->width_speed = 0;
    own->height_speed = 0;
    own->spin = 0;
}

/*
 * @routine C2:96F8 FlyerDeathBlasts
 * WHAT IT DOES: Blasts all over the boss while its colours run, a new one every fourth frame; at the 24th frame the fight is
 * settled. Then its vanishing starts and its colours fade.
 */
void FlyerDeathBlasts(Actor *a)
{
    if (a->boss.frames == 24)
        StatusEnemyBeaten(a);
    if (a->boss.frames < 52) {
        if (a->boss.frames % 4 == 0)
            EnemyDefeatMakeFlash(a);
        ActorTurnRowColours(a);
        return;
    }
    a->boss.shadow_size = 0;
    a->boss.state = FLYER_SHRINKS_AWAY;
    a->boss.frames = 0;
    begin_vanishing(flyer_own(a));
    for (int set = 4; set < 8; set++)
        EffectFadeStart(0x1E0, 0x86, set);
    ActorAskForMessage(0x8A, 0);
}
