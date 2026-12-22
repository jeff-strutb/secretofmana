/* Printing the letters of a text: the order in which the steps of a line are done. */
#include "som.h"

enum {
    FLIGHT_SCREEN = 7,          /* the background mode of the flight over the world */
    OP_CLEAR = 0x52,
    WINDOW_TALK = 0,
    LAST_LETTER_STEP = VER(8, 12),      /* the step that is reached when a line's letters are all made */
    CLEAR_ASKED = 0x40          /* in the flags at $1D00: the window is full */
};

/*
 * @routine C0:111A TextOrderLetters
 * WHAT IT DOES: Text order $53, which every letter is, and the other orders without a routine of their own:
 * prints the text, one step a frame.
 * HOW: If the window is full the order turns into the one that clears it. Else the step in $A15D picks the
 * routine from the table.
 * WAITS: no.
 * Entry: A (its high byte) and Y the text pointer. Exit: A (its high byte) and Y as the step leaves them.
 */
struct r_a16_y8 TextOrderLetters(u16 a, u16 text)
{
    if (rd8(text_state) & CLEAR_ASKED) {
        clear8(text_state, CLEAR_ASKED);
        wr8(text_command, OP_CLEAR);
        return (struct r_a16_y8){ a, (u8)text };
    }
    u8 number = rd8(text_step);
    u8 step = (u8)(number << 1);
    return TextPrintStepTable(step, step, text, number >> 7);
}

/*
 * @routine C0:113F TextStepReadLine
 * WHAT IT DOES: First step of a line: reads the letters of the script that go into it.
 * HOW: Marks the text as running and hands over to the reader, which is another one in each version.
 * WAITS: no.
 * Entry: A (its high byte). Exit: A (its high byte) and Y as the reader leaves them.
 */
struct r_a16_y8 TextStepReadLine(u16 a)
{
    set8(text_status, 0x01);
#if JP
    (void)a;
    struct r_a16_y8 out = TextReadLineKana();
#else
    struct r_a16_y8 out = TextReadLine(a);
#endif
    inc8(text_step);
    return out;
}

/*
 * @routine C0:1150 TextStepLoadLetters
 * WHAT IT DOES: Second step of a line: fetches the pictures of its letters.
 * HOW: Hands over to the routine that copies them; an empty line sets the step itself.
 * WAITS: no.
 * Entry: Y. Exit: A (its high byte) and Y as the copying leaves them.
 */
struct r_a16_y8 TextStepLoadLetters(u8 y)
{
    struct r_a16_y8 out = TextDrawLine(y);
    inc8(text_step);
    return out;
}

/*
 * @routine C0:1157 TextStepLoadMarks
 * WHAT IT DOES: Third step of a line: in the Japanese version a second pass over the letters' pictures.
 * HOW: The American version has nothing to do here and calls a routine that returns at once.
 * WAITS: no.
 * Entry: A and Y, handed through in the American version. Exit: A (its high byte) and Y: as the pass leaves
 * them, or as they came.
 */
struct r_a16_y8 TextStepLoadMarks(u16 kept, u8 letter)
{
#if JP
    (void)kept;
    (void)letter;
    struct r_a16_y8 out = TextUnpackRows();
#else
    struct r_a16_y8 out = { kept, letter };
    TextUnpackNothing();
#endif
    inc8(text_step);
    return out;
}

/*
 * @routine C0:115E TextStepFourth
 * WHAT IT DOES: Fourth step of a line: works on the pictures of the letters.
 * HOW: Hands over to the routine for it.
 * WAITS: no.
 * Entry: nothing. Exit: A (its high byte) and Y as that routine leaves them.
 */
struct r_a16_y8 TextStepFourth(void)
{
    struct r_a16_y8 out = TextBorderUpDown();
    inc8(text_step);
    return out;
}

/*
 * @routine C0:1165 TextStepFifth
 * WHAT IT DOES: Fifth step of a line: ends the work on the pictures and sets the counters of the showing.
 * HOW: Hands over to the routine for it, then clears the two counters.
 * WAITS: no.
 * Entry: the carry, clear in the game. Exit: A (its high byte) and Y as that routine leaves them.
 */
struct r_a16_y8 TextStepFifth(bool carry)
{
    struct r_a16_y8 out = TextBorderSides(carry);
    wr16(menu_dma_bytes, 0);
    wr16(menu_scratch, 0);
    inc8(text_step);
    return out;
}

/*
 * @routine C0:1175 TextStepShow
 * WHAT IT DOES: The step that shows the letters.
 * HOW: In the flight the whole line at once as sprites. In the message and money windows the whole line at
 * once too. In the talk window it gets the picture of the line ready and shows the first letter.
 * WAITS: no.
 * Entry: nothing. Exit: A (its high byte) and Y as the last work leaves them.
 */
struct r_a16_y8 TextStepShow(void)
{
    if (rd8(text_mode) == FLIGHT_SCREEN) {
        return TextSpritesNextBlock();
    }
    if (rd8(window_kind) != WINDOW_TALK) {
        return TextShowWholeLine();
    }
    u16 y = TextPrepareChar();
#if JP
    struct r_a16_y16 out = TextShowNextKana(y);
#else
    struct r_a16_y16 out = TextShowNextChar(y);
#endif
    inc8(text_step);
    TextStepShowMore();
    return (struct r_a16_y8){ out.a, (u8)out.y };
}

/*
 * @routine C0:118B TextStepShowMore
 * WHAT IT DOES: Sees whether the line is all shown, and asks for the window to be sent.
 * HOW: The routine that shows a letter has moved the step on when the line is done; if not, the step goes
 * back by one and the next letter's turn comes in the next frame.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void TextStepShowMore(void)
{
    if (rd8(text_step) != LAST_LETTER_STEP) {
        dec8(text_step);
    }
    TextAskWindowSend();
}

/*
 * @routine C0:1197 TextShowWholeLine
 * WHAT IT DOES: Shows all the letters of a line in one frame.
 * HOW: The routine for one letter again and again, until it has moved the step on.
 * WAITS: no.
 * Entry: nothing. Exit: A (its high byte) and Y as the last letter leaves them.
 */
struct r_a16_y8 TextShowWholeLine(void)
{
    struct r_a16_y16 out;

    out.y = TextPrepareLine();
    inc8(text_step);
    do {
#if JP
        out = TextShowNextKana(out.y);
#else
        out = TextShowNextChar(out.y);
#endif
    } while (rd8(text_step) != LAST_LETTER_STEP);
    inc8(text_step);
    TextAskWindowSend();
    return (struct r_a16_y8){ out.a, (u8)out.y };
}

/*
 * @routine C0:11AA TextAskWindowSend
 * WHAT IT DOES: Asks the vertical blank to send the letters and the window map.
 * HOW: Four bits in the flags at $1D04; then the shared return.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void TextAskWindowSend(void)
{
    set8(text_status, 0x66);
    TextStepDone();
}
