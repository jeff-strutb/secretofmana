/* The codes in the text: names put into it, columns, and the choices the player is given. */
#include "som.h"

/* What stands behind a code is read through the data bank, which is the text's: db. */

/* The lists of 16-bit addresses of names, in the bank of the names. */
enum { LIST_SPELLS = 0x0800, LIST_THINGS = 0x0864, LIST_ENEMIES = 0x099E, PERSON_NAME_SIZE = 12 };

/* Keeps the 24-bit address of the code's number, to go on from there. */
static void keep_place(u16 y)
{
    u16 page_and_bank = rd16(text_pointer + 1);
    wr16(text_return_or_colour + 1, page_and_bank);
    wr16(text_return_or_colour, y);
}

static u16 insert_from_list(u16 list, u16 y, u8 db)
{
    wr16(choice_pointer, list);
#if JP
    return TextInsertName(y, db);
#else
    return TextInsertNameWide(y, db);
#endif
}

#if !JP
/*
 * @routine C0:1804 TextCodeEnemyName
 * WHAT IT DOES: The text code that puts an enemy's name into the text.
 * HOW: Makes the accumulator wide, which it already is, and goes on.
 * WAITS: no.
 * Entry: Y at the enemy's number in the text, the text\'s bank in db. Exit: Y at the name.
 */
u16 TextCodeEnemyName(u16 y, u8 db)
{
    return TextInsertEnemyName(y, db);
}
#endif

/*
 * @routine C0:1806 TextInsertEnemyName
 * WHAT IT DOES: Puts the name of an enemy into the text.
 * HOW: Chooses the enemies' list for TextInsertName.
 * WAITS: no.
 * Entry: Y at the enemy's number in the text, the text\'s bank in db. Exit: Y at the name.
 */
u16 TextInsertEnemyName(u16 y, u8 db)
{
    return insert_from_list(LIST_ENEMIES, y, db);
}

#if !JP
/*
 * @routine C0:1811 TextCodeThingName
 * WHAT IT DOES: The text code that puts the name of a weapon or a thing into the text.
 * HOW: Makes the accumulator wide, which it already is, and goes on.
 * WAITS: no.
 * Entry: Y at the thing's number in the text, the text\'s bank in db. Exit: Y at the name.
 */
u16 TextCodeThingName(u16 y, u8 db)
{
    return TextInsertThingName(y, db);
}
#endif

/*
 * @routine C0:1813 TextInsertThingName
 * WHAT IT DOES: Puts the name of a weapon or a thing into the text.
 * HOW: Chooses the list that starts with the weapons for TextInsertName.
 * WAITS: no.
 * Entry: Y at the thing's number in the text, the text\'s bank in db. Exit: Y at the name.
 */
u16 TextInsertThingName(u16 y, u8 db)
{
    return insert_from_list(LIST_THINGS, y, db);
}

#if !JP
/*
 * @routine C0:181E TextCodeSpellName
 * WHAT IT DOES: The text code that puts a spell's name into the text.
 * HOW: Makes the accumulator wide, which it already is, and goes on.
 * WAITS: no.
 * Entry: Y at the spell's number in the text, the text\'s bank in db. Exit: Y at the name.
 */
u16 TextCodeSpellName(u16 y, u8 db)
{
    return TextInsertSpellName(y, db);
}
#endif

/*
 * @routine C0:1820 TextInsertSpellName
 * WHAT IT DOES: Puts the name of a spell into the text.
 * HOW: Chooses the spells' list for TextInsertName.
 * WAITS: no.
 * Entry: Y at the spell's number in the text, the text\'s bank in db. Exit: Y at the name.
 */
u16 TextInsertSpellName(u16 y, u8 db)
{
    return insert_from_list(LIST_SPELLS, y, db);
}

#if !JP
/*
 * @routine C0:182B TextCodePersonName
 * WHAT IT DOES: The text code that puts the name of one of the heroes into the text.
 * HOW: Makes the accumulator wide, which it already is, and goes on.
 * WAITS: no.
 * Entry: Y at the hero's number in the text, the text\'s bank in db. Exit: Y at the name.
 */
u16 TextCodePersonName(u16 y, u8 db)
{
    return TextInsertPersonName(y, db);
}
#endif

/*
 * @routine C0:182D TextInsertPersonName
 * WHAT IT DOES: Puts the name the player gave to one of the heroes into the text.
 * HOW: Keeps the place in the text, copies the 12 characters to letters_or_pad_setups with an
 * end byte behind them, and lets the text go on there. The number is read
 * through the data bank of the text, then the bank becomes that of work RAM.
 * WAITS: no.
 * Entry: Y at the hero's number in the text, the text\'s bank in db. Exit: Y at the copy.
 */
u16 TextInsertPersonName(u16 y, u8 db)
{
    keep_place(y);
    u16 person = rd16(AT(db, y)) & 0xFF;
    u16 four_times = (u16)(person * 4);
    wr16(text_draw_step, four_times);
    u16 from = (u16)(four_times * 2 + rd16(text_draw_step));
    wr16(text_pointer, PTR(letters_or_pad_setups));
    for (u16 i = 0; i < PERSON_NAME_SIZE; i++) {
        wr8(letters_or_pad_setups + i, rd8(names_and_pack + (u16)(from + i)));
    }
    wr8(letters_or_pad_setups + PERSON_NAME_SIZE, 0);
    return PTR(letters_or_pad_setups);
}

/*
 * @routine C0:1877 TextCodeNothing
 * WHAT IT DOES: The text code that does nothing.
 * HOW: Returns.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void TextCodeNothing(void)
{
}

/*
 * @routine C0:1878 TextCodeChoicesClear
 * WHAT IT DOES: The text code that starts a list of choices: there are none yet.
 * HOW: Clears their number.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void TextCodeChoicesClear(void)
{
    wr8(choice_count, 0);
}

/*
 * @routine C0:1883 TextCodeColumnWide
 * WHAT IT DOES: The text code that goes on at a given column of the line.
 * HOW: The column becomes the line's character count, and the reader's place in
 * the line, which it keeps at menu_scratch; both as words. A Japanese character has
 * two bytes in the line.
 * WAITS: no.
 * Entry: Y at the column in the text, the text\'s bank in db. Exit: Y behind it.
 */
u16 TextCodeColumnWide(u16 y, u8 db)
{
    u16 column = rd16(AT(db, y)) & 0xFF;
    wr16(text_line_count, column);
    wr16(menu_scratch, (u16)VER(column, column << 1));
    return (u16)(y + 1);
}

/*
 * @routine C0:1893 TextCodeColumn
 * WHAT IT DOES: The text code that goes on at a given column of the line.
 * HOW: Leaves it to TextSetColumn.
 * WAITS: no.
 * Entry: Y at the column in the text, the text\'s bank in db. Exit: Y behind it.
 */
u16 TextCodeColumn(u16 y, u8 db)
{
    u8 column = rd8(AT(db, y));
    TextSetColumn(column);
    return (u16)(y + 1);
}

/*
 * @routine C0:189D TextCodeChoice
 * WHAT IT DOES: The text code that starts one of the choices, at a given column.
 * HOW: Goes to the column and notes it as the choice's first in choice_columns.
 * WAITS: no.
 * Entry: Y at the column in the text, the text\'s bank in db. Exit: Y behind it.
 */
u16 TextCodeChoice(u16 y, u8 db)
{
    u8 column = rd8(AT(db, y));
    TextSetColumn(column);
    u8 choice = rd8(choice_count);
    wr8(choice_count, (u8)(choice + 1));
    wr8(choice_columns + choice, column);
    return (u16)(y + 1);
}

/*
 * @routine C0:18BA TextCodeChoicesEnd
 * WHAT IT DOES: The text code that ends the list of choices and stops the text.
 * HOW: Keeps the text pointer for the answer and asks for the stop with the top
 * bit of text_state. The column behind the last choice goes behind the others in
 * choice_columns, one less when the line's last character is the closing bracket.
 * WAITS: no.
 * Entry: Y behind the code in the text. Exit: nothing.
 */
void TextCodeChoicesEnd(u16 y)
{
    enum { LAST_CHAR = VER(0xCC, 0xFA) };

    wr16(choice_pointer, y);
    set16(text_state, 0x0080);
    u16 choices = rd16(choice_count) & 0xFF;
    u16 column = rd16(text_line_count) & 0xFF;
    u16 last = (u16)VER(column - 1, (column - 1) * 2);
    u16 c = rd16(text_line_buffer + last) & VER(0x00FF, 0xFFFF);
    if (c == LAST_CHAR) {
        column--;
    }
    wr8(choice_columns + choices, LO(column));
}

/*
 * @routine C0:18FB TextSetColumn
 * WHAT IT DOES: Sets the column at which the line goes on.
 * HOW: The line's character count, and the low byte of the reader's place in the
 * line at menu_scratch. A Japanese character has two bytes in the line.
 * WAITS: no.
 * Entry: A the column. Exit: nothing.
 */
void TextSetColumn(u8 a)
{
    wr8(text_line_count, a);
    wr8(menu_scratch, (u8)VER(a, a << 1));
}

#if !JP
/*
 * @routine C0:190A TextInsertNameWide
 * WHAT IT DOES: Puts a name from a list into the text.
 * HOW: Makes the accumulator wide, which it already is, and goes on.
 * WAITS: no.
 * Entry: Y at the number in the text, the text\'s bank in db, the list at choice_pointer. Exit: Y at the name.
 */
u16 TextInsertNameWide(u16 y, u8 db)
{
    return TextInsertName(y, db);
}
#endif

/*
 * @routine C0:190C TextInsertName
 * WHAT IT DOES: Lets the text go on in a name of a list, up to the name's end.
 * HOW: Keeps the place in the text and takes the name's address from the list. The
 * number is read through the data bank of the text; from here on that bank is
 * the names' $CA.
 * WAITS: no.
 * Entry: Y at the number in the text, the text\'s bank in db, the list at choice_pointer. Exit: Y at the name.
 */
u16 TextInsertName(u16 y, u8 db)
{
    keep_place(y);
    u16 number = rd16(AT(db, y)) & 0xFF;
    u16 entry = (u16)(number * 2 + rd16(choice_pointer));
    u16 name = rd16(event_starts_high + entry);
    wr16(text_pointer, name);
    return name;
}
