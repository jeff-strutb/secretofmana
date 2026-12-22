/*
 * track_levels.c: the sequence commands that set or fade a track's volume
 * and pan.
 */
#include "driver.h"

/*
 * @routine SPC:0668 SetTrackVolume
 * WHAT IT DOES: Sequence command $D2: sets a track's volume at once.
 * HOW: Ends a volume fade. The voice is not marked, so it is heard with the next note
 * or whatever else changes the volume.
 * WAITS: no.
 * Entry: X the track, A the volume. Exit: X kept.
 */
void SetTrackVolume(u8 track, u8 param)
{
    wr8(vVolume + 1 + track, param);
    wr8(vVolume + track, 0);
    wr8(vVolumeFadeTime + track, 0);
}

/*
 * @routine SPC:0674 FadeTrackVolume
 * WHAT IT DOES: Sequence command $D3: moves a track's volume to a new one over some
 * ticks.
 * HOW: The way there over the ticks, in 1/256, is added every tick by StepTrackFades.
 * No ticks set it at once.
 * WAITS: no.
 * Entry: X and zTrack the track, A the ticks. Exit: X kept.
 */
void FadeTrackVolume(u8 track, u8 param)
{
    u8 target, now;

    wr8(zTemp, param);
    wr8(vVolumeFadeTime + track, param);
    target = ReadTrackByte(track);
    if (rd8(zTemp) == 0) {
        SetTrackVolume(track, target);
        return;
    }
    now = rd8(vVolume + 1 + track);
    if (now == target) {
        wr8(vVolumeFadeTime + track, 0);
        return;
    }
    divide_way(now, target, rd8(zTemp));
    track = rd8(zTrack);
    if (target < now)
        negate16(zTemp);
    copy16(vVolumeStep + track, zTemp);
}

/* Sets a song track's pan and ends its fade. */
static void set_pan(u8 track, u8 pan)
{
    wr8(vPan + 1 + track, pan);
    wr8(vPan + track, 0);
    wr8(vPanFadeTime + track, 0);
}

/*
 * @routine SPC:06B4 SetTrackPan
 * WHAT IT DOES: Sequence command $D4: sets a track's pan at once; an effect's is moved
 * from where the S-CPU put it.
 * HOW: 0 is left, $80 the middle, $FF right. For an effect the value's distance from
 * the middle is added to the pan, up to $FF. To the left the distance is turned round
 * once too often before it is added: only a sum past $FF is kept, and anything else
 * becomes 0, so that most values to the left put the effect hard left, an original bug.
 * WAITS: no.
 * Entry: X the track, A the pan. Exit: X kept.
 */
void SetTrackPan(u8 track, u8 param)
{
    u16 pan;

    if (track < FIRST_EFFECT_TRACK) {
        set_pan(track, param);
        return;
    }
    if (param >= MIDDLE) {
        pan = param - MIDDLE;
        pan += rd8(vPan + 1 + track);
        if (pan > 0xFF)
            pan = 0xFF;
    } else {
        pan = MIDDLE - param;
        pan += rd8(vPan + 1 + track);
        if (pan <= 0xFF)
            pan = 0;
    }
    wr8(vPan + 1 + track, (u8)pan);
}

/*
 * @routine SPC:06E4 FadeTrackPan
 * WHAT IT DOES: Sequence command $D5: moves a track's pan to a new place over some
 * ticks.
 * HOW: As FadeTrackVolume does. No ticks set it at once, for an effect as well as for
 * the song.
 * WAITS: no.
 * Entry: X and zTrack the track, A the ticks. Exit: X kept.
 */
void FadeTrackPan(u8 track, u8 param)
{
    u8 target, now;

    wr8(zTemp, param);
    wr8(vPanFadeTime + track, param);
    target = ReadTrackByte(track);
    if (rd8(zTemp) == 0) {
        set_pan(track, target);
        return;
    }
    now = rd8(vPan + 1 + track);
    if (now == target) {
        wr8(vPanFadeTime + track, 0);
        return;
    }
    divide_way(now, target, rd8(zTemp));
    track = rd8(zTrack);
    if (target < now)
        negate16(zTemp);
    copy16(vPanStep + track, zTemp);
}
