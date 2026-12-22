/* Moving colours: objects that glow or shimmer. */
#include "som.h"

/* Flags of a cycle; bit 7, looked at by the callers, says that it runs. */
enum {
    BACK_AND_FORTH = 0x01,      /* turns round at the end instead of starting over */
    ROTATE = 0x20,              /* turns colours round inside the palette */
    BACKWARDS = 0x40            /* on the way back */
};

/* One step through the rows of colours from `first` to `last`. */
static u8 next_row(u32 flags, u32 first, u32 last, u32 now)
{
    u8 mode = rd8(scratch_a);
    u8 row = rd8(now);

    if (!(mode & BACKWARDS)) {
        if (row < rd8(last)) {
            row++;
            wr8(now, row);
            return row;
        }
        wr8(scratch_a, mode >> 1);
        if (!(mode & BACK_AND_FORTH)) {
            row = rd8(first);
            wr8(now, row);
            return row;
        }
        row--;
    } else {
        if (row > rd8(first)) {
            row--;
            wr8(now, row);
            return row;
        }
        row++;
    }
    wr8(now, row);
    wr8(flags, rd8(flags) ^ BACKWARDS);
    return row;
}

/* Copies row `row` of a table of colours to the sprite palettes. */
static u16 copy_row(u16 to, u8 row, u8 row_size, u8 bank, u16 table, u16 colours)
{
    wr8(WRMPYA, row);
    wr8(WRMPYB, row_size);
    wr8(scratch_p, bank);
    wr16(scratch_n, (u16)(table + rd16(RDMPYL)));
    wr16(scratch_k, colours);
    do {
        wr16(sprite_palettes + to, rd16(rd24(scratch_n)));
        inc16(scratch_n);
        inc16(scratch_n);
        to += 2;
    } while (dec16(scratch_k) != 0);
    return to;
}

/*
 * @routine C0:ED08 EffectCyclePalette
 * WHAT IT DOES: Moves the colours of an object's whole palette one step on,
 * every fourth frame.
 * HOW: The record has flags at $100, the first and last row at $101 and $102
 * and the row now at $103. The rows are palettes of 15 colours at C8:1000. With
 * bit 5 of the flags the colours already in the palette turn round instead,
 * between two places counted from colour 0.
 * WAITS: no.
 * Entry: a the flags, x the record's offset, y only handed back. Exit: y the
 * place after the last colour written, or as given.
 */
u16 EffectCyclePalette(u8 a, u16 x, u16 y)
{
    wr8(scratch_a, a);
    if (rd8(frame_counter) & 3) {
        return y;
    }
    if (rd8(scratch_a) & ROTATE) {
        u8 end = rd8(palette_cycle_now + x);
        u8 start = rd8(palette_cycle_first + x);
        return EffectRotateColours(W(end, start), (u16)(rd16(object_colours_at + x) - 2));
    }
    u8 row = next_row(palette_cycle_flags + x, palette_cycle_first + x, palette_cycle_last + x, palette_cycle_now + x);
    u16 to = rd16(object_colours_at + x);
    return copy_row(to, row, 30, 0xC8, 0x1000, 15);
}

/*
 * @routine C0:EDA8 EffectRotateColours
 * WHAT IT DOES: Turns a stretch of colours round by one place.
 * HOW: Every colour takes the next one's value and the last takes the first
 * one's. A stretch of only one colour changes places with the colour after it.
 * WAITS: no.
 * Entry: a the first colour in the low byte and the last in the high byte, 0
 * to 15; y the palette's place at $0700. Exit: y the last colour's place.
 */
u16 EffectRotateColours(u16 a, u16 y)
{
    wr16(scratch_o, y);
    u16 at = (u16)((LO(a) & 0x0F) * 2 + rd16(scratch_o));
    wr16(scratch_o, (u16)((HI(a) & 0x0F) * 2 + rd16(scratch_o)));

    u16 first = rd16(sprite_palettes + at);
    do {
        wr16(sprite_palettes + at, rd16(sprite_palettes + 2 + at));
        at += 2;
    } while (at < rd16(scratch_o));
    wr16(sprite_palettes + at, first);
    return at;
}

/*
 * @routine C0:EDD7 EffectCyclePart
 * WHAT IT DOES: Moves a few colours of an object's palette one step on, at a
 * speed of their own.
 * HOW: As the cycle of a whole palette, with the flags and rows from $104 on,
 * rows of 5 colours at D1:F600 and the place in $FA of the record. The high
 * digit of $47 is the number of frames to let pass, the low digit counts them
 * and is filled from the high one again.
 * WAITS: no.
 * Entry: a the flags, x the record's offset, y only handed back. Exit: y the
 * place after the last colour written, or as given.
 */
u16 EffectCyclePart(u8 a, u16 x, u16 y)
{
    wr8(scratch_a, a);
    u8 pace = rd8(object_colour_pace + x);
    if (pace & 0xF0) {
        if (pace & 0x0F) {
            wr8(object_colour_pace + x, (u8)(pace - 1));
            return y;
        }
        pace >>= 4;
        wr8(object_colour_pace + x, pace | rd8(object_colour_pace + x));
    }
    if (rd8(scratch_a) & ROTATE) {
        u8 end = rd8(part_cycle_now + x);
        u8 start = rd8(part_cycle_first + x);
        return EffectRotateColours(W(end, start), rd16(object_few_colours_at + x));
    }
    u8 row = next_row(part_cycle_flags + x, part_cycle_first + x, part_cycle_last + x, part_cycle_now + x);
    u16 to = rd16(object_few_colours_at + x);
    return copy_row(to, row, 10, 0xD1, 0xF600, 5);
}
