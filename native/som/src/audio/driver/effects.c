/*
 * effects.c: starting the game's effects and the driver's own three sounds.
 *
 * An effect takes one voice, or two side by side, from the top down where no other effect has them. Voice.effect says
 * which one a voice plays, so that one asked for again finds its own.
 */
#include "audio/driver/driver.h"

enum {
    LAST_VOICE = SOUND_VOICES - 1,
    EFFECT_INSTRUMENT = 4,              /* what an effect starts with */
    EFFECT_VOLUME = 100,
    FIRST_EVENT = 2,                    /* ticks to it: the voice has to be let go before */
    AGAIN_BITS = 0x0F, FROM_MIDDLE = 0x80,
    NO_VOICE = -1
};

/* An order for an effect. */
typedef struct EffectStart {
    int effect;
    bool again;                         /* it starts anew if it plays already */
    u8 pan_time, sides;                 /* as the order has them */
} EffectStart;

/* Takes a voice for an effect: whatever was on it ends. */
static void take_voice(int v)
{
    Voice *voice = &driver.voices[v];
    Track *t = &driver.effects[v];

    voice->key_off = true;
    voice->key_on = false;
    voice->volume_changed = voice->pitch_changed = false;
    voice->echo = voice->noise = voice->pitch_mod = false;
    t->echo = t->noise = t->pitch_mod = t->tied = false;
    t->playing = true;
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

static void begin_track(const EffectStart *start, int v, u16 link)
{
    Track *t = &driver.effects[v];

    ResetTrack(t, data_at(SET_EFFECTS, link));
    t->wait = FIRST_EVENT;
    fade_set_whole(&t->volume, EFFECT_VOLUME);
    PrepareEffectPan(t, start->pan_time, start->sides);
    SetInstrument(t, EFFECT_INSTRUMENT);
}

/*
 * @routine SPC:0FCE FindPlayingEffect
 * WHAT IT DOES: The uppermost voice an effect plays on; NO_VOICE when it does not.
 */
static int FindPlayingEffect(int effect)
{
    for (int v = LAST_VOICE; v >= 0; v--)
        if (driver.voices[v].effect == effect)
            return v;
    return NO_VOICE;
}

/*
 * @routine SPC:0F11 PlayOnOneVoice
 * WHAT IT DOES: Plays an effect that needs one voice: the one it plays on already, else the uppermost that no effect has. If
 * all are taken it is not heard.
 */
static void PlayOnOneVoice(const EffectStart *start, u16 link)
{
    int v = FindPlayingEffect(start->effect);

    if (v != NO_VOICE && !start->again)
        return;
    if (v == NO_VOICE)
        for (v = LAST_VOICE; v >= 0 && driver.effects[v].playing; v--)
            ;
    if (v == NO_VOICE)
        return;
    take_voice(v);
    driver.voices[v].effect = start->effect;
    begin_track(start, v, link);
}

/* The lower voice of the uppermost free pair, or NO_VOICE. */
static int free_pair(void)
{
    int v = LAST_VOICE - 1;

    while (v >= 0 && (driver.effects[v].playing || driver.effects[v + 1].playing))
        v--;
    return v;
}

/*
 * Plays an effect of two sequences on a pair of voices: the pair that ends at the voice it is found on, else the uppermost
 * free one.
 *
 * An original mistake: one found on voice 7, where a pair usually lies, starts again without its voices being let go or
 * taken. So a voice of the pair whose sequence had ended stays silent, and still counts as playing the effect.
 */
static void play_on_two_voices(const EffectStart *start, const SoundEffect *links)
{
    int v = FindPlayingEffect(start->effect);

    if (v != NO_VOICE && !start->again)
        return;
    if (v == LAST_VOICE) {
        v = LAST_VOICE - 1;
    } else {
        if (v == NO_VOICE)
            v = free_pair();
        else if (v != 0)
            v--;
        if (v == NO_VOICE)
            return;
        take_voice(v);
        take_voice(v + 1);
    }
    driver.voices[v].effect = driver.voices[v + 1].effect = start->effect;
    begin_track(start, v + 1, links->upper);
    begin_track(start, v, links->lower);
}

/*
 * @routine SPC:0E10 PlayEffect
 * WHAT IT DOES: Order 2: plays one of the game's effects. One without a sequence is none.
 */
void PlayEffect(u8 effect, u8 time_and_again, u8 sides)
{
    const SoundEffect *links = &data.sound_effects[effect];
    EffectStart start = { effect, (time_and_again & AGAIN_BITS) != 0, time_and_again & 0xF0, sides };

    if (links->lower != NO_LINK && links->upper != NO_LINK)
        play_on_two_voices(&start, links);
    else if (links->lower != NO_LINK)
        PlayOnOneVoice(&start, links->lower);
    else if (links->upper != NO_LINK)
        PlayOnOneVoice(&start, links->upper);
}

/*
 * @routine SPC:0EF6 PlaySystemSound
 * WHAT IT DOES: Plays one of the driver's own sounds, always anew and from the middle; they take each other's voice.
 */
void PlaySystemSound(u8 number)
{
    EffectStart start = { SYSTEM_SOUND, true, 0, FROM_MIDDLE };

    PlayOnOneVoice(&start, data.system_sounds[number]);
}
