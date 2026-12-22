/* color_fade.c: an actor without a picture that turns a set of colours, or a single one, into another. */
#include "actor/color_sets.h"

#include "actor/actor.h"
#include "data/data.h"
#include "sprite/script_run.h"

enum { BLUE, GREEN, RED, PARTS };
enum { FADE_SPLITS, FADE_DIVIDES, FADE_STEPS = 5 };      /* boss.state */
enum { DIVIDED_A_FRAME = 4 };           /* colours whose steps are worked out in one frame */

/* A colour's parts have their five bits above 8 bits of fraction. */
typedef struct Fade {
    int steps;                          /* still to go */
    int colours;                        /* the list to reach */
    int set;
    int first, count;                   /* which colours of the set: all, or one */
    u16 now[SET_COLOURS][PARTS];
    s16 step[SET_COLOURS][PARTS];       /* at first the parts to reach, then what each step adds */
} Fade;
static KEEP Fade fades[ACTORS - HEROES];     /* for each actor that can be made */

static Fade *fade_of(const Actor *a)
{
    return &fades[actor_number(a) - HEROES];
}

/*
 * @routine C2:28C6 EffectColorsSplit
 * WHAT IT DOES: Splits a colour into blue, green and red.
 */
static void split(u16 parts[PARTS], u16 colour)
{
    parts[BLUE] = (colour & 0x7C00) >> 2;
    parts[GREEN] = (u16)((colour & 0x03E0) << 3);
    parts[RED] = (u16)((colour & 0x001F) << 8);
}

/*
 * @routine C2:2A27 EffectColorsJoin
 * WHAT IT DOES: Puts a split colour together again, without the fractions.
 */
static u16 join(const u16 parts[PARTS])
{
    enum { WHOLE = 0x1F00 };

    return (u16)((parts[BLUE] & WHOLE) << 2 | (parts[GREEN] & WHOLE) >> 3 | (parts[RED] & WHOLE) >> 8);
}

/*
 * @routine C2:27F2 EffectFadeSetSplit
 * @routine C2:285B EffectFadeColorSplit
 * WHAT IT DOES: First frame of a fade: splits the colours of now and those to reach.
 */
static void split_colours(Fade *fade)
{
    const u16 *now = EffectColourSet(fade->set) + fade->first;
    const u16le *goal = (const u16le *)data_at(SET_COLOUR_LISTS, data.color_lists[fade->colours]) + fade->first;

    for (int i = 0; i < fade->count; i++) {
        split(fade->now[i], now[i]);
        split((u16 *)fade->step[i], goal[i]);
    }
}

/*
 * @routine C2:28FA EffectFadeSetDivideFirst
 * @routine C2:2913 EffectFadeSetDivideSecond
 * @routine C2:2934 EffectFadeSetDivideThird
 * @routine C2:2955 EffectFadeSetDivideFourth
 * @routine C2:2976 EffectFadeColorDivide
 * @routine C2:2992 EffectFadeColorWait
 * @routine C2:2999 EffectFadeDivide
 * WHAT IT DOES: The four frames after the first: works out what each step adds, for four colours a frame. A single colour
 * is done in the first of them and waits for the other three, so that it keeps time with a whole set.
 */
static void work_steps_out(Fade *fade, int first)
{
    for (int i = first; i < first + DIVIDED_A_FRAME && i < fade->count; i++) {
        for (int part = 0; part < PARTS; part++) {
            s16 way = (s16)((u16)fade->step[i][part] - fade->now[i][part]);

            fade->step[i][part] = (s16)(way / fade->steps);
            walk_on_mark_low((u32)fade->step[i][part]);         /* a walking script can test what this leaves */
        }
    }
}

/*
 * @routine C2:29BD EffectFadeSetStep
 * @routine C2:29EA EffectFadeColorStep
 * @routine C2:2A17 EffectColorsAdd
 * WHAT IT DOES: One step nearer: adds, puts the colours together again and counts the step.
 */
static void step_nearer(Fade *fade)
{
    u16 *shown = EffectColourSet(fade->set) + fade->first;

    for (int i = 0; i < fade->count; i++) {
        for (int part = 0; part < PARTS; part++)
            fade->now[i][part] = (u16)(fade->now[i][part] + fade->step[i][part]);
        shown[i] = join(fade->now[i]);
    }
    fade->steps--;
}

/* The colours to reach, as they are. */
static void reach(const Fade *fade)
{
    u16 *shown = EffectColourSet(fade->set) + fade->first;
    const u16le *goal = (const u16le *)data_at(SET_COLOUR_LISTS, data.color_lists[fade->colours]) + fade->first;

    for (int i = 0; i < fade->count; i++)
        shown[i] = goal[i];
}

/*
 * @routine C2:274C EffectFadeUpdate
 * WHAT IT DOES: State routine of a fade: carries it on by one frame. True when it is over: in the frame after the last
 * step, which puts the exact colours in.
 */
static bool EffectFadeUpdate(Actor *a)
{
    Fade *fade = fade_of(a);

    if (fade->steps == 0) {
        reach(fade);
        return true;
    }
    if (a->boss.state == FADE_STEPS) {
        step_nearer(fade);
        return false;
    }
    if (a->boss.state == FADE_SPLITS)
        split_colours(fade);
    else
        work_steps_out(fade, (a->boss.state - FADE_DIVIDES) * DIVIDED_A_FRAME);
    a->boss.state++;
    return false;
}

static Actor *start_fade(int steps, int colours, int set, int first, int count)
{
    Actor *a = ActorMake(EffectFadeUpdate, LOOK_HELPER | LOOK_EVERY_FRAME);

    if (a == NULL)
        return NULL;
    *fade_of(a) = (Fade){ .steps = steps, .colours = colours, .set = set, .first = first, .count = count };
    return a;
}

/*
 * @routine C2:272D EffectFadeStart
 * WHAT IT DOES: Starts a fade of a set of colours, or of one colour, to others. With 0 steps they are there at its first turn.
 */
Actor *EffectFadeStart(int steps, int colours, int set)
{
    return start_fade(steps, colours, set, 0, SET_COLOURS);
}

void EffectFadeColourStart(int steps, int colours, int set, int colour)
{
    start_fade(steps, colours, set, colour, 1);
}
