/* The player chooses between the answers in the text. */
#include "som.h"

enum {
    PAD_CONFIRM = 0x80, PAD_CANCEL = 0x40, PAD_LEFT = 0x02, PAD_RIGHT = 0x01,
    WINDOW_PAD_HELD = 0x02              /* in money_window_open: wait until the pad is let go */
};

/*
 * @routine C0:1A46 ChoiceRunStep
 * WHAT IT DOES: Runs the step the choosing is at: start, choose, end.
 * HOW: A table of three routines.
 * WAITS: no.
 * Entry: Y is handed on. Exit: the high byte of A, and Y.
 */
struct r_a16_y8 ChoiceRunStep(u8 y)
{
    u8 step = (u8)(rd8(choice_step) << 1);
    return ChoiceStepTable(step, step, y);
}

/*
 * @routine C0:1A52 ChoiceStart
 * WHAT IT DOES: Finds out whose pad chooses, and marks the first answer.
 * HOW: The last of the three heroes with the top bit set at $D9, the first one if none
 * has it; twice its number goes to window_pattern_from for reading the pad.
 * WAITS: no.
 * Entry: nothing. Exit: the high byte of A, and Y.
 */
struct r_a16_y8 ChoiceStart(void)
{
    u16 player = 3;
    while (player != 0 && !(rd8(DP(player_hero_bits_from_one, player)) & 0x80)) {
        player--;
    }
    if (player != 0) {
        player--;
    }
    wr16(window_pattern_from, (u16)(player * 2));
    wr8(menu_choice_count, 0);
    struct r_a16_y8 r = ChoiceTurnMark();
    wr8(menu_pad_wait, 0);
    inc8(choice_step);
    return r;
}

/*
 * @routine C0:1A76 ChoiceWait
 * WHAT IT DOES: The step in which the player chooses.
 * HOW: Reads the pad once.
 * WAITS: no.
 * Entry: Y is handed on. Exit: the high byte of A, and Y.
 */
struct r_a16_y8 ChoiceWait(u8 y)
{
    return ChoiceReadPad(y);
}

/*
 * @routine C0:1A7A ChoiceEnd
 * WHAT IT DOES: Ends the choosing; the text goes on where the answer said.
 * HOW: Tells the text's main routine with bit 7 of text_status to take the new text
 * pointer, and leaves it the command that closes the page.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void ChoiceEnd(void)
{
    set8(text_status, 0x80);
    clear8(money_window_open, WINDOW_PAD_HELD);
    wr8(choice_step, 0);
    wr8(text_command, 0);
    wr8(text_command, 0x51);
}

/*
 * @routine C0:1A96 ChoiceReadPad
 * WHAT IT DOES: Reads the choosing player's pad and does what the button says.
 * HOW: Only one button at a time counts, and only after the pad was let go. The four
 * buttons' routines are called one after the other, each with the answer
 * whether it is its button.
 * WAITS: no.
 * Entry: Y is handed to the pad reader. Exit: the high byte of A, and Y.
 */
struct r_a16_y8 ChoiceReadPad(u8 y)
{
    struct r_a16_y16 in = MenuReadPadsDoor(y);
    u16 player = rd16(window_pattern_from);
    u8 pad = rd8(DP(pads_held + 1, player));
    if (pad == 0) {
        clear8(money_window_open, WINDOW_PAD_HELD);
        return (struct r_a16_y8){ W(HI(in.a), WINDOW_PAD_HELD), (u8)in.y };
    }
    u8 window = rd8(money_window_open);
    if (window & WINDOW_PAD_HELD) {
        return (struct r_a16_y8){ W(pad, window), (u8)in.y };
    }
    struct r_a16_y8 r = ChoiceConfirm(W(window, pad), (u8)in.y, pad == PAD_CONFIRM);
    r = ChoiceCancel(W(HI(r.a), pad), r.y, pad == PAD_CANCEL);
    r = ChoiceLeft(W(HI(r.a), pad), r.y, pad == PAD_LEFT);
    r = ChoiceRight(W(HI(r.a), pad), r.y, pad == PAD_RIGHT);
    set8(money_window_open, WINDOW_PAD_HELD);
    return r;
}

/*
 * @routine C0:1ACF ChoiceConfirm
 * WHAT IT DOES: Takes the marked answer: the text goes on at its part.
 * HOW: Behind the choices in the text stand words, one for cancelling and then one for
 * each answer; the text pointer is set to the answer's word.
 * WAITS: no.
 * Entry: z when it is this button; A and Y are handed on. Exit: A's low byte as it
 * was, its high byte, and Y.
 */
struct r_a16_y8 ChoiceConfirm(u16 a, u8 y, bool z)
{
    if (!z) {
        return (struct r_a16_y8){ a, y };
    }
    u16 answer = rd16(menu_choice_count) & 0xFF;
    u16 word = (u16)((answer + 1) * 2 + rd16(choice_pointer));
    wr16(choice_pointer, word);
    wr16(text_pointer, word);
    inc8(choice_step);
    struct r_a16_y16 r = MenuSoundConfirm();
    return (struct r_a16_y8){ W(HI(r.a), LO(a)), (u8)r.y };
}

/*
 * @routine C0:1AF1 ChoiceCancel
 * WHAT IT DOES: Leaves the choosing without an answer, where the text allows it.
 * HOW: The word for cancelling, read in the text's bank, must not be 0; the text goes on at it.
 * WAITS: no.
 * Entry: z when it is this button; A and Y are handed on. Exit: A's low byte as it
 * was, its high byte, and Y.
 */
struct r_a16_y8 ChoiceCancel(u16 a, u8 y, bool z)
{
    if (!z) {
        return (struct r_a16_y8){ a, y };
    }
    u16 at = rd16(choice_pointer);
    u32 bank = (u32)rd8(text_bank) << 16;
    u8 low = rd8(bank + PTR(at_pointer) + at);
    if ((low | rd8(bank + PTR(at_pointer + 1) + at)) == 0) {
        return (struct r_a16_y8){ a, y };
    }
    wr16(text_pointer, rd16(choice_pointer));
    wr8(choice_step, (u8)(rd8(choice_step) + 1));
    struct r_a16_y16 r = MenuSoundCancel();
    return (struct r_a16_y8){ W(HI(r.a), LO(a)), (u8)r.y };
}

/* The mark goes from one answer to another; both times it is turned round. */
static struct r_a16_y8 mark_answer(u16 a, u8 answer)
{
    wr8(menu_choice_count, answer);
    struct r_a16_y8 r = ChoiceTurnMark();
    r.a = W(HI(r.a), LO(a));
    return r;
}

/*
 * @routine C0:1B20 ChoiceLeft
 * WHAT IT DOES: Marks the answer before the marked one.
 * HOW: Before the first comes the last.
 * WAITS: no.
 * Entry: z when it is this button; A and Y are handed on. Exit: A's low byte as it
 * was, its high byte, and Y.
 */
struct r_a16_y8 ChoiceLeft(u16 a, u8 y, bool z)
{
    if (!z) {
        return (struct r_a16_y8){ a, y };
    }
    (void)ChoiceTurnMark();
    u8 answer = (u8)(rd8(menu_choice_count) - 1);
    if (answer == 0xFF) {
        answer = (u8)(rd8(choice_count) - 1);
    }
    return mark_answer(a, answer);
}

/*
 * @routine C0:1B3B ChoiceRight
 * WHAT IT DOES: Marks the answer behind the marked one.
 * HOW: Behind the last comes the first.
 * WAITS: no.
 * Entry: z when it is this button; A and Y are handed on. Exit: A's low byte as it
 * was, its high byte, and Y.
 */
struct r_a16_y8 ChoiceRight(u16 a, u8 y, bool z)
{
    if (!z) {
        return (struct r_a16_y8){ a, y };
    }
    (void)ChoiceTurnMark();
    u8 answer = (u8)(rd8(menu_choice_count) + 1);
    if (answer >= rd8(choice_count)) {
        answer = 0;
    }
    return mark_answer(a, answer);
}

/*
 * @routine C0:1B55 ChoiceTurnMark
 * WHAT IT DOES: Turns the colour of the marked answer round, with the sound of a cursor.
 * HOW: Bit 3 of the high byte of each of its tiles, two rows, from its first column to the
 * next answer's. A Japanese column of characters is turned into a column of tiles
 * by a table, as four characters take seven. An answer of no width would turn 65536 tiles.
 * WAITS: no.
 * Entry: nothing. Exit: the high byte of A, and Y, which is 0.
 */
struct r_a16_y8 ChoiceTurnMark(void)
{
    enum { OTHER_COLOUR = 0x08, FIRST_CELL = VER(0x44, 0x40) };

    (void)MenuSoundCursor();
    u8 answer = rd8(menu_choice_count);
    u8 first = rd8(choice_columns + answer);
#if JP
    first = rd8(kana_column_tiles + first);
#endif
    wr8(menu_scratch, first);
    u8 behind = rd8(choice_columns + 1 + answer);
#if JP
    behind = rd8(kana_column_tiles + behind);
#endif
    u16 tiles = (u8)(behind - rd8(menu_scratch));
    wr8(menu_scratch + 1, 0);
    u8 line = rd8(text_line);
    u16 start = (u16)(line * 128 + FIRST_CELL);
    start = (u16)(start + rd16(menu_scratch));
    start = (u16)(start + rd16(menu_scratch));

    u16 at = start;
    do {
        wr8(window_map + 1 + at, rd8(window_map + 1 + at) ^ OTHER_COLOUR);
        wr8(window_map + 65 + at, rd8(window_map + 65 + at) ^ OTHER_COLOUR);
        at += 2;
    } while (--tiles != 0);
    set8(text_status, 0x44);
    return (struct r_a16_y8){ W(HI(start), 0), 0 };
}

/*
 * @routine C0:1BA5 MenuSoundConfirm
 * WHAT IT DOES: Plays the sound of a choice made.
 * HOW: Number 6 of the menus' sounds.
 * WAITS: no.
 * Entry: nothing. Exit: the high byte of A, and Y.
 */
struct r_a16_y16 MenuSoundConfirm(void)
{
    return MenuSoundPlay(6, 0);
}

/*
 * @routine C0:1BAA MenuSoundCursor
 * WHAT IT DOES: Plays the sound of a cursor that moves.
 * HOW: Number 4 of the menus' sounds.
 * WAITS: no.
 * Entry: nothing. Exit: Y.
 */
u16 MenuSoundCursor(void)
{
    return MenuSoundPlay(4, 0).y;
}

/*
 * @routine C0:1BAF MenuSoundCancel
 * WHAT IT DOES: Plays the sound of going back.
 * HOW: Number 5 of the menus' sounds.
 * WAITS: no.
 * Entry: nothing. Exit: the high byte of A, and Y.
 */
struct r_a16_y16 MenuSoundCancel(void)
{
    return MenuSoundPlay(5, 0);
}

/*
 * @routine C0:1BB2 MenuSoundPlay
 * WHAT IT DOES: Plays one of the menus' sounds and keeps the low byte of A.
 * HOW: The sound's number goes to the routine that plays it; what the jumping routine
 * pushed comes back as the low byte of A.
 * WAITS: no.
 * Entry: A the number, s1 the low byte to bring back. Exit: A and Y.
 */
struct r_a16_y16 MenuSoundPlay(u8 a, u8 s1)
{
    struct r_a16_y16 r = MenuSound(a);
    r.a = W(HI(r.a), s1);
    return r;
}
