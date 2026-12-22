/* Starting a song: its echo, its notes, and the samples it needs that are not there yet. */
#include "som.h"

enum {
    COMMAND_FADE = 0x83,        /* fade the music; port 1 shows the steps left */
    KIND_END = 0, KIND_WORDS = 2, KIND_TRIPLES = 3, KIND_MOVES = 7,

    /* places in the sound processor's memory */
    SONG_AT = 0x1A00, EFFECTS_AT = 0x2C00,
    SONG_TUNINGS_AT = 0x1840, SONG_ENVELOPES_AT = 0x18C0, SONG_DIRECTORY_AT = 0x1980,
    ECHO_END_PAGE = 0xFA,
    SONG_ROOM = EFFECTS_AT - SONG_AT,

    SLOTS = 0x20,               /* sixteen words */
    LAST_SLOT = 0x1E
};

/* Puts a count in port 0 and waits until it comes back. */
static void send_count(u8 count)
{
    wr8(APUIO0, count);
    while (rd8(APUIO0) != count) {
    }
}

/* The count after this one; 0 would end the block and is left out. */
static u8 count_after(u8 count)
{
    count++;
    return count == 0 ? 1 : count;
}

/* Finds piece `number` through a table of 24-bit addresses. The bank is left at $1E16 under a pointer with
   the offset 0; the offset is handed back and moves on in its place. */
static u16 open_data(u32 table, u8 number)
{
    u16 entry, offset;
    u8 part;

    wr16(sound_number_twice, (u16)(number * 2));
    entry = (u16)(number + rd16(sound_number_twice));
    part = rd8(table + entry);
    wr8(sound_data_from, part);
    part = rd8(table + 1 + entry);
    wr8(sound_data_from + 1, part);
    part = rd8(table + 2 + entry);
    wr8(sound_data_from + 2, part);
    offset = rd16(sound_data_from);
    wr8(sound_data_from, 0);
    wr8(sound_data_from + 1, 0);
    return offset;
}

static u8 data_byte(u16 offset)
{
    return rd8(rd24(sound_data_from) + offset);
}

/* The next offset, in the next bank where this one ends. */
static u16 data_next(u16 offset)
{
    offset++;
    if (offset == 0) {
        (void)inc8(sound_data_from + 2);
    }
    return offset;
}

/* Puts a byte of the data in a port; the next offset. */
static u16 send_data(u16 port, u16 offset)
{
    u8 value = data_byte(offset);

    wr8(port, value);
    return data_next(offset);
}

/* Stores a word where a pointer in work RAM points and moves the pointer on. */
static void append(u32 pointer, u16 value)
{
    u16 to = rd16(pointer);

    wr16(AT(0x00, to), value);
    (void)inc16(pointer);
    (void)inc16(pointer);
}

/* Fades the old song out before the new one, if one plays and the order gives a time for it. */
static void fade_old_song(void)
{
    u8 time;

    if (rd8(APUIO2) == 0) {
        return;
    }
    time = rd8(sound_order + 2) & 0xF0;
    if (time == 0) {
        return;
    }
    wr8(APUIO1, time);
    while (rd8(APUIO0) == COMMAND_FADE) {
    }
    send_count(COMMAND_FADE);
    wr8(APUIO0, 0);
}

/* Notes the old song as the one before and the new one as playing, and puts the order in the ports. */
static void change_song(void)
{
    u8 value = rd8(song_now);

    if (!(value & 0x80)) {
        wr8(song_before, value);
        wr16(song_before_how, rd16(song_now_echo));
    }
    value = rd8(sound_order + 1);
    wr8(APUIO1, value);
    wr8(song_now, value);
    value = rd8(sound_order + 2);
    wr8(APUIO2, value);
    wr8(song_now_echo, value & 0x0F);
    value = rd8(sound_order + 3);
    wr8(APUIO3, value);
    wr8(song_now_start, value);
}

/* Sends the song's sequences, and notes whether they run into the effects. */
static void send_song(void)
{
    u16 number = rd16(song_now) & 0x00FF;
    u16 from = open_data(song_sources, (u8)number);
    u8 count = 0x80;
    u8 low, high;
    u16 length;

    low = data_byte(from);
    from = data_next(from);
    high = data_byte(from);
    from = data_next(from);
    length = W(high, low);

    wr8(effects_overwritten, 0);
    if (length >= SONG_ROOM) {
        (void)inc8(effects_overwritten);
    }
    do {
        from = send_data(APUIO2, from);
        from = send_data(APUIO3, from);
        send_count(count);
        count = count_after(count);
        length -= 2;
    } while (!(length & 0x8000));
}

/* Copies the song's list of samples, marks those that are loaded, and lists the others. */
static void list_song_samples(void)
{
    u16 from;

    for (u16 slot = 0; slot != SLOTS; slot += 2) {
        wr16(sample_needed + slot, 0);
        wr16(samples_to_load + slot, 0);
    }
    from = (rd16(before_song_now) & 0xFF00) >> 3;
    wr16(song_list_end, (u16)(from + SLOTS));
    wr16(sound_data_from, PTR(song_samples));
    wr16(sound_data_from + 2, PTR(samples_to_load));
    do {
        u16 sample = rd16(song_sample_lists + from);
        u16 slot;

        append(sound_data_from, sample);
        for (slot = 0; slot != SLOTS; slot += 2) {
            if (rd16(sample_slots + slot) == sample) {
                break;
            }
        }
        if (slot != SLOTS) {
            wr16(sample_needed + slot, sample);
        } else {
            append(sound_data_from + 2, sample);
        }
        from += 2;
    } while (from != rd16(song_list_end));
}

/* Adds up the lengths of the samples to load, at $1E17. */
static void measure_new_samples(void)
{
    wr16(samples_new_bytes, 0);
    for (u16 at = 0;; at += 2) {
        u8 sample = rd8(DP(samples_to_load, at));
        bool carry = false;
        u8 length, sum;
        u16 from;

        if (sample == 0) {
            return;
        }
        from = open_data(sample_sources, (u8)(sample - 1));
        length = data_byte(from);
        sum = rd8(samples_new_bytes);
        wr8(samples_new_bytes, add8(length, sum, &carry));
        from = data_next(from);
        length = data_byte(from);
        sum = rd8(samples_new_bytes + 1);
        wr8(samples_new_bytes + 1, add8(length, sum, &carry));
    }
}

/* Marks the slots from this one on as empty. */
static void empty_slots(u16 slot)
{
    do {
        wr16(sample_slots + slot, 0);
        slot += 2;
    } while (slot != SLOTS);
}

/* One step of the moves, with the count at $1E10. */
static void send_move_step(void)
{
    send_count(rd8(sound_send_count));
    (void)inc8(sound_send_count);
}

/* Has the sound program move a sample down into a free slot: source, target and length. */
static void move_sample(u16 to, u16 from, u16 sample)
{
    u16 length, address;

    wr16(sample_slots + from, 0);
    wr16(sample_needed + from, 0);
    wr16(sample_slots + to, sample);
    wr16(APUIO2, rd16(sample_starts + from));
    send_move_step();
    wr16(APUIO2, rd16(sample_starts + to));
    send_move_step();
    length = rd16(sample_lengths + from);
    wr16(APUIO2, length);
    wr16(sample_lengths + to, length);
    address = rd16(sample_starts + to);
    wr16(sample_starts + 2 + to, (u16)(length + address));
    send_move_step();
}

/* Drops the samples the song does not need and closes the gaps they leave. */
static void make_room(void)
{
    u16 end, slot;

    /* the end of the last sample needed */
    for (end = LAST_SLOT; end != 0; end -= 2) {
        if (rd16(sample_lengths + 30 + end) != 0) {
            break;
        }
    }
    wr16(sample_slot_end, end);
    for (slot = 0; slot != SLOTS; slot += 2) {
        if (rd16(sample_needed + slot) == 0) {
            break;
        }
    }
    if (slot == rd16(sample_slot_end)) {
        empty_slots(slot);              /* no gap: only the tail goes */
        return;
    }

    wr8(APUIO1, KIND_MOVES);
    wr8(sound_send_count, 0);
    slot = 0;
    do {
        if (rd16(sample_needed + slot) == 0) {
            u16 from = slot;
            u16 sample;

            do {
                from += 2;
                if (from == rd16(sample_slot_end)) {
                    empty_slots(slot);
                    return;
                }
                sample = rd16(sample_needed + from);
            } while (sample == 0);
            move_sample(slot, from, sample);
        }
        slot += 2;
    } while (slot != rd16(sample_slot_end));
    empty_slots(slot);
}

/* Sends the samples listed at $1ECA, one behind the other, into the free slots. */
static void send_new_samples(void)
{
    u16 slot = 0;
    u8 part;

    wr8(APUIO1, KIND_TRIPLES);
    while (rd8(DP(sample_slots, slot)) != 0) {
        slot += 2;
    }
    wr16(sample_slot_end, slot);
    part = rd8(DP(sample_starts, slot));
    wr8(APUIO2, part);
    part = rd8(DP(sample_starts + 1, slot));
    wr8(APUIO3, part);
    send_count(0);
    wr8(sound_send_count, 1);

    for (u16 at = 0;; at += 2) {
        u8 sample = rd8(DP(samples_to_load, at));
        u8 low, high;
        u16 from, length, address;

        if (sample == 0) {
            return;
        }
        slot = rd16(sample_slot_end);
        wr8(sample_slots + slot, sample);
        from = open_data(sample_sources, (u8)(sample - 1));
        low = data_byte(from);
        from = data_next(from);
        high = data_byte(from);
        from = data_next(from);
        length = W(high, low);

        slot = rd16(sample_slot_end);
        wr16(DP(sample_lengths, slot), length);
        address = rd16(DP(sample_starts, slot));
        wr16(DP(sample_starts + 2, slot), (u16)(length + address));
        wr16(sample_slot_end, (u16)(slot + 2));

        do {
            from = send_data(APUIO1, from);
            from = send_data(APUIO2, from);
            from = send_data(APUIO3, from);
            send_count(rd8(sound_send_count));
            if (inc8(sound_send_count) == 0) {
                (void)inc8(sound_send_count);
            }
            length -= 3;
        } while (length != 0);
    }
}

/* Loads the samples that are missing, after making room if they would run into the echo buffer. */
static void load_new_samples(void)
{
    u16 slot = 0;
    u16 end, bytes;
    bool carry = false;

    measure_new_samples();
    while (rd16(DP(sample_slots, slot)) != 0) {
        slot += 2;
    }
    end = rd16(DP(sample_starts, slot));
    bytes = rd16(samples_new_bytes);
    end = add16(end, bytes, &carry);
    if (carry || end >= rd16(echo_buffer_start)) {
        make_room();
    }
    send_new_samples();
}

/* Puts together the tuning, the start and loop, and the envelope of each of the song's instruments. */
static void build_instruments(void)
{
    wr16(sound_data_from, PTR(song_samples));
    wr16(sound_data_from + 2, PTR(song_tunings));
    wr16(samples_new_bytes + 1, PTR(song_directory));
    wr16(sound_envelopes_to, PTR(song_envelopes));
    for (;;) {
        u16 list = rd16(sound_data_from);
        u16 sample = rd16(AT(0x00, list));
        u16 slot = 0;
        u16 entry, start, loop;

        if (sample == 0) {
            return;
        }
        (void)inc16(sound_data_from);
        (void)inc16(sound_data_from);
        while (rd16(sample_slots + slot) != sample) {
            slot += 2;
        }
        entry = (u16)((sample - 1) * 2);
        append(sound_data_from + 2, rd16(sample_tunings + entry));
        start = rd16(sample_starts + slot);
        append(samples_new_bytes + 1, start);
        loop = rd16(sample_loops + entry);
        append(samples_new_bytes + 1, (u16)(start + loop));
        append(sound_envelopes_to, rd16(sample_envelopes + entry));
    }
}

/* Sends a table from work RAM as a block of words with counts from 0. */
static void send_table(u16 target, u32 table, u16 bytes)
{
    u8 count = 0;

    wr16(APUIO2, target);
    send_count(count);
    for (u16 at = 0; at != bytes; at += 2) {
        wr16(APUIO2, rd16(table + at));
        count++;
        send_count(count);
    }
}

/*
 * @routine C3:0198 SoundPlaySong
 * WHAT IT DOES: Order 1: starts a song. The old song can be faded out first; the song's notes, the samples
 * it needs and its instruments are sent to the sound program. A song that already plays with the same echo
 * is left alone.
 * HOW: The upper half of the order's third byte is the fade's time and the lower half the echo setting. The
 * program answers the command once port 1 shows that the fade is over. Echo, effects if the last song
 * had run over them, and the song follow, each step with a new count in port 0.
 * The song's list of up to sixteen samples is compared with the slots at $1E28. Missing ones go behind the
 * last loaded; if they would reach the echo buffer, the samples this song does not need are dropped and the
 * rest moved together by the sound program itself. Last come three tables for the instruments from 32 up.
 * Oddities: a song of even length is sent with two bytes too many. Making room does not look at the
 * sixteenth slot, which is dropped even if it is needed. Neither the list of samples nor the search for a
 * sample's slot has an end but a 0 or the sample.
 * WAITS: for the end of the fade, and for the sound program at every step.
 * Entry: order, 1; its other bytes at $1E01; s1, s2, s3, the first caller's Y, X and A, saved. Exit: nothing.
 */
void SoundPlaySong(u8 order, u16 s1, u16 s2, u16 s3)
{
    u8 echo = rd8(sound_order + 2) & 0x0F;
    u8 song = rd8(sound_order + 1);
    u8 count, effects_lost;

    if (W(echo, song) == rd16(song_now)) {
        SoundOrderEnd(s1, s2, s3);
        return;
    }
    fade_old_song();
    change_song();
    while (rd8(APUIO1) != 0) {
    }
    while (rd8(APUIO0) == order) {
    }
    send_count(order);
    count = HI(SoundSendEcho(W(order + 1, 0)));

    wr8(APUIO1, KIND_WORDS);
    effects_lost = rd8(effects_overwritten);
    if (effects_lost != 0) {
        count = HI(SoundSendEffects(W(count, effects_lost)));
    }
    wr16(APUIO2, SONG_AT);
    send_count(count);
    send_song();

    list_song_samples();
    if (rd16(samples_to_load) != 0) {
        load_new_samples();
    }
    if (rd16(song_samples) != 0) {
        build_instruments();
        wr8(APUIO1, KIND_WORDS);
        send_table(SONG_TUNINGS_AT, song_tunings, 0x40);
        send_table(SONG_DIRECTORY_AT, song_directory, 0x80);
        send_table(SONG_ENVELOPES_AT, song_envelopes, 0x40);
    }
    wr8(APUIO1, KIND_END);
    wr8(APUIO0, 0);
    SoundOrderEnd(s1, s2, s3);
}

/* Notes a new echo delay and forgets the samples its buffer will run over, with all after them. */
static void change_echo_delay(u8 delay)
{
    u16 slot;

    wr8(echo_delay_now, delay);
    delay = rd8(echo_delay_now);
    if (delay == 0) {
        delay = 1;
    }
    wr8(echo_buffer_start + 1, (u8)(ECHO_END_PAGE - delay * 8));

    for (slot = 0; slot != SLOTS; slot += 2) {
        u8 end_page = rd8(sample_starts + 3 + slot);

        if (end_page >= rd8(echo_buffer_start + 1)) {
            break;
        }
    }
    for (; slot != SLOTS; slot++) {
        wr8(sample_slots + slot, 0);
    }
}

/*
 * @routine C3:060A SoundSendEcho
 * WHAT IT DOES: Sends the echo a song is played with: delay, volume, feedback and filter.
 * HOW: The lower half of the order's third byte picks four bytes from a table, sent two at a time. A new
 * delay moves the start of the echo buffer, eight pages for each step under $FA00, a delay of 0 counted as
 * 1; samples that reach that page are noted as gone.
 * WAITS: for the sound program to answer both steps.
 * Entry: count, in the high byte the count for port 0. Exit: in the high byte the next count, in the low byte
 * the last byte sent.
 */
u16 SoundSendEcho(u16 count)
{
    u8 step = HI(count);
    u16 setting = (u16)((rd8(sound_order + 2) & 0x0F) * 4);
    u8 value = rd8(echo_settings + setting);

    wr8(APUIO2, value);
    if (value != rd8(echo_delay_now)) {
        change_echo_delay(value);
    }
    value = rd8(echo_settings + 1 + setting);
    wr8(APUIO3, value);
    send_count(step);
    step++;
    value = rd8(echo_settings + 2 + setting);
    wr8(APUIO2, value);
    value = rd8(echo_settings + 3 + setting);
    wr8(APUIO3, value);
    send_count(step);
    step++;
    return W(step, value);
}

/*
 * @routine C3:067E SoundSendEffects
 * WHAT IT DOES: Sends the effects again, after a long song has been written over them.
 * HOW: A block of words to $2C00 in the sound processor's memory; its length stands before the data. The
 * count leaves out 0 while the words go.
 * WAITS: for the sound program, at every step.
 * Entry: count, in the high byte the count that opens the block. Exit: in the high byte 0, which ends the
 * block and opens the next; in the low byte the count that would have come next.
 */
u16 SoundSendEffects(u16 count)
{
    u8 step = HI(count);
    u8 value;
    u16 at = 0;

    wr16(APUIO2, EFFECTS_AT);
    send_count(step);
    step++;
    value = rd8(effects_length);
    wr8(sound_send_count, value);
    value = rd8(effects_length + 1);
    wr8(sound_send_count + 1, value);
    do {
        value = rd8(effects_data + at);
        wr8(APUIO2, value);
        value = rd8(effects_data + 1 + at);
        wr8(APUIO3, value);
        at += 2;
        send_count(step);
        step = count_after(step);
    } while (at != rd16(sound_send_count));
    return W(0, step);
}
