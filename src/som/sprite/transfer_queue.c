/* Spell effects: the list of transfers to the picture hardware, and the vertical blank that
 * sends them.
 *
 * Whoever wants something sent takes a record of 16 bytes, fills it in and puts it on the
 * list. While a spell effect runs, the effect's own vertical blank handler works the list off.
 *
 *     +0 DMA mode   +1 register   +2 source, 24 bits   +5 length   +9 step of video memory
 *     +10 destination, up to 24 bits   +13 counter to count down, 1 to 32, or 0
 *     +15 kind, plus 8 to give the source's memory back, plus $80 once it is on the list
 */
#include "som.h"

enum { TO_VIDEO = 1, TO_COLOURS = 2, TO_WORK_RAM = 3, EVERY_LINE = 5, KIND = 0x07 };
enum { RECORDS = 32, RECORD_SIZE = 16, COUNTERS = 32, FREE_SOURCE = 0x0008 };
enum { MAIN_CHANNEL = 0x80, IN_BLANK = 0x80, LAST_LINE = 0xE0 };
enum { WORK_BANK = 0x7E, JUMP_LONG = 0x5C };

/* Whether a record names a counter, and where that counter is. */
static bool names_counter(u8 number)
{
    return number != 0 && number <= COUNTERS;
}

static u16 counter_at(u8 number)
{
    return (u16)(number - 1 + rd16(transfer_counters));
}

/*
 * @routine C1:280F EffectQueueOpen
 * WHAT IT DOES: Takes the memory for the list of transfers and empties it.
 * HOW: $200 bytes for 32 records, $60 bytes for the list of their addresses with the 32
 * counters behind it, both cleared, and $C0 bytes more.
 * WAITS: no.
 * Entry: A, of which nothing is used. Exit: nothing.
 */
void EffectQueueOpen(u16 given)
{
    u16 memory = EffectMemoryTakeFilled(W(HI(given), 0), 0x0200);

    wr16(transfer_records, memory);
    memory = EffectMemoryTakeFilled(0, 0x0060);
    wr16(transfer_list, memory);
    wr16(transfer_counters, (u16)(memory + 0x0040));
    memory = EffectMemoryTake(0x00C0);
    wr16(transfer_spare_memory, memory);
    wr16(transfer_count, 0);
}

/*
 * @routine C1:284B EffectQueueClose
 * WHAT IT DOES: Gives the list's memory back; nothing calls it.
 * HOW: The three blocks one after the other.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EffectQueueClose(void)
{
    EffectMemoryGive(rd16(transfer_records));
    EffectMemoryGive(rd16(transfer_list));
    EffectMemoryGive(rd16(transfer_spare_memory));
}

/*
 * @routine C1:286C EffectQueueTakeCounter
 * WHAT IT DOES: Was to take a free counter of the 32; nothing calls it.
 * HOW: Looks for one that is 0 and counts it up. Original bug: the search never moves on, so
 * it reads the first counter up to 32 times.
 * WAITS: no.
 * Entry: nothing. Exit: nothing that anybody reads.
 */
void EffectQueueTakeCounter(void)
{
    u16 counter = rd16(transfer_counters);
    u16 left = COUNTERS;

    while (left != 0 && rd8(record_head + counter) != 0) {
        left--;
    }
    if (left != 0) {
        inc8(record_head + counter);
    }
}

/*
 * @routine C1:2896 EffectQueueTakeRecord
 * WHAT IT DOES: Takes a free transfer record of the kind asked for and fills in what the kind
 * decides: mode, register and step of video memory.
 * HOW: A record is free while its kind is 0. If a counter is named, one more transfer is
 * noted in it. The kinds: 1 video memory, 2 colours, 3 work RAM, 4 sprites, 5 a transfer on
 * every line.
 * WAITS: with all 32 taken, until the vertical blank has sent some.
 * Entry: the kind in the low byte, the number of a counter or 0 in the high one. Exit: the
 * record.
 */
u16 EffectQueueTakeRecord(u16 order)
{
    u16 record, left, counter;
    u8 kind;

    for (;;) {
        record = rd16(transfer_records);
        for (left = RECORDS; left != 0; left--) {
            if (rd8(record_head + 15 + record) == 0) {
                break;
            }
            record = (u16)(record + RECORD_SIZE);
        }
        if (left != 0) {
            break;
        }
        (void)EffectQueueFlush();
        (void)EffectWaitBlank();
    }
    wr8(record_head + 15 + record, LO(order));
    wr8(record_head + 13 + record, HI(order));
    if (names_counter(HI(order))) {
        counter = counter_at(HI(order));
        inc8(record_head + counter);
    }
    kind = LO((rd8(record_head + 15 + record) & KIND) - 1);
    wr8(record_head + record, rd8(transfer_modes + kind));
    wr8(record_head + 9 + record, rd8(transfer_steps + kind));
    wr8(record_head + 1 + record, rd8(transfer_registers + kind));
    (void)rd8(record_head + 15 + record);               /* compared with 5, and nothing comes of it */
    return record;
}

/*
 * @routine C1:2923 EffectQueueDropRecord
 * WHAT IT DOES: Frees a transfer record.
 * HOW: Counts the counter it names down; from 1 or 2 it goes to 0 at once. A record for every
 * line also takes its bit out of the channels in use and forgets the channel.
 * WAITS: no.
 * Entry: the record, or 0 for none. Exit: nothing.
 */
void EffectQueueDropRecord(u16 record)
{
    u8 number, count, channel;
    u16 counter, bit;

    if (record == 0) {
        return;
    }
    number = rd8(record_head + 13 + record);
    if (names_counter(number)) {
        counter = counter_at(number);
        count = LO(rd8(record_head + counter) - 1);
        if (count <= 1) {
            count = 0;
        }
        wr8(record_head + counter, count);
    }
    if (rd8(record_head + 15 + record) == EVERY_LINE) {
        channel = rd8(record_head + 9 + record);
        wr8(line_channels, LO(~channel) & rd8(line_channels));
        channel = rd8(record_head + 9 + record);
        bit = EffectHighestBit(channel) & 0x0007;
        wr8(line_channel_state + bit, 0);
        if (rd8(record_head + 9 + record) == MAIN_CHANNEL) {
            wr8(line_main_record, 0);
            wr8(line_main_record + 1, 0);
        }
    }
    wr8(record_head + 15 + record, 0);
}

/*
 * @routine C1:2997 EffectQueueAdd
 * WHAT IT DOES: Puts a filled in transfer record on the list for the next vertical blank.
 * HOW: Marks its kind with $80 and writes its address behind the last one. A record for every
 * line is set up on its own channel at once: mode, register, table and bank are copied to the
 * channel and its bit joins the channels in use. Original bug: the channel's registers are
 * reached from channel 7 up instead of from channel 0, so only bit 0 finds a channel.
 * WAITS: no.
 * Entry: the record, or 0 for none. Exit: only A's high byte: that of the record, or of the
 * table's address for a record for every line.
 */
u16 EffectQueueAdd(u16 record)
{
    u8 kind, channel;
    u16 count, place, registers, source;

    if (record == 0) {
        return 0;
    }
    kind = rd8(record_head + 15 + record);
    if (kind != EVERY_LINE) {
        wr8(record_head + 15 + record, kind | 0x80);
        count = rd16(transfer_count);
        place = (u16)((count << 1) + rd16(transfer_list));
        wr16(record_head + place, record);
        inc8(transfer_count);
        return W(HI(record), HI(record));
    }
    channel = rd8(record_head + 9 + record);
    registers = (u16)(EffectHighestBit(channel) << 4);
    wr16(DMAP7 + registers, rd16(record_head + record));
    wr16(BBAD7 + registers, rd16(record_head + 1 + record));
    wr16(A1B7 + registers, rd16(record_head + 4 + record));
    source = rd16(record_head + 2 + record);
    wr16(A1T7L + registers, source);
    channel = rd8(record_head + 9 + record);
    wr8(line_channels, channel | rd8(line_channels));
    if (rd8(record_head + 9 + record) == MAIN_CHANNEL) {
        wr16(line_main_record, record);
    }
    return W(HI(source), HI(record));
}

/*
 * @routine C1:2A1E EffectQueueFlush
 * WHAT IT DOES: Gets the transfers that are on the list ready to be sent, or sends them at
 * once if that is allowed.
 * HOW: With the flag for sending at once clear it only tells how many there are. Interrupts
 * are held off meanwhile. At the end the count of vertical blanks goes up and down again.
 * WAITS: no.
 * Entry: nothing. Exit: the last record dealt with, or the first of all.
 */
u16 EffectQueueFlush(void)
{
    u16 record = rd16(transfer_records);

    if (record != 0 && rd8(transfer_count) != 0) {
        if (rd8(transfer_at_once) == 0) {
            EffectQueueReady();
        } else {
            record = EffectQueueSendNow(record);
        }
    }
    inc8(effect_blanks);
    dec8(effect_blanks);
    return record;
}

/*
 * @routine C1:2A4D EffectQueueReady
 * WHAT IT DOES: Lets the vertical blank send every transfer on the list.
 * HOW: Copies their number.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EffectQueueReady(void)
{
    wr8(transfer_ready, rd8(transfer_count));
}

/*
 * @routine C1:2A5C EffectQueueSendNow
 * WHAT IT DOES: Sends every transfer on the list and frees their records.
 * HOW: Sets the number to send, sends, clears up.
 * WAITS: no.
 * Entry: X, handed back if there is nothing to do. Exit: the last record dealt with.
 */
u16 EffectQueueSendNow(u16 record)
{
    wr8(transfer_ready, rd8(transfer_count));
    record = EffectQueueSend(record);
    return EffectQueueClear(record);
}

/* Sends one record through DMA channel 7. */
static void send(u16 record)
{
    wr8(MDMAEN, 0);
    wr8(DMAP7, rd8(record_head + record));
    wr16(BBAD7, rd16(record_head + 1 + record));       /* the register and the source, */
    wr16(A1T7H, rd16(record_head + 3 + record));       /* a word at a time */
    wr16(DAS7L, rd16(record_head + 5 + record));
    wr8(VMAIN, rd8(record_head + 9 + record));
    switch (rd8(record_head + 15 + record) & KIND) {
    case TO_VIDEO:
        wr16(VMADDL, rd16(record_head + 10 + record));
        break;
    case TO_COLOURS:
        wr8(CGADD, rd8(record_head + 10 + record));
        break;
    case TO_WORK_RAM:
        wr8(WMADDL, rd8(record_head + 10 + record));
        wr8(WMADDM, rd8(record_head + 11 + record));
        wr8(WMADDH, rd8(record_head + 12 + record));
        break;
    default:
        wr16(OAMADDL, rd16(record_head + 10 + record));
        break;
    }
    wr8(MDMAEN, 0x80);
}

/*
 * @routine C1:2A80 EffectQueueSend
 * WHAT IT DOES: Sends the transfers that are ready, as many as the vertical blank has room
 * for, and leaves in their count how many were sent.
 * HOW: After each one it looks whether the line is still below the picture, the blank still
 * runs and the channel has sent everything. If not, that one does not count as sent and comes
 * again next time. After the last one, with the blank over and sending at once not allowed,
 * the last one is taken off the count too.
 * WAITS: no.
 * Entry: X, handed back if there is nothing to send. Exit: the last record sent.
 */
u16 EffectQueueSend(u16 record)
{
    u16 left, place;
    u8 line;

    if (rd16(transfer_ready) == 0) {
        return record;
    }
    left = rd16(transfer_ready);
    place = rd16(transfer_list);
    for (;;) {
        record = rd16(record_head + place);
        send(record);
        place = (u16)(place + 2);
        (void)rd8(SLHV);
        line = rd8(OPVCT);
        (void)rd8(OPVCT);
        if (line < LAST_LINE || (rd16(HVBJOY) & IN_BLANK) == 0 || rd16(DAS7L) != 0) {
            wr16(DAS7L, 0);
            wr16(transfer_ready, (u16)(rd16(transfer_ready) - left));
            return record;
        }
        left--;
        if (left == 0) {
            break;
        }
    }
    if ((rd8(HVBJOY) & IN_BLANK) == 0 && rd8(transfer_at_once) == 0) {
        dec8(transfer_ready);
        wr8(MDMAEN, 0);
    }
    return record;
}

/*
 * @routine C1:2B80 EffectQueueClear
 * WHAT IT DOES: Takes the transfers that were sent off the list and frees their records.
 * HOW: Gives back the source's memory where the record asks for it. What was not sent moves up
 * to the front of the list.
 * WAITS: no.
 * Entry: X, handed back if nothing was sent. Exit: X as the move of the list leaves it.
 */
u16 EffectQueueClear(u16 record)
{
    u16 left = rd16(transfer_ready);
    u16 place, unsent, front, rest;

    if (left == 0) {
        return record;
    }
    place = rd16(transfer_list);
    do {
        record = rd16(record_head + place);
        if ((rd16(record_head + 15 + record) & FREE_SOURCE) != 0) {
            EffectMemoryGive(rd16(record_head + 2 + record));
            record = rd16(record_head + place);
        }
        EffectQueueDropRecord(record);
        place = (u16)(place + 2);
        left--;
    } while (left != 0);
    unsent = (u16)(rd16(transfer_ready) << 1) & 0x00FF;
    unsent = (u16)(unsent + rd16(transfer_list));
    rest = rd16(transfer_count);
    rest = (u16)(rest - rd16(transfer_ready));
    wr16(transfer_count, rest);
    front = rd16(transfer_list);
    record = EffectMemoryCopy((u16)(rest << 1), unsent, front);
    wr16(transfer_ready, 0);
    return record;
}

/*
 * @routine C1:2EEC EffectBlankTake
 * WHAT IT DOES: Puts the effects' own handler in place of the game's at the vertical blank.
 * HOW: Keeps the four bytes at $0100, where the interrupt goes, and writes a far jump to
 * C1:2F5E there. The line of the timer is set to $C0. Counts how often it was done.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EffectBlankTake(void)
{
    enum { HANDLER = 0xC12F5E };

    wr16(VTIMEL, 0x00C0);
    wr16(game_blank_jump, rd16(vertical_blank_jump));
    wr16(game_blank_jump + 2, rd16(vertical_blank_jump + 2));
    wr8(vertical_blank_jump, JUMP_LONG);
    wr8(vertical_blank_jump + 1, LO(HANDLER));
    wr8(vertical_blank_jump + 2, HI(HANDLER));
    wr8(vertical_blank_jump + 3, BANK(HANDLER));
    inc8(effect_blank_taken);
    (void)rd8(RDNMI);
}

/*
 * @routine C1:2F33 EffectBlankGive
 * WHAT IT DOES: Puts the game's own handler back at the vertical blank.
 * HOW: Only when the count of takings has come down to 0; writes the four bytes at $0100 back.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EffectBlankGive(void)
{
    if (rd8(effect_blank_taken) != 0 && dec8(effect_blank_taken) != 0) {
        return;
    }
    wr16(vertical_blank_jump, rd16(game_blank_jump));
    wr16(vertical_blank_jump + 2, rd16(game_blank_jump + 2));
}

/*
 * @routine C1:2F5E EffectBlankHandler
 * WHAT IT DOES: The vertical blank while a spell effect runs: sets the layers and the mode,
 * sends the waiting transfers and register values, and puts the sprites and the colours on the
 * list for next time.
 * HOW: If the effect has not yet seen the last blank, only the count of blanks goes up. Else
 * the screen is dark while it sends, and the count goes up as 16 bits: the byte behind it is
 * written too, as it was. The interrupt comes here through the jump at $0100; the
 * registers it saves do not show in the C.
 * WAITS: no.
 * Entry: nothing. Exit: nothing; ends the interrupt.
 */
void EffectBlankHandler(void)
{
    enum { COLOURS = 0x0600, COLOURS_LENGTH = 0x0018 };
    u16 record, high;

    wr8(TM, rd8(actor_x + 1));
    wr8(TS, rd8(actor_y));
    wr8(BGMODE, rd8(effect_caster + 1));
    if (rd8(effect_blank_taken) == 0) {
        return;
    }
    if (rd8(effect_blanks) == 0) {
        (void)rd8(RDNMI);
        wr8(blank_wanted, 0);
        wr8(INIDISP, 0x80);
        record = EffectQueueFlush();
        record = EffectQueueSend(record);
        record = EffectRegistersSend(record);
        wr8(INIDISP, 0x0F);
        record = EffectQueueClear(record);
        high = EffectRegistersNote(record);
        high = EffectSpriteQueueTable(high);
        /* the counter's number is whatever A's high byte holds */
        record = EffectQueueTakeRecord(W(HI(high), TO_COLOURS));
        wr8(record_head + 4 + record, 0);
        wr8(record_head + 10 + record, 0);
        wr16(record_head + 2 + record, COLOURS);
        wr16(record_head + 5 + record, COLOURS_LENGTH);
        (void)EffectQueueAdd(record);
        inc16(effect_blanks);
    } else {
        inc8(effect_blanks);
    }
}

/*
 * @routine C1:2FE4 EffectWaitBlank
 * WHAT IT DOES: Waits for the next vertical blank.
 * HOW: The handler counts blanks up; this takes one off. A second count tells that somebody
 * waits. The timer's flag is read each time round and nothing is done with it.
 * WAITS: until the vertical blank handler has counted one.
 * Entry: nothing. Exit: the count as it was found; only its high byte is ever handed on.
 */
u16 EffectWaitBlank(void)
{
    u16 blanks;

    inc16(effect_blank_waiting);
    do {
        (void)rd16(TIMEUP);
        blanks = rd16(effect_blanks);
    } while (blanks == 0);
    dec16(effect_blanks);
    dec16(effect_blank_waiting);
    return blanks;
}

/*
 * @routine C1:3007 EffectUnpackPictures
 * WHAT IT DOES: Has the pictures of a spell effect unpacked into work RAM.
 * HOW: Calls the unpacker at C1:8009 with the data bank at $D4, where the packed pictures lie,
 * and the place in work RAM $2000 lower, as the unpacker counts it.
 * WAITS: no.
 * Entry: A and Y for the unpacker, the place in work RAM. Exit: nothing.
 */
void EffectUnpackPictures(u16 given, u16 to, u16 which)
{
    EffectDoorUnpackTiles(given, (u16)(to - 0x2000), which);
}

/*
 * @routine C1:302E EffectSendPictures
 * WHAT IT DOES: Puts a row of tile blocks on the list of transfers, from work RAM to video
 * memory.
 * HOW: Three bytes a block from the tables at DC:F800: the tile it goes to, counted from
 * $7000; the tile it comes from, or $FF to fill with zeros; and how many tiles. Bit 7 of the
 * last takes the source from register $2139 instead: video memory is saved to work RAM.
 * WAITS: with every transfer record taken, until the vertical blank has sent some.
 * Entry: how many blocks, the pictures in work RAM, the table's address. Exit: nothing.
 */
void EffectSendPictures(u16 blocks, u16 pictures, u16 table)
{
    enum { TABLES = 0xF800, ZERO_WORD = 0xC1302C, TILE_SIZE = 32, NO_TILE = 0x00FF };
    enum { FILL_MODE = 0x09, SAVE_MODE = 0x81, SAVE_REGISTER = 0x39 };
    u16 left = blocks & 0x00FF;
    u16 at = (u16)(table - TABLES);
    u16 record, tile;

    do {
        record = EffectQueueTakeRecord(TO_VIDEO);
        tile = rd16(effect_look_tiles + at) & 0x00FF;
        wr16(record_head + 10 + record, (u16)((tile << 4) + 0x7000));
        tile = rd16(effect_look_packed + at) & 0x00FF;
        if (tile != NO_TILE) {
            wr16(record_head + 2 + record, (u16)(tile * TILE_SIZE + pictures));
            if ((rd8(effect_look_packed + 1 + at) & 0x80) != 0) {
                wr8(record_head + record, SAVE_MODE);
                wr8(record_head + 1 + record, SAVE_REGISTER);
            }
            wr8(record_head + 4 + record, WORK_BANK);
        } else {
            wr16(record_head + 2 + record, PTR(ZERO_WORD));
            wr8(record_head + 4 + record, BANK(ZERO_WORD));
            wr8(record_head + record, FILL_MODE);
        }
        wr16(record_head + 5 + record, (u16)((rd16(effect_look_packed + 1 + at) & 0x007F) * TILE_SIZE));
        (void)EffectQueueAdd(record);
        at = (u16)(at + 3);
        left--;
    } while (left != 0);
}
