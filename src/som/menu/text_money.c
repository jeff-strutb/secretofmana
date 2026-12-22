/* The line of text that says how much money the party has. */
#include "som.h"

/*
 * @routine C0:1999 TextPrepareMoney
 * WHAT IT DOES: Makes the party's money a line of text and points the text at it.
 * HOW: Copies the amount to where it is turned into digits, writes the digits as
 * characters at choice_windows, and sets the text pointer there.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void TextPrepareMoney(void)
{
    for (u16 i = 0; i < 4; i++) {
        wr8(number_digits + i, rd8(party_money + i));
    }
    TextMakeDigits();
    TextMoneyDigits();
    wr16(text_pointer, PTR(choice_windows));
    wr8(text_bank, BANK(choice_windows));
}

/*
 * @routine C0:19C7 TextMoneyDigits
 * WHAT IT DOES: Writes the seven digits of an amount as text, with the word for the
 * money behind them.
 * HOW: Zeros in front of the number become blanks, all but the last digit. A
 * Japanese digit takes two bytes, the first of which chooses its page of the
 * font. The word is copied with its end byte.
 * WAITS: no.
 * Entry: the digits at number_digits. Exit: nothing.
 */
void TextMoneyDigits(void)
{
    enum { DIGITS = 7, BLANK = VER(0x80, 0xFF), DIGIT_ZERO = VER(0xB5, 0x80) };
    u16 from = 0, to = 0;

    while (from < DIGITS - 1 && rd8(number_digits + from) == 0) {
        wr8(choice_windows + to, BLANK);
        from++;
        to++;
    }
    for (; from < DIGITS; from++) {
#if JP
        wr8(choice_windows + to, 0x60);
        to++;
#endif
        u8 digit = rd8(number_digits + from);
        wr8(choice_windows + to, (u8)(digit + DIGIT_ZERO));
        to++;
    }
    wr8(choice_windows + to, 0);
    u8 c;
    from = 0;
    do {
        c = rd8(money_word + from);
        wr8(choice_windows + to, c);
        from++;
        to++;
    } while (c != 0);
}
