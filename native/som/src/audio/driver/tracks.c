/* tracks.c: reading a track: its events, and what lies ahead of them. */
#include "audio/driver/driver.h"

enum { NOTE_BASE = 10 };                /* a track's note 0 lies so far below that of data.note_pitches */

/* Starts a note's vibrato or tremolo afresh. One with a delay grows: its first three ways out are smaller. */
static void start_lfo(Lfo *l)
{
    if (!l->on)
        return;
    l->swing = (Swing){ .below = l->shape == SWING_BOTH, .size = 0 };
    l->timer = 1;
    l->delay_left = l->delay;
    l->growing = l->delay != 0 ? 3 : 0;
}

/* Strikes a note, one of the octave's twelve. */
static void play_note(Track *t, int semitone)
{
    Voice *voice = &driver.voices[t->voice];

    t->note = (u8)(t->octave * OCTAVE_NOTES + semitone + t->transpose - NOTE_BASE);
    t->pitch = WorkOutPitch(t, t->note);
    start_lfo(&t->vibrato);
    start_lfo(&t->tremolo);
    t->vibrato_pitch = 0;
    t->tremolo_level.size = 0;
    t->slide_step = 0;

    voice->volume_changed = voice->pitch_changed = true;
    voice->key_on = true;
    WriteInstrument(t);
}

/* Starts the slide the track has asked for, from where the note in hand is: at least 1 of the pitch at every tick. Where a
   rest stood between, a slide from before can have used the ticks up; it takes 256 then, as in the original. */
static void start_slide(Track *t)
{
    int from = t->pitch, to, size;

    if (t->slide_way == 0)
        return;
    if (t->slide_ticks == 0)
        t->slide_ticks = 256;
    t->note = (u8)(t->note + t->slide_way);
    to = WorkOutPitch(t, t->note);
    size = (to >= from ? to - from : from - to) / t->slide_ticks;
    if (size == 0)
        size = 1;
    t->slide_step = to >= from ? size : -size;
    t->slide_way = 0;
}

/*
 * @routine SPC:056D FindNextNote
 * WHAT IT DOES: Whether the track's next event is a tie, so that the note in hand must not be let go before it.
 * HOW: Follows the track as it will go, without changing anything. Jumps are only in songs; the converter sees to that.
 *
 * The original judges a jump on a pass wrongly: it looks up the passes and the pass to compare them with by the number of
 * the loop, not by the track. Only song 16 has such jumps, and there both ways on begin with a note or a rest, so the
 * answer is the same. The one exception is its track 3 at every fourth time round: there the original took the jump to a wrong
 * place, among whatever samples were left in the sound memory, and could hold one note two ticks longer. That is left out.
 */
static bool FindNextNote(const Track *t)
{
    const u8 *at = t->next;
    int loop = t->loop;

    for (;;) {
        u8 b = *at++;

        if (b < TRACK_COMMAND)
            return b >= NOTE_TIE && b < NOTE_REST;
        switch (b) {
        case COMMAND_END: case COMMAND_END_2: case COMMAND_END_3:
            return false;
        case COMMAND_END_LOOP:
            if (t->loops[loop].left == 1)
                loop = (loop + LOOPS - 1) % LOOPS;
            else
                at = t->loops[loop].start;
            break;
        case COMMAND_JUMP:
            at = track_link(at);
            break;
        case COMMAND_JUMP_ON_PASS:
            at = (u8)(t->passes + 1) == at[0] ? track_link(at + 1) : at + track_command_length(b);
            break;
        case COMMAND_JUMP_IF_ARMED:
            at = t->jump_armed ? track_link(at) : at + track_command_length(b);
            break;
        default:
            at += track_command_length(b);
            break;
        }
    }
}

/*
 * @routine SPC:03B1 StepTrack
 * @routine SPC:0562 ReadTrackByte
 * WHAT IT DOES: Plays a track's next event: carries out the commands before it, then strikes a note, goes on with one, or
 * rests. A song's note is dropped while an effect has its voice, and only its length counts.
 */
void StepTrack(Track *t)
{
    u8 b;

    while ((b = *t->next++) >= TRACK_COMMAND)
        if (RunTrackCommand(t, b))
            return;
    t->wait = data.note_lengths[b % NOTE_LENGTHS];
    t->tied = FindNextNote(t);
    if (b >= NOTE_REST)
        return;                         /* the note before has been let go already */
    if (b < NOTE_TIE) {
        if (!track_heard(t))
            return;
        play_note(t, b / NOTE_LENGTHS);
    }
    start_slide(t);
}
