/*
 * save.c: the saved games: the file, the check of the slots, saving, loading and the start of a new game.
 *
 * The file, 8192 bytes: four slots 1024 apart, their second copies 4096 further on, and in the very last byte the slot
 * last used. What a copy holds and in which order says save_slot.c.
 */
#include "save/save.h"

#include <stdio.h>
#include <string.h>

#include "nshvc/nshvc.h"

#include "menu/menu_screens.h"
#include "menu/party_records.h"
#include "menu/record_setup.h"
#include "save/save_slot.h"

enum { FILE_SIZE = 8192, SLOT_SIZE = 1024, SECOND_COPY = 4096, LAST_SLOT = FILE_SIZE - 1 };
enum { COPIES = 2 };

static const char FILE_NAME[] = "som.sav";

static KEEP_HERE u8 file[FILE_SIZE];
static KEEP_HERE bool bad[SAVE_SLOTS][COPIES];    /* as SaveCheckSlots found them; a save does not change it */
static KEEP u16 loaded_sum;

void save_open(void)
{
    memset(file, 0, sizeof file);
    if (nshvc_save_read(FILE_NAME, file, sizeof file) < 0)
        memset(file, 0, sizeof file);
}

static void write_file(void)
{
    if (nshvc_save_write(FILE_NAME, file, sizeof file) != 0)
        fprintf(stderr, "%s could not be written\n", FILE_NAME);
}

static u8 *copy_of(int slot, int copy) { return &file[slot * SLOT_SIZE + copy * SECOND_COPY]; }

/* ---- which slots are good ---- */

/*
 * @routine C7:5CDC SaveAddUp
 * WHAT IT DOES: Makes the sum of one copy of a slot: all bytes between the sum's own place and the last mark.
 */
static u16 SaveAddUp(const u8 *copy)
{
    u16 sum = 0;

    for (int i = SAVED_FIRST; i < SAVED_LAST_MARK; i++)
        sum += copy[i];
    return sum;
}

/*
 * @routine C7:5BCA SaveCheckSlots
 * @routine C7:5BDA SaveCheckMarks
 * @routine C7:5C04 SaveCheckMark
 * @routine C7:5C1F SaveCheckSums
 * @routine C7:5C3B SaveCheckSum
 * @routine C7:5C74 SaveCompareCopies
 * WHAT IT DOES: Finds out which copies of the four slots can be used: those with both marks and the right sum.
 * HOW: The original also compares the two copies of each slot, but then writes over what it found.
 */
void SaveCheckSlots(void)
{
    for (int slot = 0; slot < SAVE_SLOTS; slot++) {
        for (int i = 0; i < COPIES; i++) {
            const u8 *copy = copy_of(slot, i);

            bad[slot][i] = copy[0] != SAVED_MARK_FIRST || copy[SAVED_LAST_MARK] != SAVED_MARK_LAST
                || SaveAddUp(copy) != data_u16(&copy[SAVED_SUM]);
        }
    }
}

bool save_slot_good(int slot) { return !bad[slot][0] || !bad[slot][1]; }

bool save_any_good(void)
{
    for (int slot = 0; slot < SAVE_SLOTS; slot++)
        if (save_slot_good(slot))
            return true;
    return false;
}

/*
 * @routine C7:583C SavePickCopy
 * WHAT IT DOES: Finds the good copy of a slot, the first one if both are; NULL if there is none.
 */
static const u8 *SavePickCopy(int slot)
{
    return !bad[slot][0] ? copy_of(slot, 0) : !bad[slot][1] ? copy_of(slot, 1) : NULL;
}

/* ---- what is in a slot ---- */

/*
 * @routine C7:5D00 SaveFindShownSlot
 * WHAT IT DOES: Finds what the lists show of a slot: the second copy whenever the first is bad.
 */
const SavedGame *save_slot(int slot)
{
    static KEEP SavedGame shown[SAVE_SLOTS];

    save_slot_look(copy_of(slot, bad[slot][0] ? 1 : 0), &shown[slot]);
    return &shown[slot];
}

/* ---- saving ---- */

/*
 * @routine C7:56A9 SaveWriteMarks
 * WHAT IT DOES: Makes a slot good: its two marks and its sum, in both copies.
 * HOW: The sum is that of the first copy. When only the second one was good this makes the bad first one pass for good, and the
 * second one bad; a mistake of the original.
 */
static void SaveWriteMarks(int slot)
{
    u16 sum = SaveAddUp(copy_of(slot, 0));

    for (int i = 0; i < COPIES; i++) {
        u8 *copy = copy_of(slot, i);

        copy[0] = SAVED_MARK_FIRST;
        copy[SAVED_LAST_MARK] = SAVED_MARK_LAST;
        *(u16le *)&copy[SAVED_SUM] = sum;
    }
}

/*
 * @routine C7:5682 SaveFindNumber
 * WHAT IT DOES: Finds the number of the newest save, which every good slot has; 0 when there is none.
 */
static u8 SaveFindNumber(void)
{
    for (int slot = 0; slot < SAVE_SLOTS; slot++) {
        const u8 *copy = SavePickCopy(slot);

        if (copy != NULL)
            return copy[SAVED_NEWEST];
    }
    return 0;
}

static void write_in_both(int slot, int place, u8 value)
{
    copy_of(slot, 0)[place] = value;
    copy_of(slot, 1)[place] = value;
}

/*
 * @routine C7:5653 SaveShareNumber
 * WHAT IT DOES: Writes the number of the newest save into every slot that was good before it.
 */
static void SaveShareNumber(u8 number)
{
    for (int slot = 0; slot < SAVE_SLOTS; slot++) {
        if (save_slot_good(slot)) {
            write_in_both(slot, SAVED_NEWEST, number);
            SaveWriteMarks(slot);
        }
    }
}

/*
 * @routine C7:5618 SaveWriteNumber
 * WHAT IT DOES: Gives a save its number, one more than the newest had and 1 again after 99, and tells all slots.
 */
static void SaveWriteNumber(int slot)
{
    enum { NUMBERS_END = 100 };
    u8 number = SaveFindNumber() + 1;

    if (number >= NUMBERS_END)
        number = 1;
    write_in_both(slot, SAVED_NUMBER, number);
    write_in_both(slot, SAVED_NEWEST, number);
    SaveShareNumber(number);
}

/*
 * @routine C7:55D6 SaveWriteSlot
 * @routine C7:57C6 SaveFindChosenSlot
 * WHAT IT DOES: Saves the game in a slot, in both copies.
 */
void SaveWriteSlot(int slot)
{
    save_slot_write(copy_of(slot, 0));
    save_slot_write(copy_of(slot, 1));
    SaveWriteNumber(slot);
    SaveWriteMarks(slot);
    write_file();
}

/* ---- loading, a new game ---- */

/*
 * @routine C7:557A SaveLoadSlot
 * @routine C7:593C SaveLoadSum
 * WHAT IT DOES: Loads the game from a slot and works out what follows from it.
 */
bool SaveLoadSlot(int slot)
{
    enum { AFTER_LOADING = 0xFE };      /* g.place_now, until a map is entered */
    const u8 *copy;

    save_set_last_slot(slot);
    copy = SavePickCopy(slot);
    if (copy == NULL)
        return false;
    save_slot_load(copy);
    StatusPartyClear();
    g.place_now = AFTER_LOADING;
    loaded_sum = data_u16(&copy[SAVED_SUM]);
    return true;
}

/*
 * @routine C7:51C2 SaveClearGame
 * WHAT IT DOES: Sets the heroes' values, the money and the settings to those of a new game.
 */
static void SaveClearGame(void)
{
    enum { FIRST_NAME = 0x80, FIRST_MAP = 0x75, LAST_SQUARE = 15 };

    for (int hero = 0; hero < HEROES; hero++) {
        Actor *who = &g.actors[hero];

        memset(&who->spell, 0, offsetof(Actor, boss) - offsetof(Actor, spell));     /* the fields of the fighting rules */
        who->kind = who->name = (u8)(FIRST_NAME + hero);
        g.member_grid_square[hero] = LAST_SQUARE;
    }
    g.party_money = 0;
    g.saved_map = FIRST_MAP;
    memset(g.pad_layouts, 0, sizeof g.pad_layouts);
    loaded_sum = 0;
}

/*
 * @routine C7:5F4A SaveStartNewGame
 * WHAT IT DOES: Sets the heroes to their start and leaves the screen for the entry of a name, with choice 0, or for the list of
 * the saved games.
 */
void SaveStartNewGame(void)
{
    SaveClearGame();
    if (file[LAST_SLOT] >= SAVE_SLOTS)
        save_set_last_slot(0);
    if (g.menu_choice == 0) {
        memset(g.event_flags, 0, sizeof g.event_flags);
        SaveNewGameBags();
        g.menu_next_screen = MENU_SCREEN_NAME_ENTRY;
    } else {
        g.menu_next_screen = MENU_SCREEN_LOAD_FILE;
    }
    g.menu_choice = 0;
    g.menu_leave = true;
}

int save_last_slot(void) { return file[LAST_SLOT] < SAVE_SLOTS ? file[LAST_SLOT] : 0; }

void save_set_last_slot(int slot)
{
    if (file[LAST_SLOT] == slot)
        return;
    file[LAST_SLOT] = (u8)slot;
    write_file();
}

u16 save_loaded_sum(void) { return loaded_sum; }

u16 save_title_seed(void)
{
    u16 seed = 0;

    for (int slot = 0; slot < SAVE_SLOTS; slot++)
        seed ^= data_u16(&copy_of(slot, 0)[SAVED_SUM]);
    return seed;
}
