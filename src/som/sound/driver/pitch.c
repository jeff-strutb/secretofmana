/*
 * pitch.c: from a note to a DSP pitch.
 */
#include "driver.h"

enum { SEMITONES = 12, TABLE_OCTAVE = 4 };

/*
 * @routine SPC:04ED WorkOutPitch
 * WHAT IT DOES: Works out the DSP pitch of a note as the track's instrument is tuned.
 * HOW: The note divided by twelve gives octave and semitone. The semitone's pitch in
 * NoteFrequencies is multiplied by the instrument's 16-bit fraction, whose first byte
 * the track's detune is added to; below one half the semitone's pitch itself is added,
 * so that the factor runs from a half to one and a half. The table stands for octave 4:
 * the result is doubled or halved once for each octave from there. The test for a
 * negative octave never holds, since a byte over twelve is 21 at most.
 * WAITS: no.
 * Entry: X and zTrack the track, A the note in semitones. Exit: zPitch the pitch; X
 * kept.
 */
void WorkOutPitch(u8 track, u8 note)
{
    Division d = divide(note, SEMITONES);
    u8 entry = (u8)(d.remainder << 1);
    u8 semitone_high, tuning, fine, at;
    u16 pitch;

    track = rd8(zTrack);
    wr8(zWork2, d.quotient);
    copy8(zSemitone, NoteFrequencies + entry);
    semitone_high = rd8(NoteFrequencies + 1 + entry);
    wr8(zSemitone + 1, semitone_high);
    tuning = rd8(vTuning + track);
    tuning += rd8(vDetune + track);
    wr16(zPitch, (u16)(semitone_high * tuning));
    pitch = scale(rd8(zSemitone), tuning);
    pitch += rd16(zPitch);
    wr16(zPitch, pitch);
    fine = rd8(vTuning + 1 + track);
    if (fine != 0) {
        pitch = scale(high_byte(pitch), fine);
        pitch += rd16(zPitch);
    } else {
        pitch = word(rd8(zPitch), high_byte(pitch));
    }
    if (!(tuning & 0x80))
        pitch += rd16(zSemitone);
    wr16(zPitch, pitch);

    at = TABLE_OCTAVE;
    if (rd8(zWork2) & 0x80) {
        halve16(zPitch);
        at--;
    } else if (at < rd8(zWork2)) {
        do {
            double16(zPitch);
            at++;
        } while (at != rd8(zWork2));
        return;
    }
    while (at != rd8(zWork2)) {
        halve16(zPitch);
        at--;
    }
}
