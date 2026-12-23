/*
 * save.h: the saved games: four slots in one file, "som.sav", through nshvc_save_write and nshvc_save_read.
 *
 * The file has the form of the original's battery memory, 8192 bytes, so saves can be carried over in both directions:
 * each slot twice, each copy with two marks and a sum. The code writes and reads it field by field; nobody but src/save knows
 * where anything lies in it. It is read once, when the game starts, and written after every save. No file, or a short
 * one: what is missing is 0, so no slot is good. The original saved a part of each hero's record and the pack as they lay in
 * memory; here each field is turned into its bytes and back.
 */
#ifndef SOM_SAVE_H
#define SOM_SAVE_H

#include "system/state.h"

enum { SAVE_SLOTS = 4 };

void save_open(void);                           /* reads the file; system/main.c, before the first part */

/* For a network game (net/session.c): the file as it stands in memory, with what is known of its slots; that nothing is written meanwhile, only
   what stands in a copy of that memory, where it is new. */
void *save_memory(size_t *bytes);
void save_wait_to_write(bool wait);
void save_write_new(const void *memory);

/* ---- which slots are good ---- */
void SaveCheckSlots(void);                      /* looks at the marks and sums of all copies; the next three go by what it found */
bool save_slot_good(int slot);                  /* as SaveCheckSlots found it */
bool save_any_good(void);

/* ---- what is in a slot ---- */
typedef struct SavedMember {
    bool in_party;
    u8 name[12];                                /* in the letters of the text; a 0 ends a short one */
    u8 level;                                   /* one less than shown */
    u16 hp, hp_most;
    u8 mp, mp_most;
} SavedMember;
typedef struct SavedGame {
    SavedMember members[HEROES];
    u32 money;
    u8 place;                                   /* number of the place's name: event flags $FD and $FE */
    u8 number;                                  /* the save's own, 1 to 99, which goes on with every save in any slot */
    u8 mana;                                    /* how many of the eight Mana Seeds have the value 1 */
    bool plus;                                  /* a "New Game +" */
} SavedGame;
/* Read from the good copy. Never NULL: of a slot that is not good it is what lies there, as the original would show it. */
const SavedGame *save_slot(int slot);
const u8 *save_armour(int slot, int hero);      /* what he wears there: helmet, body, arms */
static inline bool save_hero_there(int slot, int hero) { return save_slot(slot)->members[hero].in_party; }

/* ---- saving, loading, a new game ---- */
void SaveWriteSlot(int slot);                   /* the game as it is, with a new number, in both copies */
bool SaveLoadSlot(int slot);                    /* into g, and the slot is the last one used; false, and nothing loaded, when it is not good */
/* All that a save holds, as before any game; then by g.menu_choice a new game, 0, or the list of the saved ones. Sets
   g.menu_next_screen and the mark that the screen is left. */
void SaveStartNewGame(void);

/* The slot last used, 0 to 3, where the list opens. The file keeps it in its last byte, and a wrong one there reads as 0. */
int save_last_slot(void);
void save_set_last_slot(int slot);

/* The sum of the slot the game was loaded from, 0 for a new game: it starts the actors' random numbers (MenuTitleChoice). */
u16 save_loaded_sum(void);
/* What starts the title's random numbers: the sums that stand in the first copies of the four slots, whether they are
   right or not, each XOR the next. These are the original's words at bytes 1, 1025, 2049 and 3073. Without a save it is 0,
   which is also what the original gets from a memory full of any one byte. */
u16 save_title_seed(void);

u8 StatusCountMana(void);                       /* Mana power now: how many seeds have the value 1 */

#endif
