/* The pads: reading them, and the adapter for more pads on the second port. */
#include "som.h"

/* Rotates one bit of a port's answer in at the bottom: data line 0 or 1. */
static u8 shift_in(u8 bits, u8 answer, u8 line)
{
    return (u8)(bits << 1 | (answer >> line & 1));
}

/* Until the console has read the pads by itself. */
static void wait_pads_read(void)
{
    while (rd8(HVBJOY) & 1) { }
}

/*
 * @routine CF:FE00 ScreenFetchPadWords
 * WHAT IT DOES: Gets the words of the three pads into $42, $44 and $46.
 * HOW: Looks for an adapter on the second port. With one, the third pad is its second
 * plug; without, only the two words the console has read are taken and the third is 0.
 * WAITS: until the console has read the pads.
 * Entry: y only handed on. Exit: a $FF with the adapter, 0 without; y 0 with it, else as
 * given.
 */
struct r_a8_y8 ScreenFetchPadWords(u8 y)
{
    enum { ADAPTER_ON_PORT_2 = 0x40 };
    struct r_stack20_stack21_stack22_stack23_stack4 found = ScreenFindPadAdapter(0, 0, 0, 0);

    if (found.stack4 & ADAPTER_ON_PORT_2) {
        struct r_y8_stack10_stack11_stack12_stack13_stack14_stack15_stack16_stack17_stack18_stack19_stack4_stack5_stack7_stack9
            pads = ScreenReadPadAdapter(0, 0, 0);
        wr16(pads_held, W(pads.stack14, pads.stack13));
        wr16(pads_held + 2, W(pads.stack12, pads.stack11));
        wr16(pads_held + 4, W(pads.stack10, pads.stack9));
        return (struct r_a8_y8){ 0xFF, pads.y };
    }
    wr16(pads_held, rd16(JOY1L));
    wr16(pads_held + 2, rd16(JOY2L));
    wr16(pads_held + 4, 0);
    return (struct r_a8_y8){ 0, y };
}

/*
 * @routine CF:FE70 ScreenFindPadAdapter
 * WHAT IT DOES: Tells on which ports an adapter for more pads is plugged in.
 * HOW: Reads data line 1 of both ports eight times with the latch up and eight times with
 * it down. An adapter answers ones only while the latch is up; a line that gives ones both
 * times is no adapter.
 * WAITS: until the console has read the pads.
 * Entry: the four bytes the bits are gathered in; what was in them is shifted out. Exit:
 * those bytes: first port latch down and up, second port latch down and up; then the
 * answer, bit 7 for the first port, bit 6 for the second.
 */
struct r_stack20_stack21_stack22_stack23_stack4 ScreenFindPadAdapter(u8 down_1, u8 up_1, u8 down_2, u8 up_2)
{
    enum { LATCH_UP = 1, ON_PORT_1 = 0x80, ON_PORT_2 = 0x40 };
    u8 found = 0;

    wait_pads_read();
    wr8(JOYSER0, 0);
    wr8(JOYSER0, LATCH_UP);
    for (int i = 0; i < 8; i++) {
        up_1 = shift_in(up_1, rd8(JOYSER0), 1);
        up_2 = shift_in(up_2, rd8(JOYSER1), 1);
    }
    wr8(JOYSER0, 0);
    for (int i = 0; i < 8; i++) {
        down_1 = shift_in(down_1, rd8(JOYSER0), 1);
        down_2 = shift_in(down_2, rd8(JOYSER1), 1);
    }

    if (up_1 == 0xFF && down_1 != 0xFF) {
        found = ON_PORT_1;
    }
    if (up_2 == 0xFF && down_2 != 0xFF) {
        found |= ON_PORT_2;
    }
    return (struct r_stack20_stack21_stack22_stack23_stack4){
        .stack20 = down_1, .stack21 = up_1, .stack22 = down_2, .stack23 = up_2, .stack4 = found
    };
}

/*
 * @routine CF:FF2A ScreenReadPadAdapter
 * WHAT IT DOES: Reads five pads, one on the first port and four on an adapter in the second.
 * HOW: The console has read the first three by itself: pad 1, and on the two data lines of
 * the second port pads 2 and 3. The one bit behind each word is read by hand; it is 1
 * where a pad is plugged in, and goes in below the word's four lowest bits. Setting the
 * programmable port to 0 turns the adapter to its other two pads, whose 16 bits and one
 * more come one by one. The game uses only the first three words.
 * WAITS: until the console has read the pads.
 * Entry: a is not used; the words the bits of pads 5 and 4 are gathered in, what was in
 * them is shifted out. Exit: y 0; pads 3, 2 and 1 in stack9 to stack14, low byte first;
 * the lowest bits with the plug bit of pads 5, 4, 3, 2 and 1 in stack15 to stack19; the
 * words of pads 5 and 4 in stack5 and stack7; 0 in stack4.
 */
struct r_y8_stack10_stack11_stack12_stack13_stack14_stack15_stack16_stack17_stack18_stack19_stack4_stack5_stack7_stack9
ScreenReadPadAdapter(u16 a, u16 pad_5, u16 pad_4)
{
    enum { OTHER_PAIR = 0x00, FIRST_PAIR = 0x80 };

    (void)a;
    wait_pads_read();
    u8 pad_1_high = rd8(JOY1H);
    u8 pad_1_low = rd8(JOY1L);
    u8 plug_1 = shift_in(pad_1_low & 0x0F, rd8(JOYSER0), 0);
    u8 pad_2_high = rd8(JOY2H);
    u8 pad_2_low = rd8(JOY2L);
    u8 pad_3_high = rd8(JOY4H);
    u8 pad_3_low = rd8(JOY4L);
    u8 answer = rd8(JOYSER1);
    u8 plug_2 = shift_in(pad_2_low & 0x0F, answer, 0);
    u8 plug_3 = shift_in(pad_3_low & 0x0F, answer, 1);

    wr8(WRIO, OTHER_PAIR);
    for (int i = 0; i < 16; i++) {
        answer = rd8(JOYSER1);
        pad_4 = (u16)(pad_4 << 1 | (answer & 1));
        pad_5 = (u16)(pad_5 << 1 | (answer >> 1 & 1));
    }
    answer = rd8(JOYSER1);
    u8 plug_4 = shift_in(LO(pad_4) & 0x0F, answer, 0);
    u8 plug_5 = shift_in(LO(pad_5) & 0x0F, answer, 1);
    wr8(WRIO, FIRST_PAIR);

    return (struct r_y8_stack10_stack11_stack12_stack13_stack14_stack15_stack16_stack17_stack18_stack19_stack4_stack5_stack7_stack9){
        .y = 0,
        .stack4 = 0,
        .stack5 = pad_5,
        .stack7 = pad_4,
        .stack9 = pad_3_low, .stack10 = pad_3_high,
        .stack11 = pad_2_low, .stack12 = pad_2_high,
        .stack13 = pad_1_low, .stack14 = pad_1_high,
        .stack15 = plug_5, .stack16 = plug_4, .stack17 = plug_3, .stack18 = plug_2, .stack19 = plug_1
    };
}
