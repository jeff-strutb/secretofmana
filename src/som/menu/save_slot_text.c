/* The words and numbers about a save slot, made ready in the text buffer. */
#include "som.h"

/*
 * Text is put together at $7E:9C00 and drawn from there. The US game has one byte a letter,
 * the Japanese one puts the page byte $60 before some. $7F ends a line, 0 the text, and $5C with
 * a number moves on to a column.
 */
enum {
    LETTER_G = 0xA1,
    LETTER_H = VER(0xA2, 0xE1),
    LETTER_L = VER(0xA6, 0xE5),
    LETTER_M = VER(0xA7, 0xE6),
    LETTER_P = VER(0xAA, 0xE9),
    SLASH = VER(0xC1, 0xF8),
    BLANK = VER(0x80, 0xFF),
    DIGIT_ZERO = VER(0xB5, 0x80),
    PAGE = 0x60,
    END_OF_LINE = 0x7F,
    TO_COLUMN = 0x5C
};

/* One byte into the text. Gives the next place. */
static u16 put(u16 at, u8 code)
{
    wr8(window_map + at, code);
    return (u16)(at + 1);
}

/* One digit, 0 to 9. */
static u16 put_digit(u16 at, u8 digit)
{
#if JP
    at = put(at, PAGE);
#endif
    return put(at, (u8)(digit + DIGIT_ZERO));
}

/* A letter made by the number routine, or a blank where it left a 0. */
static u16 put_or_blank(u16 at, u32 place)
{
    u8 code = rd8(place);

    if (code == 0) {
        return put(at, BLANK);
    }
#if JP
    wr8(window_map + 1 + at, code);
    wr8(window_map + at, PAGE);
    return (u16)(at + 2);
#else
    return put(at, code);
#endif
}

/* True when both copies of the slot shown are bad. */
static bool slot_is_empty(void)
{
    return (rd8(save_bad_copies_shifted) & 3) == 3;
}

/* Where the values of the character shown start in the slot shown: $80 bytes for each. */
static u16 member_values(void)
{
    u16 slot = SaveFindShownSlot();
    u16 values;

    wr16(menu_count_inner, slot);
    values = (u16)((rd16(save_member_shown) & 0x00FF) << 7);
    return (u16)(values + rd16(menu_count_inner));
}

/*
 * @routine C7:530C SaveTextMember
 * WHAT IT DOES: Puts together the lines about one character: name, level, HP and MP.
 * HOW: Three lines in all: name and level, HP, MP. A character who is not in the party, and any in
 * an empty slot, gets three empty lines. The level stands at a column of its own; the US version
 * counts columns in units twice as wide and goes through the routine that doubles the number.
 * WAITS: no.
 * Entry: the place in the text. Exit: the next place.
 */
u16 SaveTextMember(u16 at)
{
    u16 slot = SaveFindShownSlot();
    u16 head;

    wr16(menu_count_inner, slot);
    head = (u16)((rd16(save_member_shown) & 0x00FF) << 1);
    wr16(menu_scratch, head);
    head = (u16)(head << 1);
    head = (u16)(head + rd16(menu_scratch));
    head = (u16)(head + rd16(menu_count_inner));
    if (rd8(save_memory + 643 + head) == 1 && !slot_is_empty()) {
        at = SaveTextMemberName(at);
#if JP
        at = TextPutColumn(7, at);
        at = SaveTextMemberLevelJp(at);
#else
        at = TextPutColumnDouble(7, at);
        at = SaveTextMemberLevel(at);
#endif
        at = TextPutLineEnd(at);
        at = TextPutTwoBlanks(at);
#if JP
        at = SaveTextMemberHpJp(at);
#else
        at = SaveTextMemberHp(at);
#endif
        at = TextPutLineEnd(at);
        at = TextPutTwoBlanks(at);
        at = SaveTextMemberMp(at);
        at = TextPutLineEnd(at);
    } else {
        at = TextPutLineEnd(at);
        at = TextPutLineEnd(at);
        at = TextPutLineEnd(at);
    }
    return at;
}

/*
 * @routine C7:5386 TextPutTwoBlanks
 * WHAT IT DOES: Adds two blanks to the text.
 * HOW: The routine for one blank, twice.
 * WAITS: no.
 * Entry: the place in the text. Exit: the next place.
 */
u16 TextPutTwoBlanks(u16 at)
{
#if JP
    return TextPutBlankJp(TextPutBlankJp(at));
#else
    return TextPutBlank(TextPutBlank(at));
#endif
}

#if JP
/*
 * @routine_jp C7:543D TextPutBlankJp
 * WHAT IT DOES: Adds a blank to the text.
 * HOW: Code $FF.
 * WAITS: no.
 * Entry: the place in the text. Exit: the next place.
 */
u16 TextPutBlankJp(u16 at)
{
    return TextPutCode(BLANK, at);
}
#endif

#if !JP
/*
 * @routine C7:5389 TextPutBlank
 * WHAT IT DOES: Adds a blank to the text.
 * HOW: Code $80.
 * WAITS: no.
 * Entry: the place in the text. Exit: the next place.
 */
u16 TextPutBlank(u16 at)
{
    return TextPutCode(BLANK, at);
}
#endif

/*
 * @routine C7:538D TextPutLineEnd
 * WHAT IT DOES: Ends the line in the text.
 * HOW: Code $7F.
 * WAITS: no.
 * Entry: the place in the text. Exit: the next place.
 */
u16 TextPutLineEnd(u16 at)
{
    return TextPutCode(END_OF_LINE, at);
}

/*
 * @routine C7:538F TextPutCode
 * WHAT IT DOES: Adds one byte to the text.
 * HOW: Stores it and moves on.
 * WAITS: no.
 * Entry: the byte; the place in the text. Exit: the next place.
 */
u16 TextPutCode(u8 code, u16 at)
{
    return put(at, code);
}

/*
 * @routine C7:5394 SaveTextMemberName
 * WHAT IT DOES: Adds a character's name from the save slot.
 * HOW: Twelve bytes a name; stops early at a 0, which is stored but not counted.
 * WAITS: no.
 * Entry: the place in the text. Exit: the next place.
 */
u16 SaveTextMemberName(u16 at)
{
    enum { NAME_BYTES = 12 };
    u16 slot = SaveFindShownSlot();
    u16 name;
    u8 left;

    wr16(menu_count_inner, slot);
    name = (u16)((rd16(save_member_shown) & 0x00FF) << 2);
    wr16(menu_scratch, name);
    name = (u16)(name << 1);
    name = (u16)(name + rd16(menu_scratch));
    name = (u16)(name + rd16(menu_count_inner));
    for (left = NAME_BYTES; left != 0; left--) {
        u8 letter = rd8(save_memory + 3 + name);

        wr8(window_map + at, letter);
        if (letter == 0) {
            break;
        }
        name = (u16)(name + 1);
        at = (u16)(at + 1);
    }
    return at;
}

#if JP
/*
 * @routine_jp C7:547C SaveTextMemberLevelJp
 * WHAT IT DOES: Adds a character's level, after an L.
 * HOW: Two blanks are put down, one step is taken back, and the routine for the number, which
 * steps on once itself, follows them.
 * WAITS: no.
 * Entry: the place in the text. Exit: the next place.
 */
u16 SaveTextMemberLevelJp(u16 at)
{
    at = put(at, LETTER_L);
    at = TextPutTwoBlanks(at);
    return SaveTextLevelNumber((u16)(at - 1));
}

/*
 * @routine_jp C7:548A SaveTextMemberHpJp
 * WHAT IT DOES: Adds a character's HP, now and most.
 * HOW: The letters HP, a blank and the two numbers.
 * WAITS: no.
 * Entry: the place in the text. Exit: the next place.
 */
u16 SaveTextMemberHpJp(u16 at)
{
    at = put(at, LETTER_H);
    at = put(at, LETTER_P);
    at = TextPutBlankJp(at);
    return SaveTextHpNumbers(at);
}
#endif

#if !JP
/*
 * @routine C7:53C8 SaveTextMemberLevel
 * WHAT IT DOES: Adds a character's level, after an L.
 * HOW: Two blanks are put down, one step is taken back, and the routine for the number, which
 * steps on once itself, follows them.
 * WAITS: no.
 * Entry: the place in the text. Exit: the next place.
 */
u16 SaveTextMemberLevel(u16 at)
{
    at = put(at, LETTER_L);
    at = TextPutTwoBlanks(at);
    return SaveTextLevelNumber((u16)(at - 1));
}

/*
 * @routine C7:53D6 SaveTextMemberHp
 * WHAT IT DOES: Adds a character's HP, now and most.
 * HOW: The letters HP, column 6 and the two numbers.
 * WAITS: no.
 * Entry: the place in the text. Exit: the next place.
 */
u16 SaveTextMemberHp(u16 at)
{
    at = put(at, LETTER_H);
    at = put(at, LETTER_P);
    at = TextPutColumnDouble(6, at);
    return SaveTextHpNumbers(at);
}
#endif

/*
 * @routine C7:53EB SaveTextMemberMp
 * WHAT IT DOES: Adds a character's MP, now and most.
 * HOW: The letters MP and the two numbers. Nothing for the first character, who has no magic.
 * WAITS: no.
 * Entry: the place in the text. Exit: the next place.
 */
u16 SaveTextMemberMp(u16 at)
{
    if (rd8(save_member_shown) == 0) {
        return at;
    }
    at = put(at, LETTER_M);
    at = put(at, LETTER_P);
#if JP
    at = TextPutTwoBlanks(at);
#else
    at = TextPutColumnDouble(6, at);
    at = TextPutBlank(at);
#endif
    return SaveTextMpNumbers(at);
}

/*
 * @routine C7:5408 SaveTextMpNumbers
 * WHAT IT DOES: Adds the two MP numbers with a slash between them.
 * HOW: Two digits each.
 * WAITS: no.
 * Entry: the place in the text. Exit: the next place.
 */
u16 SaveTextMpNumbers(u16 at)
{
    at = TextPutSmallNumber(at, SaveGetMp());
    at = put(at, SLASH);
#if JP
    at = TextPutBlankJp(at);
#else
    at = TextPutBlank(at);
#endif
    return TextPutSmallNumber(at, SaveGetMpMost());
}

/*
 * @routine C7:5464 SaveTextManaCount
 * WHAT IT DOES: Makes the text of the slot's Mana power, one digit.
 * HOW: Counts the eight Mana Seeds of the slot that are sealed.
 * WAITS: no.
 * Entry: nothing. Exit: the next place in the text.
 */
u16 SaveTextManaCount(void)
{
    return put_digit(0, SaveCountManaFlags());
}

/*
 * @routine C7:5473 SaveTextMoney
 * WHAT IT DOES: Makes the text of the slot's money.
 * HOW: Copies the number out of the slot, turns it into digits and adds it; the US version
 * has eight blanks before it and a G after it.
 * WAITS: no.
 * Entry: nothing. Exit: the next place in the text.
 */
u16 SaveTextMoney(void)
{
    u16 money = (u16)(SaveFindShownSlot() + 0x006D);
    u16 at = 0;
    u8 i;

    for (i = 0; i < 4; i++) {
        wr8(number_digits + i, rd8(save_memory + money));
        money = (u16)(money + 1);
    }
    TextMakeDigits();
#if !JP
    while (at < 8) {
        at = put(at, BLANK);
    }
#endif
    at = TextPutLongNumber(at);
#if !JP
    at = put(at, LETTER_G);
#endif
    return at;
}

/*
 * @routine C7:54B0 TextPutLongNumber
 * WHAT IT DOES: Adds a number of seven digits to the text, blanks for its leading zeros.
 * HOW: The digits lie at $7E:A136, one a byte; the last one is written even if it is 0.
 * WAITS: no.
 * Entry: the place in the text. Exit: the next place.
 */
u16 TextPutLongNumber(u16 at)
{
    enum { DIGITS = 7 };
    u8 i;

    for (i = 0; i < DIGITS - 1 && rd8(number_digits + i) == 0; i++) {
#if JP
        at = TextPutBlankJp(at);
#else
        at = TextPutBlank(at);
#endif
    }
    for (; i < DIGITS; i++) {
#if JP
        at = put(at, PAGE);
#endif
        at = put(at, (u8)(rd8(number_digits + i) + DIGIT_ZERO));
    }
    return at;
}

/*
 * @routine C7:54DB TextMakeDigits
 * WHAT IT DOES: Turns a number of three bytes into decimal digits.
 * HOW: Bit by bit from the top: doubles a decimal number of four bytes at $7E:A146 and adds the
 * bit that falls out of the number at $7E:A136. Then the digits go to $7E:A136, one a byte: the top
 * byte as it is, the other three split in two. That is seven digits; from ten million on the
 * first one is more than 9.
 * WAITS: no.
 * Entry: nothing; the number is at $7E:A136. Exit: nothing.
 */
void TextMakeDigits(void)
{
    enum { NUMBER_BITS = 24, DECIMAL_BYTES = 4 };
    u8 bit;
    u8 i;
    u8 to;

    for (i = 0; i < DECIMAL_BYTES; i++) {
        wr8(number_decimal + i, 0);
    }
    wr8(menu_count_rows, 0);
    for (bit = 0; bit < NUMBER_BITS; bit++) {
        bool c = false;
        u8 part;

        for (i = 0; i < DECIMAL_BYTES; i++) {
            u8 one = rd8(number_decimal + i);
            u8 same = rd8(number_decimal + i);

            wr8(number_decimal + i, add_decimal(one, same, &c));
        }
        part = rd8(number_digits);
        wr8(number_digits, (u8)(part << 1));
        c = part >> 7;
        part = rd8(number_digits + 1);
        wr8(number_digits + 1, (u8)(part << 1 | c));
        c = part >> 7;
        part = rd8(number_digits + 2);
        wr8(number_digits + 2, (u8)(part << 1 | c));
        c = part >> 7;
        wr8(number_decimal, add_decimal(0, rd8(number_decimal), &c));
    }

    wr8(number_digits, rd8(number_decimal + 3));
    to = 1;
    for (i = 3; i != 0; i--) {
        u8 pair = rd8(number_decimal_from_one + i);

        wr8(number_digits + to, pair >> 4);
        to++;
        wr8(number_digits + to, pair & 0x0F);
        to++;
    }
}

#if !JP
/*
 * @routine C7:59E0 TextPutColumnDouble
 * WHAT IT DOES: Adds the code that moves on to a column, the column counted in twos.
 * HOW: Doubles the number and goes on into the plain routine.
 * WAITS: no.
 * Entry: the column; the place in the text. Exit: the next place.
 */
u16 TextPutColumnDouble(u8 column, u16 at)
{
    return TextPutColumn((u8)(column << 1), at);
}
#endif

/*
 * @routine C7:59E1 TextPutColumn
 * WHAT IT DOES: Adds the code that moves on to a column.
 * HOW: $5C and the number, the number stored first.
 * WAITS: no.
 * Entry: the column; the place in the text. Exit: the next place.
 */
u16 TextPutColumn(u8 column, u16 at)
{
    wr8(window_map + 1 + at, column);
    wr8(window_map + at, TO_COLUMN);
    return (u16)(at + 2);
}

/*
 * @routine C7:59EC SaveTextStart
 * WHAT IT DOES: Starts a slot's text with the first character's level.
 * HOW: Nothing for an empty slot.
 * WAITS: no.
 * Entry: nothing. Exit: the next place in the text.
 */
u16 SaveTextStart(void)
{
    if (slot_is_empty()) {
        return 0;
    }
    return SaveTextFirstLevel(0);
}

/*
 * @routine C7:59FC SaveTextHpNumbers
 * WHAT IT DOES: Adds the two HP numbers of a character with a slash between them.
 * HOW: Three digits each. Nothing for an empty slot.
 * WAITS: no.
 * Entry: the place in the text. Exit: the next place.
 */
u16 SaveTextHpNumbers(u16 at)
{
    if (slot_is_empty()) {
        return at;
    }
    TextMakeNumber(SaveGetHp());
    at = TextPutThreeDigits(at);
    at = put(at, SLASH);
    TextMakeNumber(SaveGetHpMost());
    return TextPutThreeDigits(at);
}

/*
 * @routine C7:5A1E TextPutThreeDigits
 * WHAT IT DOES: Adds the last three digits of a number that has been made ready.
 * HOW: The hundreds, or a blank for a leading zero, then the routine for the last two.
 * WAITS: no.
 * Entry: the place in the text. Exit: the next place.
 */
u16 TextPutThreeDigits(u16 at)
{
    return TextPutLastTwoDigits(put_or_blank(at, pad_setups_kept));
}

/*
 * @routine C7:5A32 SaveTextPlace
 * WHAT IT DOES: Adds the name of the place where the slot was saved, if there is one.
 * HOW: Nothing for an empty slot.
 * WAITS: no.
 * Entry: the place in the text. Exit: the next place.
 */
u16 SaveTextPlace(u16 at)
{
    if (slot_is_empty()) {
        SaveTextNothing();
        return at;
    }
    return SaveTextPlaceName(at);
}

/*
 * @routine C7:5A3B SaveTextPlaceName
 * WHAT IT DOES: Adds the name of the place where the slot was saved.
 * HOW: The place's number is in the event flags $FD and $FE, four bits each. The names lie in bank CA
 * behind a table of pointers and end with a 0. The index is doubled as a byte, so numbers from
 * 128 on would start over. The US version puts a blank before the name.
 * WAITS: no.
 * Entry: the place in the text. Exit: the next place.
 */
u16 SaveTextPlaceName(u16 at)
{
    u16 slot = SaveFindShownSlot();
    u8 number;
    u16 letters;
    u8 letter;

    wr8(menu_scratch, (u8)((rd8(save_memory + 257 + slot) & 0x0F) << 4));
    number = rd8(save_memory + 258 + slot) >> 4;
    number = (u8)(number + rd8(menu_scratch));
    letters = rd16(place_name_pointers + (u8)(number << 1));
#if !JP
    at = put(at, BLANK);
#endif
    while ((letter = rd8(event_starts_high + letters)) != 0) {
        at = put(at, letter);
        letters = (u16)(letters + 1);
    }
    SaveTextNothing();
    return at;
}

/*
 * @routine C7:5A86 SaveTextNothing
 * WHAT IT DOES: Nothing.
 * HOW: The return the two routines before it share.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void SaveTextNothing(void)
{
}

/*
 * @routine C7:5A87 SaveTextNumberAlone
 * WHAT IT DOES: Makes a text of the save number alone.
 * HOW: Starts at the front of the text.
 * WAITS: no.
 * Entry: nothing. Exit: the next place in the text.
 */
u16 SaveTextNumberAlone(void)
{
    return SaveTextNumber(0);
}

/*
 * @routine C7:5A8A SaveTextNumber
 * WHAT IT DOES: Adds the slot's own save number.
 * HOW: The low seven bits, as two digits; a blank before it in the US version. Nothing for an
 * empty slot.
 * WAITS: no.
 * Entry: the place in the text. Exit: the next place.
 */
u16 SaveTextNumber(u16 at)
{
    u16 slot;
    u16 number;

    if (slot_is_empty()) {
        return at;
    }
    slot = SaveFindShownSlot();
    number = rd16(save_memory + 695 + slot) & 0x007F;
#if !JP
    at = TextPutBlank(at);
#endif
    return TextPutSmallNumber(at, number);
}

/*
 * @routine C7:5AAB SaveTextFirstName
 * WHAT IT DOES: Adds the first character's name, or the word for an empty slot.
 * HOW: At column 5. The word has five letters; a name ends at a 0 or after twelve bytes.
 * WAITS: no.
 * Entry: the place in the text. Exit: the next place.
 */
u16 SaveTextFirstName(u16 at)
{
    u8 i;

#if JP
    at = TextPutColumn(5, at);
#else
    at = TextPutColumnDouble(5, at);
#endif
    if (slot_is_empty()) {
        for (i = 0; i < 5; i++) {
            at = put(at, rd8(save_empty_word + i));
        }
    } else {
        u16 name = SaveFindShownSlot();

        for (i = 0; i < 12; i++) {
            u8 letter = rd8(save_memory + 3 + name);

            if (letter == 0) {
                break;
            }
            at = put(at, letter);
            name = (u16)(name + 1);
        }
    }
    return at;
}

/*
 * @routine C7:5AED SaveTextFirstLevel
 * WHAT IT DOES: Adds the first character's level, with a blank and an L before it.
 * HOW: Makes character 0 the one shown and goes on with the number.
 * WAITS: no.
 * Entry: the place in the text. Exit: the next place.
 */
u16 SaveTextFirstLevel(u16 at)
{
#if JP
    at = TextPutBlankJp(at);
#else
    at = TextPutBlank(at);
#endif
    wr8(window_map + at, LETTER_L);
    wr8(save_member_shown, 0);
    return SaveTextLevelNumber(at);
}

/*
 * @routine C7:5AF8 SaveTextLevelNumber
 * WHAT IT DOES: Adds the level of the character shown.
 * HOW: Steps over the letter before it first.
 * WAITS: no.
 * Entry: the place of the letter before it. Exit: the next place.
 */
u16 SaveTextLevelNumber(u16 at)
{
    return TextPutSmallNumber((u16)(at + 1), SaveGetLevel());
}

/*
 * @routine C7:5AFC TextPutSmallNumber
 * WHAT IT DOES: Adds a number of up to two digits.
 * HOW: Makes the digits, then adds the last two.
 * WAITS: no.
 * Entry: the place in the text; the number. Exit: the next place.
 */
u16 TextPutSmallNumber(u16 at, u16 number)
{
    TextMakeNumber(number);
    return TextPutLastTwoDigits(at);
}

/*
 * @routine C7:5AFF TextPutLastTwoDigits
 * WHAT IT DOES: Adds the last two digits of a number that has been made ready.
 * HOW: The tens, or a blank for a leading zero, and the ones. In the Japanese version each has
 * its page byte, the last one from the place the number routine keeps it.
 * WAITS: no.
 * Entry: the place in the text. Exit: the next place.
 */
u16 TextPutLastTwoDigits(u16 at)
{
    at = put_or_blank(at, pad_setups_kept + VER(1, 2));
#if JP
    at = put(at, rd8(number_last_page_byte));
#endif
    return put(at, rd8(pad_setups_kept + VER(2, 4)));
}

/*
 * @routine C7:5B17 SaveCountManaFlags
 * WHAT IT DOES: Counts the Mana Seeds sealed in the slot shown.
 * HOW: Finds the slot; the counting is done in bank C0.
 * WAITS: no.
 * Entry: nothing. Exit: the number, 0 to 8.
 */
u8 SaveCountManaFlags(void)
{
    return SaveCountMana(SaveFindShownSlot());
}

/*
 * @routine C7:5B25 SaveGetLevel
 * WHAT IT DOES: Gives the level of the character shown.
 * HOW: It is stored one less than it is shown; the sum is cut to a byte.
 * WAITS: no.
 * Entry: nothing. Exit: the level.
 */
u16 SaveGetLevel(void)
{
    u16 level = rd16(save_memory + 260 + member_values());

    return (u16)(level + 1) & 0x00FF;
}

/*
 * @routine C7:5B48 SaveGetHp
 * WHAT IT DOES: Gives the hit points the character shown has.
 * HOW: A word in the slot.
 * WAITS: no.
 * Entry: nothing. Exit: the number.
 */
u16 SaveGetHp(void)
{
    return rd16(save_memory + 261 + member_values());
}

/*
 * @routine C7:5B67 SaveGetHpMost
 * WHAT IT DOES: Gives the most hit points the character shown can have.
 * HOW: A word in the slot.
 * WAITS: no.
 * Entry: nothing. Exit: the number.
 */
u16 SaveGetHpMost(void)
{
    return rd16(save_memory + 263 + member_values());
}

/*
 * @routine C7:5B86 SaveGetMp
 * WHAT IT DOES: Gives the magic points the character shown has.
 * HOW: A byte in the slot, read as a word.
 * WAITS: no.
 * Entry: nothing. Exit: the number.
 */
u16 SaveGetMp(void)
{
    return rd16(save_memory + 265 + member_values()) & 0x00FF;
}

/*
 * @routine C7:5BA8 SaveGetMpMost
 * WHAT IT DOES: Gives the most magic points the character shown can have.
 * HOW: A byte in the slot, read as a word.
 * WAITS: no.
 * Entry: nothing. Exit: the number.
 */
u16 SaveGetMpMost(void)
{
    return rd16(save_memory + 266 + member_values()) & 0x00FF;
}

/*
 * @routine C7:5D17 TextMakeNumber
 * WHAT IT DOES: Turns a number into up to five letters, with 0 for each leading zero.
 * HOW: Clears 13 bytes, then divides by ten with the hardware, last digit first, and stops when
 * nothing is left. A number of 0 gets its one digit. The Japanese version keeps a page byte
 * before each letter; it is written before the test, so one stands before the first digit too.
 * WAITS: no; the divider has had its time when the result is read.
 * Entry: the number. Exit: nothing; the last digit is at $7E:A239 (JP $7E:A23B).
 */
void TextMakeNumber(u16 number)
{
    u8 i;

    for (i = 0; i < 13; i++) {
        wr8(letters_or_pad_setups + i, 0);
    }
    if (number == 0) {
#if JP
        wr8(number_last_page_byte, PAGE);
#endif
        wr8(pad_setups_kept + VER(2, 4), DIGIT_ZERO);
        return;
    }
    for (i = 0; i < 5; i++) {
        wr16(WRDIVL, number);
        wr8(WRDIVB, 10);
#if JP
        wr8(letters_or_pad_setups + (11 - 2 * i), PAGE);
#endif
        if (number == 0) {
            break;
        }
#if JP
        wr8(letters_or_pad_setups + 3 + (9 - 2 * i), (u8)(DIGIT_ZERO + rd8(RDMPYL)));
#else
        wr8(letters_or_pad_setups + (10 - i), (u8)(DIGIT_ZERO + rd8(RDMPYL)));
#endif
        number = rd16(RDDIVL);
    }
}
