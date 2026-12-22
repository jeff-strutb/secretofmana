/*
 * song_levels.c: the sequence commands that work on the whole song: its
 * tempo and its volume.
 */
#include "driver.h"

/*
 * @routine SPC:0620 SetTempo
 * WHAT IT DOES: Sequence command $F3: sets the song's tempo at once.
 * HOW: What the clock gains every timer tick; ends a tempo fade. An effect's track
 * cannot set it.
 * WAITS: no.
 * Entry: X the track, A the tempo. Exit: X kept.
 */
void SetTempo(u8 track, u8 param)
{
    if (track >= FIRST_EFFECT_TRACK)
        return;
    wr8(zTempo + 1, param);
    wr8(zTempo, 0);
    wr8(zTempoFadeTime, 0);
}

/*
 * @routine SPC:062D FadeTempo
 * WHAT IT DOES: Sequence command $F4: moves the song's tempo to a new one over some
 * ticks.
 * HOW: The way there over the ticks, in 1/256, is added every music tick by TickTracks.
 * No ticks set it at once. An effect's track cannot fade the tempo, but the ticks are
 * stored before that is looked at, so the command there sets the song's last tempo fade
 * going again, an original bug.
 * WAITS: no.
 * Entry: X and zTrack the track, A the ticks. Exit: X kept.
 */
void FadeTempo(u8 track, u8 param)
{
    u8 target, now;

    wr8(zTempoFadeTime, param);
    target = ReadTrackByte(track);
    if (track >= FIRST_EFFECT_TRACK)
        return;
    if (rd8(zTempoFadeTime) == 0) {
        SetTempo(track, target);
        return;
    }
    now = rd8(zTempo + 1);
    if (now == target) {
        wr8(zTempoFadeTime, 0);
        return;
    }
    divide_way(now, target, rd8(zTempoFadeTime));
    track = rd8(zTrack);
    if (target < now)
        negate16(zTemp);
    wr16(zTempoStep, rd16(zTemp));
}

/*
 * @routine SPC:0665 SetSongVolume
 * WHAT IT DOES: Sequence command $F8: sets the volume of the whole song.
 * HOW: Every music voice is scaled by it when its volume is next worked out, but for
 * those that play the instrument SetFullVolumeInstrument names.
 * WAITS: no.
 * Entry: A the volume. Exit: X kept.
 */
void SetSongVolume(u8 param)
{
    wr8(zSongVolume, param);
}

/*
 * @routine SPC:09B4 SetFullVolumeInstrument
 * WHAT IT DOES: Sequence command $FD: names one instrument that keeps its full volume
 * when the song turns itself down.
 * HOW: UpdateVoice leaves zSongVolume out for it. An effect's track cannot set it.
 * WAITS: no.
 * Entry: X the track, A the instrument. Exit: X kept.
 */
void SetFullVolumeInstrument(u8 track, u8 param)
{
    if (track < FIRST_EFFECT_TRACK)
        wr8(vFullVolumeInstrument, param);
}
