/* The weapon and magic skill screens: levels and experience, and the data of the chosen skill. */
#include "som.h"

enum {
    HELP_WEAPONS = 5, HELP_MAGIC = 6,
    CONTROLLER_EDIT = 6, MAGIC_SKILL = 8,       /* screens, $A202 */
    SKILLS_STARTED = 0x08,                      /* $A212 */
    GRID_ACTIVE = 0x40,                         /* $A20A */
    SKILLS = 8, NOT_OWNED = 0xFF, SPELL_BITS = 0x3F,
    /* places in a character's record from $7E:E180 on */
    WEAPON_LEVELS = 0x40, MAGIC_LEVELS = 0x44, SPELLS_KNOWN = 0x48,
    WEAPON_EXPERIENCE = 0x50, MAGIC_EXPERIENCE = 0x58,
    /* text codes */
    WEAPON_NAME = 0x55, SPELL_NAME = 0x56, COLON = VER(0xC5, 0xF5),
    FIRST_ELEMENT_NAME = 0x2A,
    LIST_VRAM = VER(0x7040, 0x6FE0), DATA_VRAM = VER(0x6500, 0x64A0)
};

/* Text code: go on at a column. The American version counts them in twos. */
static u16 put_column(u8 column, u16 at)
{
#if JP
    return TextPutColumn(column, at);
#else
    return TextPutColumnDouble(column, at);
#endif
}

/* One code into the text. */
static u16 put_code(u16 at, u8 code)
{
    wr8(window_map + at, code);
    return (u16)(at + 1);
}

/* A code with the number that belongs to it; the number is stored first. */
static u16 put_name_code(u16 at, u8 code, u8 number)
{
    wr8(window_map + 1 + at, number);
    wr8(window_map + at, code);
    return (u16)(at + 2);
}

/* Where a list of skills is drawn: eight lines on the right of the screen. */
static void draw_skill_list(u16 text_end)
{
    wr16(text_vram_next, LIST_VRAM);
    wr16(menu_dma_bytes, 0x0380);
    wr16(text_draw_step, 0x01C0);
    wr8(menu_count_inner, SKILLS);
    TextDrawLines(text_end);
}

/*
 * @routine C7:62FD MenuSetupMagicSkills
 * WHAT IT DOES: Sets up the magic skill screen.
 * HOW: Help text 6, then as the weapon skill screen.
 * WAITS: in the sending of the tiles.
 * Entry: nothing. Exit: Y as the windows' drawing leaves it.
 */
u16 MenuSetupMagicSkills(void)
{
    wr8(help_text, HELP_MAGIC);
    return MenuSetupSkills();
}

/*
 * @routine C7:6304 MenuSetupWeaponSkills
 * WHAT IT DOES: Sets up the weapon skill screen.
 * HOW: Help text 5, then the part both skill screens share.
 * WAITS: in the sending of the tiles.
 * Entry: nothing. Exit: Y as the windows' drawing leaves it.
 */
u16 MenuSetupWeaponSkills(void)
{
    wr8(help_text, HELP_WEAPONS);
    return MenuSetupSkills();
}

/*
 * @routine C7:6309 MenuSetupSkills
 * WHAT IT DOES: The part of the set-up that both skill screens share.
 * HOW: Draws the screen and the character's name, hides the sprites, then loads the icons and writes the
 * list of the kind the help text's number tells. The windows are drawn anew and the grid's cursor is not
 * lit yet.
 * WAITS: in the sending of the tiles.
 * Entry: nothing. Exit: Y as the windows' drawing leaves it.
 */
u16 MenuSetupSkills(void)
{
    MenuDrawScreenFar();
    TextMakeMemberName();
    (void)MenuSpritesHideAllFar();
    MenuSetLitColors();
    if (rd8(help_text) == HELP_WEAPONS) {
        MenuLoadWeaponIcons();
        MenuListWeaponSkills();
    } else {
        MenuLoadMagicIcons();
        MenuListMagicSkills();
    }
    u16 left = MenuDrawWindowsAnew();
    MenuFinishOpenFar();
    clear8(menu_state, SKILLS_STARTED);
    return left;
}

/*
 * @routine C7:6401 MenuShowSkillData
 * WHAT IT DOES: Shows the data of the skill the cursor is on.
 * HOW: Two routines, one for magic and one for weapons, by the screen's number.
 * WAITS: in the sending of the tiles.
 * Entry: nothing. Exit: Y as the marking of the choice leaves it.
 */
u16 MenuShowSkillData(void)
{
    if (rd8(menu_screen) == MAGIC_SKILL) {
        return MenuShowMagicData();
    }
    return MenuShowWeaponData();
}

/*
 * @routine C7:6411 MenuShowWeaponData
 * WHAT IT DOES: Shows a weapon's type, its energy orbs and its description.
 * HOW: Starts with six line ends, which leave the lines empty for a weapon the party has not got; the
 * text's end is then set at the choice's number of lines. The orbs are two numbers with a stroke between
 * them, each stored one less than shown. The description goes by the number of the weapon as it is now.
 * WAITS: in the sending of the tiles.
 * Entry: nothing. Exit: Y as the marking of the choice leaves it.
 */
u16 MenuShowWeaponData(void)
{
    enum { TYPE_TEXT = VER(0x7BA5, 0x77E9), ORBS_TEXT = VER(0x7BAA, 0x77EE) };
    enum { STROKE_TEXT = VER(0x7BB5, 0x77F6) };

    (void)TextPutSixLineEnds();
    u16 choice = rd8(menu_choice);
    u16 at = choice;
    if (rd8(weapon_kinds_owned + choice) != NOT_OWNED) {
#if JP
        at = TextPutBlankJp(0);
#else
        at = TextPutBlank(0);
#endif
        at = TextPutMenuText(at, TYPE_TEXT);
        at = put_column(VER(4, 7), at);
        choice = rd16(menu_choice) & 0x00FF;
        at = TextPutMenuText(at, rd16(weapon_kind_names + choice * 2u));
        at = TextPutLineEnd(at);

        at = put_column(4, at);
        at = TextPutMenuText(at, ORBS_TEXT);
#if !JP
        at = TextPutTwoBlanks(at);
#endif
        choice = rd8(menu_choice);
        at = TextPutSmallNumber(at, (u8)(rd8(weapon_levels + choice) + 1));
        at = TextPutMenuText(at, STROKE_TEXT);
        at = TextPutSmallNumber(at, (u8)(rd8(weapon_orbs + choice) + 1));
        at = TextPutLineEnd(at);

        u16 weapon = RingWeaponNumberDoor((u8)rd16(menu_choice));
        at = TextPutDescription(at, rd16(weapon_description_pointers + (u16)(weapon * 2))).x;
    }
    return MenuDrawSkillData(at);
}

/*
 * @routine C7:649E MenuShowMagicData
 * WHAT IT DOES: Lists the spells the character knows of the chosen element, with their descriptions.
 * HOW: Six bits say which spells are known. The spells are numbered six an element, and the ones from 42
 * on have the names and texts of the six before them. Original bug: the loop's count is in the register
 * the description's place comes back in, so after a spell the loop goes on for that many rounds more. No
 * bits are left by the last of them, so nothing is written but the running number at $7E:A1D0.
 * WAITS: in the sending of the tiles.
 * Entry: nothing. Exit: Y as the marking of the choice leaves it.
 */
u16 MenuShowMagicData(void)
{
    enum { SPELLS_PER_ELEMENT = 6, SHARED_FROM = 0x2A };
    u16 at = TextPutSixLineEnds();

    wr8(menu_count_rows, rd8(menu_choice));
    u8 known = MenuGetSpellsKnown() & SPELL_BITS;
    if (known != 0) {
        u16 twice = (u16)((rd16(menu_choice) & 0x00FF) * 2);
        wr16(menu_scratch, twice);
        u8 first = (u8)(twice * 2 + rd16(menu_scratch));
        u16 left = SPELLS_PER_ELEMENT;
        at = 0;
        wr8(text_shown_count, first);
        do {
            bool knows = known & 1;
            known >>= 1;
            if (knows) {
                at = put_code(at, SPELL_NAME);
                u8 spell = rd8(text_shown_count);
                if (spell >= SHARED_FROM) {
                    spell -= SPELLS_PER_ELEMENT;
                }
                at = put_code(at, spell);
                at = put_column(8, at);
                at = put_code(at, COLON);
                struct r_x16_y16 text = TextPutDescription(at, rd16(spell_description_pointers + spell * 2u));
                left = text.y;
                at = TextPutLineEnd(text.x);
            }
            inc8(text_shown_count);
            left--;
        } while (left != 0);
    }
    return MenuDrawSkillData(at);
}

/*
 * @routine C7:6512 MenuDrawSkillData
 * WHAT IT DOES: Draws the lines made for the chosen skill and lights the choice again.
 * HOW: Six lines. Drawing the windows anew takes the light off the choice; for the lighting the screen's
 * number is 6 for a moment.
 * WAITS: in the sending of the tiles.
 * Entry: where the text ends. Exit: Y as the marking of the choice leaves it.
 */
u16 MenuDrawSkillData(u16 text_end)
{
    wr16(text_vram_next, DATA_VRAM);
    wr16(menu_dma_bytes, 0x03C0);
    wr16(text_draw_step, 0x01E0);
    wr8(menu_count_inner, 6);
    TextDrawLines(text_end);
    u16 left = MenuDrawWindowsAnew();
    u8 screen = rd8(menu_screen);
    wr8(menu_screen, CONTROLLER_EDIT);
    left = MenuMarkChoice(left);
    wr8(menu_screen, screen);
    set8(menu_flags, GRID_ACTIVE);
    return left;
}

/*
 * @routine C7:6549 MenuListMagicSkills
 * WHAT IT DOES: Writes the list of the eight elements: level, experience and name.
 * HOW: An element without a known spell gets an empty line.
 * WAITS: in the sending of the tiles.
 * Entry: nothing. Exit: nothing.
 */
void MenuListMagicSkills(void)
{
    u16 at = 0;
    u8 element;

    wr8(menu_count_rows, 0);
    do {
        wr16(menu_work_word, at);
        at = TextPutTwoBlanks(at);
#if !JP
        at = TextPutTwoBlanks(at);
#endif
        if (MenuGetSpellsKnown() & SPELL_BITS) {
            at = MenuPutMagicLevel(at);
            at = put_code(at, COLON);
            at = MenuPutMagicExperience(at);
            at = put_name_code(at, SPELL_NAME, (u8)(rd8(menu_count_rows) + FIRST_ELEMENT_NAME));
        }
        at = TextPutLineEnd(at);
        wr16(menu_work_word, at);
        at = rd16(menu_work_word);
        element = inc8(menu_count_rows);
    } while (element != SKILLS);
    draw_skill_list(at);
}

/*
 * @routine C7:65B4 MenuListWeaponSkills
 * WHAT IT DOES: Writes the list of the eight kinds of weapon: level, experience and name.
 * HOW: A kind the party has not got ($FF) gets an empty line. The name is the weapon's as it is now.
 * WAITS: in the sending of the tiles.
 * Entry: nothing. Exit: nothing.
 */
void MenuListWeaponSkills(void)
{
    u16 at = 0;
    u16 kind = 0;

    wr8(menu_count_rows, 0);
    do {
        wr16(menu_work_word, at);
        at = TextPutTwoBlanks(at);
#if !JP
        at = TextPutTwoBlanks(at);
#endif
        if (rd8(weapon_kinds_owned + kind) != NOT_OWNED) {
            at = MenuPutWeaponLevel(at);
            at = put_code(at, COLON);
            at = MenuPutWeaponExperience(at);
            at = put_name_code(at, WEAPON_NAME, (u8)RingWeaponNumberDoor((u8)kind));
        }
        at = TextPutLineEnd(at);
        wr16(menu_work_word, at);
        kind++;
    } while (inc8(menu_count_rows) != SKILLS);
    draw_skill_list(at);
}

/*
 * @routine C7:6619 MenuPutWeaponExperience
 * WHAT IT DOES: Adds the two digits of a weapon skill's experience to the text.
 * HOW: The stored byte goes through the weapon tables' routine, which is given the character's record and
 * the kind of weapon.
 * WAITS: no.
 * Entry: the place in the text; the kind at $7E:A175. Exit: the next place.
 */
u16 MenuPutWeaponExperience(u16 at)
{
    wr16(menu_count_inner, WEAPON_EXPERIENCE);
    struct r_a16_x16 place = MenuFindSkillByte();
    u8 stored = rd8(member_kind + place.x);
    u16 record = (u16)((rd16(menu_character) & 0x00FF) << 9);
    u16 kind = rd16(menu_count_rows) & 0x00FF;
    u8 shown = StatusDoorWeaponValue(stored, record, kind);
    return TextPutSmallNumber(at, shown);
}

/*
 * @routine C7:664E MenuPutMagicExperience
 * WHAT IT DOES: Adds the two digits of a magic skill's experience to the text.
 * HOW: The byte is shown as it is stored.
 * WAITS: no.
 * Entry: the place in the text; the element at $7E:A175. Exit: the next place.
 */
u16 MenuPutMagicExperience(u16 at)
{
    wr16(menu_count_inner, MAGIC_EXPERIENCE);
    struct r_a16_x16 place = MenuFindSkillByte();
    return TextPutSmallNumber(at, W(HI(place.a), rd8(member_kind + place.x)));
}

/*
 * @routine C7:6661 MenuGetSpellsKnown
 * WHAT IT DOES: Fetches which spells of an element the character knows.
 * HOW: A byte an element in the character's record; the low six bits are the spells.
 * WAITS: no.
 * Entry: the element at $7E:A175. Exit: the byte.
 */
u8 MenuGetSpellsKnown(void)
{
    wr16(menu_count_inner, SPELLS_KNOWN);
    return rd8(member_kind + MenuFindSkillByte().x);
}

/*
 * @routine C7:6670 MenuPutMagicLevel
 * WHAT IT DOES: Adds a magic skill's level to the text.
 * HOW: Names the place of the magic levels to the shared routine.
 * WAITS: no.
 * Entry: the place in the text; the element at $7E:A175. Exit: the next place.
 */
u16 MenuPutMagicLevel(u16 at)
{
    wr16(menu_count_inner, MAGIC_LEVELS);
    return MenuPutSkillLevel(at);
}

/*
 * @routine C7:6679 MenuPutWeaponLevel
 * WHAT IT DOES: Adds a weapon skill's level to the text.
 * HOW: Names the place of the weapon levels to the shared routine.
 * WAITS: no.
 * Entry: the place in the text; the kind at $7E:A175. Exit: the next place.
 */
u16 MenuPutWeaponLevel(u16 at)
{
    wr16(menu_count_inner, WEAPON_LEVELS);
    return MenuPutSkillLevel(at);
}

/*
 * @routine C7:6680 MenuPutSkillLevel
 * WHAT IT DOES: Adds a skill's level, one digit, to the text.
 * HOW: Two skills share a byte in the character's record, the even one in the upper half. The level is
 * also left at $7E:A15A. In the Japanese version a page byte goes before the digit.
 * WAITS: no.
 * Entry: the place in the text; at $7E:A171 the levels' place in the record, at $A175 the skill.
 * Exit: the next place.
 */
u16 MenuPutSkillLevel(u16 at)
{
    enum { DIGIT_ZERO = VER(0xB5, 0x80), LETTER_PAGE = 0x60 };
    u16 record = (u16)(rd8(menu_character) << 9);

    wr16(menu_scratch, record);
    u16 skill = rd16(menu_count_rows) & 0x00FF;
    u16 place = (u16)((skill >> 1) + rd16(menu_scratch));
    place = (u16)(place + rd16(menu_count_inner));
    u8 level = rd8(member_kind + place);
    if (skill & 1) {
        level &= 0x0F;
    } else {
        level >>= 4;
    }
    wr8(menu_sprite_y, level);
#if JP
    at = put_code(at, LETTER_PAGE);
#endif
    return put_code(at, (u8)(level + DIGIT_ZERO));
}

/*
 * @routine C7:66BF MenuFindSkillByte
 * WHAT IT DOES: Works out where a skill's byte lies in the character's record.
 * HOW: 512 bytes a character, plus the skill, plus the place given.
 * WAITS: no.
 * Entry: the place at $7E:A171, the skill at $A175. Exit: A 0; X the offset from $7E:E180.
 */
struct r_a16_x16 MenuFindSkillByte(void)
{
    wr16(menu_scratch, (u16)((rd16(menu_character) & 0x00FF) << 9));
    u16 place = rd16(menu_count_rows) & 0x00FF;
    place = (u16)(place + rd16(menu_scratch));
    place = (u16)(place + rd16(menu_count_inner));
    return (struct r_a16_x16){ 0, place };
}
