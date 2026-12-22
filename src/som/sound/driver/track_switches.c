/*
 * track_switches.c: the sequence commands that switch something on or off for
 * a track's voice: echo, noise, pitch modulation.
 *
 * Music and effects each have a mask. What the DSP gets is the music's, less
 * the voices effects have taken, and the effects'.
 */
#include "driver.h"

enum { NOISE_FREQUENCY = 0x1F };

/* What the DSP gets out of a mask of the music and one of the effects. */
static u8 both(u16 music, u16 effect)
{
    u8 on = (u8)~rd8(zEffectVoices);

    on &= rd8(music);
    on |= rd8(effect);
    return on;
}

/*
 * @routine SPC:07CE EchoOn
 * WHAT IT DOES: Sequence command $E2: gives a track echo.
 * HOW: Its voice goes into its mask; falls into UpdateEcho.
 * WAITS: no.
 * Entry: X the track, zVoiceBit its voice. Exit: X kept.
 */
void EchoOn(u8 track)
{
    set_bits(track < FIRST_EFFECT_TRACK ? zMusicEcho : zEffectEcho, rd8(zVoiceBit));
    UpdateEcho();
}

/*
 * @routine SPC:07DA UpdateEcho
 * WHAT IT DOES: Works out which voices have echo.
 * HOW: The music's on its own voices, and the effects'.
 * WAITS: no.
 * Entry: nothing. Exit: X kept, zEchoOn.
 */
void UpdateEcho(void)
{
    wr8(zEchoOn, both(zMusicEcho, zEffectEcho));
}

/*
 * @routine SPC:07E5 EchoOff
 * WHAT IT DOES: Sequence command $E3: takes a track's echo away.
 * HOW: Its voice leaves its mask; then UpdateEcho.
 * WAITS: no.
 * Entry: X the track, zVoiceBit its voice. Exit: X kept.
 */
void EchoOff(u8 track)
{
    u8 voice = rd8(zVoiceBit);

    clear_bits(track < FIRST_EFFECT_TRACK ? zMusicEcho : zEffectEcho, voice);
    UpdateEcho();
}

/*
 * @routine SPC:07F5 NoiseOn
 * WHAT IT DOES: Sequence command $DE: makes a track play noise instead of its sample.
 * HOW: Its voice goes into its mask. An effect also takes the DSP's one noise frequency
 * for itself. Falls into UpdateNoise.
 * WAITS: no.
 * Entry: X the track, zVoiceBit its voice. Exit: X kept.
 */
void NoiseOn(u8 track)
{
    if (track < FIRST_EFFECT_TRACK) {
        set_bits(zMusicNoise, rd8(zVoiceBit));
    } else {
        set_bits(zEffectNoise, rd8(zVoiceBit));
        set_bits(zFlags, FLAG_EFFECT_NOISE);
    }
    UpdateNoise();
}

/*
 * @routine SPC:0803 UpdateNoise
 * WHAT IT DOES: Works out which voices play noise, and how high it is.
 * HOW: The effects' frequency goes into zDspFlags while an effect plays noise, else the
 * song's. The voices are the music's on its own voices, and the effects'.
 * WAITS: no.
 * Entry: nothing. Exit: X kept, zDspFlags, zNoiseOn.
 */
void UpdateNoise(void)
{
    u8 flags = rd8(zDspFlags) & (u8)~NOISE_FREQUENCY;

    if (rd8(zFlags) & FLAG_EFFECT_NOISE)
        flags |= rd8(zEffectNoiseClock);
    else
        flags |= rd8(zMusicNoiseClock);
    wr8(zDspFlags, flags);
    wr8(zNoiseOn, both(zMusicNoise, zEffectNoise));
}

/*
 * @routine SPC:081D NoiseOff
 * WHAT IT DOES: Sequence command $DF: gives a track its sample back.
 * HOW: Its voice leaves its mask. When it was the only effect voice with noise the
 * song's noise frequency comes back. Then UpdateNoise.
 * WAITS: no.
 * Entry: X the track, zVoiceBit its voice. Exit: X kept.
 */
void NoiseOff(u8 track)
{
    u8 voice = rd8(zVoiceBit);

    if (track < FIRST_EFFECT_TRACK) {
        clear_bits(zMusicNoise, voice);
    } else {
        u8 noisy = rd8(zEffectNoise);

        wr8(zEffectNoise, noisy & (u8)~voice);
        if (noisy == voice)
            clear_bits(zFlags, FLAG_EFFECT_NOISE);
    }
    UpdateNoise();
}

/*
 * @routine SPC:0831 SetNoiseFrequency
 * WHAT IT DOES: Sequence command $DD: sets how high the noise is.
 * HOW: Music and effects each keep their own; then UpdateNoise.
 * WAITS: no.
 * Entry: X the track, A the frequency, 0 to 31. Exit: X kept.
 */
void SetNoiseFrequency(u8 track, u8 param)
{
    wr8(track < FIRST_EFFECT_TRACK ? zMusicNoiseClock : zEffectNoiseClock, param & NOISE_FREQUENCY);
    UpdateNoise();
}

/*
 * @routine SPC:083F PitchModOn
 * WHAT IT DOES: Sequence command $E0: bends a track's pitch with the output of the voice
 * before it.
 * HOW: Its voice goes into its mask; falls into UpdatePitchMod.
 * WAITS: no.
 * Entry: X the track, zVoiceBit its voice. Exit: X kept.
 */
void PitchModOn(u8 track)
{
    set_bits(track < FIRST_EFFECT_TRACK ? zMusicPitchMod : zEffectPitchMod, rd8(zVoiceBit));
    UpdatePitchMod();
}

/*
 * @routine SPC:084B UpdatePitchMod
 * WHAT IT DOES: Works out which voices have pitch modulation.
 * HOW: The music's on its own voices, and the effects'.
 * WAITS: no.
 * Entry: nothing. Exit: X kept, zPitchModOn.
 */
void UpdatePitchMod(void)
{
    wr8(zPitchModOn, both(zMusicPitchMod, zEffectPitchMod));
}

/*
 * @routine SPC:0856 PitchModOff
 * WHAT IT DOES: Sequence command $E1: ends a track's pitch modulation.
 * HOW: Its voice leaves its mask; then UpdatePitchMod.
 * WAITS: no.
 * Entry: X the track, zVoiceBit its voice. Exit: X kept.
 */
void PitchModOff(u8 track)
{
    u8 voice = rd8(zVoiceBit);

    clear_bits(track < FIRST_EFFECT_TRACK ? zMusicPitchMod : zEffectPitchMod, voice);
    UpdatePitchMod();
}
