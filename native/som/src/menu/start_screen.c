/* start_screen.c: see start_screen.h. */
#include "menu/start_screen.h"

#include "menu/text_choice.h"
#include "menu/touch_help.h"
#include "menu/window.h"
#include "system/kept.h"

/* The label of the button beside the choices, the title, and the choices, each as long as its window. */
static const char *const words = JP ? "セレクト" "ゲームセレクト" "ニューゲーム " "ゲームにさんか" "ゲームファイル"
                               : " SELECT " " GAME  SELECT " " NEW GAME   " " JOIN GAME  " " GAME FILE  ";

static KEEP bool joins;

const u8 *StartScreenWords(void)
{
    enum { MOST = 72 };
    static KEEP u8 codes[MOST];

    MenuCodes(words, codes, sizeof codes);
    return codes;
}

#define CELL(row, column) ((row) * 32 + (column)) & 0xFF, ((row) * 32 + (column)) >> 8

const u8 *StartScreenWindows(void)
{
    enum { CHOICE = 0x40 | WINDOW_ENTRY_WINDOW, LINE = 2, WIDE = JP ? 7 : 6 };
    static const u8 windows[] = {
        WINDOW_ENTRY_FOUR, CELL(7, 6), WINDOW_ENTRY_WINDOW, CELL(0, 1), LINE, 7,
        CHOICE, CELL(4, 16), LINE, WIDE, CHOICE, CELL(8, 16), LINE, WIDE, CHOICE, CELL(12, 16), LINE, WIDE,
        WINDOW_ENTRY_WINDOW, CELL(16, 0), 4 * LINE, 30, 0
    };

    return windows;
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
