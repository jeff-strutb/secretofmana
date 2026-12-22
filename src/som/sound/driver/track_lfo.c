/*
 * track_lfo.c: the sequence commands for vibrato, tremolo and the pan loop.
 *
 * Vibrato and tremolo jump between the note and one or two levels beside
 * it. Their depth byte holds the depth in bits 0 to 5 and the shape in bits
 * 6 and 7: $00 and $80 to below the note (or quieter) and back, $40 to above
 * (or louder) and back, $C0 to above and below in turn. The pan loop is
 * a slope that turns round.
 */
#include "driver.h"

/*
 * @routine SPC:0737 SetVibrato
 * WHAT IT DOES: Sequence command $D7: gives a track a vibrato.
 * HOW: Delay, rate plus one and depth are kept; the first turn comes with the next tick
 * once the delay is over, and the note after starts it afresh. Falls into StopVibrato
 * to store the depth.
 * WAITS: no.
 * Entry: X the track, A the delay. Exit: X kept.
 */
void SetVibrato(u8 track, u8 param)
{
    wr8(vVibratoDelay + track, param);
    wr8(vVibratoRate + track, ReadTrackByte(track) + 1);
    wr8(vVibratoTimer + track, 1);
    StopVibrato(track, ReadTrackByte(track));
}

/*
 * @routine SPC:0749 StopVibrato
 * WHAT IT DOES: Sequence command $D8: ends a track's vibrato.
 * HOW: The depth becomes A, which is 0 for a command without parameters. What the
 * vibrato adds to the pitch at that moment stays until the next note.
 * WAITS: no.
 * Entry: X the track, A the depth. Exit: X kept.
 */
void StopVibrato(u8 track, u8 param)
{
    wr8(vVibratoDepth + track, param);
}

/*
 * @routine SPC:074D SetTremolo
 * WHAT IT DOES: Sequence command $D9: gives a track a tremolo.
 * HOW: As SetVibrato does; falls into StopTremolo to store the depth.
 * WAITS: no.
 * Entry: X the track, A the delay. Exit: X kept.
 */
void SetTremolo(u8 track, u8 param)
{
    wr8(vTremoloDelay + track, param);
    wr8(vTremoloRate + track, ReadTrackByte(track) + 1);
    wr8(vTremoloTimer + track, 1);
    StopTremolo(track, ReadTrackByte(track));
}

/*
 * @routine SPC:075F StopTremolo
 * WHAT IT DOES: Sequence command $DA: ends a track's tremolo.
 * HOW: The depth becomes A, which is 0 for a command without parameters. What the
 * tremolo does to the volume at that moment stays until the next note.
 * WAITS: no.
 * Entry: X the track, A the depth. Exit: X kept.
 */
void StopTremolo(u8 track, u8 param)
{
    wr8(vTremoloDepth + track, param);
}

/*
 * @routine SPC:0763 SetPanLoop
 * WHAT IT DOES: Sequence command $DB: makes a track wander from side to side.
 * HOW: Ticks for one way, plus one, and a depth whose bit 7 makes it start to the left.
 * The step is the depth over the ticks in 1/256, and the depth itself in 1/256 from 128
 * ticks up; at least 1. The first way is half as long, so that the loop swings evenly
 * about the track's pan. The level starts at 0.
 * WAITS: no.
 * Entry: X and zTrack the track, A the ticks. Exit: X kept.
 */
void SetPanLoop(u8 track, u8 param)
{
    u8 ticks = param + 1;
    u8 depth, size;

    wr8(vPanLoopRate + track, ticks);
    ticks = ticks == 0 ? 0x80 : ticks >> 1;         /* 0 is 256 */
    if (ticks == 0)
        ticks = 1;
    wr8(vPanLoopTimer + track, ticks);

    depth = ReadTrackByte(track);
    size = rd8(zParam) & 0x7F;
    if (depth & 0x80)
        size ^= 0x7F;
    wr8(zTemp, size);
    if (ticks & 0x80) {
        wr8(zTemp + 1, 0);
    } else {
        Division d = divide(rd8(zTemp), ticks);

        wr8(zTemp + 1, d.quotient);
        d = divide(word(0, d.remainder), ticks);
        wr8(zTemp, d.quotient);
        if (rd16(zTemp) == 0)
            (void)increase(zTemp);
    }
    if (depth & 0x80)
        negate16(zTemp);
    track = rd8(zTrack);
    copy16(vPanLoopStep + track, zTemp);
    StopPanLoop(track, rd8(zParam));
}

/*
 * @routine SPC:07B4 StopPanLoop
 * WHAT IT DOES: Sequence command $DC: ends a track's pan loop.
 * HOW: The depth becomes A, which is 0 for a command without parameters, and the level
 * goes back to the middle. SetPanLoop falls in here to store its depth.
 * WAITS: no.
 * Entry: X the track, A the depth. Exit: X kept.
 */
void StopPanLoop(u8 track, u8 param)
{
    wr8(vPanLoopDepth + track, param);
    wr8(vPanLoopLevel + track, 0);
    wr8(vPanLoopLevel + 1 + track, 0);
}
