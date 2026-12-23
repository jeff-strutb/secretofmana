/* touch_help.c: see touch_help.h. */
#include "menu/touch_help.h"

#include "input/told.h"
#include "menu/text_lines.h"
#include "pause/letters.h"
#include "system/kept.h"
#include "system/language.h"

/* A row of a help window is read in two lines, the first of LINE_LETTERS letters: one that has no more ends with two line ends, a longer one
   with one. Each has as many rows as the game's own, which the window counts on. By g.help_text. */
static const char *const japanese_texts[] = {
    "「ニューゲーム」は、最初から始めます。\n" "「ニューゲーム+」は、いろいろ変わっています。\n"
    "「ゲームにさんか」は、ネットワークであそびます。\n" "「ゲームファイル」は、続きから始めます。\n",
    "セーブをすると、ふるいデータが消えます。\n" "セーブする:「セーブ」  しない:「戻る」",
    "ゲージをなぞるとカラーが変わります。\n" "ウィンドウを左右になぞるともよう、上下でわくが変わります。\n" "「OK」でとうろく、「戻る」でキャンセル",
    NULL,
    "行動パターンを決めてください。\n" "パワーをどこまでためますか?\n" "012345678",
    "武器のレベルかくにんができます。\n" "見たい武器をさわると、見ることができます。\n\n",
    "魔法のレベルかくにんができます。\n" "見たい精れいをさわると、見ることができます。\n\n",
    "へんこうしたいボタンのウィンドウをさわってください。\n" "上のコントローラーをさわると、タイプが変わります。\n"
    "「OK」でとうろく、「戻る」でキャンセル\n\n",
    NULL
};
static const char *const english_texts[] = {
    "TAP “NEW GAME” TO START FROM THE BEGINNING.\n" "TAP “NEW GAME +” FOR THE SAME WITH MANY CHANGES.\n"
    "TAP “JOIN GAME” TO PLAY WITH OTHERS ON YOUR NETWORK.\n" "TAP “GAME FILE” TO START FROM WHERE YOU LAST SAVED.\n",
    "SAVING OVER AN OLD FILE WILL ERASE THE OLD DATA.\n" "TAP “SAVE” TO SAVE IT.  TAP “BACK” TO LEAVE IT.",
    "DRAG A GAUGE TO CHANGE ITS COLOR. SWIPE THE WINDOW ABOVE:\n" "SIDEWAYS FOR ITS PATTERN, UP AND DOWN FOR ITS FRAME.\n"
    "TAP “OK” TO SET.  TAP “BACK” TO EXIT.",
    " TAP A LETTER TO ENTER IT, OR THE NAME TO TYPE IT.\n" " NAMES CAN BE UP TO 6 LETTERS LONG.\n" " TAP “OK” TO CONTINUE.\n\n",
    "TAP A PLACE FOR ACTION TYPE AND A LEVEL FOR THE GAUGE.\n" "KEEP GAUGE UP TO WHICH LEVEL?  TAP IT, THEN TAP “OK”.\n" " 0 1 2 3 4 5 6 7 8",
    "CHECK THE WEAPON SKILL/LEVEL DATA HERE.\n" "TAP A WEAPON TO SEE ITS DATA.\n\n\n",
    "CHECK THE MAGIC SKILL/LEVEL DATA HERE.\n" "TAP AN ELEMENTAL TO SEE ITS DATA.\n\n",
    "TAP A WINDOW TO CHANGE WHAT ITS BUTTON DOES.\n" "TAP THE CONTROLLER ABOVE TO CHANGE ITS TYPE.\n"
    "TAP “OK” TO SET.  TAP “BACK” TO EXIT.\n\n",
    NULL
};

/* The choice of a game has two choices more than the cartridge's text tells of. */
static const char start_by_buttons[] =
    "“NEW GAME” STARTS ANEW, “NEW GAME +” WITH MANY CHANGES.\n" "“JOIN GAME” LETS YOU PLAY WITH OTHERS ON YOUR NETWORK.\n"
    "“GAME FILE” GOES ON FROM WHERE YOU LAST SAVED.\n" "PRESS B-BUTTON TO START.\n\n";
static const char japanese_start_by_buttons[] =
    "「ニューゲーム」は最初から、「+」は変わったゲームです。\n" "「ゲームにさんか」は、ネットワークであそびます。\n"
    "「ゲームファイル」は、続きから始めます。\n" "Bボタンで決定してください。\n";

/* The name's help for a keyboard; the Japanese screen has none. */
static const char name_by_keyboard[] =
    " TYPE A NAME, OR PICK LETTERS WITH THE ARROWS AND SPACE.\n" " NAMES CAN BE UP TO 6 LETTERS LONG.\n" " PRESS RETURN TO CONTINUE.\n\n";

static const char *help_text(int number)
{
    enum { HELP_START = 0, HELP_NAME = 3 };

    if (told_flag(g.menu_pad, TOLD_BY_TOUCH))
        return japanese ? japanese_texts[number] : english_texts[number];
    if (number == HELP_START)
        return japanese ? japanese_start_by_buttons : start_by_buttons;
    return !japanese && number == HELP_NAME && told_flag(g.menu_pad, TOLD_BY_KEYBOARD) ? name_by_keyboard : NULL;
}

void MenuCodes(const char *s, u8 *codes, int most)
{
    int length = 0;

    while (*s != 0 && length < most - 2) {
        if (*s == '\n') {
            codes[length++] = MENU_CODE_LINE_END;
            s++;
        } else {
            length += letter_codes(&s, &codes[length]);
        }
    }
    codes[length] = MENU_CODE_END;
}

const u8 *TouchHelp(int number)
{
    enum { MOST = 400 };
    static KEEP u8 made[MOST];          /* g.text_pointer stays at its end after the menu is gone */
    const char *s = help_text(number);

    if (s == NULL)
        return NULL;
    MenuCodes(s, made, MOST);
    return made;
}
