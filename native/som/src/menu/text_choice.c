/* text_choice.c: the player chooses between the answers in a text. */
#include "menu/text_choice.h"

#include <stdlib.h>

#include "engine/pads.h"
#include "input/controls.h"
#include "input/told.h"
#include "menu/menu_setup.h"
#include "menu/text_inside.h"
#include "system/flow.h"

/*
 * @routine C0:1BA5 MenuSoundConfirm
 * @routine C0:1BB2 MenuSoundPlay
 */
void MenuSoundConfirm(void) { MenuSound(6); }

/*
 * @routine C0:1BAA MenuSoundCursor
 */
void MenuSoundCursor(void) { MenuSound(4); }

/*
 * @routine C0:1BAF MenuSoundCancel
 */
void MenuSoundCancel(void) { MenuSound(5); }

/* The column of tiles, from the window's left edge on, where a column of letters begins. */
static int tile_column(int letter_column)
{
    enum { FIRST_COLUMN = 2 };

    return JP ? data.kana_column_tiles[letter_column] : FIRST_COLUMN + letter_column;
}

/*
 * @routine C0:1B55 ChoiceTurnMark
 * WHAT IT DOES: Turns the colour of the marked answer round, with the sound of the cursor.
 * HOW: All its tiles, two rows, up to where the next answer begins. An answer of no width would keep the original busy turning
 * every tile an even number of times; here it does nothing.
 */
static void turn_mark(void)
{
    enum { OTHER_COLOUR = 0x0800, COLUMNS = 32 };
    int behind = tile_column(g.choice_columns[text.answer + 1]);
    u16 *row = &g.window_map[(text.line * 2 + 1) * COLUMNS];

    MenuSoundCursor();
    for (int column = tile_column(g.choice_columns[text.answer]); column < behind; column++) {
        row[column] ^= OTHER_COLOUR;
        row[column + COLUMNS] ^= OTHER_COLOUR;
    }
    g.text_status.update = true;
    g.text_status.map_changed = true;
}

/* The player who chooses: the last of the three who holds the party, else the first. */
static int find_chooser(void)
{
    enum { SPEAKS = 0x80 };

    for (int player = COUNT(g.player_hero_bits) - 1; player > 0; player--) {
        if (g.player_hero_bits[player] & SPEAKS)
            return player;
    }
    return 0;
}

/*
 * @routine C0:1A52 ChoiceStart
 */
static void start_choice(void)
{
    text.chooser = find_chooser();
    text.answer = 0;
    turn_mark();
    g.menu_pad_wait = 0;
    text.choice_step++;
}

/*
 * @routine C0:1ACF ChoiceConfirm
 * WHAT IT DOES: Takes the marked answer: the event goes on at its word, behind the one for going back.
 */
static void confirm(void)
{
    enum { WORD = 2 };

    g.text_pointer += (text.answer + 1) * WORD;
    text.choice_step++;
    MenuSoundConfirm();
}

/*
 * @routine C0:1AF1 ChoiceCancel
 * WHAT IT DOES: Goes back without an answer, where the text has a word for that: the event goes on at it.
 */
static void cancel(void)
{
    if (data_u16(g.text_pointer) == 0)
        return;
    text.choice_step++;
    MenuSoundCancel();
}

static void mark(int answer)
{
    turn_mark();
    text.answer = answer;
    turn_mark();
}

/* The answer at a place on the screen, or near it; -1: none. */
static int answer_at(int x, int y)
{
    enum { DOTS = 8, AROUND = 20, FIRST_LINE = 33, LINES_APART = 14 };         /* the middle of a line's letters */

    if (abs(y - (FIRST_LINE + text.line * LINES_APART)) > AROUND)
        return -1;
    for (int answer = 0; answer < text.answers; answer++) {
        const int left = tile_column(g.choice_columns[answer]) * DOTS, right = tile_column(g.choice_columns[answer + 1]) * DOTS;

        if (x >= left - (answer == 0 ? AROUND : 0) && x < right)
            return answer;
    }
    return -1;
}

/* A tapped answer is marked and taken. */
static bool obey_tap(void)
{
    int x, y, answer;

    if (!told_tap(text.chooser, &x, &y))
        return false;
    answer = answer_at(x, y);
    if (answer < 0)
        return false;
    if (answer != text.answer)
        mark(answer);
    confirm();
    return true;
}

/*
 * @routine C0:1A96 ChoiceReadPad
 * @routine C0:1A76 ChoiceWait
 * @routine C0:1B20 ChoiceLeft
 * @routine C0:1B3B ChoiceRight
 * WHAT IT DOES: Reads the choosing player's pad and does what the button says.
 * HOW: Only one button at a time counts, and only after the pad was let go. The buttons A, X, L and R are not looked at.
 */
static void read_pad(void)
{
    enum { BUTTONS = 0xFF00 };
    int held;

    ScreenReadPads();
    if (flow_leaving() || obey_tap())
        return;
    held = g.pads_held[text.chooser] & BUTTONS;
    if (held == 0) {
        text.pad_held = false;
        return;
    }
    if (text.pad_held)
        return;
    if (held == BUTTON_B)
        confirm();
    else if (held == BUTTON_Y)
        cancel();
    else if (held == BUTTON_LEFT)
        mark(text.answer == 0 ? text.answers - 1 : text.answer - 1);
    else if (held == BUTTON_RIGHT)
        mark(text.answer + 1 >= text.answers ? 0 : text.answer + 1);
    text.pad_held = true;
}

/*
 * @routine C0:1A7A ChoiceEnd
 * WHAT IT DOES: The choosing is over: the window closes, and then the text ends at the word chosen.
 */
static void end_choice(void)
{
    g.text_status.answered = true;
    text.pad_held = false;
    text.choice_step = 0;
    text.order = TEXT_CLOSE_WINDOW;
}

enum { START, CHOOSE };                 /* text.choice_step; behind them the end */

bool TextAwaitsAnswer(bool *goes_back)
{
    if (text.order != TEXT_CHOOSE || text.choice_step != CHOOSE)
        return false;
    *goes_back = data_u16(g.text_pointer) != 0;
    return true;
}

int TextChooser(void)
{
    bool goes_back;

    return TextAwaitsAnswer(&goes_back) ? text.chooser : -1;
}

/*
 * @routine C0:1A46 ChoiceRunStep
 */
void ChoiceRunStep(void)
{
    if (text.choice_step == START)
        start_choice();
    else if (text.choice_step == CHOOSE)
        read_pad();
    else
        end_choice();
}
