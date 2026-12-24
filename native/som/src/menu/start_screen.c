/* start_screen.c: see start_screen.h. */
#include "menu/start_screen.h"

#include "menu/text_choice.h"
#include "menu/touch_help.h"
#include "menu/window.h"
#include "system/kept.h"
#include "system/language.h"

/* The title and the choices, each as long as its window is wide: two letters a column, or a Japanese one. */
static const char words[] =
    "  GAME  SELECT  "
    "         NEW GAME         " "        NEW GAME +        "
    "        JOIN GAME         " "        GAME FILE         ";
static const char japanese_words[] =
    "ゲームセレクト "
    "   ニューゲーム    " "   ニューゲーム+   "
    "   ゲームにさんか   " "   ゲームファイル   ";

static KEEP bool joins;

const u8 *StartScreenWords(void)
{
    enum { MOST = 160 };
    static KEEP u8 codes[MOST];

    MenuCodes(japanese ? japanese_words : words, codes, sizeof codes);
    return codes;
}

#define CELL(row, column) ((row) * 32 + (column)) & 0xFF, ((row) * 32 + (column)) >> 8

/* The title in the middle above, the choices two by two, and the box that tells of them, a line each. */
const u8 *StartScreenWindows(void)
{
    enum { CHOICE = 0x40 | WINDOW_ENTRY_WINDOW, LINE = 2, TITLE = 8, WIDE = 13, BOX = 30, RIGHT = 17 };
    static const u8 windows[] = {
        WINDOW_ENTRY_WINDOW, CELL(0, 11), LINE, TITLE,
        CHOICE, CELL(5, 0), LINE, WIDE, CHOICE, CELL(5, RIGHT), LINE, WIDE,
        CHOICE, CELL(11, 0), LINE, WIDE, CHOICE, CELL(11, RIGHT), LINE, WIDE,
        WINDOW_ENTRY_WINDOW, CELL(17, 0), 4 * LINE, BOX, 0
    };

    return windows;
}

int StartScreenBeside(int choice, bool other_row, bool with_files)
{
    const int to = choice ^ (other_row ? 2 : 1);

    if (to != START_FILE || with_files)
        return to;
    return other_row ? START_JOIN : choice;
}

void StartScreenJoin(void)
{
    MenuSoundConfirm();
    joins = true;
}

bool StartScreenJoins(void)
{
    const bool now = joins;

    joins = false;
    return now;
}
