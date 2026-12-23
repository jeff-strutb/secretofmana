/* text_reader.c: the bytes of a text become the letters of one line; its codes: names, columns, answers. */
#include <string.h>

#include "menu/text_inside.h"
#include "system/language.h"

/*
 * @routine C0:17B0 TextMarkEnd
 * @routine C0:17BA TextKeepPointer
 * @routine C0:179E TextLineFull
 * WHAT IT DOES: A line has no place left.
 * HOW: The Japanese text's line ends with it, but not inside a run of letters of another page: what is left of the run goes into
 * the next piece. A name that does not fit is dropped, and the text goes on behind it.
 */
static void line_full(const u8 **at)
{
    if (text.state.inserted) {
        text.state.inserted = false;
        text.state.line_full = true;
        *at = text.after_name;
    }
    if (text.page_run == 0) {
        text.font_page = 0;
        text.page_run = 1;
        text.line_ends = true;
    }
}

/*
 * @routine C0:17C7 TextPutChar
 * @routine_jp C0:1AE3 TextPutSingle
 * WHAT IT DOES: Puts one letter into the line; true when that was the last place.
 */
static bool put_letter(u8 code, const u8 **at)
{
    if (text.count >= LINE_LETTERS)
        TextFail("a letter behind the end of the line, at place", text.count);
    text.letters[text.count++] = (u16)(text.font_page << 8 | code);
    if (japanese)
        text.page_run--;
    if (--text.places_left != 0)
        return false;
    line_full(at);
    return true;
}

/* ---- Japanese ---- */

static void back_to_first_page(void)
{
    text.font_page = 0;
    text.page_run = 1;
}

/*
 * @routine_jp C0:1ACA TextPutRun
 * WHAT IT DOES: Puts a run of letters of one page of the font into the line.
 */
static bool put_run(const u8 **at)
{
    do {
        u8 code = *(*at)++;

        if (put_letter(code, at))
            return true;
    } while (text.page_run != 0);
    back_to_first_page();
    return false;
}

/* 0x5F to 0x67 say that the next 1 to 8 bytes are of page 1, 0x68 to 0x7E that the next 1 to 4 are of a later one. */
static bool put_kana(u8 code, const u8 **at)
{
    if (code >= 0x80) {
        if (put_letter(code, at))
            return true;
        if (text.page_run == 0)
            back_to_first_page();
        return false;
    }
    if (code < 0x68) {
        text.font_page = 1;
        text.page_run = (code & 7) + 1;
    } else {
        text.font_page = (code & 0x1C) >> 2;
        text.page_run = (code & 3) + 1;
    }
    return put_run(at);
}

/* ---- English ---- */

/* 0x80 to 0xD2 are letters, 0x60 to 0x7E and 0xD3 to 0xFF two each. The two stretches have entries in common: 0x70 to 0x7E are
   the same pairs as 0xD3 to 0xE1. */
static bool put_latin(u8 code, const u8 **at)
{
    enum { FIRST_PAIR = 0x60, FIRST_LETTER = 0x80, LAST_LETTER = 0xD2, UPPER_PAIRS = 0xC3 };
    u16 pair;

    if (code >= FIRST_LETTER && code <= LAST_LETTER)
        return put_letter(code, at);
    if (code < FIRST_PAIR)
        TextFail("no letters have the code", code);
    pair = data.letter_pairs[code < FIRST_LETTER ? code - FIRST_PAIR : code - UPPER_PAIRS];
    return put_letter((u8)pair, at) || put_letter((u8)(pair >> 8), at);
}

/*
 * @routine C0:190C TextInsertName
 * @routine C0:190A TextInsertNameWide
 * WHAT IT DOES: The text goes on in a name, up to its end.
 */
static const u8 *insert_name(const u8 *number, const u8 *name)
{
    text.after_name = number + 1;
    return name;
}

/*
 * @routine C0:182D TextInsertPersonName
 * @routine C0:182B TextCodePersonName
 * WHAT IT DOES: The name the player gave to one of the characters, with an end behind it. One without a name yet has nothing.
 */
static const u8 *person_name(int person)
{
    enum { NO_NAME = 0xFF };            /* SaveNewGameBags fills all names with it */

    if (person >= HEROES)
        TextFail("the name of a character is wanted that there is not:", person);
    memcpy(g.person_name, g.names[person], sizeof(g.names[person]));
    g.person_name[sizeof(g.names[person])] = 0;
    if (g.person_name[0] == NO_NAME)
        g.person_name[0] = 0;
    return g.person_name;
}

/*
 * @routine C0:18FB TextSetColumn
 * @routine C0:1883 TextCodeColumnWide
 * @routine C0:1893 TextCodeColumn
 * WHAT IT DOES: The line goes on at a column. That does not change how many more letters it takes.
 */
static void set_column(int column)
{
    if (column > LINE_LETTERS)
        TextFail("a column behind the end of the line:", column);
    text.count = column;
}

/*
 * @routine C0:189D TextCodeChoice
 */
static void begin_answer(int column)
{
    if (text.answers >= COUNT(g.choice_columns) - 1)
        TextFail("too many answers:", text.answers + 1);
    set_column(column);
    g.choice_columns[text.answers++] = (u8)column;
}

/*
 * @routine C0:18BA TextCodeChoicesEnd
 * WHAT IT DOES: The answers are complete, and the text stops here until one is chosen.
 * HOW: The column behind the last goes behind the others, one less when the line ends with the closing bracket.
 */
static void end_answers(void)
{
    const int BRACKET = japanese ? 0xFA : 0xCC;
    int column = text.count;

    text.state.stopped = true;
    if (column > 0 && text.letters[column - 1] == BRACKET)
        column--;
    g.choice_columns[text.answers] = (u8)column;
}

/*
 * @routine C0:1806 TextInsertEnemyName
 * @routine C0:1804 TextCodeEnemyName
 * @routine C0:1813 TextInsertThingName
 * @routine C0:1811 TextCodeThingName
 * @routine C0:1820 TextInsertSpellName
 * @routine C0:181E TextCodeSpellName
 * @routine C0:1878 TextCodeChoicesClear
 * @routine C0:1877 TextCodeNothing
 * WHAT IT DOES: Carries out a code; returns where the text goes on.
 * HOW: The code that does nothing counts as a name, as in the original.
 */
static const u8 *run_code(u8 code, const u8 *at)
{
    if (code <= TEXT_PERSON_NAME)
        text.state.inserted = true;
    switch (code) {
    case TEXT_ENEMY_NAME:
        return insert_name(at, data_at(SET_NAMES, data.enemy_names[*at]));
    case TEXT_THING_NAME:
        return insert_name(at, data_at(SET_NAMES, data.thing_names[*at]));
    case TEXT_SPELL_NAME:
        return insert_name(at, data_at(SET_NAMES, data.spell_names[*at]));
    case TEXT_PERSON_NAME:
        return insert_name(at, person_name(*at));
    case TEXT_ANSWERS:
        text.answers = 0;
        return at;
    case TEXT_COLUMN_WIDE:
    case TEXT_COLUMN:
        set_column(*at);
        return at + 1;
    case TEXT_ANSWER:
        begin_answer(*at);
        return at + 1;
    case TEXT_ANSWERS_END:
        end_answers();
        return at;
    }
    return at;                  /* TEXT_NOTHING */
}

/* Reads what stands at `at`; true when the line is over. */
static bool read_next(const u8 **at)
{
    enum { FIRST_LETTERS = 0x5F };
    u8 code;

    if (text.state.stopped) {
        text.line_ends = true;
        return true;
    }
    code = *(*at)++;
    if (code == TEXT_LINE_END) {
        text.line_ends = true;
        return true;
    }
    if (code >= FIRST_LETTERS)
        return japanese ? put_kana(code, at) : put_latin(code, at);
    g.menu_text_ended = true;
    if (code >= TEXT_NOTHING && code <= TEXT_COLUMN) {
        *at = run_code(code, *at);
        return false;
    }
    if (!text.state.inserted) {
        (*at)--;                /* an order, or the text's end */
        return true;
    }
    if (text.after_name == NULL)
        TextFail("a name ends that never began, at code", code);
    text.state.inserted = false;
    *at = text.after_name;
    return false;
}

/*
 * @routine C0:16B8 TextReadLine
 * @routine_jp C0:199F TextReadLineKana
 * WHAT IT DOES: Reads the text on until the line is full, the line or the text ends, or an order comes, which is left for the
 * script. What is not written of the line is blank.
 */
void TextReadLine(void)
{
    const int BLANK = japanese ? 0xFF : 0x80;
    const u8 *at = g.text_pointer;

    for (int i = 0; i < COUNT(text.letters); i++)
        text.letters[i] = BLANK;
    text.places_left = text.line_letters - text.line_shown;
    text.count = 0;
    text.line_ends = false;
    while (!read_next(&at))
        ;
    g.text_pointer = at;
    text.shown_count = 0;
}
