/*
 * main.c: the driver's start, its loop, and the clocks that step the tracks.
 */
#include "driver.h"

enum {
    ZERO_PAGE_END = 0xF0, SHADOWED_REGISTERS = 6, FIRST_ECHO_DELAY = 2,
    GAIN_HOLD = 0xA0,                   /* a fall at rate 0: the envelope stays where it is */
    MAIN_VOLUME = 0x7F,
    EFFECT_TEMPO = 0x78,                /* what the effects' clock gains every timer tick */
    KEY_OFF_TICKS = 2                   /* a note is let go this long before the next event */
};

/*
 * @routine SPC:0200 DriverStart
 * WHAT IT DOES: Starts the driver after the S-CPU has loaded it: clears its memory, sets
 * the DSP and the timer up, makes the echo buffer, and goes to the main loop.
 * HOW: Zero page up to $EF is cleared; page one and the per-track words are not, since
 * ResetTrack sets what a track needs. Every voice's gain is set to hold its envelope,
 * for PauseSounds. Timer 0 runs at 36 times 125 us, 4.5 ms. The echo buffer starts at
 * two steps of 16 ms. Both ratios start in the middle, no voice plays an effect, and
 * every voice is keyed off.
 * WAITS: for timer 1 while the echo buffer is set up.
 * Entry: nothing; the boot program jumps here. Exit: never; into MainLoop.
 */
_Noreturn void DriverStart(void)
{
    u8 at = 0;

    do
        wr8(at++, 0);
    while (at != ZERO_PAGE_END);

    WriteDsp(DSP_MAIN_LEFT, 0);
    WriteDsp(DSP_MAIN_RIGHT, 0);
    WriteDsp(DSP_ECHO_LEFT, 0);
    WriteDsp(DSP_ECHO_RIGHT, 0);
    WriteDsp(DSP_PITCH_MOD, 0);
    WriteDsp(DSP_NOISE, 0);
    WriteDsp(DSP_ECHO_ON, 0);
    WriteDsp(DSP_DIRECTORY, SampleDirectory >> 8);
    for (at = DSP_GAIN; at < 0x80; at += 0x10) {
        wr8(DSP_ADDRESS, at);
        wr8(DSP_DATA, GAIN_HOLD);
    }

    wr8(CONTROL, 0xF0);
    wr8(TIMER0, TIMER0_PERIOD);
    wr8(CONTROL, TIMER0_ON);
    wr8(zEchoDelay, FIRST_ECHO_DELAY);
    BeginEchoDelay();
    FinishEchoDelay();
    WriteDsp(DSP_MAIN_LEFT, MAIN_VOLUME);
    WriteDsp(DSP_MAIN_RIGHT, MAIN_VOLUME);

    wr8(zKeyOff, ALL);
    wr8(zFadeDivider, FADE_TICKS);
    set_bits(zTempoScale + 1, MIDDLE);
    set_bits(zPitchScale + 1, MIDDLE);
    for (at = 8; at != 0; at--)
        wr8(vVoiceEffect - 1 + at, NONE);
    MainLoop();
}

/* What the S-CPU reads in ports 1 to 3 when it has not asked for levels. */
static void answer(void)
{
    u8 left = 0;

    wr16(PORT2, rd16(zMusicVoices));
    if (rd8(zFlags) & FLAG_FOLLOW_FADE) {
        left = rd8(zMusicVolumeFadeTime);
        if (left == 0)
            clear_bits(zFlags, FLAG_FOLLOW_FADE);
    }
    wr8(PORT1, left);
}

/* Works out every voice in zWork, from this track up. */
static void update_voices(u8 track)
{
    do {
        if (shift_down(zWork) & 1) {
            wr8(zTrack, track);
            UpdateVoice(track);
        }
        track += 2;
    } while (shift_up(zVoiceBit) != 0);
}

/*
 * @routine SPC:0279 MainLoop
 * WHAT IT DOES: The driver's loop: takes the S-CPU's commands and, on every timer tick,
 * makes the DSP play.
 * HOW: Between ticks it only looks for commands. A tick first writes the six DSP
 * registers that belong to all voices, keys off and on last, so that all voices start
 * together with what the tick before worked out. Then the ports: levels if asked for,
 * else the voices of music and effects in ports 2 and 3 and, while a fade is followed,
 * its steps left in port 1. Every seventh tick steps the S-CPU's fades, unless sounds
 * are paused. TickTracks runs the clocks, and UpdateVoice each voice that sounds: a
 * music track only where no effect has the voice. The timer's count is only tested, so
 * ticks that pass during a long one are lost.
 * WAITS: for timer 0 and for commands.
 * Entry: nothing. Exit: never.
 */
_Noreturn void MainLoop(void)
{
    for (;;) {
        u8 k, free;

        if (PollCommand())
            continue;                   /* a song has started: from the top */
        if (rd8(COUNTER0) == 0)
            continue;

        for (k = SHADOWED_REGISTERS; k != 0; k--) {
            copy8(DSP_ADDRESS, DspShadowRegisters - 1 + k);
            copy8(DSP_DATA, rd8(DspShadowSources - 1 + k));
        }
        wr8(zKeyOff, 0);
        wr8(zKeyOn, 0);

        if (rd8(zFlags) & FLAG_REPORT)
            ReportLevels();
        else
            answer();
        if (rd16(zPausedMusic) == 0 && decrease(zFadeDivider) == 0) {
            wr8(zFadeDivider, FADE_TICKS);
            StepSoundFades();
        }
        TickTracks();

        wr8(zVoiceBit, 1);
        free = (u8)~rd8(zEffectVoices);
        wr8(zWork, free & rd8(zMusicVoices));
        update_voices(0);
        wr8(zVoiceBit, 1);
        copy8(zWork, zEffectVoices);
        update_voices(FIRST_EFFECT_TRACK);
    }
}

/* Lets a note go two ticks before the next event, unless it is tied to it. */
static void let_go_in_time(u8 track, u16 holds)
{
    u8 held;

    if (rd8(zTrackWait + track) != KEY_OFF_TICKS)
        return;
    held = rd8(holds);
    held &= rd8(zVoiceBit);
    if (held == 0)
        set_bits(zKeyOff, rd8(zVoiceBit));
}

/* The waits before a note's vibrato and tremolo. */
static void step_delays(u8 track)
{
    if (rd8(vVibratoDelayLeft + track) != 0)
        (void)decrease(vVibratoDelayLeft + track);
    if (rd8(vTremoloDelayLeft + track) != 0)
        (void)decrease(vTremoloDelayLeft + track);
}

/* One music tick of one track. */
static void tick_music_track(u8 track)
{
    wr8(zTrack, track);
    if (decrease(zTrackWait + track) == 0) {
        StepTrack(track);
    } else {
        u8 taken = rd8(zEffectVoices);

        if (taken & rd8(zVoiceBit))
            return;
        let_go_in_time(track, zMusicHold);
        step_delays(track);
    }
    StepTrackFades(track);
}

/* One effect tick of one track. */
static void tick_effect_track(u8 track)
{
    wr8(zTrack, track);
    if (decrease(zTrackWait + track) == 0) {
        StepTrack(track);
    } else {
        let_go_in_time(track, zEffectHold);
        step_delays(track);
    }
    StepTrackFades(track);
}

/* What the song's tempo adds to its clock: scaled by the S-CPU's ratio, 1 to 255. */
static u8 scaled_tempo(void)
{
    u8 ratio = rd8(zTempoScale + 1) ^ MIDDLE;
    u8 part = scale(rd8(zTempo + 1), ratio);

    if (rd8(zTempoScale + 1) & MIDDLE) {
        u16 sum = (u16)(part << 1);

        sum += rd8(zTempo + 1);
        return sum > 0xFF ? 0xFF : (u8)sum;
    }
    return part != 0 ? part : 1;
}

/* Adds to a clock; true when a tick is due: at every carry, or always in fast forward. */
static bool run_clock(u16 clock, u8 gain)
{
    u16 sum = (u16)(gain + rd8(clock));

    wr8(clock, (u8)sum);
    return rd8(zFlags) & FLAG_FAST || sum > 0xFF;
}

/*
 * @routine SPC:02F7 TickTracks
 * WHAT IT DOES: Runs the two clocks for one timer tick and, when one of them is full,
 * steps the song's tracks or the effects' by one tick of their own.
 * HOW: The song's clock gains the tempo as the S-CPU's ratio scales it: from $80 up the
 * tempo grows to its double, below it falls to its half. The effects' clock always
 * gains $78. In fast forward both tick every time. A track counts down to its next
 * event; at 0 StepTrack plays it, and two ticks before that the note is keyed off
 * unless the look-ahead found it tied. Between events the delays of vibrato and tremolo
 * count down, but for a music track whose voice an effect has taken neither these nor
 * the fades move. The tempo's own fade steps after the song's tracks.
 * WAITS: no.
 * Entry: nothing. Exit: nothing kept.
 */
void TickTracks(void)
{
    u8 track;

    if (run_clock(zMusicClock, scaled_tempo())) {
        track = 0;
        wr8(zVoiceBit, 1);
        copy8(zWork, zMusicVoices);
        do {
            if (shift_down(zWork) & 1)
                tick_music_track(track);
            track += 2;
        } while (shift_up(zVoiceBit) != 0);
        if (rd8(zTempoFadeTime) != 0) {
            u16 tempo;

            (void)decrease(zTempoFadeTime);
            tempo = rd16(zTempoStep);
            tempo += rd16(zTempo);
            wr16(zTempo, tempo);
        }
    }
    if (run_clock(zEffectClock, EFFECT_TEMPO)) {
        track = FIRST_EFFECT_TRACK;
        wr8(zVoiceBit, 1);
        copy8(zWork, zEffectVoices);
        do {
            if (shift_down(zWork) & 1)
                tick_effect_track(track);
            track += 2;
        } while (shift_up(zVoiceBit) != 0);
    }
}
