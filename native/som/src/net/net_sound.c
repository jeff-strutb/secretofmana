/* net_sound.c: see net_sound.h. */
#include "net/net_sound.h"

#include <string.h>

#include "audio/sound.h"
#include "net/steps.h"

enum { KEPT = 64, MOST = 24 };          /* steps, and sounds in one */
enum { HEARD = 64, NEAR = 10 };         /* effects that were heard last; one so many steps from another is the same */
enum { NONE = -1 };

static struct StepSounds {
    s32 step;
    int count;
    SoundBytes sounds[MOST];
} steps[KEPT];
static struct Heard { s32 step; u8 effect; bool claimed; } heard[HEARD];
static int next_heard;
static bool on;
static struct StepSounds *running;
static s32 music_told;                  /* the first step whose music was not told */

void net_sound_begin(s32 first)
{
    on = true;
    running = NULL;
    music_told = first;
    for (int i = 0; i < KEPT; i++)
        steps[i].step = NONE;
    for (int i = 0; i < HEARD; i++)
        heard[i].step = NONE;
}

void net_sound_end(void) { on = false; }

void net_sound_step(s32 step)
{
    running = &steps[step % KEPT];
    running->step = step;
    running->count = 0;
}

bool net_sound_take(SoundBytes sound)
{
    if (!on || running == NULL)
        return false;
    if (running->count < MOST)
        running->sounds[running->count++] = sound;
    return true;
}

/* It has been heard already: each that was heard counts for one. */
static bool was_heard(s32 step, u8 effect)
{
    struct Heard *nearest = NULL;

    for (int i = 0; i < HEARD; i++) {
        const s32 away = heard[i].step > step ? heard[i].step - step : step - heard[i].step;

        if (heard[i].step == NONE || heard[i].effect != effect || heard[i].claimed || away > NEAR)
            continue;
        if (nearest == NULL || away < (nearest->step > step ? nearest->step - step : step - nearest->step))
            nearest = &heard[i];
    }
    if (nearest != NULL)
        nearest->claimed = true;
    return nearest != NULL;
}

static const struct StepSounds *sounds_of(s32 step)
{
    return step >= 0 && steps[step % KEPT].step == step ? &steps[step % KEPT] : NULL;
}

static void tell_effects(s32 step)
{
    const struct StepSounds *s = sounds_of(step);

    for (int i = 0; s != NULL && i < s->count; i++) {
        if (!sound_is_effect(s->sounds[i].order) || was_heard(step, s->sounds[i].first))
            continue;
        heard[next_heard] = (struct Heard){ step, s->sounds[i].first, true };
        next_heard = (next_heard + 1) % HEARD;
        sound_tell(s->sounds[i]);
    }
}

void net_sound_tell(s32 present, s32 certain)
{
    running = NULL;
    for (int i = 0; i < HEARD; i++)
        heard[i].claimed = false;
    for (s32 step = present - STEPS_AHEAD_MOST - 2; step < present; step++)
        tell_effects(step);
    if (music_told < certain - KEPT)
        music_told = certain - KEPT;
    for (; music_told < certain; music_told++) {
        const struct StepSounds *s = sounds_of(music_told);

        for (int i = 0; s != NULL && i < s->count; i++)
            if (!sound_is_effect(s->sounds[i].order))
                sound_tell(s->sounds[i]);
    }
}
