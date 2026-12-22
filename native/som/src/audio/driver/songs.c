/* songs.c: starting a song with its echo, and what the game sets over all music: volume, speed and pitch. */
#include "audio/driver/driver.h"

enum {
    SONG_VOLUME_FULL = 0xFF,
    VOLUME_STEP = 17,                   /* the game's volumes 0 to 15 as 0 to 255 */
    RATIO_DOWN = 8, RATIO_STEP = 18
};

/* ---- starting a song ---- */

/* The old song ends: every voice is let go. */
void song_begin(void)
{
    for (int v = 0; v < SOUND_VOICES; v++)
        nshvc_voice_key_off((u32)v);
    driver.start = SONG_KEYS_OFF;
    driver.start_ticks = KEY_OFF_TICKS;
}

/* Turns the echo off and gives it the length of the new one. The engine takes that when it has come round in the old
   buffer; what is in the new one is gone when it has come round there. Both times pass before anything sounds. */
static void clear_echo(void)
{
    const EchoSetting *echo = &data.echo_settings[driver.due.second & 0x0F];
    int old_delay = driver.echo.delay;

    for (int v = 0; v < SOUND_VOICES; v++) {
        driver.voices[v].echo = driver.voices[v].noise = driver.voices[v].pitch_mod = false;
        nshvc_voice_options((u32)v, 0, 0, 0);
    }
    driver.echo = *echo;
    nshvc_echo(echo->delay, 0, 0, 0, NULL);
    driver.start = SONG_ECHO_CLEARS;
    driver.start_ticks = (old_delay + echo->delay) * TICKS_A_DELAY;
}

/* What the sounds before leave is cleared, but for this, as in the original: Voice.effect, so that an effect the song has
   cut off counts as playing and is not heard when it is asked for again without a new start; a track's passes, pan fade
   and instrument; a fade of the song's tempo; the noise rates and whose rate counts. */
static void clear_sounds(void)
{
    for (int v = 0; v < SOUND_VOICES; v++) {
        Track *both[] = { &driver.song[v], &driver.effects[v] };
        Voice *voice = &driver.voices[v];

        for (int i = 0; i < 2; i++) {
            both[i]->playing = both[i]->held = both[i]->tied = both[i]->jump_armed = false;
            both[i]->echo = both[i]->noise = both[i]->pitch_mod = false;
        }
        voice->key_on = voice->key_off = false;
        voice->volume_changed = voice->pitch_changed = false;
        voice->muted = false;
    }
    driver.fast = false;
    fade_set_whole(&driver.speed_ratio, MIDDLE);
    driver.speed_ratio.left = 0;
    fade_set_whole(&driver.pitch_ratio, MIDDLE);
    driver.pitch_ratio.left = 0;
    fade_set_whole(&driver.tempo, 1);
    driver.song_clock = 0xFF;           /* the first step is a tick */
    driver.song_volume = SONG_VOLUME_FULL;
}

/* The song's tracks, and the music's volume: from one level to the other over the time the old song had for its end. */
static void start_tracks(void)
{
    const Song *song = &data.songs[driver.due.first];

    driver.song_at = data_wide(data.song_places[driver.due.first]);
    for (int v = 0; v < SOUND_VOICES; v++) {
        Track *t = &driver.song[v];

        if (song->tracks[v] == NO_LINK)
            continue;
        t->playing = true;
        ResetTrack(t, driver.song_at + song->tracks[v]);
        driver.full_volume_instrument = NO_INSTRUMENT;
    }
    fade_set_whole(&driver.music_volume, (u8)((driver.due.third >> 4) * VOLUME_STEP));
    SetMusicVolume((u8)((driver.due.second & 0xF0) | (driver.due.third & 0x0F)));
}

/* The echo is clear: it gets its volume, feedback and filter, and the song begins. */
static void begin_tracks(void)
{
    const EchoSetting *echo = &driver.echo;

    clear_sounds();
    nshvc_echo(echo->delay, echo->feedback, echo->volume, echo->volume, data.echo_filters[echo->filter].taps);
    start_tracks();
    driver.start = SONG_GOES_ON;
    driver.ticks = SOUND_TICKS_A_STEP;
}

/*
 * @routine SPC:12DE BeginEchoDelay
 * @routine SPC:132F FinishEchoDelay
 * WHAT IT DOES: The next part of starting a song, when the time of the one before is over: first the voices fall silent,
 * then the echo runs out.
 */
void song_start_next(void)
{
    if (driver.start == SONG_KEYS_OFF)
        clear_echo();
    else
        begin_tracks();
    if (driver.start == SONG_ECHO_CLEARS && driver.start_ticks == 0)
        begin_tracks();                 /* neither echo has a length */
}

/*
 * @routine SPC:0CF1 PlaySong
 * WHAT IT DOES: Order 1: stops everything and starts a song, when the one that plays has faded out, if the order gives a
 * time for that.
 */
void PlaySong(SoundOrder order)
{
    u8 fade_time = order.second & 0xF0;

    driver.due = order;
    if (fade_time != 0 && song_plays()) {
        SetMusicVolume(fade_time);
        driver.start = SONG_FADES_OUT;
    } else {
        song_begin();
    }
}

/*
 * @routine SPC:0DE5 ResetTrack
 * WHAT IT DOES: Makes a track ready to be played from its start, with its first event on the next tick. A pan fade goes on,
 * so one the song before left running moves the new song's pan until its track sets one.
 */
void ResetTrack(Track *t, const u8 *start)
{
    t->next = start;
    t->loop = 0;
    t->slide_way = 0;
    t->slide_step = 0;
    t->vibrato.on = false;
    t->tremolo.on = false;
    t->pan_loop.on = false;
    t->pan_loop.level = 0;
    t->detune = 0;
    t->transpose = 0;
    t->volume.left = 0;
    t->wait = 1;
}

/* ---- the game's fades ---- */

/* Sets a level at once or starts its way there; true when it is there. `time` is in steps of 31.5 ms. */
static bool set_level(Fade *level, u8 target, u8 time)
{
    int now = fade_whole(level);

    if (time != 0 && now != target) {
        level->level = (u16)(now << 8);
        level->step = fade_step(now, target, time);
        level->left = time;
        return false;
    }
    level->level = (u16)(target << 8);
    level->step = 0;
    level->left = 0;
    return true;
}

static void music_volume_changed(void)
{
    for (int v = 0; v < SOUND_VOICES; v++)
        if (driver.song[v].playing)
            driver.voices[v].volume_changed = true;
}

static void music_pitch_changed(void)
{
    for (int v = 0; v < SOUND_VOICES; v++)
        if (driver.song[v].playing)
            driver.voices[v].pitch_changed = true;
}

/*
 * @routine SPC:1011 SetMusicVolume
 * @routine SPC:100F FadeMusicAndReport
 * WHAT IT DOES: The music's volume: the time in the upper half, 16 steps each, the volume in the lower.
 */
void SetMusicVolume(u8 time_and_volume)
{
    if (set_level(&driver.music_volume, (u8)((time_and_volume & 0x0F) * VOLUME_STEP), time_and_volume & 0xF0))
        music_volume_changed();
}

/* A ratio out of an order's lower half: 0 and 8 the middle, 1 to 7 up from it by 18 each, 9 to 15 up from 0 by 18 each. */
static u8 read_ratio(u8 half)
{
    if (half > RATIO_DOWN)
        return (u8)((half - RATIO_DOWN - 1) * RATIO_STEP);
    return (u8)(MIDDLE + half % RATIO_DOWN * RATIO_STEP);
}

/*
 * @routine SPC:1066 SetTempoScale
 * WHAT IT DOES: Plays the music faster or slower than it was written; the effects keep their speed.
 */
void SetTempoScale(u8 time_and_ratio)
{
    set_level(&driver.speed_ratio, read_ratio(time_and_ratio & 0x0F), time_and_ratio & 0xF0);
}

/*
 * @routine SPC:10C0 SetPitchScale
 * WHAT IT DOES: Plays the music higher, up to nearly an octave, or lower, down to one.
 */
void SetPitchScale(u8 time_and_ratio)
{
    if (set_level(&driver.pitch_ratio, read_ratio(time_and_ratio & 0x0F), time_and_ratio & 0xF0))
        music_pitch_changed();
}

/*
 * @routine SPC:13E5 StepSoundFades
 */
void StepSoundFades(void)
{
    if (fade_tick(&driver.music_volume))
        music_volume_changed();
    fade_tick(&driver.speed_ratio);
    if (fade_tick(&driver.pitch_ratio))
        music_pitch_changed();
}
