/*
 * driver.c: the driver's start, its step every 4.5 ms, the clocks that move the tracks on, and the game's orders.
 *
 * What a step works out for keys, noise, echo and pitch modulation the engine is given at the beginning of the next, so
 * that all voices start together.
 */
#include <string.h>

#include "audio/driver/driver.h"
#include "audio/sound.h"

enum {
    MAIN_VOLUME = 0x7F, FIRST_ECHO_DELAY = 2,
    EFFECT_TEMPO = 0x78,                /* what the effects' clock gains at every step */
    LET_GO_TICKS = 2                    /* a note is let go this long before the next event */
};

/* The orders, as audio/sound.h lists them. */
enum {
    ORDER_SONG = 0x01, ORDER_EFFECT = 0x02, ORDER_SYSTEM_SOUND = 0x10, ORDER_VOLUME = 0x80, ORDER_VOLUME_2 = 0x83,
    ORDER_TEMPO = 0x86, ORDER_PITCH = 0x89, ORDER_STOP_ALL = 0xF0, ORDER_STOP_MUSIC = 0xF1, ORDER_STOP_EFFECTS = 0xF2,
    ORDER_STEREO = 0xF3, ORDER_MONO = 0xF4, ORDER_MUTE = 0xF5, ORDER_HOLD = 0xF6, ORDER_GO_ON = 0xF7, ORDER_FAST = 0xF8,
    ORDER_FAST_2 = 0xF9, ORDER_OWN_SPEED = 0xFA, ORDER_ARM_JUMP = 0xFB, ORDER_CHANGE_SIDES = 0xFC
};

Driver driver;
nshvc_sample instrument_samples[INSTRUMENTS];
atomic_bool song_can_fade;
Driver driver_held, driver_to_take_up;
atomic_bool driver_held_known;

/*
 * @routine SPC:0200 DriverStart
 * WHAT IT DOES: Sets the driver up: nothing plays, an echo of 32 ms that is not heard, all ratios in the middle.
 */
static void DriverStart(void)
{
    memset(&driver, 0, sizeof driver);
    driver.ready = true;
    driver.ticks = SOUND_TICKS_A_STEP;
    driver.fade_steps = STEPS_A_FADE_STEP;
    driver.full_volume_instrument = NO_INSTRUMENT;
    driver.echo.delay = FIRST_ECHO_DELAY;
    fade_set_whole(&driver.speed_ratio, MIDDLE);
    fade_set_whole(&driver.pitch_ratio, MIDDLE);
    for (int v = 0; v < SOUND_VOICES; v++) {
        driver.song[v].voice = (u16)v;
        driver.voices[v].key_off = true;
    }
    for (int i = 0; i < EFFECT_TRACKS; i++) {
        driver.effects[i].voice = (u16)(SOUND_VOICES + i / SLOT_TRACKS * SLOT_VOICES + 1 + i % SLOT_TRACKS);
        driver.effects[i].effect = true;
    }
    nshvc_echo_writes(1);
    nshvc_echo(FIRST_ECHO_DELAY, 0, 0, 0, data.echo_filters[0].taps);
    nshvc_sound_volume(MAIN_VOLUME, MAIN_VOLUME);
}

bool song_plays(void)
{
    for (int v = 0; v < SOUND_VOICES; v++)
        if (driver.song[v].playing)
            return true;
    return false;
}

/* ---- the orders ---- */

static void change_all_volumes(void)
{
    for (int v = 0; v < voices_used(); v++)
        driver.voices[v].volume_changed = true;
}

/*
 * @routine SPC:111F SetMono
 */
static void SetMono(bool on)
{
    driver.mono = on;
    change_all_volumes();
}

static void silence(Voice *voice)
{
    voice->key_off = true;
    voice->key_on = false;
    voice->echo = voice->noise = voice->pitch_mod = false;
}

/* Ends a track of the song or an effect. */
static void drop_track(Track *t)
{
    silence(&driver.voices[t->voice]);
    t->playing = false;
    t->echo = t->noise = t->pitch_mod = false;
}

/*
 * @routine SPC:112C StopSounds
 * WHAT IT DOES: Stops the music, the effects, or both. Music held by a pause is forgotten; effects held are not, and come
 * back when it goes on, as in the original.
 */
static void StopSounds(bool music, bool effects)
{
    if (music)
        for (int v = 0; v < SOUND_VOICES; v++) {
            drop_track(&driver.song[v]);
            driver.song[v].held = false;
        }
    if (!effects)
        return;
    driver.effect_noise = false;
    for (int i = 0; i < effect_tracks(); i++)
        drop_track(&driver.effects[i]);
}

/*
 * @routine SPC:117A MuteVoices
 * WHAT IT DOES: Silences some of the song's tracks: a bit for each.
 */
static void MuteVoices(u8 voices)
{
    for (int v = 0; v < SOUND_VOICES; v++)
        driver.voices[v].muted = voices >> v & 1;
    change_all_volumes();
}

/*
 * @routine SPC:1181 ArmSongJump
 * WHAT IT DOES: Lets the song leave the part it is in: each of its tracks takes the next jump that waits for this.
 */
static void ArmSongJump(void)
{
    for (int v = 0; v < SOUND_VOICES; v++)
        driver.song[v].jump_armed = driver.song[v].playing;
}

/* Whether tracks wait for the end of a pause. */
static bool tracks_held(void)
{
    for (int v = 0; v < SOUND_VOICES; v++)
        if (driver.song[v].held)
            return true;
    for (int i = 0; i < effect_tracks(); i++)
        if (driver.effects[i].held)
            return true;
    return false;
}

static void hold_or_free(Track *t, bool hold)
{
    if (hold) {
        t->held = t->playing;
        t->playing = false;
    } else {
        t->playing = t->held;
        t->held = false;
    }
}

/*
 * @routine SPC:118E PauseSounds
 * WHAT IT DOES: Holds all sounds where they are, and goes on with them.
 * HOW: The envelopes stay at their levels, the volumes are 0, and the tracks that play are put aside, if there are any.
 * Afterwards those put aside are the ones that play: effects started during the pause are lost with that. A note that was
 * due to start when the pause began is lost too.
 */
static void PauseSounds(bool hold)
{
    bool any = false;

    if (hold) {
        for (int v = 0; v < voices_used(); v++) {
            nshvc_voice_gain((u32)v, NSHVC_GAIN_EXP_DOWN, 0);
            nshvc_voice_volume((u32)v, 0, 0);
            driver.voices[v].key_on = false;
        }
        any = song_plays();
        for (int i = 0; i < effect_tracks(); i++)
            any |= driver.effects[i].playing;
    } else {
        for (int v = 0; v < voices_used(); v++) {
            SoundEnvelope e = driver.voices[v].envelope;

            nshvc_voice_adsr((u32)v, e.attack, e.decay, e.sustain_level, e.sustain_rate);
        }
        any = tracks_held();
        if (any)
            change_all_volumes();
    }
    if (!any)
        return;
    for (int v = 0; v < SOUND_VOICES; v++)
        hold_or_free(&driver.song[v], hold);
    for (int i = 0; i < effect_tracks(); i++)
        hold_or_free(&driver.effects[i], hold);
}

/*
 * @routine SPC:12AC SetFastForward
 */
static void SetFastForward(bool on)
{
    driver.fast = on;
    driver.ticks = on ? FAST_TICKS_A_STEP : SOUND_TICKS_A_STEP;
}

/*
 * @routine SPC:0CAF PollCommand
 * @routine SPC:0FF9 RunControlCommand
 * @routine SPC:12DD NoCommand
 * @routine SPC:1185 SwapEffectSides
 * WHAT IT DOES: Carries out an order. A number that is none does nothing, as in the original.
 */
static void take_order(SoundOrder o)
{
    switch (o.order) {
    case ORDER_SONG: PlaySong(o); break;
    case ORDER_EFFECT: PlayEffect(o.first, o.second, o.third); break;
    case ORDER_VOLUME: case ORDER_VOLUME_2: SetMusicVolume(o.first); break;
    case ORDER_TEMPO: SetTempoScale(o.first); break;
    case ORDER_PITCH: SetPitchScale(o.first); break;
    case ORDER_STOP_ALL: StopSounds(true, true); break;
    case ORDER_STOP_MUSIC: StopSounds(true, false); break;
    case ORDER_STOP_EFFECTS: StopSounds(false, true); break;
    case ORDER_STEREO: SetMono(false); break;
    case ORDER_MONO: SetMono(true); break;
    case ORDER_MUTE: MuteVoices(o.first); break;
    case ORDER_HOLD:
        PauseSounds(true);
        driver_held = driver;
        atomic_store(&driver_held_known, true);
        break;
    case ORDER_GO_ON: PauseSounds(false); break;
    case ORDER_FAST: case ORDER_FAST_2: SetFastForward(true); break;
    case ORDER_OWN_SPEED: SetFastForward(false); break;
    case ORDER_ARM_JUMP: ArmSongJump(); break;
    case ORDER_CHANGE_SIDES: driver.sides_changed = o.first != 0; break;    /* heard when a volume next changes */
    default:
        if (o.order >= ORDER_SYSTEM_SOUND && o.order < ORDER_SYSTEM_SOUND + SYSTEM_SOUNDS)
            PlaySystemSound(o.order - ORDER_SYSTEM_SOUND);
        break;
    }
}

/* What sounds is let go, on the voices of both. Of a song that comes back the notes that were sounding stay out, and the next ones are heard. */
static void take_up(void)
{
    const EchoSetting *echo = &driver_to_take_up.echo;

    driver = driver_to_take_up;
    for (int v = 0; v < VOICES; v++) {
        Voice *voice = &driver.voices[v];

        voice->key_on = false;
        voice->key_off = voice->volume_changed = voice->pitch_changed = true;
        nshvc_voice_volume((u32)v, 0, 0);
        nshvc_voice_sample((u32)v, instrument_samples[voice->instrument]);
    }
    nshvc_echo(echo->delay, echo->feedback, echo->volume, echo->volume, data.echo_filters[echo->filter].taps);
}

/* ---- the clocks ---- */

/* What the song's clock gains: its tempo by the game's ratio, up to double or down to half, 1 to 255. */
static int scaled_tempo(void)
{
    int tempo = fade_whole(&driver.tempo), ratio = fade_whole(&driver.speed_ratio);
    int gain;

    if (ratio >= MIDDLE) {
        gain = (tempo * (ratio - MIDDLE) >> 8) * 2 + tempo;
        return gain > 0xFF ? 0xFF : gain;
    }
    gain = tempo * (ratio + MIDDLE) >> 8;
    return gain != 0 ? gain : 1;
}

/* True when a tick is due: whenever the clock passes 255, and always in fast forward. */
static bool run_clock(u8 *clock, int gain)
{
    int sum = *clock + gain;

    *clock = (u8)sum;
    return driver.fast || sum > 0xFF;
}

/* One tick of a track: down to its next event, letting the note go in time unless it is tied to that. */
static void tick_track(Track *t)
{
    if (--t->wait == 0) {
        StepTrack(t);
    } else {
        if (t->wait == LET_GO_TICKS && !t->tied)
            driver.voices[t->voice].key_off = true;
        if (t->vibrato.delay_left != 0)
            t->vibrato.delay_left--;
        if (t->tremolo.delay_left != 0)
            t->tremolo.delay_left--;
    }
    StepTrackFades(t);
}

/*
 * @routine SPC:02F7 TickTracks
 * WHAT IT DOES: Runs the two clocks for a step, and moves the song's tracks or the effects' on by a tick when theirs is
 * full. The song's tempo fades by the song's own ticks.
 */
static void TickTracks(void)
{
    if (run_clock(&driver.song_clock, scaled_tempo())) {
        for (int v = 0; v < SOUND_VOICES; v++)
            if (driver.song[v].playing)
                tick_track(&driver.song[v]);
        fade_tick(&driver.tempo);
    }
    if (run_clock(&driver.effect_clock, EFFECT_TEMPO))
        for (int i = 0; i < effect_tracks(); i++)
            if (driver.effects[i].playing)
                tick_track(&driver.effects[i]);
}

/* ---- the step ---- */

/* Gives the engine what the step before has worked out for all voices. */
static void write_voices(void)
{
    nshvc_sound_noise_rate(driver.noise_rate);
    for (int v = 0; v < voices_used(); v++) {
        Voice *voice = &driver.voices[v];

        nshvc_voice_options((u32)v, voice->noise, voice->echo, voice->pitch_mod);
        if (voice->key_off)
            nshvc_voice_key_off((u32)v);
        if (voice->key_on)
            nshvc_voice_key_on((u32)v, instrument_samples[voice->instrument]);
        voice->key_off = voice->key_on = false;
    }
}

/*
 * @routine SPC:0279 MainLoop
 * WHAT IT DOES: A step: the voices get what is due, the game's fades, the clocks and the tracks move on, and every voice
 * that plays is worked out.
 * HOW: A song that waits for the fade starts behind the first step that begins with the fade over, when the original's
 * game had seen it. The game's fades stand still in a pause.
 */
static void step(void)
{
    bool faded_out = driver.start == SONG_FADES_OUT && driver.music_volume.left == 0;

    write_voices();
    atomic_store(&song_can_fade, song_plays() && fade_whole(&driver.music_volume) != 0);
    if (!tracks_held() && --driver.fade_steps == 0) {
        driver.fade_steps = STEPS_A_FADE_STEP;
        StepSoundFades();
    }
    TickTracks();
    for (int v = 0; v < SOUND_VOICES; v++)
        if (driver.song[v].playing)
            UpdateVoice(&driver.song[v]);
    for (int i = 0; i < effect_tracks(); i++)
        if (driver.effects[i].playing)
            UpdateVoice(&driver.effects[i]);
    if (faded_out)
        song_begin();
}

/* Between an order for a song and its first note all other orders stay in the queue, as the original's game stood still. */
void sound_tick(void)
{
    SoundMessage m;

    while (driver.start == SONG_GOES_ON && nshvc_music_receive(&m, sizeof m) == sizeof m) {
        if (m.kind == MESSAGE_START)
            DriverStart();
        else if (m.kind == MESSAGE_TAKE_UP)
            take_up();
        else
            take_order(m.order);
    }
    if (!driver.ready)
        return;
    if (driver.start == SONG_KEYS_OFF || driver.start == SONG_ECHO_CLEARS) {
        if (--driver.start_ticks == 0)
            song_start_next();
        return;
    }
    if (--driver.ticks == 0) {
        driver.ticks = driver.fast ? FAST_TICKS_A_STEP : SOUND_TICKS_A_STEP;
        step();
    }
}
