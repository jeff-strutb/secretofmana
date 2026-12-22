/* Event orders for the game's flags: setting them, counting them and choosing by them. */
#include "som.h"

/* Each flag is a byte from $CF00. Its low four bits are the value the events use. */
enum { VALUE = 0x0F, KEPT = 0xF0 };

static u8 order_byte(u8 at)
{
    return rd8(rd24(event_pointer) + at);
}

/*
 * @routine C1:EC46 EventOrderFlagUp
 * WHAT IT DOES: Event order $29: counts a flag up by one, at most to 15.
 * HOW: The byte behind the order is the flag. The first flag, the beginning of the game, is special:
 * while it is 0 and bit 7 of $ED is clear, that bit is set, the presses are forgotten and the flag stays
 * 0; with the bit set the flag becomes 1, the game's data are made ready and the status line is shown.
 * WAITS: for the vertical blank when the status line is shown.
 * Entry: y handed through. Exit: nothing.
 */
void EventOrderFlagUp(u8 y)
{
    u8 flag = rd8(scratch_f);
    u8 value = rd8(event_flags + flag);
    if (flag != 0 || value != 0) {
        value = (u8)(value + 1) & VALUE;
        wr8(scratch_a, value != 0 ? value : VALUE);
        EventSetFlagAndRun(flag, y);
        return;
    }
    u8 started = rd8(map_has_fights);
    if (!(started & 0x80)) {
        wr8(map_has_fights, started ^ 0x80);
        wr8(pads_pressed, 0);
        wr8(pads_pressed + 1, 0);
        wr8(pads_pressed + 2, 0);
        wr8(scratch_a, 0);
        EventSetFlagAndRun(0, y);
        return;
    }
    inc8(event_flags);
    inc16(event_pointer);
    inc16(event_pointer);
    EffectLightRing();
    ScreenHealthRebuildShown();
}

/*
 * @routine C1:EC7F EventOrderFlagDown
 * WHAT IT DOES: Event order $2A: counts a flag down by one, at least to 0.
 * HOW: The byte behind the order is the flag.
 * WAITS: no.
 * Entry: y handed through. Exit: nothing.
 */
void EventOrderFlagDown(u8 y)
{
    u8 flag = rd8(scratch_f);
    u8 value = rd8(event_flags + flag) & VALUE;
    wr8(scratch_a, value != 0 ? (u8)(value - 1) : 0);
    EventSetFlagAndRun(flag, y);
}

/*
 * @routine C1:EC8D EventSetFlagAndRun
 * WHAT IT DOES: Gives a flag a new value and goes on with the event.
 * HOW: The high four bits of the flag's byte stay. The order is two bytes long.
 * WAITS: no.
 * Entry: x the flag, y handed through, $0000 the value. Exit: nothing.
 */
void EventSetFlagAndRun(u8 x, u8 y)
{
    u8 kept = rd8(event_flags + x) & KEPT;
    wr8(event_flags + x, kept | rd8(scratch_a));
    inc16(event_pointer);
    inc16(event_pointer);
    EventRun(y);
}

/*
 * @routine C1:EE8C EventOrderFlagSet
 * WHAT IT DOES: Event order $30: gives a flag a value.
 * HOW: The flag and the value stand behind the order. The high four bits of the flag's byte stay. The
 * event's turn ends.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EventOrderFlagSet(void)
{
    wr8(scratch_a, order_byte(2));
    u8 flag = rd8(scratch_f);
    u8 kept = rd8(event_flags + flag) & KEPT;
    wr8(event_flags + flag, kept | rd8(scratch_a));
    wr16(event_pointer, (u16)(rd16(event_pointer) + 3));
}

/*
 * @routine C1:F140 EventOrderIfFlag
 * WHAT IT DOES: Event order $42: does the next order only if a flag lies in a span.
 * HOW: The flag and one byte with the least value (high digit) and the greatest (low digit) stand behind
 * the order. Outside the span two bytes more are passed. The whole byte of the flag is compared.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EventOrderIfFlag(void)
{
    u8 span = order_byte(2);
    wr8(scratch_b, span);
    wr8(scratch_a, span & 0x0F);
    wr8(scratch_b, rd8(scratch_b) >> 4);
    u8 flag = rd8(scratch_f);
    u16 next = (u16)(rd16(event_pointer) + 3);
    u8 value = rd8(event_flags + flag);
    if (value < rd8(scratch_b) || value > rd8(scratch_a)) {
        next = (u16)(next + 2);
    }
    wr16(event_pointer, next);
    EventRun(LO(next));
}

/*
 * @routine C1:F16F EventOrderFlagBits
 * WHAT IT DOES: Event order $43: works on a flag with a number and looks at the result.
 * HOW: The first byte behind the order is the way and the number, the second the flag; the common
 * routine does the rest.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EventOrderFlagBits(void)
{
    wr8(scratch_e, order_byte(2));
    EventFlagBits(2);
}

/*
 * @routine C1:F175 EventFlagBits
 * WHAT IT DOES: Joins a flag's value and a number, and goes on with the event only if the result is not 0.
 * HOW: The way is in the high digit: bit 4 or else bit 5 sets the number's bits, else bit 6 turns them
 * over, else the value stays; bit 7 puts the result back into the flag. The first two do the same. With
 * a result of 0 the order is not passed, so it is done again in every frame until something else changes
 * the flag.
 * WAITS: no; it looks once a frame.
 * Entry: y handed through, $0004 the flag, $0005 the way and the number. Exit: nothing.
 */
void EventFlagBits(u8 y)
{
    enum { SET = 0x10, SET_TOO = 0x20, TURN = 0x40, STORE = 0x80 };

    u8 flag = rd8(scratch_e);
    wr8(scratch_c, rd8(event_flags + flag) & VALUE);
    u8 way = rd8(scratch_f);
    if (way & (SET | SET_TOO | TURN)) {
        u8 number = rd8(scratch_f);
        u8 value = rd8(scratch_c);
        value = way & (SET | SET_TOO) ? number | value : number ^ value;
        wr8(scratch_c, value & VALUE);
    }
    if (rd8(scratch_f) & STORE) {
        u8 kept = rd8(event_flags + flag) & KEPT;
        wr8(event_flags + flag, kept | rd8(scratch_c));
    }
    if (rd8(scratch_c) != 0) {
        EventGoOnAt((u16)(rd16(event_pointer) + 3), y);
    }
}

/*
 * @routine C1:F1BE EventPassFive
 * WHAT IT DOES: Passes an order of five bytes and goes on. Nothing calls it.
 * HOW: Runs into the next routine.
 * WAITS: no.
 * Entry: y handed through. Exit: nothing.
 */
void EventPassFive(u8 y)
{
    EventGoOnAt((u16)(rd16(event_pointer) + 5), y);
}

/*
 * @routine C1:F1C6 EventGoOnAt
 * WHAT IT DOES: Goes on with the event at another place in the same bank.
 * HOW: Sets the pointer and runs the next order.
 * WAITS: no.
 * Entry: a the place, y handed through. Exit: nothing.
 */
void EventGoOnAt(u16 a, u8 y)
{
    wr16(event_pointer, a);
    EventRun(y);
}

/*
 * @routine C1:F1CF EventOrderTwoFlags
 * WHAT IT DOES: Event order $48: works on a flag with the value of another flag.
 * HOW: Behind the order stand the way, the flag and the other flag. Its value takes the number's place,
 * the pointer is counted up by one for the longer order, and the routine for one flag does the rest. If
 * that ends with 0 the pointer is left one byte too far.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EventOrderTwoFlags(void)
{
    wr8(scratch_e, order_byte(2));
    u8 other = order_byte(3);
    clear8(scratch_f, 0x0F);
    u8 value = rd8(event_flags + other) & VALUE;
    wr8(scratch_f, value | rd8(scratch_f));
    inc16(event_pointer);
    EventFlagBits(3);
}
