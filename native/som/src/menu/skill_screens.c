/* skill_screens.c: the weapon and magic skill screens: levels and experience, and the data of the chosen skill. */
#include "menu/skill_screens.h"

#include "data/data.h"
#include "menu/actor_growth.h"
#include "menu/menu_choice.h"
#include "menu/menu_screens.h"
#include "menu/menu_setup.h"
#include "menu/menu_sprites.h"
#include "menu/menu_text.h"
#include "menu/ring_list.h"
#include "menu/status_screen.h"
#include "menu/text.h"
#include "menu/text_lines.h"
#include "system/state.h"
#include "system/language.h"

#define CODE_COLON (japanese ? 0xF5 : 0xC5)

static const Actor *hero_shown(void)
{
    return &g.actors[g.menu_character];
}

/*
 * @routine C7:6661 MenuGetSpellsKnown
 * WHAT IT DOES: Fetches which spells of an element the character knows, a bit for each of the six.
 */
u8 MenuGetSpellsKnown(int element)
{
    return hero_shown()->spells_known[element] & 0x3F;
}

int MenuGetWeaponLevel(int kind)
{
    return hero_shown()->weapon_skills[kind];
}

bool MenuWeaponIsOwned(int kind)
{
    return g.pack[PACK_WEAPONS + kind].thing != PACK_FREE;
}

/* ---- the list ---- */

/*
 * @routine C7:6680 MenuPutSkillLevel
 * @routine C7:6679 MenuPutWeaponLevel
 * @routine C7:6670 MenuPutMagicLevel
 * @routine C7:6619 MenuPutWeaponExperience
 * @routine C7:664E MenuPutMagicExperience
 * @routine C7:66BF MenuFindSkillByte
 * WHAT IT DOES: Adds a skill to the list: level, experience in two digits, and the name, a code and its number.
 */
static void put_skill(MenuText *text, int level, int experience, u8 name_code, int name)
{
    if (japanese)
        TextPutCode(text, MENU_CODE_DIGIT_PAGE);
    TextPutCode(text, (u8)(MENU_CODE_ZERO + level));
    TextPutCode(text, CODE_COLON);
    TextPutSmallNumber(text, experience);
    TextPutCode(text, name_code);
    TextPutCode(text, (u8)name);
}

static void begin_line(MenuText *text)
{
    TextPutTwoBlanks(text);
    if (!japanese)
        TextPutTwoBlanks(text);
}

/* Eight lines on the right of the screen. */
static void draw_list(const MenuText *text)
{
    const int LINES_SHOWN = 8, FIRST_TILE = japanese ? 508 : 520, TILES_A_LINE = 56;

    TextDrawLines(text, LINES_SHOWN, FIRST_TILE, TILES_A_LINE, TILES_A_LINE);
}

/*
 * @routine C7:6549 MenuListMagicSkills
 * WHAT IT DOES: Writes the list of the eight elements. One without a known spell gets an empty line. The experience is
 * shown as it is stored.
 */
static void MenuListMagicSkills(void)
{
    enum { FIRST_ELEMENT_NAME = 42 };
    const Actor *hero = hero_shown();
    MenuText text = { 0 };

    for (int element = 0; element < SPIRITS; element++) {
        begin_line(&text);
        if (MenuGetSpellsKnown(element) != 0)
            put_skill(&text, hero->magic_skills[element], hero->magic_skill_points[element], TEXT_SPELL_NAME,
                      FIRST_ELEMENT_NAME + element);
        TextPutLineEnd(&text);
    }
    draw_list(&text);
}

/*
 * @routine C7:65B4 MenuListWeaponSkills
 * WHAT IT DOES: Writes the list of the eight kinds of weapon. A kind the party has not got gets an empty line. The name is
 * the weapon's as it is now, the experience a percentage of what the next level takes.
 */
static void MenuListWeaponSkills(void)
{
    const Actor *hero = hero_shown();
    MenuText text = { 0 };

    for (int kind = 0; kind < WEAPON_KINDS; kind++) {
        begin_line(&text);
        if (MenuWeaponIsOwned(kind))
            put_skill(&text, hero->weapon_skills[kind], StatusSkillPercent(hero, hero->weapon_skill_points[kind], kind),
                      TEXT_THING_NAME, RingWeaponNumber(kind));
        TextPutLineEnd(&text);
    }
    draw_list(&text);
}

/*
 * @routine C0:2AE3 MenuDrawWindowsAnew
 * WHAT IT DOES: Draws the screen's windows and labels again from an empty tile map.
 * HOW: Forgets the choices counted so far, since the windows register themselves again.
 */
static void MenuDrawWindowsAnew(void)
{
    g.menu_choice_count = 0;
    MenuDrawMap();
}

/*
 * @routine C7:6309 MenuSetupSkills
 * WHAT IT DOES: The part of the set-up that both skill screens share. The grid's cursor is not lit yet.
 */
static void MenuSetupSkills(int help, void (*load_icons)(void), void (*write_list)(void))
{
    g.help_text = (u8)help;
    MenuDrawScreen();
    TextMakeMemberName();
    MenuSpritesHideAll();
    MenuSetLitColors();
    load_icons();
    write_list();
    MenuDrawWindowsAnew();
    MenuFinishOpen();
    g.menu_skills_started = false;
}

/*
 * @routine C7:62FD MenuSetupMagicSkills
 * WHAT IT DOES: Sets up the magic skill screen.
 */
void MenuSetupMagicSkills(void)
{
    enum { HELP_MAGIC = 6 };

    MenuSetupSkills(HELP_MAGIC, MenuLoadMagicIcons, MenuListMagicSkills);
}

/*
 * @routine C7:6304 MenuSetupWeaponSkills
 * WHAT IT DOES: Sets up the weapon skill screen.
 */
void MenuSetupWeaponSkills(void)
{
    enum { HELP_WEAPONS = 5 };

    MenuSetupSkills(HELP_WEAPONS, MenuLoadWeaponIcons, MenuListWeaponSkills);
}

/* ---- the skill chosen ---- */

/*
 * @routine C7:6512 MenuDrawSkillData
 * WHAT IT DOES: Draws the lines made for the chosen skill and lights the choice again, since drawing the windows anew takes
 * the light off it.
 */
static void MenuDrawSkillData(const MenuText *text)
{
    const int LINES_SHOWN = 6, FIRST_TILE = japanese ? 148 : 160, TILES_A_LINE = 60;

    TextDrawLines(text, LINES_SHOWN, FIRST_TILE, TILES_A_LINE, TILES_A_LINE);
    MenuDrawWindowsAnew();
    MenuMarkChoiceQuietly();
    g.menu_grid_lit = true;
}

static void put_menu_text(MenuText *text, u16 place)
{
    TextPutText(text, data_at(SET_MENU_TEXTS, place));
}

/*
 * @routine C7:6411 MenuShowWeaponData
 * WHAT IT DOES: Shows a weapon's type, its orbs and its description; nothing for a weapon the party has not got.
 * HOW: The orbs are two numbers with a stroke between them, each stored one less than shown.
 */
static void MenuShowWeaponData(void)
{
    int kind = g.menu_choice;
    MenuText text = { 0 };

    if (MenuWeaponIsOwned(kind)) {
        TextPutBlank(&text);
        put_menu_text(&text, data.menu_words[MENU_WORD_TYPE]);
        TextPutColumn(&text, japanese ? 7 : 4);
        put_menu_text(&text, data.weapon_kind_names[kind]);
        TextPutLineEnd(&text);

        TextPutColumn(&text, 4);
        put_menu_text(&text, data.menu_words[MENU_WORD_ORBS]);
        if (!japanese)
            TextPutTwoBlanks(&text);
        TextPutSmallNumber(&text, (u8)(g.event_flags[FLAG_WEAPON_LEVELS + kind] + 1));
        put_menu_text(&text, data.menu_words[MENU_WORD_STROKE]);
        TextPutSmallNumber(&text, (u8)(g.event_flags[FLAG_WEAPON_ORBS + kind] + 1));
        TextPutLineEnd(&text);

        TextPutText(&text, data_at(SET_NAMES, data.weapon_description_pointers[RingWeaponNumber(kind)]));
    }
    MenuDrawSkillData(&text);
}

/*
 * @routine C7:649E MenuShowMagicData
 * WHAT IT DOES: Lists the spells the character knows of the chosen element, with their descriptions.
 * HOW: The spells are numbered six an element, and the ones from 42 on have the names and texts of the six before them.
 */
static void MenuShowMagicData(void)
{
    enum { SPELLS_PER_ELEMENT = 6, SHARED_FROM = 42 };
    int known = MenuGetSpellsKnown(g.menu_choice);
    MenuText text = { 0 };

    for (int i = 0; i < SPELLS_PER_ELEMENT; i++) {
        int spell = g.menu_choice * SPELLS_PER_ELEMENT + i;

        if (!(known >> i & 1))
            continue;
        if (spell >= SHARED_FROM)
            spell -= SPELLS_PER_ELEMENT;
        TextPutCode(&text, TEXT_SPELL_NAME);
        TextPutCode(&text, (u8)spell);
        TextPutColumn(&text, 8);
        TextPutCode(&text, CODE_COLON);
        TextPutText(&text, data_at(SET_NAMES, data.spell_description_pointers[spell]));
        TextPutLineEnd(&text);
    }
    MenuDrawSkillData(&text);
}

/*
 * @routine C7:6401 MenuShowSkillData
 * WHAT IT DOES: Shows the data of the skill the cursor is on.
 */
void MenuShowSkillData(void)
{
    if (g.menu_screen == MENU_SCREEN_MAGIC_SKILL)
        MenuShowMagicData();
    else
        MenuShowWeaponData();
}
