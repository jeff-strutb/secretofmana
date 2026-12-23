/*
 * effects.c: starting the game's effects and the driver's own three sounds.
 *
 * An effect that is not playing takes the lowest free slot; one asked for again finds its own.
 */
#include "audio/driver/driver.h"

enum {
    EFFECT_INSTRUMENT = 4,              /* what an effect starts with */
    EFFECT_VOLUME = 100,
    FIRST_EVENT = 2,                    /* ticks to it: the voice has to be let go before */
    AGAIN_BITS = 0x0F, FROM_MIDDLE = 0x80,
    NO_SLOT = -1
};

/* An order for an effect. */
typedef struct EffectStart {
    int effect;
    bool again;                         /* it starts anew if it plays already */
    u8 pan_time, sides;                 /* as the order has them */
} EffectStart;

/* Lets go what a track of an effect has on its voice, and makes both ready for a new sequence. */
static void take_voice(Track *t)
{
    Voice *voice = &driver.voices[t->voice];

    voice->key_off = true;
    voice->key_on = false;
    voice->volume_changed = voice->pitch_changed = false;
    voice->echo = voice->noise = voice->pitch_mod = false;
    t->echo = t->noise = t->pitch_mod = t->tied = false;
    t->playing = false;
}

/*
 * @routine SPC:0F91 PrepareEffectPan
 * WHAT IT DOES: The pan an effect starts at, and its way to the one it goes to, in sixteenths; 0 stands for the middle.
 */
static void PrepareEffectPan(Track *t, u8 time, u8 sides)
{
    u8 from = sides & 0xF0, to = (u8)(sides << 4);

    if (from == 0)
        from = MIDDLE;
    if (to == 0)
        to = MIDDLE;
    fade_set_whole(&t->pan, from);
    t->pan.left = time;
    if (time != 0)
        t->pan.step = fade_step(from, to, time);
}

static void begin_track(const EffectStart *start, Track *t, u16 link)
{
    t->playing = true;
    ResetTrack(t, data_at(SET_EFFECTS, link));
    t->wait = FIRST_EVENT;
    fade_set_whole(&t->volume, EFFECT_VOLUME);
    PrepareEffectPan(t, start->pan_time, start->sides);
    SetInstrument(t, EFFECT_INSTRUMENT);
}

static bool slot_taken(int slot)
{
    const Track *t = &driver.effects[slot * SLOT_TRACKS];

    return t[0].playing || t[0].held || t[1].playing || t[1].held;
}

/*
 * @routine SPC:0FCE FindPlayingEffect
 * WHAT IT DOES: The slot an effect plays in; NO_SLOT when it does not.
 */
static int FindPlayingEffect(int effect)
{
    for (int slot = 0; slot < driver.slots; slot++)
        if (driver.slot_effects[slot] == effect && slot_taken(slot))
            return slot;
    return NO_SLOT;
}

/* The lowest slot that is free. There is one: an effect is only given one when it has none. */
static int free_slot(void)
{
    int slot = 0;

    while (slot < driver.slots && slot_taken(slot))
        slot++;
    if (slot == driver.slots)
        driver.slots++;
    return slot;
}

static void begin_half(const EffectStart *start, Track *t, u16 link, bool let_go)
{
    if (let_go || !t->playing)
        take_voice(t);
    if (link != NO_LINK)
        begin_track(start, t, link);
}

/*
 * @routine SPC:0F11 PlayOnOneVoice
 * WHAT IT DOES: Plays an effect of one sequence or two, in the slot it plays in already or in a free one. One that plays goes on, unless it is
 * to start again.
 * HOW: One of two sequences starts again without its voices being let go before, as in the original wherever it lay on the uppermost pair. There
 * a voice whose sequence had ended stayed silent then; here it plays again too.
 */
static void play_in_slot(const EffectStart *start, u16 lower, u16 upper)
{
    int slot = FindPlayingEffect(start->effect);
    bool pair = lower != NO_LINK && upper != NO_LINK;

    if (slot != NO_SLOT && !start->again)
        return;
    if (slot == NO_SLOT)
        slot = free_slot();
    driver.slot_effects[slot] = start->effect;
    begin_half(start, &driver.effects[slot * SLOT_TRACKS], lower, !pair);
    begin_half(start, &driver.effects[slot * SLOT_TRACKS + 1], upper, !pair);
}

/*
 * @routine SPC:0E10 PlayEffect
 * WHAT IT DOES: Order 2: plays one of the game's effects. One without a sequence is none.
 */
void PlayEffect(u8 effect, u8 time_and_again, u8 sides)
{
    const SoundEffect *links = &data.sound_effects[effect];
    EffectStart start = { effect, (time_and_again & AGAIN_BITS) != 0, time_and_again & 0xF0, sides };

    if (links->lower != NO_LINK || links->upper != NO_LINK)
        play_in_slot(&start, links->lower, links->upper);
}

/*
 * @routine SPC:0EF6 PlaySystemSound
 * WHAT IT DOES: Plays one of the driver's own sounds, always anew and from the middle; they cut each other off.
 */
void PlaySystemSound(u8 number)
{
    EffectStart start = { SYSTEM_SOUND, true, 0, FROM_MIDDLE };

    play_in_slot(&start, data.system_sounds[number], NO_LINK);
}
