/* Unpacking the actors' pictures.
 * The packing suits tiles of two planes a row: a control byte stands before every eight bytes, highest
 * bit first. A bit 1 takes the next byte of the packed data, a bit 0 repeats the byte two places back,
 * the same plane one line up.
 *
 * Working places: $0279 where the packed data is, $027C where work RAM is written, $0268 the size,
 * $026A the last byte and $026C the one before it, $026E the control bits left.
 */
#include "som.h"

enum {
    PICTURE_LIST_END = 0xFF,
    PIECE_SIZE = 0x0400,
    TWICE_PACKED_AT = 0x6000, TWICE_PACKED_BANK = 0x7F
};

/* No byte before the first two. */
static void forget_last_bytes(void)
{
    wr16(picture_scratch_2, 0);
    wr16(picture_scratch_3, 0);
}

/* The size in bytes becomes a count of control bytes. */
static void size_to_blocks(void)
{
    u16 size = (u16)(rd16(picture_scratch_1) + 7);

    wr16(picture_scratch_1, size >> 3);
}

/* Fetches a control byte, to the high half of $026E where its bits are shifted out. */
static void next_control(void)
{
    u16 control = rd16(rd24(actor_source));

    wr16(picture_scratch_4, (u16)(control << 8 | control >> 8));
    inc16(actor_source);
}

/* The next byte of the picture, with whatever follows it in the high half. */
static u16 next_byte(void)
{
    u16 control = rd16(picture_scratch_4);
    u16 byte;

    wr16(picture_scratch_4, (u16)(control << 1));
    if (control & 0x8000) {
        byte = rd16(rd24(actor_source));
        inc16(actor_source);
    } else {
        byte = rd16(picture_scratch_3);
    }
    wr8(picture_scratch_3, rd8(picture_scratch_2));
    wr16(picture_scratch_2, byte);
    return byte;
}

/* First unpacking of a picture packed twice, to 7F:6000; then the second one is made ready. */
static void unpack_first_time(u16 picture)
{
    u16 entry = (u16)(picture << 3);
    u16 bank = rd16(packed_picture_bank + entry);
    u16 from, banks;

    wr16(actor_scratch_1, bank);
    wr16(actor_scratch_5, bank);
    wr16(actor_scratch_2, rd16(packed_picture_from + entry));
    wr16(actor_scratch_3, rd16(packed_picture_to + entry));
    wr16(actor_scratch_4, rd16(packed_picture_size + entry));
    from = rd16(actor_scratch_2);
    wr16(actor_scratch_5 + 1, TWICE_PACKED_BANK);
    banks = rd16(actor_scratch_5);
    SpriteDoorBlockCopy(banks, from, TWICE_PACKED_AT);
    wr8(actor_source + 2, TWICE_PACKED_BANK);
    wr16(actor_source, TWICE_PACKED_AT);
    wr16(VMADDL, rd16(actor_scratch_3));
    wr16(picture_scratch_1, rd16(actor_scratch_4));
    forget_last_bytes();
}

/*
 * @routine C2:2476 EffectUnpackPieces
 * WHAT IT DOES: Unpacks the pieces of picture an effect needs into work RAM.
 * HOW: The table at D0:BAC0 says which list of four the effect uses; $0246 is the place in the lists.
 * WAITS: no.
 * Entry: effect, its number. Exit: nothing.
 */
void EffectUnpackPieces(u16 effect)
{
    u16 list = rd16(effect_piece_lists + effect) & 0x00FF;

    wr16(multiply_a, (u16)(list << 2));
    EffectUnpackNextPiece();
}

/*
 * @routine C2:2482 EffectUnpackNextPiece
 * WHAT IT DOES: Finds the next piece in the list and unpacks it; an $FF ends the list.
 * HOW: The list holds numbers of pieces; the table at D0:BB0C gives their addresses in bank DB. Goes on
 * in EffectUnpackPiece, which comes back here for the next one. A list of four full pieces runs on into
 * the next list.
 * WAITS: no.
 * Entry: nothing in registers; the place in the lists in $0246. Exit: nothing.
 */
void EffectUnpackNextPiece(void)
{
    u16 piece = rd16(picture_piece_lists + rd16(multiply_a)) & 0x00FF;

    if (piece == PICTURE_LIST_END) {
        EffectUnpackEnd();
        return;
    }
    wr16(actor_source, rd16(picture_pieces + (u16)(piece << 1)));
    wr16(picture_scratch_1, PIECE_SIZE);
    EffectUnpackPiece();
}

/*
 * @routine C2:249D EffectUnpackPiece
 * WHAT IT DOES: Unpacks one piece of an effect's picture, then goes on with the list.
 * HOW: The first piece of a list goes to 7F:7000, each further one $400 behind the one before.
 * WAITS: no.
 * Entry: nothing in registers; address and size in $0279 and $0268. Exit: nothing.
 */
void EffectUnpackPiece(void)
{
    u16 place = rd16(multiply_a) & 0x0003;

    wr16(actor_target, (u16)(place * PIECE_SIZE + 0x7000));
    wr8(actor_source + 2, 0xDB);
    wr8(actor_target + 2, 0x7F);
    forget_last_bytes();
    (void)ActorUnpackBytes();
    inc16(multiply_a);
    EffectUnpackNextPiece();
}

/*
 * @routine C2:24C2 EffectUnpackEnd
 * WHAT IT DOES: Nothing; the end of a list of pieces.
 * HOW: Returns.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EffectUnpackEnd(void)
{
}

/*
 * @routine C2:24C3 ActorUnpackToRam
 * WHAT IT DOES: Unpacks a picture into work RAM.
 * HOW: Its entry of eight bytes at D0:BC52: bank of the packed data, bank to write to, address of the
 * packed data, address to write to, size.
 * WAITS: no.
 * Entry: picture, its number. Exit: 0, the count that ran out.
 */
u16 ActorUnpackToRam(u16 picture)
{
    u16 entry = (u16)(picture << 3);

    wr8(actor_source + 2, rd8(packed_picture_bank + entry));
    wr8(actor_target + 2, rd8(packed_picture_to_bank + entry));
    wr16(actor_source, rd16(packed_picture_from + entry));
    wr16(actor_target, rd16(packed_picture_to + entry));
    wr16(picture_scratch_1, rd16(packed_picture_size + entry));
    forget_last_bytes();
    return ActorUnpackBytes();
}

/*
 * @routine C2:24F1 ActorUnpackBytes
 * WHAT IT DOES: Unpacks to work RAM.
 * HOW: Eight bytes for each control byte. Each store is two bytes wide, so one byte behind the end is
 * written too. When a block ends exactly at $4000, the next goes to $6000: the picture steps over
 * whatever lies between.
 * WAITS: no.
 * Entry: nothing in registers; the working places set. Exit: 0, the count that ran out.
 */
u16 ActorUnpackBytes(void)
{
    size_to_blocks();
    do {
        u16 to;

        next_control();
        for (u8 left = 8; left != 0; left--) {
            u16 byte = next_byte();

            wr16(rd24(actor_target), byte);
            inc16(actor_target);
        }
        to = rd16(actor_target);
        if (to == 0x4000) {
            wr16(actor_target, (u16)(to + 0x2000));
        }
    } while (dec16(picture_scratch_1) != 0);
    return 0;
}

/*
 * @routine C2:2534 ActorUnpackToVram
 * WHAT IT DOES: Unpacks a picture straight into video RAM.
 * HOW: The same entries as ActorUnpackToRam; the address to write to is one of video RAM.
 * WAITS: no; the screen must be off.
 * Entry: picture, its number. Exit: 0, the count that ran out.
 */
u8 ActorUnpackToVram(u16 picture)
{
    u16 entry = (u16)(picture << 3);

    wr8(actor_source + 2, rd8(packed_picture_bank + entry));
    wr16(actor_source, rd16(packed_picture_from + entry));
    wr16(VMADDL, rd16(packed_picture_to + entry));
    wr16(picture_scratch_1, rd16(packed_picture_size + entry));
    forget_last_bytes();
    return ActorUnpackVramBytes();
}

/*
 * @routine C2:255E ActorUnpackVramBytes
 * WHAT IT DOES: Unpacks to video RAM, at the address already set there.
 * HOW: Bytes go in turn to the low and the high half of a word; $0270 changes between 0 and 1.
 * WAITS: no; the screen must be off.
 * Entry: nothing in registers; the working places set. Exit: 0, the count that ran out.
 */
u8 ActorUnpackVramBytes(void)
{
    wr16(picture_scratch_5, 0);
    size_to_blocks();
    do {
        next_control();
        for (u8 left = 8; left != 0; left--) {
            u16 half;

            (void)next_byte();
            half = rd16(picture_scratch_5) ^ 0x0001;
            wr16(picture_scratch_5, half);
            if (half != 0) {
                wr8(VMDATAL, rd8(picture_scratch_2));
            } else {
                wr8(VMDATAH, rd8(picture_scratch_2));
            }
        }
    } while (dec16(picture_scratch_1) != 0);
    return 0;
}

/*
 * @routine C2:25AD ActorUnpackTurnPicture
 * WHAT IT DOES: Unpacks a mode 7 picture into the high bytes of video RAM.
 * HOW: The same entries as ActorUnpackToRam; the address to write to is one of video RAM.
 * WAITS: no; the screen must be off.
 * Entry: picture, its number. Exit: 0, the count that ran out.
 */
u8 ActorUnpackTurnPicture(u16 picture)
{
    u16 entry = (u16)(picture << 3);

    wr16(VMADDL, rd16(packed_picture_to + entry));
    wr16(actor_source, rd16(packed_picture_from + entry));
    wr16(picture_scratch_1, rd16(packed_picture_size + entry));
    forget_last_bytes();
    wr8(actor_source + 2, rd8(packed_picture_bank + entry));
    return ActorUnpackTurnBytes();
}

/*
 * @routine C2:25D7 ActorUnpackTurnBytes
 * WHAT IT DOES: Unpacks to the high bytes of video RAM, where mode 7 has its dots.
 * HOW: Every byte goes to the high half of the data port.
 * WAITS: no; the screen must be off.
 * Entry: nothing in registers; the working places set. Exit: 0, the count that ran out.
 */
u8 ActorUnpackTurnBytes(void)
{
    size_to_blocks();
    do {
        next_control();
        for (u8 left = 8; left != 0; left--) {
            (void)next_byte();
            wr8(VMDATAH, rd8(picture_scratch_2));
        }
    } while (dec16(picture_scratch_1) != 0);
    return 0;
}

/*
 * @routine C2:2614 ActorUnpackTwiceToVram
 * WHAT IT DOES: Unpacks a picture that is packed twice into video RAM.
 * HOW: The general unpacker writes to 7F:6000; from there the plane unpacker goes to video RAM.
 * WAITS: no; the screen must be off.
 * Entry: picture, its number. Exit: 0, the count that ran out.
 */
u8 ActorUnpackTwiceToVram(u16 picture)
{
    unpack_first_time(picture);
    return ActorUnpackVramBytes();
}

/*
 * @routine C2:2660 ActorUnpackTwiceTurnPicture
 * WHAT IT DOES: Unpacks a mode 7 picture that is packed twice into the high bytes of video RAM.
 * HOW: As ActorUnpackTwiceToVram, with every byte to the high half of the data port.
 * WAITS: no; the screen must be off.
 * Entry: picture, its number. Exit: 0, the count that ran out.
 */
u8 ActorUnpackTwiceTurnPicture(u16 picture)
{
    unpack_first_time(picture);
    return ActorUnpackTurnBytes();
}
