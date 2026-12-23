/*
 * save_screen.c: the screens that list the save slots and show what is in one, with their texts.
 *
 * A slot without a good copy counts as empty.
 */
#include "menu/save_screen.h"

#include "data/data.h"
#include "menu/menu_choice.h"
#include "menu/menu_setup.h"
#include "menu/menu_sprites.h"
#include "menu/menu_text.h"
#include "menu/menu_transfer.h"
#include "menu/start_screen.h"
#include "menu/text_lines.h"
#include "save/save.h"
#include "system/state.h"
#include "system/language.h"

enum { LETTER_G = 0xA1 };                           /* English alone */
#define LETTER_H (japanese ? 0xE1 : 0xA2)
#define LETTER_L (japanese ? 0xE5 : 0xA6)
#define LETTER_M (japanese ? 0xE6 : 0xA7)
#define LETTER_P (japanese ? 0xE9 : 0xAA)
enum { HELP_START_LIST = 0, HELP_SLOT = 1, HELP_NONE = 0xFF };
enum { MAP_COLUMNS = 32, MEMBER_LINES = 9 };

/* ---- the texts ---- */

/*
 * @routine C7:5394 SaveTextMemberName
 * WHAT IT DOES: Adds a character's name.
 */
static void put_name(MenuText *text, const SavedMember *who)
{
    for (int i = 0; i < COUNT(who->name) && who->name[i] != 0; i++)
        TextPutCode(text, who->name[i]);
}

/*
 * @routine C7:5AF8 SaveTextLevelNumber
 * @routine C7:5B25 SaveGetLevel
 * WHAT IT DOES: Adds a character's level, which is stored one less than shown, in a byte.
 */
static void put_level(MenuText *text, const SavedMember *who)
{
    TextPutSmallNumber(text, (u8)(who->level + 1));
}

/*
 * @routine C7:59FC SaveTextHpNumbers
 * @routine C7:5B48 SaveGetHp
 * @routine C7:5B67 SaveGetHpMost
 * WHAT IT DOES: Adds the two numbers of a character's hit points with a stroke between them.
 */
static void put_hp_numbers(MenuText *text, const SavedMember *who)
{
    TextPutThreeDigits(text, who->hp);
    TextPutCode(text, MENU_CODE_SLASH);
    TextPutThreeDigits(text, who->hp_most);
}

/*
 * @routine C7:5408 SaveTextMpNumbers
 * @routine C7:5B86 SaveGetMp
 * @routine C7:5BA8 SaveGetMpMost
 * WHAT IT DOES: Adds the two numbers of a character's magic points with a stroke between them.
 */
static void put_mp_numbers(MenuText *text, const SavedMember *who)
{
    TextPutSmallNumber(text, who->mp);
    TextPutCode(text, MENU_CODE_SLASH);
    TextPutBlank(text);
    TextPutSmallNumber(text, who->mp_most);
}

/*
 * @routine C7:53C8 SaveTextMemberLevel
 * @routine_jp C7:547C SaveTextMemberLevelJp
 * WHAT IT DOES: Adds an L, two blanks and a character's level.
 */
static void put_member_level(MenuText *text, const SavedMember *who)
{
    TextPutCode(text, LETTER_L);
    TextPutTwoBlanks(text);
    put_level(text, who);
}

/*
 * @routine C7:53D6 SaveTextMemberHp
 * @routine_jp C7:548A SaveTextMemberHpJp
 * WHAT IT DOES: Adds a character's hit points, now and most.
 */
static void put_member_hp(MenuText *text, const SavedMember *who)
{
    TextPutCode(text, LETTER_H);
    TextPutCode(text, LETTER_P);
    if (japanese)
        TextPutBlank(text);
    else
        TextPutColumn(text, 6);
    put_hp_numbers(text, who);
}

/*
 * @routine C7:53EB SaveTextMemberMp
 * WHAT IT DOES: Adds a character's magic points, now and most.
 */
static void put_member_mp(MenuText *text, const SavedMember *who)
{
    TextPutCode(text, LETTER_M);
    TextPutCode(text, LETTER_P);
    if (japanese) {
        TextPutTwoBlanks(text);
    } else {
        TextPutColumn(text, 6);
        TextPutBlank(text);
    }
    put_mp_numbers(text, who);
}

/*
 * @routine C7:530C SaveTextMember
 * WHAT IT DOES: Adds the three lines about one character: name and level, hit points, magic points. They are empty for one
 * who is not in the party and in an empty slot, and the first hero, who has no magic, has only blanks in the third.
 */
static void put_member(MenuText *text, int slot, int hero)
{
    const SavedMember *who = &save_slot(slot)->members[hero];

    if (!who->in_party || !save_slot_good(slot)) {
        for (int line = 0; line < 3; line++)
            TextPutLineEnd(text);
        return;
    }
    put_name(text, who);
    TextPutColumn(text, 7);
    put_member_level(text, who);
    TextPutLineEnd(text);
    TextPutTwoBlanks(text);
    put_member_hp(text, who);
    TextPutLineEnd(text);
    TextPutTwoBlanks(text);
    if (hero != 0)
        put_member_mp(text, who);
    TextPutLineEnd(text);
}

/*
 * @routine C7:5A32 SaveTextPlace
 * @routine C7:5A3B SaveTextPlaceName
 * WHAT IT DOES: Adds the name of the place where the game was saved. Nothing for an empty slot.
 */
static void put_place(MenuText *text, int slot)
{
    const u8 *letter;

    if (!save_slot_good(slot))
        return;
    if (!japanese)
        TextPutBlank(text);
    /* no event gives the two flags a place above 31, and the table has 64 */
    letter = data_at(SET_PLACE_NAMES, data.place_name_pointers[save_slot(slot)->place]);
    while (*letter != 0)
        TextPutCode(text, *letter++);
}

/*
 * @routine C7:5A8A SaveTextNumber
 * WHAT IT DOES: Adds the save's own number. Nothing for an empty slot.
 */
static void put_save_number(MenuText *text, int slot)
{
    if (!save_slot_good(slot))
        return;
    if (!japanese)
        TextPutBlank(text);
    TextPutSmallNumber(text, save_slot(slot)->number);
}

/*
 * @routine C7:5473 SaveTextMoney
 * WHAT IT DOES: Adds the money, in the American version after eight blanks and with a G behind it.
 */
static void put_money(MenuText *text, int slot)
{
    if (!japanese) {
        for (int i = 0; i < 8; i++)
            TextPutBlank(text);
    }
    TextPutLongNumber(text, save_slot(slot)->money);
    if (!japanese)
        TextPutCode(text, LETTER_G);
}

/*
 * @routine C7:5464 SaveTextManaCount
 * @routine C7:5B17 SaveCountManaFlags
 * WHAT IT DOES: Adds the Mana power, 0 to 8: how many of the eight Mana Seeds are sealed.
 */
static void put_mana(MenuText *text, int slot)
{
    if (japanese)
        TextPutCode(text, MENU_CODE_DIGIT_PAGE);
    TextPutCode(text, (u8)(MENU_CODE_ZERO + save_slot(slot)->mana));
}

/*
 * @routine C7:5AAB SaveTextFirstName
 * WHAT IT DOES: Adds the hero's name, or the word for an empty slot.
 */
static void put_first_name(MenuText *text, int slot)
{
    enum { WORD_LETTERS = 5 };

    TextPutColumn(text, 5);
    if (save_slot_good(slot)) {
        put_name(text, &save_slot(slot)->members[0]);
    } else {
        for (int i = 0; i < WORD_LETTERS; i++)
            TextPutCode(text, data.save_empty_word[i]);
    }
}

/*
 * @routine C7:59EC SaveTextStart
 * @routine C7:5AED SaveTextFirstLevel
 * WHAT IT DOES: Begins a slot's text with the hero's level, an L before it. Nothing for an empty slot.
 */
static void put_first_level(MenuText *text, int slot)
{
    if (!save_slot_good(slot))
        return;
    TextPutBlank(text);
    TextPutCode(text, LETTER_L);
    put_level(text, &save_slot(slot)->members[0]);
}

/* ---- the list ---- */

/*
 * @routine C7:5DDC MenuFindLeadingPlayer
 * WHAT IT DOES: Finds the player whose controller the menu listens to: the first who has started an
 * event that still runs, the first of all when there is none.
 */
void MenuFindLeadingPlayer(void)
{
    enum { STARTED_THE_EVENT = 0x80 };
    int who = 0;

    while (who < COUNT(g.player_hero_bits) && !(g.player_hero_bits[who] & STARTED_THE_EVENT))
        who++;
    if (who == COUNT(g.player_hero_bits))
        who = 0;
    g.menu_player = (u8)who;
    g.menu_pad = (u8)who;
}

/*
 * @routine C7:5D68 SaveDrawSlotText
 * WHAT IT DOES: Draws a text of two lines about a slot in the list, the first or the second of its two.
 */
static void draw_slot_text(const MenuText *text, int slot, int which)
{
    enum { LINES = 2, LINE_TILES = 56, SECOND_TEXT = 84 };

    TextDrawLines(text, LINES, data.save_list_tiles[slot] + which * SECOND_TEXT, LINE_TILES, LINE_TILES);
}

/* Level, name and hit points of the hero. */
static void draw_slot_hero(int slot)
{
    MenuText text = { 0 };

    put_first_level(&text, slot);
    put_first_name(&text, slot);
    TextPutLineEnd(&text);
    if (!japanese) {
        TextPutTwoBlanks(&text);
        TextPutBlank(&text);
    }
    if (save_slot_good(slot))
        put_hp_numbers(&text, &save_slot(slot)->members[0]);
    draw_slot_text(&text, slot, 0);
}

/* The place and the save's number. */
static void draw_slot_place(int slot)
{
    MenuText text = { 0 };

    TextPutColumn(&text, 5);
    put_place(&text, slot);
    TextPutLineEnd(&text);
    if (japanese) {
        TextPutColumn(&text, 4);
    } else {
        TextPutColumn(&text, 3);
        TextPutBlank(&text);
    }
    put_save_number(&text, slot);
    draw_slot_text(&text, slot, 1);
}

/*
 * @routine C7:5979 SaveDrawList
 * WHAT IT DOES: Checks the slots and draws the texts of all four in the list.
 */
void SaveDrawList(void)
{
    SaveCheckSlots();
    for (int slot = 0; slot < SAVE_SLOTS; slot++) {
        draw_slot_hero(slot);
        draw_slot_place(slot);
    }
    g.menu_map_changed = false;
}

/* What all three openings of a list have in common, up to the choice. */
static void draw_list_screen(u8 help)
{
    g.help_text = help;
    MenuDrawScreen();
    MenuSpritesHideAll();
    MenuSendSprites();
    MenuSetLitColors();
}

/*
 * @routine C7:5229 SaveOpenStartList
 * WHAT IT DOES: Opens the choice between the new games and a saved one. It stands on the last when there is a good
 * slot, else on the first, and the slot last used is forgotten.
 */
void SaveOpenStartList(void)
{
    enum { SOUND_START = 8 };

    MenuSound(SOUND_START);
    g.menu_player = 0;
    draw_list_screen(HELP_START_LIST);
    SaveCheckSlots();
    if (save_any_good()) {
        g.menu_choice = START_FILE;
    } else {
        g.menu_choice = START_NEW;
        save_set_last_slot(0);
    }
    MenuMarkChoiceQuietly();
    MenuFinishOpen();
}

/*
 * @routine C7:527B SaveOpenList
 * WHAT IT DOES: Opens the list of the four save slots, on the slot used last.
 */
static void open_list(void)
{
    g.menu_files_wanted = true;
    draw_list_screen(HELP_NONE);
    g.menu_choice = (u8)save_last_slot();
    MenuMarkChoice();
    MenuFinishOpen();
}

/*
 * @routine C7:5273 SaveOpenListInGame
 * WHAT IT DOES: Opens the list of save slots from within the game, for the controller of the player who leads.
 */
void SaveOpenListInGame(void)
{
    MenuFindLeadingPlayer();
    open_list();
}

/*
 * @routine C7:5278 SaveOpenListAtStart
 * WHAT IT DOES: Opens the list of save slots before a game runs, for the first player.
 */
void SaveOpenListAtStart(void)
{
    g.menu_player = 0;
    open_list();
}

/* ---- one slot ---- */

/*
 * @routine C7:553F SaveLayMemberTiles
 * WHAT IT DOES: Puts the tiles of the characters' lines on the map: nine lines of twelve cells, two tiles high, their
 * numbers counting up.
 */
static void lay_member_tiles(void)
{
    const int ROW = 2, COLUMN = japanese ? 5 : 7, CELLS = 12, FIRST_TILE = 0x2218;
    u16 tile = FIRST_TILE;

    for (int line = 0; line < MEMBER_LINES; line++) {
        u16 *upper = &g.menu_tilemap[(ROW + line * 2) * MAP_COLUMNS + COLUMN];

        for (int cell = 0; cell < CELLS; cell++) {
            upper[cell] = tile++;
            tile++;
            upper[cell + MAP_COLUMNS] = tile++;
            tile++;
        }
    }
    MenuSendTileMap();
}

/*
 * @routine C7:5369 SaveDrawMembers
 * WHAT IT DOES: Puts together and draws the nine lines about the three characters.
 */
static void draw_members(int slot)
{
    enum { FIRST_TILE = 0x218, LINE_TILES = 48 };
    MenuText text = { 0 };

    for (int hero = 0; hero < HEROES; hero++)
        put_member(&text, slot, hero);
    TextDrawLines(&text, MEMBER_LINES, FIRST_TILE, LINE_TILES, LINE_TILES);
}

/*
 * @routine C7:541E SaveDrawSideTexts
 * @routine C7:5A87 SaveTextNumberAlone
 * WHAT IT DOES: Draws the four short texts about a slot: place, money, save number and Mana power.
 */
static void draw_side_texts(int slot)
{
    static void (*const put[4])(MenuText *text, int slot) = { put_place, put_money, put_save_number, put_mana };

    for (int which = 0; which < COUNT(put); which++) {
        MenuText text = { 0 };

        put[which](&text, slot);
        TextDrawLines(&text, 1, data.save_side_text_tiles[which], 0, data.save_side_text_lengths[which]);
    }
}

/*
 * @routine C7:52AF SaveOpenSlot
 * WHAT IT DOES: Opens the screen that shows what is in the slot chosen: the characters, their lines and, unless the slot is
 * empty, the texts at the side.
 */
void SaveOpenSlot(void)
{
    int slot = g.menu_choice;

    MenuFindLeadingPlayer();
    g.help_text = HELP_SLOT;
    MenuDrawScreen();
    lay_member_tiles();
    MenuLoadSpriteGraphics();
    MenuColoursOfSaved(slot);
    draw_members(slot);
    if (save_slot_good(slot))
        draw_side_texts(slot);
    MenuSpritesHideAll();
    SaveShowParty(slot);
    MenuSendSprites();
    MenuFinishOpen();
}
