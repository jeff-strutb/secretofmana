/*
 * track_commands.c: the commands in a track: a byte from TRACK_COMMAND up and its parameters.
 *
 * Links count from the start of the song. The jumps, the passes and what belongs to the whole song are for the song's
 * tracks alone; an effect's reads them over.
 */
#include "audio/driver/driver.h"

/* Those the look-ahead follows are in driver.h. */
enum {
    COMMAND_VOLUME = 0xD2, COMMAND_FADE_VOLUME, COMMAND_PAN, COMMAND_FADE_PAN, COMMAND_SLIDE, COMMAND_VIBRATO,
    COMMAND_NO_VIBRATO, COMMAND_TREMOLO, COMMAND_NO_TREMOLO, COMMAND_PAN_LOOP, COMMAND_NO_PAN_LOOP, COMMAND_NOISE_RATE,
    COMMAND_NOISE_ON, COMMAND_NOISE_OFF, COMMAND_PITCH_MOD_ON, COMMAND_PITCH_MOD_OFF, COMMAND_ECHO_ON, COMMAND_ECHO_OFF,
    COMMAND_OCTAVE, COMMAND_OCTAVE_UP, COMMAND_OCTAVE_DOWN, COMMAND_TRANSPOSE, COMMAND_TRANSPOSE_BY, COMMAND_DETUNE,
    COMMAND_INSTRUMENT, COMMAND_ATTACK, COMMAND_DECAY, COMMAND_SUSTAIN_LEVEL, COMMAND_SUSTAIN_RATE, COMMAND_OWN_ENVELOPE,
    COMMAND_START_LOOP,
    COMMAND_TEMPO = 0xF3, COMMAND_FADE_TEMPO, COMMAND_NOTHING, COMMAND_NOTHING_2, COMMAND_NOTHING_3, COMMAND_SONG_VOLUME,
    COMMAND_CLEAR_PASSES = 0xFC, COMMAND_FULL_VOLUME
};

enum { LFO_DEPTH = 0x3F, LFO_ABOVE = 0x40, LFO_BOTH = 0xC0, NOISE_RATE = 0x1F };

/* The bytes behind each command. */
static const u8 command_bytes[] = {
    1, 2, 1, 2, 2, 3, 0, 3, 0, 2, 0, 1, 0, 0,   /* volume to noise */
    0, 0, 0, 0, 1, 0, 0, 1, 1, 1, 1, 1, 1, 1,   /* pitch modulation to the sustain level */
    1, 0, 1, 0, 0, 1, 2, 1, 2, 2, 1, 3, 2, 2,   /* the sustain rate to the jumps */
    0, 1, 0, 0
};

int track_command_length(u8 command)
{
    return command_bytes[command - TRACK_COMMAND];
}

const u8 *track_link(const u8 *at)
{
    return driver.song_at + data_u16(at);
}

/* ---- what the voices play with: the song's where no effect has the voice, and the effects' ---- */

/*
 * @routine SPC:07DA UpdateEcho
 */
static void UpdateEcho(void)
{
    for (int v = 0; v < SOUND_VOICES; v++)
        driver.voices[v].echo = (driver.song[v].echo && track_heard(&driver.song[v])) || driver.effects[v].echo;
}

/*
 * @routine SPC:084B UpdatePitchMod
 */
static void UpdatePitchMod(void)
{
    for (int v = 0; v < SOUND_VOICES; v++)
        driver.voices[v].pitch_mod =
            (driver.song[v].pitch_mod && track_heard(&driver.song[v])) || driver.effects[v].pitch_mod;
}

/*
 * @routine SPC:0803 UpdateNoise
 * WHAT IT DOES: Which voices play noise, and how high: there is one rate, the effects' while one of them plays noise.
 */
static void UpdateNoise(void)
{
    driver.noise_rate = driver.effect_noise ? driver.effect_noise_rate : driver.song_noise_rate;
    for (int v = 0; v < SOUND_VOICES; v++)
        driver.voices[v].noise = (driver.song[v].noise && track_heard(&driver.song[v])) || driver.effects[v].noise;
}

/*
 * @routine SPC:07CE EchoOn
 * @routine SPC:07E5 EchoOff
 */
static void set_echo(Track *t, bool on)
{
    t->echo = on;
    UpdateEcho();
}

/*
 * @routine SPC:083F PitchModOn
 * @routine SPC:0856 PitchModOff
 * WHAT IT DOES: Bends the track's pitch with the sound of the voice before it.
 */
static void set_pitch_mod(Track *t, bool on)
{
    t->pitch_mod = on;
    UpdatePitchMod();
}

static bool other_effect_noise(const Track *t)
{
    for (int v = 0; v < SOUND_VOICES; v++)
        if (driver.effects[v].noise && v != t->voice)
            return true;
    return false;
}

/*
 * @routine SPC:07F5 NoiseOn
 * @routine SPC:081D NoiseOff
 * WHAT IT DOES: Noise instead of the track's sample. The song's rate comes back when the only effect with noise ends its own.
 */
static void set_noise(Track *t, bool on)
{
    if (t->effect) {
        if (on)
            driver.effect_noise = true;
        else if (t->noise && !other_effect_noise(t))
            driver.effect_noise = false;
    }
    t->noise = on;
    UpdateNoise();
}

/*
 * @routine SPC:0831 SetNoiseFrequency
 */
static void SetNoiseFrequency(const Track *t, u8 rate)
{
    if (t->effect)
        driver.effect_noise_rate = rate;
    else
        driver.song_noise_rate = rate;
    UpdateNoise();
}

/* ---- volume and pan ---- */

static void set_fade(Fade *f, u8 whole)
{
    f->level = (u16)(whole << 8);
    f->left = 0;
}

/* Moves a level to another over some ticks, or sets it at once with none. */
static void start_fade(Fade *f, u8 ticks, u8 target)
{
    u8 now = fade_whole(f);

    if (ticks == 0) {
        set_fade(f, target);
    } else if (now == target) {
        f->left = 0;
    } else {
        f->step = fade_step(now, target, ticks);
        f->left = ticks;
    }
}

/*
 * @routine SPC:06B4 SetTrackPan
 * WHAT IT DOES: Sets a track's pan. An effect's is moved from where the game put it by the way from the middle.
 *
 * An original mistake: to the left that way is turned round once too often before it is added, and only a sum past the right
 * end is kept, so that most values to the left put the effect far left.
 */
static void SetTrackPan(Track *t, u8 pan)
{
    int sum;

    if (!t->effect) {
        set_fade(&t->pan, pan);
        return;
    }
    if (pan >= MIDDLE) {
        sum = fade_whole(&t->pan) + pan - MIDDLE;
        fade_set_whole(&t->pan, sum > 0xFF ? 0xFF : (u8)sum);
    } else {
        sum = fade_whole(&t->pan) + MIDDLE - pan;
        fade_set_whole(&t->pan, sum > 0xFF ? (u8)(sum - 0x100) : 0);
    }
}

/*
 * @routine SPC:0763 SetPanLoop
 * WHAT IT DOES: Makes a track wander from side to side, beginning to the right, or to the left when the depth is negative.
 * HOW: The first way takes half the time, so that it swings evenly about the track's pan. When that is 128 ticks the
 * step is half of what it should be, as in the original.
 */
static void SetPanLoop(Track *t, u8 ticks, s8 depth)
{
    PanLoop *l = &t->pan_loop;
    int size = depth < 0 ? -depth - 1 : depth;
    int first, step;

    l->rate = (u8)(ticks + 1);
    first = l->rate == 0 ? 128 : l->rate / 2;
    if (first == 0)
        first = 1;
    if (first == 128) {
        step = size;
    } else {
        step = size * 256 / first;
        if (step == 0)
            step = 1;
    }
    l->timer = (u8)first;
    l->step = (s16)(depth < 0 ? -step : step);
    l->level = 0;
    l->on = depth != 0;
}

/*
 * @routine SPC:07B4 StopPanLoop
 */
static void StopPanLoop(Track *t)
{
    t->pan_loop.on = false;
    t->pan_loop.level = 0;
}

/* ---- vibrato and tremolo ---- */

/*
 * @routine SPC:0737 SetVibrato
 * @routine SPC:074D SetTremolo
 * WHAT IT DOES: Delay, rate, and a depth of six bits with the shape in the two above it. The first turn comes with the next
 * tick once the delay is over.
 */
static void set_lfo(Lfo *l, const u8 *p)
{
    l->delay = p[0];
    l->rate = (u8)(p[1] + 1);
    l->timer = 1;
    l->on = p[2] != 0;
    l->depth = p[2] & LFO_DEPTH;
    if ((p[2] & LFO_BOTH) == LFO_BOTH)
        l->shape = SWING_BOTH;
    else
        l->shape = p[2] & LFO_ABOVE ? SWING_ABOVE : SWING_BELOW;
}

/* ---- the notes ---- */

/*
 * @routine SPC:0866 SetInstrument
 * WHAT IT DOES: Gives a track an instrument, heard with the next note.
 */
void SetInstrument(Track *t, u8 instrument)
{
    const Instrument *in = &data.instruments[instrument];

    t->instrument = instrument;
    t->tuning = in->tuning;
    t->envelope = in->envelope;
}

/*
 * @routine SPC:0890 SetAttack
 * @routine SPC:08BE SetDecay
 * @routine SPC:08D1 SetSustainLevel
 * @routine SPC:08E3 SetSustainRate
 * @routine SPC:08F3 ResetEnvelope
 * WHAT IT DOES: Changes a part of a track's envelope, or gives it its instrument's own back; heard at once.
 */
static void set_envelope(Track *t, u8 command, u8 rate)
{
    switch (command) {
    case COMMAND_ATTACK: t->envelope.attack = rate & 15; break;
    case COMMAND_DECAY: t->envelope.decay = rate & 7; break;
    case COMMAND_SUSTAIN_LEVEL: t->envelope.sustain_level = rate & 7; break;
    case COMMAND_SUSTAIN_RATE: t->envelope.sustain_rate = rate & 31; break;
    case COMMAND_OWN_ENVELOPE: t->envelope = data.instruments[t->instrument].envelope; break;
    }
    WriteEnvelope(t);
}

/*
 * @routine SPC:0720 SetSlide
 * WHAT IT DOES: Makes the next note or tie slide to another pitch: the ticks less one, and the way in semitones.
 */
static void SetSlide(Track *t, u8 ticks, s8 way)
{
    t->slide_ticks = (u16)(ticks + 1);
    t->slide_way = way;
}

/* ---- the whole song ---- */

/*
 * @routine SPC:0620 SetTempo
 */
static void SetTempo(const Track *t, u8 tempo)
{
    if (!t->effect)
        set_fade(&driver.tempo, tempo);
}

/*
 * @routine SPC:062D FadeTempo
 * WHAT IT DOES: Moves the song's tempo to a new one over some of its ticks.
 *
 * An original mistake: in an effect's track, which may not do this, it still sets the ticks, so that the song's last tempo fade
 * goes on again. No effect of the game has it.
 */
static void FadeTempo(const Track *t, u8 ticks, u8 target)
{
    if (t->effect)
        driver.tempo.left = ticks;
    else
        start_fade(&driver.tempo, ticks, target);
}

/* ---- loops, jumps and the end ---- */

/*
 * @routine SPC:0944 StartLoop
 * WHAT IT DOES: Begins a part that is played once more than `again` says, or for ever with 0. A track has four such places and
 * goes round in them, so that one never ended is forgotten in time.
 */
static void StartLoop(Track *t, u8 again)
{
    t->loop = (t->loop + 1) % LOOPS;
    t->loops[t->loop] = (Loop){ t->next, again != 0 ? (u8)(again + 1) : 0 };
}

/*
 * @routine SPC:096B EndLoop
 */
static void EndLoop(Track *t)
{
    Loop *l = &t->loops[t->loop];

    if (l->left == 1) {
        t->loop = (t->loop + LOOPS - 1) % LOOPS;
        return;
    }
    if (l->left != 0)
        l->left--;
    t->next = l->start;
}

/*
 * @routine SPC:0917 JumpOnPass
 * WHAT IT DOES: Jumps, but only the time it is come by that the command names, so that a repeat can end differently.
 */
static void JumpOnPass(Track *t, const u8 *p)
{
    if (t->effect)
        return;
    t->passes++;
    if (t->passes == p[0])
        t->next = track_link(p + 1);
}

/*
 * @routine SPC:0995 JumpIfArmed
 * WHAT IT DOES: Jumps if the game has asked for it (ArmSongJump), so that it can lead a song into another part.
 */
static void JumpIfArmed(Track *t, const u8 *p)
{
    if (t->effect || !t->jump_armed)
        return;
    t->jump_armed = false;
    t->next = track_link(p);
}

/*
 * @routine SPC:09BC EndTrack
 * WHAT IT DOES: Ends a track. The song is heard again on an effect's voice from its next note on.
 */
static void EndTrack(Track *t)
{
    t->playing = false;
    if (t->effect)
        driver.voices[t->voice].effect = NO_EFFECT;
    set_noise(t, false);
    set_pitch_mod(t, false);
    set_echo(t, false);
}

/*
 * @routine SPC:054E RunTrackCommand
 * @routine SPC:0668 SetTrackVolume
 * @routine SPC:0674 FadeTrackVolume
 * @routine SPC:06E4 FadeTrackPan
 * @routine SPC:0749 StopVibrato
 * @routine SPC:075F StopTremolo
 * @routine SPC:072B AddTranspose
 * @routine SPC:072F SetTranspose
 * @routine SPC:07C0 RaiseOctave
 * @routine SPC:07C6 LowerOctave
 * @routine SPC:07CA SetOctave
 * @routine SPC:09B0 SetDetune
 * @routine SPC:0665 SetSongVolume
 * @routine SPC:09B4 SetFullVolumeInstrument
 * @routine SPC:093A ClearPass
 * @routine SPC:0905 JumpTrack
 * @routine SPC:06B3 SkipCommandF5
 * @routine SPC:06B0 SkipCommandF6
 * @routine SPC:0733 SkipCommandF7
 * WHAT IT DOES: Carries out a command. A volume or pan set at once is heard with the next note, or whatever else has the volume
 * worked out again. What a vibrato or tremolo does at the moment it ends stays until the next note.
 */
bool RunTrackCommand(Track *t, u8 command)
{
    const u8 *p = t->next;

    t->next += track_command_length(command);
    switch (command) {
    case COMMAND_VOLUME: set_fade(&t->volume, p[0]); break;
    case COMMAND_FADE_VOLUME: start_fade(&t->volume, p[0], p[1]); break;
    case COMMAND_PAN: SetTrackPan(t, p[0]); break;
    case COMMAND_FADE_PAN: start_fade(&t->pan, p[0], p[1]); break;
    case COMMAND_SLIDE: SetSlide(t, p[0], (s8)p[1]); break;
    case COMMAND_VIBRATO: set_lfo(&t->vibrato, p); break;
    case COMMAND_NO_VIBRATO: t->vibrato.on = false; break;
    case COMMAND_TREMOLO: set_lfo(&t->tremolo, p); break;
    case COMMAND_NO_TREMOLO: t->tremolo.on = false; break;
    case COMMAND_PAN_LOOP: SetPanLoop(t, p[0], (s8)p[1]); break;
    case COMMAND_NO_PAN_LOOP: StopPanLoop(t); break;
    case COMMAND_NOISE_RATE: SetNoiseFrequency(t, p[0] & NOISE_RATE); break;
    case COMMAND_NOISE_ON: set_noise(t, true); break;
    case COMMAND_NOISE_OFF: set_noise(t, false); break;
    case COMMAND_PITCH_MOD_ON: set_pitch_mod(t, true); break;
    case COMMAND_PITCH_MOD_OFF: set_pitch_mod(t, false); break;
    case COMMAND_ECHO_ON: set_echo(t, true); break;
    case COMMAND_ECHO_OFF: set_echo(t, false); break;
    case COMMAND_OCTAVE: t->octave = p[0]; break;
    case COMMAND_OCTAVE_UP: t->octave++; break;
    case COMMAND_OCTAVE_DOWN: t->octave--; break;
    case COMMAND_TRANSPOSE: t->transpose = (s8)p[0]; break;
    case COMMAND_TRANSPOSE_BY: t->transpose = (s8)(t->transpose + (s8)p[0]); break;
    case COMMAND_DETUNE: t->detune = p[0]; break;
    case COMMAND_INSTRUMENT: SetInstrument(t, p[0]); break;
    case COMMAND_ATTACK: case COMMAND_DECAY: case COMMAND_SUSTAIN_LEVEL: case COMMAND_SUSTAIN_RATE:
        set_envelope(t, command, p[0]);
        break;
    case COMMAND_OWN_ENVELOPE: set_envelope(t, command, 0); break;
    case COMMAND_START_LOOP: StartLoop(t, p[0]); break;
    case COMMAND_END_LOOP: EndLoop(t); break;
    case COMMAND_TEMPO: SetTempo(t, p[0]); break;
    case COMMAND_FADE_TEMPO: FadeTempo(t, p[0], p[1]); break;
    case COMMAND_NOTHING: case COMMAND_NOTHING_2: case COMMAND_NOTHING_3: break;
    case COMMAND_SONG_VOLUME: driver.song_volume = p[0]; break;
    case COMMAND_JUMP_ON_PASS: JumpOnPass(t, p); break;
    case COMMAND_JUMP:
        if (!t->effect)
            t->next = track_link(p);
        break;
    case COMMAND_JUMP_IF_ARMED: JumpIfArmed(t, p); break;
    case COMMAND_CLEAR_PASSES:
        if (!t->effect)
            t->passes = 0;
        break;
    case COMMAND_FULL_VOLUME:
        if (!t->effect)
            driver.full_volume_instrument = p[0];
        break;
    case COMMAND_END: case COMMAND_END_2: case COMMAND_END_3:
        EndTrack(t);
        return true;
    }
    return false;
}
