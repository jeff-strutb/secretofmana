/* The status screen's lines: name, level, points, experience, Mana power, money and ailments. */
#include "som.h"

/* Text codes of single letters, and the texts in bank C7. */
enum {
    SLASH = VER(0xC1, 0xF8), DIGIT_ZERO = VER(0xB5, 0x80), DIGIT_PAGE = 0x60, BLANK = 0x80,
    TEXT_LEVEL = VER(0x7B24, 0x778B), TEXT_HP = VER(0x7B2D, 0x7794), TEXT_MP = VER(0x7B33, 0x7798),
    TEXT_EXPERIENCE = VER(0x7B39, 0x779D), TEXT_NEXT_LEVEL = VER(0x7B41, 0x77A5),
    TEXT_MANA_POWER = VER(0x7B53, 0x77AF), TEXT_MONEY = VER(0x7B61, 0x77BC), TEXT_GP = VER(0x7B6A, 0x77C2),
    LAST_LEVEL = 99
};

/* Text code: go on at column 4. The American version counts them in twos. */
static u16 put_margin(u16 at)
{
#if JP
    return TextPutColumn(4, at);
#else
    return TextPutColumnDouble(4, at);
#endif
}

/* One code into the text. */
static u16 put_code(u16 at, u8 code)
{
    wr8(window_map + at, code);
    return (u16)(at + 1);
}

/* Copies a text up to its zero. */
static struct r_x16_y16 copy_text(u8 bank, u16 at, u16 text)
{
    for (;;) {
        u8 code = rd8(((u32)bank << 16) + text);
        if (code == 0) {
            return (struct r_x16_y16){ at, text };
        }
        wr8(window_map + at, code);
        at++;
        text++;
    }
}

/*
 * @routine C7:6890 StatusDrawLines
 * WHAT IT DOES: Writes and draws the lines of the status screen.
 * HOW: Name, level, hit points, Mana points, experience and what is missing for the next level. A healthy
 * character has Mana power and money after them, nine lines in all; one with ailments has their names,
 * and ten lines.
 * WAITS: in the sending of the tiles.
 * Entry: nothing. Exit: nothing.
 */
void StatusDrawLines(void)
{
    u16 at = StatusPutName(0);
    at = StatusPutLevel(at);
    at = StatusPutHp(at);
    at = StatusPutMp(at);
    at = StatusPutExperience(at);
    at = StatusPutNextLevel(at);
    struct r_a16_z ailments = StatusGetAilments();
    if (ailments.z) {
        at = StatusPutManaPower(at);
        at = TextPutLineEnd(at);
        at = StatusPutMoney(at);
    } else {
        at = StatusPutAilments(ailments.a, at);
    }
    wr16(text_vram_next, 0x6C20);
    wr16(menu_dma_bytes, 0x0380);
    wr16(text_draw_step, 0x01C0);
    wr8(menu_count_inner, 9);
    if (!StatusGetAilments().z) {
        wr8(menu_count_inner, 10);
    }
    TextDrawLines(at);
}

/*
 * @routine C7:68E7 StatusPutAilments
 * WHAT IT DOES: Adds the names of the character's ailments to the text, a line each.
 * HOW: Goes through the 16 bits from the top and takes the names from a table. $7E:A169 was meant to count
 * the lines so that four are made, but nothing adds to it: there is no limit, and four line ends always
 * follow.
 * WAITS: no.
 * Entry: the ailments' bits, the place in the text. Exit: the next place.
 */
u16 StatusPutAilments(u16 ailments, u16 at)
{
    enum { AILMENTS = 16, LINES = 4 };

    wr16(window_bottom, ailments);
    wr16(ailment_lines, 0);
    for (u16 n = 0; n < AILMENTS; n++) {
        u16 bits = rd16(window_bottom);
        wr16(window_bottom, (u16)(bits << 1));
        if (bits & 0x8000) {
            at = TextPutMenuText(at, rd16(ailment_name_pointers + n * 2u));
            at = TextPutLineEnd(at);
        }
        if (rd16(ailment_lines) == LINES) {
            return at;
        }
    }
    u16 line = rd16(ailment_lines);
    do {
        at = TextPutLineEnd(at);
        line++;
    } while (line != LINES);
    return at;
}

/*
 * @routine C7:6933 StatusPutExperience
 * WHAT IT DOES: Adds the line with the character's experience to the text.
 * HOW: The number has three bytes; a fourth is copied along to $7E:A136 and not used.
 * WAITS: no.
 * Entry: the place in the text. Exit: the next place.
 */
u16 StatusPutExperience(u16 at)
{
    at = TextPutMenuText(at, TEXT_EXPERIENCE);
    u16 record = StatusFindRecord();
    for (u16 i = 0; i < 4; i++) {
        wr8(number_digits + i, rd8(actor_experience + record));
        record++;
    }
    TextMakeDigits();
    at = TextPutLongNumber(at);
    return TextPutLineEnd(at);
}

/*
 * @routine C7:695B StatusPutNextLevel
 * WHAT IT DOES: Adds the line with the experience missing for the next level to the text.
 * HOW: Only below level 99; at 99 the line stays empty.
 * WAITS: no.
 * Entry: the place in the text; the level at $7E:A16E. Exit: the next place.
 */
u16 StatusPutNextLevel(u16 at)
{
    if (rd8(status_level_shown) != LAST_LEVEL) {
        at = TextPutMenuText(at, TEXT_NEXT_LEVEL);
        StatusFindMissingExperience();
        TextMakeDigits();
        at = TextPutLongNumber(at);
    }
    return TextPutLineEnd(at);
}

/*
 * @routine C7:6978 StatusPutManaPower
 * WHAT IT DOES: Adds the line with the Mana power to the text.
 * HOW: The number of Mana Seeds counted, one digit.
 * WAITS: no.
 * Entry: the place in the text. Exit: the next place.
 */
u16 StatusPutManaPower(u16 at)
{
    at = TextPutMenuText(at, TEXT_MANA_POWER);
    return StatusPutDigit(StatusCountMana(), at);
}

/*
 * @routine C7:6986 StatusPutDigit
 * WHAT IT DOES: Adds one digit and a line end to the text.
 * HOW: The digit is stored first, then the blank before it, or the page byte in the Japanese version.
 * WAITS: no.
 * Entry: the digit's value, the place in the text. Exit: the next place.
 */
u16 StatusPutDigit(u8 value, u16 at)
{
    wr8(window_map + 1 + at, (u8)(value + DIGIT_ZERO));
    wr8(window_map + at, VER(BLANK, DIGIT_PAGE));
    return TextPutLineEnd((u16)(at + 2));
}

/*
 * @routine C7:6997 StatusPutMoney
 * WHAT IT DOES: Adds the line with the party's money to the text.
 * HOW: The number has three bytes; the one after it is copied along and not used. GP follows it. The text
 * ends here, so no line end.
 * WAITS: no.
 * Entry: the place in the text. Exit: the next place.
 */
u16 StatusPutMoney(u16 at)
{
    at = TextPutMenuText(at, TEXT_MONEY);
    for (u16 i = 0; i < 4; i++) {
        wr8(number_digits + i, rd8(party_money + i));
    }
    TextMakeDigits();
    at = TextPutLongNumber(at);
    return TextPutMenuText(at, TEXT_GP);
}

/*
 * @routine C7:69C2 StatusPutHp
 * WHAT IT DOES: Adds the line with the hit points to the text: what is left, a stroke, the most.
 * HOW: Three digits each.
 * WAITS: no.
 * Entry: the place in the text. Exit: the next place.
 */
u16 StatusPutHp(u16 at)
{
    at = put_margin(at);
    at = TextPutMenuText(at, TEXT_HP);
    u16 record = StatusFindRecord();
    TextMakeNumber(rd16(object_hit_points + record));
    at = TextPutThreeDigits(at);
    at = put_code(at, SLASH);
    TextMakeNumber(rd16(object_hit_points_most + record));
    at = TextPutThreeDigits(at);
    return TextPutLineEnd(at);
}

/*
 * @routine C7:69F8 StatusPutMp
 * WHAT IT DOES: Adds the line with the Mana points to the text: what is left, a stroke, the most.
 * HOW: Two digits each. The first character has none, so his line stays empty.
 * WAITS: no.
 * Entry: the place in the text. Exit: the next place.
 */
u16 StatusPutMp(u16 at)
{
    if (rd8(menu_character) != 0) {
        at = put_margin(at);
        at = TextPutMenuText(at, TEXT_MP);
        u16 record = StatusFindRecord();
        at = TextPutSmallNumber(at, rd8(object_magic_points + record));
        at = put_code(at, SLASH);
#if JP
        at = TextPutBlankJp(at);
#else
        at = TextPutBlank(at);
#endif
        at = TextPutSmallNumber(at, rd8(object_magic_points_most + record));
    }
    return TextPutLineEnd(at);
}

/*
 * @routine C7:6A2F StatusPutLevel
 * WHAT IT DOES: Adds the line with the character's level to the text.
 * HOW: The level is stored one less than shown; the shown one is kept at $7E:A16E for the line about the
 * next level.
 * WAITS: no.
 * Entry: the place in the text. Exit: the next place.
 */
u16 StatusPutLevel(u16 at)
{
    at = put_margin(at);
    at = TextPutMenuText(at, TEXT_LEVEL);
    u8 level = (u8)(rd8(actor_level + StatusFindRecord()) + 1);
    wr8(status_level_shown, level);
    at = TextPutSmallNumber(at, level);
    return TextPutLineEnd(at);
}

/*
 * @routine C7:6A4F StatusPutName
 * WHAT IT DOES: Adds the line with the character's name to the text.
 * HOW: Up to twelve bytes, or to the first zero.
 * WAITS: no.
 * Entry: the place in the text. Exit: the next place.
 */
u16 StatusPutName(u16 at)
{
    enum { NAME_BYTES = 12 };

    at = put_margin(at);
    u8 by_four = (u8)(rd8(menu_character) << 2);
    wr8(menu_scratch, by_four);
    by_four = (u8)(by_four << 1);
    u16 from = (u8)(by_four + rd8(menu_scratch));
    for (int n = 0; n < NAME_BYTES; n++) {
        u8 letter = rd8(names_and_pack + from);
        if (letter == 0) {
            break;
        }
        at = put_code(at, letter);
        from++;
    }
    return TextPutLineEnd(at);
}

/*
 * @routine C7:6A7B StatusFindMissingExperience
 * WHAT IT DOES: Works out how much experience is missing for the next level.
 * HOW: Three bytes: the number at $7E:E17D of the record less the experience at $E18D.
 * WAITS: no.
 * Entry: nothing. Exit: nothing; the difference is at $7E:A136.
 */
void StatusFindMissingExperience(void)
{
    u16 record = StatusFindRecord();
    bool carry = true;

    for (u16 i = 0; i < 3; i++) {
        u8 wanted = rd8(actor_next_level_at + record);
        wr8(number_digits + i, sub8(wanted, rd8(actor_experience + record), &carry));
        record++;
    }
}

/*
 * @routine C7:6A95 StatusFindRecord
 * WHAT IT DOES: Works out where the record of the character on the screen starts.
 * HOW: 512 bytes a character.
 * WAITS: no.
 * Entry: nothing. Exit: Y, the offset.
 */
u16 StatusFindRecord(void)
{
    return (u16)((rd16(menu_character) & 0x00FF) << 9);
}

/*
 * @routine C7:6AA4 StatusGetAilments
 * WHAT IT DOES: Fetches the ailments of the character on the screen.
 * HOW: A word of the record without its two lowest bits.
 * WAITS: no.
 * Entry: nothing. Exit: the bits, and whether there are none.
 */
struct r_a16_z StatusGetAilments(void)
{
    u16 record = (u16)((rd16(menu_character) & 0x00FF) << 9);
    u16 ailments = rd16(actor_condition_now + record) & 0xFFFC;

    return (struct r_a16_z){ ailments, ailments == 0 };
}

/*
 * @routine C7:6AB7 TextPutDescription
 * WHAT IT DOES: Adds a text from bank CA, a weapon's or a spell's description.
 * HOW: Sets the data bank and goes on into the copying.
 * WAITS: no.
 * Entry: the place in the text, the text's address. Exit: the next place; the address of the text's end.
 */
struct r_x16_y16 TextPutDescription(u16 at, u16 text)
{
    return TextCopyToMenu(at, text, BANK(event_starts_high));
}

/*
 * @routine C7:6ABE TextPutMenuText
 * WHAT IT DOES: Adds a text from bank C7, one of the menus' own.
 * HOW: The same copying as for descriptions, with this bank as the data bank.
 * WAITS: no.
 * Entry: the place in the text, the text's address. Exit: the next place.
 */
u16 TextPutMenuText(u16 at, u16 text)
{
    return TextCopyToMenu(at, text, 0xC7).x;
}

/*
 * @routine C7:6AC3 TextCopyToMenu
 * WHAT IT DOES: Copies a text up to its zero, which is not copied.
 * HOW: Reads by the data bank its two ways in have set, and puts it back at the end.
 * WAITS: no.
 * Entry: the place in the text, the text's address and bank. Exit: the next place; the address of the text's end.
 */
struct r_x16_y16 TextCopyToMenu(u16 at, u16 text, u8 db)
{
    return copy_text(db, at, text);
}

/*
 * @routine C7:6BCF TextPutSixLineEnds
 * WHAT IT DOES: Starts the text with six empty lines.
 * HOW: Six line ends.
 * WAITS: no.
 * Entry: nothing. Exit: the next place in the text.
 */
u16 TextPutSixLineEnds(void)
{
    u16 at = 0;

    for (int n = 0; n < 6; n++) {
        at = TextPutLineEnd(at);
    }
    return at;
}
