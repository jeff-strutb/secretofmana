/* status_text.c: the status screen's lines: name, level, points, experience, Mana power, money and ailments. */
#include "menu/status_screen.h"

#include "data/data.h"
#include "menu/menu_text.h"
#include "save/save.h"
#include "system/state.h"
#include "system/language.h"

enum { MARGIN = 4 };

static const Actor *hero_shown(void)
{
    return &g.actors[g.menu_character];
}

/*
 * @routine C7:6AC3 TextCopyToMenu
 * @routine C7:6AB7 TextPutDescription
 * @routine C7:6ABE TextPutMenuText
 * WHAT IT DOES: Adds a text of the game's data, up to its zero, which is not copied.
 */
void TextPutText(MenuText *text, const u8 *codes)
{
    while (*codes != 0)
        TextPutCode(text, *codes++);
}

static void put_word(MenuText *text, MenuWord word)
{
    TextPutText(text, data_at(SET_MENU_TEXTS, data.menu_words[word]));
}

/*
 * @routine C7:6AA4 StatusGetAilments
 * WHAT IT DOES: Fetches the ailments of the character on the screen.
 */
u16 StatusGetAilments(void)
{
    return hero_shown()->condition & ~AILMENTS_DOWN;
}

/*
 * @routine C7:6A4F StatusPutName
 * WHAT IT DOES: Adds the line with the character's name: up to twelve letters, or to the first zero.
 */
static void StatusPutName(MenuText *text)
{
    const u8 *name = g.names[g.menu_character];

    TextPutColumn(text, MARGIN);
    for (int i = 0; i < COUNT(g.names[0]) && name[i] != 0; i++)
        TextPutCode(text, name[i]);
    TextPutLineEnd(text);
}

/* The level is stored one less than shown. */
static int level_shown(void)
{
    return (u8)(hero_shown()->level + 1);
}

/*
 * @routine C7:6A2F StatusPutLevel
 * WHAT IT DOES: Adds the line with the character's level.
 */
static void StatusPutLevel(MenuText *text)
{
    TextPutColumn(text, MARGIN);
    put_word(text, MENU_WORD_LEVEL);
    TextPutSmallNumber(text, level_shown());
    TextPutLineEnd(text);
}

/*
 * @routine C7:69C2 StatusPutHp
 * WHAT IT DOES: Adds the line with the hit points: what is left, a stroke, the most.
 */
static void StatusPutHp(MenuText *text)
{
    TextPutColumn(text, MARGIN);
    put_word(text, MENU_WORD_HP);
    TextPutThreeDigits(text, hero_shown()->hit_points);
    TextPutCode(text, MENU_CODE_SLASH);
    TextPutThreeDigits(text, hero_shown()->hit_points_most);
    TextPutLineEnd(text);
}

/*
 * @routine C7:69F8 StatusPutMp
 * WHAT IT DOES: Adds the line with the Mana points: what is left, a stroke, the most. The first character has none, so his
 * line stays empty.
 */
static void StatusPutMp(MenuText *text)
{
    if (g.menu_character != 0) {
        TextPutColumn(text, MARGIN);
        put_word(text, MENU_WORD_MP);
        TextPutSmallNumber(text, hero_shown()->magic_points);
        TextPutCode(text, MENU_CODE_SLASH);
        TextPutBlank(text);
        TextPutSmallNumber(text, hero_shown()->magic_points_most);
    }
    TextPutLineEnd(text);
}

/*
 * @routine C7:6933 StatusPutExperience
 * WHAT IT DOES: Adds the line with the character's experience.
 */
static void StatusPutExperience(MenuText *text)
{
    put_word(text, MENU_WORD_EXPERIENCE);
    TextPutLongNumber(text, hero_shown()->experience);
    TextPutLineEnd(text);
}

/*
 * @routine C7:6A7B StatusFindMissingExperience
 * WHAT IT DOES: Works out how much experience is missing for the next level, in 24 bits.
 */
static u32 StatusFindMissingExperience(void)
{
    return (hero_shown()->next_level_at - hero_shown()->experience) & 0xFFFFFF;
}

/*
 * @routine C7:695B StatusPutNextLevel
 * WHAT IT DOES: Adds the line with the experience missing for the next level. At level 99 it stays empty.
 */
static void StatusPutNextLevel(MenuText *text)
{
    enum { LAST_LEVEL = 99 };

    if (level_shown() != LAST_LEVEL) {
        put_word(text, MENU_WORD_NEXT_LEVEL);
        TextPutLongNumber(text, StatusFindMissingExperience());
    }
    TextPutLineEnd(text);
}

/*
 * @routine C7:6978 StatusPutManaPower
 * @routine C7:6986 StatusPutDigit
 * WHAT IT DOES: Adds the line with the Mana power, one digit.
 */
static void StatusPutManaPower(MenuText *text)
{
    put_word(text, MENU_WORD_MANA_POWER);
    TextPutCode(text, japanese ? MENU_CODE_DIGIT_PAGE : MENU_CODE_BLANK);
    TextPutCode(text, (u8)(MENU_CODE_ZERO + StatusCountMana()));
    TextPutLineEnd(text);
}

/*
 * @routine C7:6997 StatusPutMoney
 * WHAT IT DOES: Adds the line with the party's money, the last one.
 */
static void StatusPutMoney(MenuText *text)
{
    put_word(text, MENU_WORD_MONEY);
    TextPutLongNumber(text, g.party_money);
    put_word(text, MENU_WORD_GP);
}

/*
 * @routine C7:68E7 StatusPutAilments
 * WHAT IT DOES: Adds the names of the character's ailments, a line each, the highest bit first. The rest of the text is
 * empty.
 */
static void StatusPutAilments(MenuText *text, u16 ailments)
{
    for (int i = 0; i < 16; i++) {
        if (!(ailments >> (15 - i) & 1))
            continue;
        TextPutText(text, data_at(SET_MENU_TEXTS, data.ailment_name_pointers[i]));
        TextPutLineEnd(text);
    }
}

/*
 * @routine C7:6890 StatusDrawLines
 * WHAT IT DOES: Writes and draws the lines of the status screen.
 * HOW: A healthy character has Mana power and money after the others, nine lines in all; one with ailments has their names
 * there, as many as go into ten lines.
 */
void StatusDrawLines(void)
{
    enum { FIRST_TILE = 388, TILES_A_LINE = 56, LINES_HEALTHY = 9, LINES_AILING = 10 };
    u16 ailments = StatusGetAilments();
    MenuText text = { 0 };

    StatusPutName(&text);
    StatusPutLevel(&text);
    StatusPutHp(&text);
    StatusPutMp(&text);
    StatusPutExperience(&text);
    StatusPutNextLevel(&text);
    if (ailments == 0) {
        StatusPutManaPower(&text);
        TextPutLineEnd(&text);
        StatusPutMoney(&text);
    } else {
        StatusPutAilments(&text, ailments);
    }
    TextDrawLines(&text, ailments == 0 ? LINES_HEALTHY : LINES_AILING, FIRST_TILE, TILES_A_LINE, TILES_A_LINE);
}
