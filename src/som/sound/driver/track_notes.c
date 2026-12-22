/*
 * track_notes.c: the sequence commands that change how a track's notes are
 * played: octave, tuning, slides, instrument and envelope.
 */
#include "driver.h"

enum {
    ENVELOPE_ON = 0x80, ATTACK_BITS = 0x0F, DECAY_BITS = 0x70, SUSTAIN_LEVEL_BITS = 0xE0,
    SUSTAIN_RATE_BITS = 0x1F
};

/*
 * @routine SPC:0720 SetSlide
 * WHAT IT DOES: Sequence command $D6: makes the next note slide to another pitch.
 * HOW: Keeps the time, plus one, and the way in semitones; StepTrack starts the slide
 * with the next note or tie. $FF gives 256 ticks.
 * WAITS: no.
 * Entry: X the track, A the ticks. Exit: X kept.
 */
void SetSlide(u8 track, u8 param)
{
    wr8(vSlideTime + track, param + 1);
    wr8(vSlideInterval + track, ReadTrackByte(track));
}

/*
 * @routine SPC:072B AddTranspose
 * WHAT IT DOES: Sequence command $E8: moves a track's notes up or down from where they
 * are transposed to now.
 * HOW: Adds to vTranspose; falls into SetTranspose.
 * WAITS: no.
 * Entry: X the track, A the semitones, signed. Exit: X kept.
 */
void AddTranspose(u8 track, u8 param)
{
    SetTranspose(track, param + rd8(vTranspose + track));
}

/*
 * @routine SPC:072F SetTranspose
 * WHAT IT DOES: Sequence command $E7: transposes a track.
 * HOW: Added to every note from the next on.
 * WAITS: no.
 * Entry: X the track, A the semitones, signed. Exit: X kept.
 */
void SetTranspose(u8 track, u8 param)
{
    wr8(vTranspose + track, param);
}

/*
 * @routine SPC:07C0 RaiseOctave
 * WHAT IT DOES: Sequence command $E5: one octave up.
 * HOW: Adds one and goes to SetOctave.
 * WAITS: no.
 * Entry: X the track. Exit: X kept.
 */
void RaiseOctave(u8 track)
{
    SetOctave(track, rd8(zOctave + track) + 1);
}

/*
 * @routine SPC:07C6 LowerOctave
 * WHAT IT DOES: Sequence command $E6: one octave down.
 * HOW: Takes one off and falls into SetOctave.
 * WAITS: no.
 * Entry: X the track. Exit: X kept.
 */
void LowerOctave(u8 track)
{
    SetOctave(track, rd8(zOctave + track) - 1);
}

/*
 * @routine SPC:07CA SetOctave
 * WHAT IT DOES: Sequence command $E4: sets a track's octave.
 * HOW: Used from the next note on.
 * WAITS: no.
 * Entry: X the track, A the octave. Exit: X kept.
 */
void SetOctave(u8 track, u8 param)
{
    wr8(zOctave + track, param);
}

/*
 * @routine SPC:0866 SetInstrument
 * WHAT IT DOES: Sequence command $EA: gives a track an instrument.
 * HOW: Copies the instrument's pitch factor and envelope to the track. The DSP hears of
 * it with the next note.
 * WAITS: no.
 * Entry: X the track, A the instrument. Exit: X kept.
 */
void SetInstrument(u8 track, u8 instrument)
{
    u8 entry = (u8)(instrument << 1);

    wr8(zInstrument + track, instrument);
    copy16(vTuning + track, InstrumentTuning + entry);
    copy16(vAdsr + track, InstrumentAdsr + entry);
}

/*
 * @routine SPC:0883 WriteInstrument
 * WHAT IT DOES: Writes a track's instrument to its voice: sample and envelope.
 * HOW: The sample's number is the instrument's; then WriteEnvelope.
 * WAITS: no.
 * Entry: X the track, zVoiceBit its voice. Exit: X kept.
 */
void WriteInstrument(u8 track)
{
    u8 sample = rd8(zInstrument + track);

    wr8(DSP_ADDRESS, voice_register(track) | DSP_SAMPLE);
    wr8(DSP_DATA, sample);
    WriteEnvelope(track);
}

/*
 * @routine SPC:0890 SetAttack
 * WHAT IT DOES: Sequence command $EB: sets how fast a track's notes rise.
 * HOW: Four bits of the first envelope byte; falls into WriteEnvelope.
 * WAITS: no.
 * Entry: X the track, A the rate, 0 to 15. Exit: X kept.
 */
void SetAttack(u8 track, u8 param)
{
    u8 envelope;

    wr8(zParam, param & ATTACK_BITS);
    envelope = rd8(vAdsr + track) & DECAY_BITS;
    envelope |= rd8(zParam);
    wr8(vAdsr + track, envelope | ENVELOPE_ON);
    WriteEnvelope(track);
}

/*
 * @routine SPC:08A0 WriteEnvelope
 * WHAT IT DOES: Writes a track's envelope to its voice.
 * HOW: Two DSP registers from vAdsr, unless an effect has the voice.
 * WAITS: no.
 * Entry: X the track, zVoiceBit its voice. Exit: X kept.
 */
void WriteEnvelope(u8 track)
{
    u8 at;

    if (track < FIRST_EFFECT_TRACK) {
        u8 taken = rd8(zEffectVoices);

        if (taken & rd8(zVoiceBit))
            return;
    }
    at = voice_register(track) | DSP_ENVELOPE;
    WriteDsp(at, rd8(vAdsr + track));
    WriteDsp(at + 1, rd8(vAdsr + 1 + track));
}

/*
 * @routine SPC:08BE SetDecay
 * WHAT IT DOES: Sequence command $EC: sets how fast a track's notes fall to their
 * sustain level.
 * HOW: Three bits of the first envelope byte; then WriteEnvelope.
 * WAITS: no.
 * Entry: X the track, A the rate, 0 to 7. Exit: X kept.
 */
void SetDecay(u8 track, u8 param)
{
    u8 envelope;

    wr8(zParam, (u8)((param & 0x07) << 4));
    envelope = rd8(vAdsr + track) & ATTACK_BITS;
    envelope |= rd8(zParam);
    wr8(vAdsr + track, envelope | ENVELOPE_ON);
    WriteEnvelope(track);
}

/*
 * @routine SPC:08D1 SetSustainLevel
 * WHAT IT DOES: Sequence command $ED: sets the level a track's notes are held at.
 * HOW: The upper three bits of the second envelope byte; then WriteEnvelope.
 * WAITS: no.
 * Entry: X the track, A the level, 0 to 7. Exit: X kept.
 */
void SetSustainLevel(u8 track, u8 param)
{
    u8 envelope;

    wr8(zParam, (u8)((param & 0x07) << 5));
    envelope = rd8(vAdsr + 1 + track) & SUSTAIN_RATE_BITS;
    envelope |= rd8(zParam);
    wr8(vAdsr + 1 + track, envelope);
    WriteEnvelope(track);
}

/*
 * @routine SPC:08E3 SetSustainRate
 * WHAT IT DOES: Sequence command $EE: sets how fast a held note dies away.
 * HOW: The lower five bits of the second envelope byte; then WriteEnvelope.
 * WAITS: no.
 * Entry: X the track, A the rate, 0 to 31. Exit: X kept.
 */
void SetSustainRate(u8 track, u8 param)
{
    u8 envelope;

    wr8(zParam, param & SUSTAIN_RATE_BITS);
    envelope = rd8(vAdsr + 1 + track) & SUSTAIN_LEVEL_BITS;
    envelope |= rd8(zParam);
    wr8(vAdsr + 1 + track, envelope);
    WriteEnvelope(track);
}

/*
 * @routine SPC:08F3 ResetEnvelope
 * WHAT IT DOES: Sequence command $EF: gives a track its instrument's own envelope back.
 * HOW: Copies it from InstrumentAdsr again; then WriteEnvelope.
 * WAITS: no.
 * Entry: X the track, zVoiceBit its voice. Exit: X kept.
 */
void ResetEnvelope(u8 track)
{
    u8 entry = (u8)(rd8(zInstrument + track) << 1);

    copy16(vAdsr + track, InstrumentAdsr + entry);
    WriteEnvelope(track);
}

/*
 * @routine SPC:09B0 SetDetune
 * WHAT IT DOES: Sequence command $E9: puts a track a little out of tune.
 * HOW: Added to the first byte of the instrument's pitch factor from the next note on:
 * 1/256 of the semitone's pitch each.
 * WAITS: no.
 * Entry: X the track, A the amount. Exit: X kept.
 */
void SetDetune(u8 track, u8 param)
{
    wr8(vDetune + track, param);
}
