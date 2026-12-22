/*
 * sound_fades.c: what the S-CPU sets for all music from outside: its volume,
 * tempo ratio and pitch ratio, each at once or as a fade.
 *
 * A command's first parameter holds the target in its lower half and the
 * time in its upper: 16 to 240 steps of seven timer ticks, 0 for at once.
 */
#include "driver.h"

enum { TIME_BITS = 0xF0, RATIO_BITS = 0x07, RATIO_DOWN = 0x08, RATIO_STEP = 18 };

/* The step of a fade from one value to another over zParam1's time. It is at least 1
   without the test: the time is 240 at most and the way 1 at least. */
static u16 work_out_step(u8 from, u8 to)
{
    divide_way(from, to, rd8(zParam1));
    if (rd16(zTemp) == 0)
        (void)increase(zTemp);
    if (to < from)
        negate16(zTemp);
    return rd16(zTemp);
}

/*
 * @routine SPC:100F FadeMusicAndReport
 * WHAT IT DOES: Command $83: sets or fades the music's volume, and lets the S-CPU follow
 * the fade in port 1.
 * HOW: Sets the flag MainLoop looks at; falls into SetMusicVolume.
 * WAITS: no.
 * Entry: zParam1. Exit: nothing kept.
 */
void FadeMusicAndReport(void)
{
    set_bits(zFlags, FLAG_FOLLOW_FADE);
    SetMusicVolume();
}

/*
 * @routine SPC:1011 SetMusicVolume
 * WHAT IT DOES: Command $80: sets the music's volume, or starts a fade to it.
 * HOW: The target is 0 to 15 times 17. The time is answered in port 1 as well. A fade
 * that is there already is set at once. StepSoundFades does the rest.
 * WAITS: no.
 * Entry: zParam1 the target and the time. Exit: nothing kept.
 */
void SetMusicVolume(void)
{
    u8 target = rd8(zParam1);
    u8 time, now;

    (void)keep_bits(zParam1, TIME_BITS);
    wr8(zParam2, (u8)((target & 0x0F) * 0x11));
    copy8(PORT1, zParam1);
    target = rd8(zParam2);
    time = rd8(zParam1);
    wr8(zMusicVolumeFadeTime, time);
    if (time != 0) {
        now = rd8(zMusicVolume + 1);
        if (now != target) {
            wr16(zMusicVolumeStep, work_out_step(now, target));
            wr8(zMusicVolume, 0);
            return;
        }
        wr8(zMusicVolumeFadeTime, 0);
    }
    wr8(zMusicVolume + 1, target);
    wr8(zMusicVolume, 0);
    wr8(zMusicVolumeStep + 1, 0);
    wr8(zMusicVolumeStep, 0);
    set_bits(zVolumeChanged, rd8(zMusicVoices));
}

/* A ratio out of zParam1's lower half: 0 the middle, 1 to 7 up from it by 18 each,
   8 the middle again, 9 to 15 up from 0 by 18 each. */
static u8 read_ratio(void)
{
    u8 ratio = rd8(zParam1) & RATIO_BITS;

    if (ratio != 0) {
        if (rd8(zParam1) & RATIO_DOWN)
            ratio--;
        ratio *= RATIO_STEP;
        if (rd8(zParam1) & RATIO_DOWN)
            return ratio;
    }
    return ratio ^ MIDDLE;
}

/*
 * @routine SPC:1066 SetTempoScale
 * WHAT IT DOES: Command $86: plays the music faster or slower than it was written, at
 * once or over some time.
 * HOW: 1 to 7 are faster, the last nearly twice as fast; 9 to 15 slower, from half the
 * tempo up; 0 and 8 the tempo as written. The effects' clock is not touched.
 * WAITS: no.
 * Entry: zParam1 the ratio and the time. Exit: nothing kept.
 */
void SetTempoScale(void)
{
    u8 target, time, now;

    wr8(zParam2, read_ratio());
    (void)keep_bits(zParam1, TIME_BITS);
    target = rd8(zParam2);
    time = rd8(zParam1);
    wr8(zTempoScaleFadeTime, time);
    if (time != 0) {
        now = rd8(zTempoScale + 1);
        if (now != target) {
            wr16(zTempoScaleStep, work_out_step(now, target));
            wr8(zTempoScale, 0);
            return;
        }
        wr8(zTempoScaleFadeTime, 0);
    }
    wr8(zTempoScale + 1, target);
    wr8(zTempoScale, 0);
    wr8(zTempoScaleStep + 1, 0);
    wr8(zTempoScaleStep, 0);
}

/*
 * @routine SPC:10C0 SetPitchScale
 * WHAT IT DOES: Command $89: plays the music higher or lower than it was written, at
 * once or over some time.
 * HOW: The ratio is SetTempoScale's: up to nearly an octave higher, or down to an octave
 * lower. The command's own byte is raised by one first, which nothing reads.
 * WAITS: no.
 * Entry: zParam1 the ratio and the time. Exit: nothing kept.
 */
void SetPitchScale(void)
{
    u8 target, time, now;

    (void)increase(zCommand);
    wr8(zParam2, read_ratio());
    (void)keep_bits(zParam1, TIME_BITS);
    target = rd8(zParam2);
    time = rd8(zParam1);
    wr8(zPitchScaleFadeTime, time);
    if (time != 0) {
        now = rd8(zPitchScale + 1);
        if (now != target) {
            wr16(zPitchScaleStep, work_out_step(now, target));
            wr8(zPitchScale, 0);
            return;
        }
        wr8(zPitchScaleFadeTime, 0);
    }
    wr8(zPitchScale + 1, target);
    wr8(zPitchScale, 0);
    wr8(zPitchScaleStep + 1, 0);
    wr8(zPitchScaleStep, 0);
    set_bits(zPitchChanged, rd8(zMusicVoices));
}

/* One step of a fade; true when it changed the value's high byte. */
static bool step(u16 time, u16 level, u16 by)
{
    u16 sum;
    bool changed;

    if (rd8(time) == 0)
        return false;
    (void)decrease(time);
    sum = rd16(by);
    sum += rd16(level);
    changed = high_byte(sum) != rd8((u16)(level + 1));
    wr16(level, sum);
    return changed;
}

/*
 * @routine SPC:13E5 StepSoundFades
 * WHAT IT DOES: One step of the fades the S-CPU has started: music volume, tempo ratio,
 * pitch ratio.
 * HOW: A fade adds its step while it has steps left. A new volume or pitch marks all of
 * the music's voices.
 * WAITS: no.
 * Entry: nothing. Exit: nothing kept.
 */
void StepSoundFades(void)
{
    if (step(zMusicVolumeFadeTime, zMusicVolume, zMusicVolumeStep))
        set_bits(zVolumeChanged, rd8(zMusicVoices));
    if (rd8(zTempoScaleFadeTime) != 0) {
        u16 ratio;

        (void)decrease(zTempoScaleFadeTime);
        ratio = rd16(zTempoScaleStep);
        ratio += rd16(zTempoScale);
        wr16(zTempoScale, ratio);
    }
    if (step(zPitchScaleFadeTime, zPitchScale, zPitchScaleStep))
        set_bits(zPitchChanged, rd8(zMusicVoices));
}
