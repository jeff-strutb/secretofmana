/*
 * tracks.c: reading a track: its notes, its commands, what lies ahead, and
 * its end.
 *
 * A byte below $B4 is a note: over 15 the semitone, the rest its length in
 * NoteLengths. Up to $C2 it is a tie and up to $D1 a rest, with their
 * lengths. $D2 to $FF are commands.
 */
#include "driver.h"

enum { NOTE_BASE = 10 };        /* a track's semitone 0 lies so far below the table's */

/* Starts a note's vibrato or tremolo afresh. Depth, delay and what follows them
   are a tremolo's one byte after a vibrato's. */
static void start_lfo(u8 track)
{
    u8 depth = rd8(vVibratoDepth + track);
    u8 delay;

    if (depth != 0) {
        wr8(vVibratoSwing + track, depth >= LFO_BOTH ? 0x80 : 0);
        wr8(vVibratoTimer + track, 1);
        delay = rd8(vVibratoDelay + track);
        wr8(vVibratoDelayLeft + track, delay);
        wr8(vVibratoGrowth + track, delay != 0 ? LFO_GROWTH : 0);
    }
    depth = rd8(vTremoloDepth + track);
    if (depth != 0) {
        wr8(vTremoloSwing + track, depth >= LFO_BOTH ? 0x80 : 0);
        wr8(vTremoloTimer + track, 1);
        delay = rd8(vTremoloDelay + track);
        wr8(vTremoloDelayLeft + track, delay);
        wr8(vTremoloGrowth + track, delay != 0 ? LFO_GROWTH : 0);
    }
}

/* Plays the note in zParam. */
static void play_note(u8 track)
{
    Division d = divide(rd8(zParam), NOTE_LENGTHS);
    u8 note, taken;

    wr8(zParam, d.quotient);
    track = rd8(zTrack);
    note = (u8)(rd8(zOctave + track) * 12);
    note += rd8(zParam);
    note += rd8(vTranspose + track);
    note -= NOTE_BASE;
    wr8(vNote + track, note);
    WorkOutPitch(track, note);
    copy16(vPitch + track, zPitch);

    start_lfo(track);
    wr8(vVibratoPitch + track, 0);
    wr8(vVibratoPitch + 1 + track, 0);
    wr8(vTremoloLevel + track, 0);
    wr8(vSlideStep + track, 0);
    wr8(vSlideStep + 1 + track, 0);

    if (track < FIRST_EFFECT_TRACK) {
        taken = rd8(zEffectVoices);
        if (taken & rd8(zVoiceBit))
            return;
    }
    set_bits(zVolumeChanged, rd8(zVoiceBit));
    set_bits(zPitchChanged, rd8(zVoiceBit));
    set_bits(zKeyOn, rd8(zVoiceBit));
    WriteInstrument(track);
}

/* Starts the slide a track has asked for, from the pitch of the note in hand. */
static void start_slide(u8 track)
{
    u8 way = rd8(vSlideInterval + track);
    u8 ticks;
    u16 from, to;
    bool up;

    if (way == 0)
        return;
    way += rd8(vNote + track);
    wr8(vNote + track, way);
    WorkOutPitch(track, way);

    copy16(zTemp, vPitch + track);
    to = rd16(zPitch);
    from = rd16(zTemp);
    up = to >= from;
    wr16(zTemp, to - from);
    if (!up)
        negate16(zTemp);
    ticks = rd8(vSlideTime + track);
    if (ticks == 0) {                   /* 256 */
        copy8(zTemp, zTemp + 1);
        wr8(zTemp + 1, 0);
    } else {
        Division d = divide(rd8(zTemp + 1), ticks);

        wr8(zTemp + 1, d.quotient);
        d = divide(word(rd8(zTemp), d.remainder), ticks);
        wr8(zTemp, d.quotient);
    }
    if (rd16(zTemp) == 0)
        (void)increase(zTemp);
    if (!up)
        negate16(zTemp);
    track = rd8(zTrack);
    copy16(vSlideStep + track, zTemp);
    wr8(vSlideInterval + track, 0);
}

/*
 * @routine SPC:03B1 StepTrack
 * WHAT IT DOES: Plays a track's next event: carries out the commands before it, then
 * strikes a note, goes on with one, or rests.
 * HOW: Commands run until a note, tie or rest comes, or the track ends. The event's
 * length sets the wait, and FindNextNote tells whether the note will be tied. A rest
 * needs nothing more: the note before it has been keyed off already. A note sets the
 * pitch from octave, semitone and transposition, starts vibrato and tremolo afresh and
 * marks the voice for the next tick; a song's note is dropped while an effect has its
 * voice, and only its length counts. After a note or a tie a slide the track has asked
 * for starts: the way to the new pitch over its ticks, at least 1 each.
 * WAITS: no.
 * Entry: X and zTrack the track, zVoiceBit its voice. Exit: X kept.
 */
void StepTrack(u8 track)
{
    u8 b, taken;

    for (;;) {
        b = ReadTrackByte(track);
        if (b < TRACK_COMMAND)
            break;
        if (RunTrackCommand(track, b))
            return;
    }
    track = rd8(zTrack);
    copy8(zTrackWait + track, NoteLengths + b % NOTE_LENGTHS);
    FindNextNote(track);

    if (rd8(zParam) < NOTE_TIE) {
        if (track < FIRST_EFFECT_TRACK) {
            taken = rd8(zEffectVoices);
            if (taken & rd8(zVoiceBit))
                return;
        }
        play_note(track);
    } else if (rd8(zParam) >= NOTE_REST) {
        return;
    }
    start_slide(track);
}

/*
 * @routine SPC:054E RunTrackCommand
 * WHAT IT DOES: Carries out one sequence command, $D2 to $FF.
 * HOW: The routine's address from TrackCommands is pushed, and the RET of ReadTrackByte
 * goes to it with the command's first parameter in A; a command without parameters gets
 * 0 there, which the commands that switch something off use. EndTrack drops the return
 * address and goes back to the caller of StepTrack.
 * WAITS: no.
 * Entry: X and zTrack the track, A the command, carry set, zVoiceBit the voice. Exit: X
 * kept; true when the track ended.
 */
bool RunTrackCommand(u8 track, u8 command)
{
    u8 which = command - TRACK_COMMAND;
    u8 param = 0;

    (void)rd16_high_first(TrackCommands + 2 * which);
    if (rd8(TrackCommandLengths + which) != 0)
        param = ReadTrackByte(track);
    switch (command) {
    case 0xD2: SetTrackVolume(track, param); break;
    case 0xD3: FadeTrackVolume(track, param); break;
    case 0xD4: SetTrackPan(track, param); break;
    case 0xD5: FadeTrackPan(track, param); break;
    case 0xD6: SetSlide(track, param); break;
    case 0xD7: SetVibrato(track, param); break;
    case 0xD8: StopVibrato(track, param); break;
    case 0xD9: SetTremolo(track, param); break;
    case 0xDA: StopTremolo(track, param); break;
    case 0xDB: SetPanLoop(track, param); break;
    case 0xDC: StopPanLoop(track, param); break;
    case 0xDD: SetNoiseFrequency(track, param); break;
    case 0xDE: NoiseOn(track); break;
    case 0xDF: NoiseOff(track); break;
    case 0xE0: PitchModOn(track); break;
    case 0xE1: PitchModOff(track); break;
    case 0xE2: EchoOn(track); break;
    case 0xE3: EchoOff(track); break;
    case 0xE4: SetOctave(track, param); break;
    case 0xE5: RaiseOctave(track); break;
    case 0xE6: LowerOctave(track); break;
    case 0xE7: SetTranspose(track, param); break;
    case 0xE8: AddTranspose(track, param); break;
    case 0xE9: SetDetune(track, param); break;
    case 0xEA: SetInstrument(track, param); break;
    case 0xEB: SetAttack(track, param); break;
    case 0xEC: SetDecay(track, param); break;
    case 0xED: SetSustainLevel(track, param); break;
    case 0xEE: SetSustainRate(track, param); break;
    case 0xEF: ResetEnvelope(track); break;
    case 0xF0: StartLoop(track); break;
    case 0xF1: EndLoop(track); break;
    case 0xF3: SetTempo(track, param); break;
    case 0xF4: FadeTempo(track, param); break;
    case 0xF5: SkipCommandF5(); break;
    case 0xF6: SkipCommandF6(track); break;
    case 0xF7: SkipCommandF7(track); break;
    case 0xF8: SetSongVolume(param); break;
    case 0xF9: JumpOnPass(track, param); break;
    case 0xFA: JumpTrack(track, param); break;
    case 0xFB: JumpIfArmed(track, param); break;
    case 0xFC: ClearPass(track); break;
    case 0xFD: SetFullVolumeInstrument(track, param); break;
    default: return EndTrack(track);    /* $F2, $FE and $FF */
    }
    return false;
}

/*
 * @routine SPC:0562 ReadTrackByte
 * WHAT IT DOES: Reads a track's next byte.
 * HOW: Moves the track's position on. Its RET is also the one RunTrackCommand jumps
 * with.
 * WAITS: no.
 * Entry: X the track. Exit: A the byte, zParam too; X and Y kept.
 */
u8 ReadTrackByte(u8 track)
{
    u8 b = rd8(rd16(zTrackPos + track));

    wr8(zParam, b);
    if (increase(zTrackPos + track) == 0)
        (void)increase(zTrackPos + 1 + track);
    return b;
}

/* The look-ahead takes a jump whose address lies so far from zPointer. */
static void peek_jump(u8 offset)
{
    u8 low = rd8((u16)(rd16(zPointer) + offset));
    u8 high = rd8((u16)(rd16(zPointer) + (u8)(offset + 1)));

    wr16(zPointer, (u16)(word(low, high) + rd16(zSongOffset)));
}

/* It comes to the end of a loop: back to its start, or out of it. */
static void peek_end_loop(u8 track)
{
    u8 slot = rd8(zPeekDepth);
    u8 left = rd8(vLoopsLeft + slot);

    if (left == 1) {
        (void)decrease(zPeekDepth);
        if (rd8(zPeekDepth) == (u8)(2 * track - 1))
            wr8(zPeekDepth, rd8(zPeekDepth) + 4);
        return;
    }
    copy8(zPointer, vLoopStart + (u8)(2 * slot));
    copy8(zPointer + 1, vLoopStart + 1 + (u8)(2 * slot));
}

static void peek_over(u8 bytes)
{
    while (bytes-- != 0)
        (void)increase16(zPointer);
}

/*
 * @routine SPC:056D FindNextNote
 * WHAT IT DOES: Looks ahead for the track's next note, tie or rest, to know whether the
 * note in hand must be let go before it.
 * HOW: Follows the sequence with zPointer and zPeekDepth, which start as copies of the
 * track's own: jumps and loops are taken as the track will take them, other commands
 * stepped over. A tie puts the voice in the hold mask of music or effects; a note, a
 * rest or the end of the track takes it out. A jump that depends on the pass is judged
 * wrongly: both the count of passes and the pass to compare it with are looked up at
 * the loop slot's number, not at the track and the next byte. That is right only for
 * the first track outside its first loop, an original bug that can hold a note too long
 * or cut it short.
 * WAITS: no.
 * Entry: X the track, zVoiceBit its voice. Exit: X kept.
 */
void FindNextNote(u8 track)
{
    u8 b, voice;

    wr16(zPointer, rd16(zTrackPos + track));
    copy8(zPeekDepth, zLoopDepth + track);
    for (;;) {
        b = rd8(rd16(zPointer));
        if (b < TRACK_COMMAND)
            break;
        (void)increase16(zPointer);
        if (b == COMMAND_END)
            break;
        if (b == COMMAND_JUMP) {
            peek_jump(0);
        } else if (b == COMMAND_END_LOOP) {
            peek_end_loop(track);
        } else if (b == COMMAND_JUMP_ON_PASS) {
            u8 slot = rd8(zPeekDepth);
            u8 pass = rd8(vLoopPass + slot) + 1;

            if (pass == rd8((u16)(rd16(zPointer) + slot)))
                peek_jump(slot + 1);
            else
                peek_over(3);
        } else if (b == COMMAND_JUMP_IF_ARMED) {
            u8 armed = rd8(zVoiceBit);

            armed &= rd8(zJumpArmed);
            if (armed != 0)
                peek_jump(0);
            else
                peek_over(2);
        } else {
            peek_over(rd8(TrackCommandLengths + b - TRACK_COMMAND));
        }
    }
    voice = rd8(zVoiceBit);
    if (b >= NOTE_TIE && b < NOTE_REST)
        set_bits(track < FIRST_EFFECT_TRACK ? zMusicHold : zEffectHold, voice);
    else
        clear_bits(track < FIRST_EFFECT_TRACK ? zMusicHold : zEffectHold, voice);
}

/*
 * @routine SPC:06B0 SkipCommandF6
 * WHAT IT DOES: Sequence command $F6: nothing; its two parameters are read over.
 * HOW: Reads the second; the first has been read already.
 * WAITS: no.
 * Entry: X the track. Exit: X kept.
 */
void SkipCommandF6(u8 track)
{
    (void)ReadTrackByte(track);
}

/*
 * @routine SPC:06B3 SkipCommandF5
 * WHAT IT DOES: Sequence command $F5: nothing; its parameter has been read already.
 * HOW: Returns.
 * WAITS: no.
 * Entry: nothing. Exit: X kept.
 */
void SkipCommandF5(void)
{
}

/*
 * @routine SPC:0733 SkipCommandF7
 * WHAT IT DOES: Sequence command $F7: nothing; its two parameters are read over.
 * HOW: Reads the second, as SkipCommandF6 does.
 * WAITS: no.
 * Entry: X the track. Exit: X kept.
 */
void SkipCommandF7(u8 track)
{
    (void)ReadTrackByte(track);
}

/*
 * @routine SPC:09BC EndTrack
 * WHAT IT DOES: Sequence commands $F2, $FE and $FF: ends the track.
 * HOW: Its voice leaves the voices of music or effects, and for an effect the voice is
 * marked as playing none, so that the song's track is heard there again from its next
 * note on. Noise, pitch modulation and echo are taken from it. Two pops drop the way
 * back into StepTrack, which would read on.
 * WAITS: no.
 * Entry: X the track, zVoiceBit its voice; the return address into StepTrack on the
 * stack. Exit: to the caller of StepTrack; X kept. The C hands back true.
 */
bool EndTrack(u8 track)
{
    u8 voice = rd8(zVoiceBit);

    if (track < FIRST_EFFECT_TRACK) {
        clear_bits(zMusicVoices, voice);
    } else {
        clear_bits(zEffectVoices, voice);
        wr8(vVoiceEffect + voice_of(track), NONE);
    }
    NoiseOff(track);
    PitchModOff(track);
    EchoOff(track);
    return true;
}
