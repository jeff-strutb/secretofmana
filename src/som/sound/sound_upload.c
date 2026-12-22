/* Loading the sound program into the sound processor after a reset. */
#include "som.h"

enum {
    BOOT_READY = 0xBBAA,        /* what the boot program shows in ports 0 and 1 */
    BOOT_TRIES = 0x0800,
    BOOT_BEGIN = 0xCC,
    PROGRAM_START = 0x0200,     /* in the sound processor's memory */
    SAMPLES_START = 0x4800,
    ECHO_END_PAGE = 0xFA,
    FIRST_ECHO_DELAY = 2,
    BLOCKS = 6,
    KIND_BREAK_OFF = 0x08,      /* end of a transfer, but do not start the song */
    STOP_ALL = 0xF0,
    NO_SONG = 0xFF,
    SOUND_BANK = 0xC3
};

/* Puts a count in port 0 and waits until it comes back. */
static void send_count(u8 count)
{
    wr8(APUIO0, count);
    while (rd8(APUIO0) != count) {
    }
}

/* Clears so many bytes of the sound code's work RAM, from the last one down. */
static void clear_sound_ram(u16 bytes)
{
    for (u16 left = bytes; left != 0; left--) {
        wr8(before_sound_ram + left, 0);
    }
}

/*
 * @routine C3:002C SoundStart
 * WHAT IT DOES: Gets the sound program going when the game starts, or finds it still running after a reset
 * that did not reach the sound processor.
 * HOW: Looks up to 2048 times for the boot program's $AA and $BB in the ports. If it does not answer, and the
 * notes in work RAM say that the program was loaded (the end of the fixed samples stands at both places it is
 * kept) and the order in hand is $F0, the program is taken to be running. In every other case it is
 * loaded. The caller's registers are saved for the end; the C gives zeros for them.
 * WAITS: for the boot program, 2048 looks at most; then as the way it takes.
 * Entry: the order at $1E00. Exit: nothing.
 */
void SoundStart(void)
{
    u16 loaded;

    for (u16 tries = BOOT_TRIES; tries != 0; tries--) {
        if (rd16(APUIO0) == BOOT_READY) {
            SoundUpload(BOOT_READY, 0, 0, 0);
            return;
        }
    }
    loaded = rd16(fixed_samples_end);
    if (loaded == 0 || rd16(sample_starts) != loaded || rd8(sound_order) != STOP_ALL) {
        SoundUpload(BOOT_READY, 0, 0, 0);
        return;
    }
    SoundStopLeftOver(0, 0, 0);
}

/*
 * @routine C3:005D SoundStopLeftOver
 * WHAT IT DOES: Quiets a sound program that ran on through a reset, and forgets the songs and samples of
 * before.
 * HOW: Kind 8 in port 1 and 0 in port 0 break off a transfer it may be waiting in, without starting the song.
 * The notes from $1E00 to $1EEF are cleared; those after them, on the echo and the fixed samples, still hold.
 * The first sample slot begins after the fixed samples again. Then the order $F0, stop everything, is given.
 * WAITS: as the order does.
 * Entry: s1, s2, s3, the first caller's Y, X and A, saved. Exit: nothing.
 */
void SoundStopLeftOver(u16 s1, u16 s2, u16 s3)
{
    wr8(APUIO1, KIND_BREAK_OFF);
    wr8(APUIO0, 0);
    clear_sound_ram(0xF0);
    wr16(sample_starts, rd16(fixed_samples_end));
    wr8(song_now, NO_SONG);
    wr8(sound_order, STOP_ALL);
    SoundTakeOrder(s1, s2, s3);
}

/* Shows the boot program where the next block goes. */
static void send_block_target(u16 block)
{
    u8 part = rd8(sound_block_targets + block);

    wr8(APUIO2, part);
    part = rd8(sound_block_targets + 1 + block);
    wr8(APUIO3, part);
}

/* Sends the bytes of a block, whose length stands before them; the count after the last one. */
static u8 send_block(u16 block)
{
    u8 count = 0;
    u8 part;
    bool carry = false;
    u16 at;

    part = rd8(sound_block_sources + block);
    wr8(sound_data_from, part);
    part = rd8(sound_block_sources + 1 + block);
    wr8(sound_data_from + 1, part);
    wr8(sound_data_from + 2, SOUND_BANK);

    /* the end, counted from the length word */
    part = rd8(rd24(sound_data_from));
    wr8(sound_send_count, add8(part, 2, &carry));
    part = rd8(rd24(sound_data_from) + 1);
    wr8(sound_send_count + 1, add8(part, 0, &carry));

    at = 2;
    do {
        part = rd8(rd24(sound_data_from) + at);
        wr8(APUIO1, part);
        send_count(count);
        count++;
        at++;
    } while (at != rd16(sound_send_count));
    return count;
}

/*
 * @routine C3:007E SoundUpload
 * WHAT IT DOES: Loads the sound program, the effects and the samples that are always there into the sound
 * processor, starts the program, and sets up the notes the game keeps on it.
 * HOW: The console's boot protocol: $CC opens the first block, then each byte goes to port 1 with a count
 * from 0 in port 0, which the boot program answers. A count at least three further, never 0, opens the
 * next of the six blocks, or, with 0 in port 1, starts the program at $0200. Then the 256 bytes at $1E00
 * are cleared, no song is playing, the first free place for samples is the end of the fixed ones, and the
 * echo has a delay of 2, so that its buffer begins 16 pages under $FA00. An empty loop of 2048 passes
 * gives the program time to start.
 * WAITS: for the boot program, at every step.
 * Entry: ready, what ports 0 and 1 show when the boot program is ready; s1, s2, s3, the first caller's Y, X
 * and A, saved. Exit: nothing.
 */
void SoundUpload(u16 ready, u16 s1, u16 s2, u16 s3)
{
    u16 samples_end;

    while (rd16(APUIO0) != ready) {
    }
    send_block_target(0);
    wr8(APUIO1, BOOT_BEGIN);
    send_count(BOOT_BEGIN);

    for (u16 block = 0;;) {
        u8 count = (u8)(send_block(block) + 3);

        if (count == 0) {
            count = 1;
        }
        block += 2;
        if (block == BLOCKS * 2) {
            wr16(APUIO2, PROGRAM_START);
            wr8(APUIO1, 0);
            send_count(count);
            break;
        }
        send_block_target(block);
        wr8(APUIO1, count);
        send_count(count);
    }
    wr8(APUIO0, 0);

    clear_sound_ram(0x100);
    wr8(song_now, NO_SONG);
    samples_end = (u16)(rd16(fixed_samples_length) + SAMPLES_START);
    wr16(fixed_samples_end, samples_end);
    wr16(sample_starts, samples_end);
    /* the empty loop stands here */
    wr8(sound_bytes_unread, 0);
    wr8(sound_bytes_unread + 1, SOUND_BANK);
    wr8(echo_delay_now, FIRST_ECHO_DELAY);
    wr8(echo_buffer_start + 1, ECHO_END_PAGE - FIRST_ECHO_DELAY * 8);
    wr8(echo_buffer_start, 0);
    SoundOrderEnd(s1, s2, s3);
}
