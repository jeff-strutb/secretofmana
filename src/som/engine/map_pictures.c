/* The turning pictures of a map: groups of four tiles that change between four drawn frames. */
#include "som.h"

/*
 * There is room for eight pictures, a record of 8 bytes for each at $7F:8000: how
 * the frames follow each other and which picture it is, a counter for that, the
 * address of the first frame in bank $DC (never below $8000, so that its top bit
 * says that the record is in use), the place in video memory, and the offset of
 * the frame shown. In each frame one picture has its turn; the vertical
 * blank sends 128 bytes from $92 to the place in $96.
 */
enum { PICTURES = 8, RECORD_BYTES = 8, FRAME_BYTES = 0x80, ALL_FRAMES = 0x1FF };

/* Bits of $90. */
enum { PICTURES_ON = 0x40, PICTURE_TO_SEND = 0x80 };

/* How the frames follow each other: the top bits of a record's first byte. */
enum {
    ORDER_BITS = 0xC0,
    ROUND = 0x00,               /* 0 1 2 3 0 1 ... */
    THERE_AND_BACK = 0x40,      /* 0 1 2 3 2 1 0 ... */
    TWO_ON_ONE_BACK = 0x80,
    NOW_AND_THEN = 0xC0         /* once round, then a rest of random length */
};

/*
 * @routine C1:B033 MapPicturesTurn
 * WHAT IT DOES: Gives one of the map's turning pictures its next frame.
 * HOW: The picture is chosen by the low three bits of the frame counter, so each
 * comes round every eighth frame. $90 then tells the vertical blank to
 * send. Nothing is done when the map has no such pictures.
 * WAITS: no.
 * Entry: a is not used, y is handed on. Exit: y, or the counter of the picture.
 */
u8 MapPicturesTurn(u8 a, u8 y)
{
    (void)a;
    if (!(rd8(map_pictures_state_or_scale) & PICTURES_ON)) {
        return y;
    }
    u8 record = (u8)((rd8(frame_counter) & (PICTURES - 1)) * RECORD_BYTES);
    y = MapPictureNextFrame(record, y);
    wr8(map_pictures_state_or_scale, PICTURES_ON | PICTURE_TO_SEND);
    return y;
}

/* Moves the record's offset on, or back, and round the four frames. */
static u16 step_frame(u8 record, s16 by)
{
    u16 at = (u16)(rd16(map_picture_at + record) + by) & ALL_FRAMES;
    wr16(map_picture_at + record, at);
    return at;
}

/* Counts the record's steps from 0 to below `steps`; hands back the step it was at. */
static u8 count_step(u8 record, u8 steps)
{
    u8 step = rd8(map_picture_step + record);
    u8 next = (u8)(step + 1);
    wr8(map_picture_step + record, next < steps ? next : 0);
    return step;
}

/* The picture rests on its first frame until its counter falls below 0; then a
   new rest is drawn from the frame counter and the picture goes round. */
static u16 frame_now_and_then(u8 record)
{
    if (rd16(map_picture_at + record) != 0) {
        return step_frame(record, FRAME_BYTES);
    }
    u8 rest = rd8(map_picture_step + record);
    if (!(rest & 0x80)) {
        wr8(map_picture_step + record, (u8)(rest - 1));
        return 0;
    }
    bool carry = true;          /* the top bit of the record's first byte, shifted out */
    u8 count = rd8(frame_counter);
    rest = add8(count, rd8(frame_counter + 1), &carry) & 0x7F;
    wr8(map_picture_step + record, rest);
    return step_frame(record, FRAME_BYTES);
}

/*
 * @routine C1:B052 MapPictureNextFrame
 * WHAT IT DOES: Chooses the next frame of one turning picture and notes where it is and
 * where it goes.
 * HOW: The top two bits of the record say how the frames follow each other: round,
 * there and back, two on and one back, or once round after a random rest of up to
 * 128 turns. $92 gets the frame's address, or 0 when the record is not in use,
 * $96 its place in video memory.
 * WAITS: no.
 * Entry: the record's offset, y to hand on. Exit: y, or the counter where the order of
 * the frames goes by one.
 */
u8 MapPictureNextFrame(u8 x, u8 y)
{
    if (!(rd8(map_picture_frames + 1 + x) & 0x80)) {
        wr16(picture_part_from, 0);
        return y;
    }

    u16 frame;
    switch (rd8(map_picture_order + x) & ORDER_BITS) {
    case ROUND:
        frame = step_frame(x, FRAME_BYTES);
        break;
    case THERE_AND_BACK: {
        static const u8 frame_of_step[6] = { 0, 1, 2, 3, 2, 1 };
        y = count_step(x, 6);
        frame = (u16)((y < 6 ? frame_of_step[y] : 1) * FRAME_BYTES);
        break;
    }
    case TWO_ON_ONE_BACK:
        y = count_step(x, 3);
        frame = step_frame(x, y == 2 ? -FRAME_BYTES : FRAME_BYTES);
        break;
    default:
        frame = frame_now_and_then(x);
        break;
    }
    wr16(picture_part_from, (u16)(frame + rd16(map_picture_frames + x)));
    wr16(picture_part_to_or_heading, rd16(map_picture_vram + x));
    return y;
}

/*
 * @routine C1:B0EC MapPicturesSetUp
 * WHAT IT DOES: Sets up the turning pictures of a map that is being loaded.
 * HOW: $1C is the map's setting: bit 7 says that there are such pictures, the low
 * six bits which set. The table at $C8:0400 gives the first pair of each set, and the
 * set ends where the next one begins; the pictures themselves are bytes at $C8:0441. An
 * empty set counts as one pair. Records 2 to 7 are first marked as not in use; the
 * first two are always filled.
 * WAITS: no.
 * Entry: the setting in $1C; a, of which the high byte is handed on. Exit: a, or 0 when
 * pictures were set up.
 */
u16 MapPicturesSetUp(u16 a)
{
    u8 setting = rd8(work_m);
    if (!(setting & 0x80)) {
        wr8(map_pictures_state_or_scale, 0);
        return a;
    }
    wr8(map_pictures_state_or_scale, PICTURES_ON);

    u8 set = setting & 0x3F;
    u8 end = rd8(map_picture_sets + 1 + set);
    u8 pictures = (u8)((end - rd8(map_picture_sets + set)) << 1);
    wr8(scratch_b, pictures != 0 ? pictures : 2);
    wr8(scratch_a, 0);
    u16 picture = (u16)(rd8(map_picture_sets + set) << 1);

    for (u8 record = 2; record < PICTURES; record++) {
        wr8(map_picture_frames + 1 + record * RECORD_BYTES, 0);
    }

    struct r_a16_y16 made = { 0, 0 };
    do {
        made = MapPictureMakeRecord(rd8(map_picture_list + picture), made.y);
        picture++;
        inc8(scratch_a);
    } while (dec8(scratch_b) != 0);
    return made.a;
}

/*
 * @routine C1:B147 MapPictureMakeRecord
 * WHAT IT DOES: Fills the record of one turning picture.
 * HOW: The low six bits of the byte are the picture's number: its four frames of 128
 * bytes are at $8000 plus 512 times the number. Its place in video memory is $3600 plus
 * 64 words for each picture before it.
 * WAITS: no.
 * Entry: the picture's byte, the record's offset; the count of pictures in $00. Exit: 0,
 * the offset of the next record.
 */
struct r_a16_y16 MapPictureMakeRecord(u8 a, u16 y)
{
    u32 record = map_picture_order + y;
    wr8(record, a);
    wr8(record + 1, 0);
    wr16(record + 2, W((a & 0x3F) << 1 | 0x80, 0));
    wr16(record + 4, (u16)(0x3600 + ((rd16(scratch_a) & (PICTURES - 1)) << 6)));
    wr16(record + 6, 0);
    return (struct r_a16_y16){ 0, (u16)(y + RECORD_BYTES) };
}
