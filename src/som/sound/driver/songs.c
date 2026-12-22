/*
 * songs.c: starting a song.
 */
#include "driver.h"

enum {
    KEY_OFF_WAIT = 0x40,                /* 8 ms in timer 0's 125 us */
    LOAD_ONLY = 0x08                    /* the last kind of the transfer: do not start the song */
};

/* Answers the S-CPU's count and waits for it to go on. */
static void answer(u8 count)
{
    wr8(PORT0, count);
    while (rd8(PORT0) == count)
        ;
}

/*
 * @routine SPC:0CF1 PlaySong
 * WHAT IT DOES: Command 1: stops everything, takes a new song from the S-CPU and starts
 * it.
 * HOW: Every voice is keyed off, and 8 ms are given to that. Then the S-CPU sends, a
 * word at a time, the echo's delay and volume, and its feedback and filter; the new
 * echo buffer is begun with them, and is finished once ReceiveTransfer has taken the
 * song, its samples and its tables. All that the sounds before left is cleared: voices,
 * masks, ratios, the song's own volume. Muted voices stay so only while levels are
 * reported. If the last kind of the transfer has bit 3 set that is all: after a reset
 * the S-CPU breaks a transfer off with such a kind. Else the header's eight track
 * addresses are moved to where the song lies and the tracks set up; an address equal to
 * the header's last word stands for no track. The command's third byte sets the music's
 * volume, its upper half to start with and its lower half to fade to over the time in
 * the upper half of the second, both as SetMusicVolume has them. The command's first
 * byte, the song's number, is not used. The stack starts over, and the loop is entered
 * from its top.
 * WAITS: for timer 0, for the S-CPU at every step, and for the echo buffer.
 * Entry: zCommand to zParam3 the command. Exit: to MainLoop.
 */
void PlaySong(void)
{
    u8 count, track, k;
    u16 bytes;

    WriteDsp(DSP_KEY_OFF, ALL);
    wr8(CONTROL, 0);
    wr8(TIMER0, KEY_OFF_WAIT);
    wr8(CONTROL, TIMER0_ON);
    (void)rd8(COUNTER0);
    while (rd8(COUNTER0) == 0)
        ;
    wr8(CONTROL, 0);
    wr8(TIMER0, TIMER0_PERIOD);
    wr8(CONTROL, TIMER0_ON);

    count = rd8(PORT0);
    wr8(zEchoDelay, rd8(PORT2) & 0x0F);
    copy8(zEchoVolume, PORT3);
    answer(count);
    count = rd8(PORT0);
    bytes = rd16(PORT2);
    wr8(zEchoFeedback, low_byte(bytes));
    wr8(zEchoFilter, high_byte(bytes));
    answer(count);
    BeginEchoDelay();
    ReceiveTransfer(count);

    wr16(zMusicVoices, 0);              /* and zEffectVoices: these are pairs */
    wr16(zMusicEcho, 0);
    wr16(zMusicNoise, 0);
    wr16(zMusicPitchMod, 0);
    wr8(zEchoOn, 0);
    wr8(zNoiseOn, 0);
    wr8(zPitchModOn, 0);
    clear_bits(zFlags, FLAG_FAST);
    wr16(zKeyOn, 0);
    wr8(zTempoScale + 1, 0);
    set_bits(zTempoScale + 1, MIDDLE);
    wr8(zTempoScaleFadeTime, 0);
    wr8(zPitchScale + 1, 0);
    set_bits(zPitchScale + 1, MIDDLE);
    wr8(zPitchScaleFadeTime, 0);
    wr16(zVolumeChanged, 0);
    wr16(zMusicHold, 0);
    wr8(zJumpArmed, 0);
    wr16(zPausedMusic, 0);
    wr8(zTempo + 1, 1);
    wr8(zMusicClock, 0xFF);
    wr8(zSongVolume, 0xFF);
    if (!(rd8(zFlags) & FLAG_REPORT))
        wr8(zMutedVoices, 0);
    FinishEchoDelay();

    if (!(rd8(zParam) & LOAD_ONLY)) {
        for (k = 16; k != 0; k--)
            copy8(zTrackPos - 1 + k, SongTracks - 1 + k);
        copy16(zSongOffset, SongHeader);
        wr16(zSongOffset, (u16)(SongData - rd16(zSongOffset)));
        track = 14;
        wr8(zVoiceBit, 0x80);
        wr16(zTemp, rd16(SongEnd));
        do {
            u16 start = rd16(zTrackPos + track);

            if (start != rd16(zTemp)) {
                set_bits(zMusicVoices, rd8(zVoiceBit));
                start += rd16(zSongOffset);
                wr16(zTrackPos + track, start);
                wr8(vFullVolumeInstrument, NONE);
                ResetTrack(track);
            }
            track -= 2;
        } while (shift_down(zVoiceBit) != 1);

        wr8(zMusicVolume + 1, (rd8(zParam3) >> 4) * 0x11);
        wr8(zParam1, rd8(zParam2) & 0xF0);
        k = rd8(zParam3) & 0x0F;
        k |= rd8(zParam1);
        wr8(zParam1, k);
        wr8(zCommand, 0x81);
        SetMusicVolume();
    }
    (void)rd8(COUNTER0);
}

/*
 * @routine SPC:0DE5 ResetTrack
 * WHAT IT DOES: Makes a track ready to be played from its start.
 * HOW: No loop open, no slide, vibrato, tremolo or pan loop, no detune, no
 * transposition, no volume fade, and its first event on the next tick. A pan fade is
 * not ended, so one the song before left running goes on into the new song unless its
 * track sets a pan.
 * WAITS: no.
 * Entry: X the track. Exit: X and Y kept.
 */
void ResetTrack(u8 track)
{
    wr8(zLoopDepth + track, (u8)(2 * track));
    wr8(vSlideInterval + track, 0);
    wr8(vSlideStep + track, 0);
    wr8(vSlideStep + 1 + track, 0);
    wr8(vVibratoDepth + track, 0);
    wr8(vTremoloDepth + track, 0);
    wr8(vPanLoopDepth + track, 0);
    wr8(vPanLoopLevel + track, 0);
    wr8(vPanLoopLevel + 1 + track, 0);
    wr8(vDetune + track, 0);
    wr8(vTranspose + track, 0);
    wr8(vVolumeFadeTime + track, 0);
    wr8(zTrackWait + track, 1);
}
