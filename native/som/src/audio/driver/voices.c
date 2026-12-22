/* voices.c: what a voice sounds like: its instrument, and volume, pan and pitch as everything that moves them has them. */
#include "audio/driver/driver.h"

enum {
    TABLE_OCTAVE = 4,                   /* the one data.note_pitches stands for */
    VIBRATO_MOST = 15,                  /* a full vibrato is 15/256 of the pitch */
    EFFECT_VOLUME_SCALE = 0x90          /* effects play at 9/16 of their volume */
};

/* A fraction of a value: `by` 256ths of it. */
static int scale(int value, int by) { return value * by >> 8; }

/*
 * @routine SPC:04ED WorkOutPitch
 * WHAT IT DOES: The pitch of a note as the track's instrument is tuned.
 * HOW: The semitone's pitch times the instrument's fraction, or times one more than that where it is below a half; twice or
 * half of it for each octave from the table's. Of the product with the fraction's upper byte only the upper half is multiplied
 * by the lower one, and the detune changes only the upper, where it wraps. The engine takes the lowest fourteen bits.
 */
u16 WorkOutPitch(const Track *t, u8 note)
{
    int octave = note / OCTAVE_NOTES;
    u16 semitone = data.note_pitches[note % OCTAVE_NOTES];
    u8 upper = (u8)((t->tuning >> 8) + t->detune), lower = (u8)t->tuning;
    u16 pitch = (u16)scale(semitone, upper);

    pitch = (u16)(pitch + scale(pitch >> 8, lower));
    if (upper < 0x80)
        pitch = (u16)(pitch + semitone);
    for (; octave > TABLE_OCTAVE; octave--)
        pitch = (u16)(pitch * 2);
    for (; octave < TABLE_OCTAVE; octave++)
        pitch /= 2;
    return pitch;
}

/*
 * @routine SPC:08A0 WriteEnvelope
 * WHAT IT DOES: Gives a track's envelope to its voice, unless an effect has that.
 */
void WriteEnvelope(const Track *t)
{
    SoundEnvelope e = t->envelope;

    if (!track_heard(t))
        return;
    driver.voices[t->voice].envelope = e;
    nshvc_voice_adsr(t->voice, e.attack, e.decay, e.sustain_level, e.sustain_rate);
}

/*
 * @routine SPC:0883 WriteInstrument
 * WHAT IT DOES: Gives a track's instrument to its voice. The note is struck with the next step; one that still sounds goes on
 * into the new sample where its own loops.
 */
void WriteInstrument(const Track *t)
{
    driver.voices[t->voice].instrument = t->instrument;
    nshvc_voice_sample(t->voice, instrument_samples[t->instrument]);
    WriteEnvelope(t);
}

/* ---- at a track's own ticks ---- */

static void step_slide(Track *t)
{
    if (t->slide_step == 0)
        return;
    t->pitch = (u16)(t->pitch + t->slide_step);
    if (--t->slide_ticks == 0)
        t->slide_step = 0;
    driver.voices[t->voice].pitch_changed = true;
}

/* The pan loop stops at either end and turns round when its time is up. */
static void step_pan_loop(Track *t)
{
    PanLoop *l = &t->pan_loop;
    int before = l->level >> 8, level = l->level + l->step;

    if (!l->on)
        return;
    if (level > INT16_MAX)
        level = 0x7F00 | (level & 0xFF);
    else if (level < INT16_MIN)
        level = INT16_MIN + (level & 0xFF);
    l->level = (s16)level;
    if (l->level >> 8 != before)
        driver.voices[t->voice].volume_changed = true;
    if (--l->timer == 0) {
        l->step = (s16)-l->step;
        l->timer = l->rate;
    }
}

/*
 * @routine SPC:09DF StepTrackFades
 * WHAT IT DOES: One tick of what moves in a track by itself: its fades, the slide and the pan loop.
 */
void StepTrackFades(Track *t)
{
    Voice *voice = &driver.voices[t->voice];

    if (fade_tick(&t->volume))
        voice->volume_changed = true;
    if (fade_tick(&t->pan))
        voice->volume_changed = true;
    step_slide(t);
    step_pan_loop(t);
}

/* ---- at every step ---- */

static u8 at_least_1(int size) { return (u8)(size != 0 ? size : 1); }

/* How far the next way out goes: twice the depth and one; the first three of one that grows a quarter, a half and three
   quarters of that. */
static u8 way_out(Lfo *l)
{
    int far = l->depth * 2 + 1;

    switch (l->growing) {
    case 3: far = far >> 2; break;
    case 2: far = far >> 1; break;
    case 1: far = (far >> 1) + (far >> 2); break;
    }
    if (l->growing != 0)
        l->growing--;
    return at_least_1(far);
}

/*
 * @routine SPC:0C5E TurnLfo
 * WHAT IT DOES: The next place of a vibrato or tremolo: from the note out to its side, and from there back; one to both sides
 * goes from above to as far below, and from below out above.
 */
static void TurnLfo(Lfo *l)
{
    if (l->shape == SWING_BOTH) {
        if (!l->swing.below)
            l->swing.below = true;
        else
            l->swing = (Swing){ .below = false, .size = way_out(l) };
    } else {
        l->swing.below = l->shape == SWING_BELOW;
        l->swing.size = l->swing.size != 0 ? 0 : way_out(l);
    }
}

/* One step; true when it turned. */
static bool step_lfo(Lfo *l)
{
    if (!l->on || l->delay_left != 0 || --l->timer != 0)
        return false;
    TurnLfo(l);
    l->timer = l->rate;
    return true;
}

/* What a vibrato adds to the pitch where it stands. */
static s16 swing_in_pitch(const Track *t)
{
    int most = t->pitch * VIBRATO_MOST >> 8;
    int part = most * (t->vibrato.swing.size * 2) >> 8;

    return (s16)(t->vibrato.swing.below ? -part : part);
}

/* How far right a voice stands, 0 to 255, its pan loop added. */
static int work_out_pan(const Track *t)
{
    int pan = fade_whole(&t->pan) + (t->pan_loop.level >> 8);

    return pan < 0 ? 0 : pan > 0xFF ? 0xFF : pan;
}

/* How loud a voice is: its volume with the tremolo, and the volumes over it. */
static int work_out_volume(const Track *t)
{
    int volume = fade_whole(&t->volume), far = t->tremolo_level.size * 2;

    if (far != 0) {
        if (t->tremolo_level.below)
            volume = scale(volume, 0x100 - far);
        else
            volume += scale(volume, far);
        if (volume > 0xFF)
            volume = 0xFF;
    }
    if (t->effect)
        return scale(volume, EFFECT_VOLUME_SCALE);
    volume = scale(volume, fade_whole(&driver.music_volume));
    if (t->instrument != driver.full_volume_instrument)
        volume = scale(volume, driver.song_volume);
    return volume;
}

/* Left and right share the volume as the pan says; the engine takes half of each. */
static void write_volume(const Track *t)
{
    int right = driver.mono ? 0xFF - MIDDLE : work_out_pan(t);
    int volume = driver.voices[t->voice].muted ? 0 : work_out_volume(t);
    s8 left_volume = (s8)(scale(volume, 0xFF - right) >> 1), right_volume = (s8)(scale(volume, right) >> 1);

    if (t->effect && driver.sides_changed)
        nshvc_voice_volume(t->voice, right_volume, left_volume);
    else
        nshvc_voice_volume(t->voice, left_volume, right_volume);
}

/* The note's pitch with its vibrato, and for music the game's ratio: a half to nearly double. */
static void write_pitch(const Track *t)
{
    u16 pitch = (u16)(t->pitch + t->vibrato_pitch);
    int ratio = fade_whole(&driver.pitch_ratio);

    if (!t->effect) {
        if (ratio < MIDDLE)
            pitch = (u16)scale(pitch, ratio + MIDDLE);
        else
            pitch = (u16)(pitch + scale(pitch, ratio - MIDDLE) * 2);
    }
    nshvc_voice_pitch(t->voice, pitch);
}

/*
 * @routine SPC:0AC0 UpdateVoice
 * WHAT IT DOES: One step of a voice that sounds: moves its vibrato and tremolo, and gives the engine its volume and pitch if
 * they changed.
 */
void UpdateVoice(Track *t)
{
    Voice *voice = &driver.voices[t->voice];

    if (step_lfo(&t->vibrato)) {
        t->vibrato_pitch = swing_in_pitch(t);
        voice->pitch_changed = true;
    }
    if (step_lfo(&t->tremolo)) {
        t->tremolo_level = t->tremolo.swing;
        voice->volume_changed = true;
    }
    if (voice->volume_changed)
        write_volume(t);
    if (voice->pitch_changed)
        write_pitch(t);
    voice->volume_changed = voice->pitch_changed = false;
}
