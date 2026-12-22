/* text_money.c: the line of text that says how much money the party has. */
#include "menu/menu_text.h"
#include "menu/text_inside.h"
#include "menu/text_lines.h"

/*
 * @routine C0:1999 TextPrepareMoney
 * @routine C0:19C7 TextMoneyDigits
 * WHAT IT DOES: Makes the party's money a text: seven digits, blanks for the zeros in front, and the word for the money.
 */
const u8 *TextMakeMoney(void)
{
    static KEEP MenuText money;
    const u8 *word = data_at(SET_MENU_TEXTS, data.menu_words[MENU_WORD_GP]);

    money.length = 0;
    TextPutLongNumber(&money, g.party_money);
    do
        TextPutCode(&money, *word);
    while (*word++ != 0);
    return money.codes;
}
