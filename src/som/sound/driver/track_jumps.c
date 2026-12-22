/*
 * track_jumps.c: loops and jumps in a track.
 *
 * A track has four loop slots and uses them in a ring; its depth is the
 * number of the slot in use among those of all tracks. The addresses in the
 * commands are those the song was written for; zSongOffset moves them to
 * where it lies. Effects can loop, but the jumps are for the song alone: on
 * an effect's track they are read over.
 */
#include "driver.h"

enum { LOOP_SLOTS = 4 };

/*
 * @routine SPC:0905 JumpTrack
 * WHAT IT DOES: Sequence command $FA: goes on somewhere else in the song.
 * HOW: The address plus zSongOffset becomes the track's position.
 * WAITS: no.
 * Entry: X the track, A the address's low byte. Exit: X kept.
 */
void JumpTrack(u8 track, u8 param)
{
    u8 high;

    (void)ReadTrackByte(track);
    if (track >= FIRST_EFFECT_TRACK)
        return;
    high = rd8(zParam);
    wr16(zTrackPos + track, (u16)(word(param, high) + rd16(zSongOffset)));
}

/*
 * @routine SPC:0917 JumpOnPass
 * WHAT IT DOES: Sequence command $F9: jumps, but only the given time it is come by, so
 * that a repeat can end differently.
 * HOW: Counts the pass, one count for the whole track, and jumps when it is the one
 * named. ClearPass sets the count back.
 * WAITS: no.
 * Entry: X the track, A the pass. Exit: X kept.
 */
void JumpOnPass(u8 track, u8 pass)
{
    u8 now;

    wr8(zTemp + 2, pass);
    wr8(zTemp, ReadTrackByte(track));
    wr8(zTemp + 1, ReadTrackByte(track));
    if (track >= FIRST_EFFECT_TRACK)
        return;
    now = rd8(vLoopPass + track) + 1;
    wr8(vLoopPass + track, now);
    if (now == rd8(zTemp + 2)) {
        u16 to = rd16(zTemp);

        to += rd16(zSongOffset);
        wr16(zTrackPos + track, to);
    }
}

/*
 * @routine SPC:093A ClearPass
 * WHAT IT DOES: Sequence command $FC: starts counting passes for JumpOnPass afresh.
 * HOW: Clears the track's count. Nothing else does, a new song neither, so a sequence
 * has to give this command before the first jump that counts.
 * WAITS: no.
 * Entry: X the track. Exit: X kept.
 */
void ClearPass(u8 track)
{
    if (track < FIRST_EFFECT_TRACK)
        wr8(vLoopPass + track, 0);
}

/*
 * @routine SPC:0944 StartLoop
 * WHAT IT DOES: Sequence command $F0: starts a part that is played once more than its
 * parameter says, or for ever with 0.
 * HOW: Takes the next of the track's four slots, going round, and keeps the passes and
 * the place there.
 * WAITS: no.
 * Entry: X the track, zParam how often to go back. Exit: X kept.
 */
void StartLoop(u8 track)
{
    u8 slot, count;

    (void)increase(zLoopDepth + track);
    slot = (u8)(2 * track + LOOP_SLOTS);
    if (rd8(zLoopDepth + track) == slot)
        wr8(zLoopDepth + track, slot - LOOP_SLOTS);
    slot = rd8(zLoopDepth + track);
    count = rd8(zParam);
    if (count != 0)
        count++;
    wr8(vLoopsLeft + slot, count);
    copy16(vLoopStart + (u8)(2 * slot), zTrackPos + track);
}

/*
 * @routine SPC:096B EndLoop
 * WHAT IT DOES: Sequence command $F1: goes back to the start of the loop, or on when it
 * has been played often enough.
 * HOW: Counts the slot's passes down unless they are 0, for ever. After the last the
 * track goes back to the slot before, round the ring of four.
 * WAITS: no.
 * Entry: X the track. Exit: X kept.
 */
void EndLoop(u8 track)
{
    u8 slot = rd8(zLoopDepth + track);
    u8 left = rd8(vLoopsLeft + slot);

    if (left == 1) {
        slot = (u8)(2 * track - 1);
        (void)decrease(zLoopDepth + track);
        if (rd8(zLoopDepth + track) == slot)
            wr8(zLoopDepth + track, slot + LOOP_SLOTS);
        return;
    }
    if (left != 0)
        wr8(vLoopsLeft + slot, left - 1);
    copy16(zTrackPos + track, vLoopStart + (u8)(2 * slot));
}

/*
 * @routine SPC:0995 JumpIfArmed
 * WHAT IT DOES: Sequence command $FB: jumps if the S-CPU has asked for it, so that the
 * game can lead a song into another part.
 * HOW: ArmSongJump sets a bit for every music voice; the track that comes by takes its
 * own and jumps.
 * WAITS: no.
 * Entry: X the track, A the address's low byte. Exit: X kept.
 */
void JumpIfArmed(u8 track, u8 param)
{
    u8 armed, high;

    (void)ReadTrackByte(track);
    if (track >= FIRST_EFFECT_TRACK)
        return;
    armed = rd8(zVoiceBit);
    armed &= rd8(zJumpArmed);
    if (armed == 0)
        return;
    clear_bits(zJumpArmed, armed);
    high = rd8(zParam);
    wr16(zTrackPos + track, (u16)(word(param, high) + rd16(zSongOffset)));
}
