/* Moving colours of a map: rows of the palette that turn, swing or run through sets. Each motion has a record
 * of 16 bytes at $7E:D200: $0 kind, $1 direction, $2 frames left, $3 frames a step, $4 first colour of the
 * row as an offset, $6 step, $8 address of the sets, $A first and last colour of a turning part,
 * $C its length. */
#include "som.h"

enum {
    TURN_ON, TURN_BACK, TURN_BOTH,          /* the colours of a part of the row go round */
    TO_BLACK,                               /* swings between the row and another set */
    SWING,                                  /* the same with a set from ROM */
    ONE_COLOUR,                             /* the last colour of the row alone changes */
    SETS_8,                                 /* runs through 7 sets and the map's own row */
    SETS_16                                 /* the same with 15 sets */
};
enum { ROW_WITHOUT_FIRST = 30 };            /* 15 colours of 2 bytes; a set has as many */
enum { MOTION_BYTES = 16 };

/*
 * @routine C2:BAD6 MapColourMotionStep
 * WHAT IT DOES: Moves the colours of the map on, every other frame.
 * HOW: Each motion has a count of frames; when it runs out it is set again and the motion takes a step.
 * WAITS: no.
 * Entry: the y register. Exit: the same, as the last step left it.
 */
u8 MapColourMotionStep(u8 y)
{
    if (rd8(frame_counter) & 1) {
        return y;
    }
    u8 count = rd8(colour_motion_count);
    if (count == 0) {
        return y;
    }
    wr8(scratch_a, count);
    wr8(scratch_b, 0);
    do {
        u8 motion = rd8(scratch_b);
        if (dec8(colour_motion_wait + motion) & 0x80) {
            wr8(colour_motion_wait + motion, rd8(colour_motion_pace + motion));
            y = MapColourMotionMove(rd8(colour_motion_kind + motion), motion, y);
        }
        wr8(scratch_b, (u8)(rd8(scratch_b) + MOTION_BYTES));
    } while (dec8(scratch_a) != 0);
    return y;
}

static void turn_round(u8 motion)
{
    wr8(colour_motion_back + motion, rd8(colour_motion_back + motion) ^ 1);
}

/* The colours of a part of the row go round by one place. */
static u8 turn_part(u8 motion, bool back, u8 y)
{
    u8 length = rd8(colour_motion_length + motion);
    if (length == 0) {
        return y;
    }
    wr16(scratch_c, rd16(colour_motion_ends + motion));
    u16 at = rd16(colour_motion_row + motion);
    if (!back) {
        at |= rd8(scratch_d);
        u16 last = rd16(screen_palettes + at);
        for (; length != 0; length--) {
            wr16(screen_palettes + at, rd16(map_kept_places + 14 + at));
            at = (u16)(at - 2);
        }
        wr16(screen_palettes + at, last);
    } else {
        at |= rd8(scratch_c);
        u16 first = rd16(screen_palettes + at);
        for (; length != 0; length--) {
            wr16(screen_palettes + at, rd16(screen_palettes + 2 + at));
            at = (u16)(at + 2);
        }
        wr16(screen_palettes + at, first);
    }
    return LO(at);
}

/* Copies a set of 15 colours into the row, behind its first colour. */
static u8 show_set(u8 motion, u8 number, u8 bank)
{
    wr8(WRMPYA, number);
    wr8(WRMPYB, ROW_WITHOUT_FIRST);
    u16 to = (u16)(rd16(colour_motion_row + motion) + 2) | 0x0600;
    u16 sets = rd16(colour_motion_sets + motion);
    u16 from = (u16)(sets + rd16(RDMPYL));
    move_up(AT(0x7E, to), AT(bank, from), ROW_WITHOUT_FIRST);
    return LO(to + ROW_WITHOUT_FIRST);
}

static u8 swing(u8 motion)
{
    u8 now;
    u8 next;

    if (rd8(colour_motion_back + motion) == 0) {
        now = rd8(colour_motion_step + motion);
        next = (u8)(now + 1);
        if (next >= 15) {
            turn_round(motion);
            next = 15;
        }
    } else {
        now = rd8(colour_motion_step + motion);
        next = (u8)(now - 1);
        if (next & 0x80) {
            turn_round(motion);
            next = 0;
        }
    }
    wr8(colour_motion_step + motion, next);
    return show_set(motion, now, 0x7E);
}

static u8 change_one_colour(u8 motion)
{
    inc8(colour_motion_step + motion);
    u16 colour = rd16(colour_motion_row + motion) | 0x001E;
    u16 step = (u16)(rd16(colour_motion_step + motion) << 1) & 0x001E;
    if (step == 0x001E) {
        wr16(screen_palettes + colour, rd16(map_colours + colour));
    } else {
        u16 from = (u16)(step + rd16(colour_motion_sets + motion));
        wr16(screen_palettes + colour, rd16(layer_movements + from));
    }
    return LO(colour);
}

/* The next of `sets` sets; the last one is the map's own row. */
static u8 next_set(u8 motion, u8 sets)
{
    u8 step = (u8)(rd8(colour_motion_step + motion) + 1);
    if (step >= sets) {
        step = 0;
    }
    wr8(colour_motion_step + motion, step);
    if (step != sets - 1) {
        return show_set(motion, step, 0xC8);
    }
    u8 at = rd8(colour_motion_row + motion);
    for (int i = 0; i < 15; i++) {
        wr16(screen_palettes + 2 + at, rd16(map_colours + 2 + at));
        at = (u8)(at + 2);
    }
    return at;
}

/*
 * @routine C2:BB0F MapColourMotionMove
 * WHAT IT DOES: Takes one step of one motion.
 * HOW: Kinds 0 to 2 move the colours of a part of the row round, kind 2 changing its direction after as many
 * steps as the part has colours. Kinds 3 and 4 swing over 16 sets that were mixed in work RAM. Kind 5
 * gives the last colour of the row 15 values from ROM and then its own. Kind 7 and all others run through
 * sets in ROM and end with the map's own row, kept at $7E:DE00.
 * WAITS: no.
 * Entry: the kind, the motion's record, the y register. Exit: the low byte of the place after the last colour
 * written, or what the way there left in y.
 */
u8 MapColourMotionMove(u8 kind, u8 motion, u8 y)
{
    switch (kind) {
    case TURN_ON:
    case TURN_BACK:
        return turn_part(motion, kind != TURN_ON, y);
    case TURN_BOTH: {
        u8 direction = rd8(colour_motion_back + motion);
        u8 step = (u8)(rd8(colour_motion_step + motion) + 1);
        if (step >= rd8(colour_motion_length + motion)) {
            turn_round(motion);
            step = 0;
        }
        wr8(colour_motion_step + motion, step);
        return turn_part(motion, direction != 0, direction);
    }
    case TO_BLACK:
    case SWING:
        return swing(motion);
    case ONE_COLOUR:
        return change_one_colour(motion);
    case SETS_16:
        return next_set(motion, 16);
    case SETS_8:
    default:
        return next_set(motion, 8);
    }
}

/*
 * @routine C2:BC7E MapColourMotionBegin
 * WHAT IT DOES: Sets up the moving colours of a map.
 * HOW: Bit 7 of $1C says that there are any, the rest is the number of the list. The map's own colours are
 * kept at $7E:DE00. The table at $C8:0802 has the start of each list, and the start of the next is its
 * end; the lists at $C8:087B have a byte a motion, two for some kinds. $9B counts the motions.
 * WAITS: no.
 * Entry: a register to keep the high byte of. Exit: that high byte, or the place behind the last record.
 */
u16 MapColourMotionBegin(u16 kept)
{
    wr8(colour_motion_count, 0);
    u8 list = rd8(work_m);
    if (!(list & 0x80)) {
        return W(HI(kept), list);
    }
    list = rd8(work_m) & 0x7F;
    for (u32 i = 0; i < 0x100; i += 2) {
        wr16(map_colours + i, rd16(screen_palettes + i));
        wr16(sprite_palettes_plain + i, rd16(sprite_palettes + i));
    }
    wr8(work_a, rd8(colour_motion_lists + 1 + list));
    wr8(work_b, 0);
    u16 entry = rd8(colour_motion_lists + list);
    wr16(work_c, PTR(colour_motion_mixed));

    u16 motion = 0;
    do {
        u8 order = rd8(colour_motion_orders + entry);
        entry = MapColourMotionAdd(order, entry, motion, order >> 7);
        motion = (u16)(motion + MOTION_BYTES);
        inc8(colour_motion_count);
        entry = (u16)(entry + 1);
    } while (entry < rd16(work_a));
    return motion;
}

/*
 * @routine C2:BCD9 MapColourMotionAdd
 * WHAT IT DOES: Makes the record of one motion.
 * HOW: The order has the row in its low three bits, the speed in the next two and the kind in the top three.
 * With bit 7 a second byte follows, the number of the first set. The kinds that swing get 16 sets
 * mixed in work RAM, 480 bytes, between the row and another set. For kind 4 that is one from ROM. For kind
 * 3 it should be the 32 zero bytes at $C2:BEFD, black, but the bank is given as 1, and there are pieces of
 * program at that address.
 * WAITS: no.
 * Entry: the order, its place in the list, the record, whether the order has bit 7; the next free place for
 * mixed sets in $12. Exit: the place in the list, on the last byte used.
 */
u16 MapColourMotionAdd(u8 order, u16 entry, u16 motion, bool with_set)
{
    if (with_set) {
        entry = (u16)(entry + 1);
        wr8(WRMPYA, rd8(colour_motion_orders + entry));
        wr8(WRMPYB, ROW_WITHOUT_FIRST);
    }
    wr8(colour_motion_row + motion, (u8)((order & 7) << 5));
    wr8(colour_motion_row + 1 + motion, 0);
    u8 speed = order >> 3 & 3;
    wr8(colour_motion_wait + motion, speed);
    wr8(colour_motion_pace + motion, speed);
    wr16(colour_motion_step + motion, 0);
    u16 set = rd16(RDMPYL);
    wr16(colour_motion_sets + motion, (u16)(set + rd16(colour_motion_first_set)));
    wr8(colour_motion_back + motion, 0);
    u8 kind = order >> 5;
    wr8(colour_motion_kind + motion, kind);

    if (kind < TO_BLACK) {
        MapColourMotionFindPart(motion);
        return entry;
    }
    if (kind > SWING) {
        return entry;
    }
    if (kind == TO_BLACK) {
        wr16(object_now, 0xBEFD);
        wr16(work_g, 0x0001);
    } else {
        wr16(object_now, rd16(colour_motion_sets + motion));
        wr16(work_g, 0x00C8);
    }

    u16 colour = (u16)(rd16(colour_motion_row + motion) + 2);
    for (u16 i = 0; i < ROW_WITHOUT_FIRST; i += 2) {
        u32 other = rd24(object_now);
        wr16(scratch_a, rd16(other + i));
        wr16(scratch_c, rd16(screen_palettes + colour));
        wr16(work_i, (u16)(i + rd16(work_c)));
        MapColourMotionMix(LO(i));
        colour = (u16)(colour + 2);
    }
    u16 mixed = rd16(work_c);
    wr16(colour_motion_sets + motion, mixed);
    wr16(work_c, (u16)(mixed + 16 * ROW_WITHOUT_FIRST));
    return entry;
}

/* One part of a colour, between the row's (share $00) and the other set's (share $FF). */
static u8 between(u32 other, u32 own)
{
    u8 part = rd8(other);
    u8 share = rd8(scratch_a);
    if (share == 0) {
        return rd8(own);
    }
    share = (u8)(share + 1);
    if (share == 0) {
        return part;
    }
    wr8(WRMPYA, part);
    wr8(WRMPYB, share);
    u8 rest = (u8)-share;
    part = rd8(own);
    u16 sum = rd16(RDMPYL);
    wr16(WRMPYA, W(rest, part));
    return HI(sum + rd16(RDMPYL));
}

/*
 * @routine C2:BD8D MapColourMotionMix
 * WHAT IT DOES: Mixes 16 steps from one colour to another, one for each of the 16 sets.
 * HOW: Red, green and blue are taken apart into $4 to $6 for the other colour and $7 to $9 for the row's own.
 * The share at $0 goes up by $11 each step. If the row's own colour has bit 15 set it is copied to all
 * sets as it is; then the place is shifted by the offset in y as well, which is 0 in the other case,
 * so that it lands further on than it should.
 * WAITS: no.
 * Entry: the offset of the colour in its set; the other colour in $0, the row's own in $2, the place in the
 * first set in $18. Exit: nothing.
 */
void MapColourMotionMix(u8 shift)
{
    enum { PART = 0x1F };

    wr8(scratch_f, rd16(scratch_a) >> 5 & PART);
    wr8(scratch_e, rd8(scratch_a) & PART);
    wr8(scratch_g, rd8(scratch_b) >> 2 & PART);
    wr8(scratch_i, rd16(scratch_c) >> 5 & PART);
    wr8(scratch_h, rd8(scratch_c) & PART);
    wr8(scratch_i + 1, rd8(scratch_d) >> 2 & PART);
    wr8(scratch_a, 0);
    u8 share;
    do {
        if (!(rd8(scratch_d) & 0x80)) {
            wr8(scratch_c, between(scratch_e, scratch_h));
            wr8(scratch_d, between(scratch_g, scratch_i + 1));
            u8 green = between(scratch_f, scratch_i);
            wr8(scratch_d, (u8)(rd8(scratch_d) << 1 | (green >> 4 & 1)));
            wr8(scratch_d, (u8)(rd8(scratch_d) << 1 | (green >> 3 & 1)));
            wr8(scratch_c, (u8)(green << 5) | rd8(scratch_c));
            shift = 0;
        }
        u16 colour = rd16(scratch_c);
        wr16(AT(0x7E, rd16(work_i)) + shift, colour);
        wr16(work_i, (u16)(rd16(work_i) + ROW_WITHOUT_FIRST));
        share = rd8(scratch_a);
        wr8(scratch_a, (u8)(share + 0x11));
    } while (share + 0x11 <= 0xFF);
}

/*
 * @routine C2:BEB1 MapColourMotionFindPart
 * WHAT IT DOES: Finds the part of a row whose colours go round.
 * HOW: Bit 15 of a colour marks those that stay. The part begins at the first colour without it and ends
 * before the next one with it. In a row where all stay it becomes 1 to 15 (the original loads a 3 for the end
 * that is lost at once). If only the last colour is free, the first of the next row is looked at too, and
 * taken in if it is free.
 * WAITS: no.
 * Entry: the motion's record. Exit: nothing; the number of the first and the last colour, doubled, and the
 * difference are in the record.
 */
void MapColourMotionFindPart(u16 motion)
{
    u16 colour = (u8)(rd8(colour_motion_row + motion) + 2);
    u16 number = 1;
    u8 first = 1;

    while (rd8(screen_palettes + 1 + colour) & 0x80) {
        colour = (u16)(colour + 2);
        number++;
        if (number >= 16) {
            break;
        }
    }
    if (number < 16) {
        first = LO(number);
        colour = (u16)(colour + 2);
        number++;
        while (!(rd8(screen_palettes + 1 + colour) & 0x80)) {
            colour = (u16)(colour + 2);
            number++;
            if (number >= 16) {
                break;
            }
        }
    }
    u16 part = W(number - 1, first);
    wr16(scratch_c, part);
    wr16(colour_motion_ends + motion, (u16)(part << 1));
    u8 last = rd8(scratch_d);
    wr8(colour_motion_length + motion, (u8)(last - rd8(scratch_c)));
}
