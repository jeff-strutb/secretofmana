/*
 * quick_save.c: the file of the quick save.
 *
 * A head, whose form is the same in every build, then the game's state as kept_save(, link_pack) gives it and the sound's.
 */
#include "save/quick_save.h"

#include <stdlib.h>
#include <string.h>

#include "net/session.h"
#include "nshvc/nshvc.h"

#include "audio/sound.h"
#include "data/data.h"
#include "menu/hero_names.h"
#include "save/save_slot.h"
#include "system/flow.h"
#include "system/language.h"
#include "system/print.h"
#include "video/video.h"

static const char FILE_NAME[] = "quick.sav";
static const char MARK[] = "SOMQUICK";

enum { FORM = 1 };                      /* another one whenever the head changes */
typedef struct Head {
    char mark[8];
    u32 form, version;                  /* the version: the language its texts are in, 1 for Japanese */
    SavedGame shown;
    u32 program, data;                  /* their prints */
    u32 state_bytes, sound_bytes;       /* no bytes of sound: there was no state of it */
    u32 print;                          /* of all that follows */
} Head;
_Static_assert(sizeof(SavedGame) == 68 && sizeof(Head) == 104, "the head has the same form in every build");

static Head head;                       /* of the file that is there */
static QuickSave there;
static u32 program, game_data;          /* the prints of this run */

static QuickSave judge(const Head *h, int bytes)
{
    if (bytes < (int)sizeof *h || memcmp(h->mark, MARK, sizeof h->mark) != 0 || h->form != FORM || h->version > 1)
        return QUICK_SAVE_NONE;
    if (h->program != program || h->data != game_data || h->state_bytes != kept_size())
        return QUICK_SAVE_FOREIGN;
    return QUICK_SAVE_GOOD;
}

static void look(void)
{
    there = judge(&head, nshvc_save_read(FILE_NAME, &head, sizeof head));
}

void quick_save_open(void)
{
    program = program_print();
    game_data = data_print();
    look();
}

QuickSave quick_save_there(void) { return there; }

const SavedGame *quick_save_shown(void)
{
    static SavedGame shown;

    shown = head.shown;
    if (head.version != japanese)
        for (int hero = 0; hero < HEROES; hero++)
            HeroNameTurn(head.shown.members[hero].name, shown.members[hero].name, japanese);
    return &shown;
}

static SavedGame game_now(void)
{
    enum { NUMBER_MOST = 99 };
    SavedGame now = save_shown_now();

    now.number = there != QUICK_SAVE_NONE && head.shown.number < NUMBER_MOST ? head.shown.number + 1 : 1;
    return now;
}

bool quick_save_write(void)
{
    size_t state = kept_size(), sound = sound_state_size();
    u8 *file = calloc(1, sizeof(Head) + state + sound);
    bool written = false;

    if (file == NULL)
        return false;
    if (kept_save(file + sizeof(Head), link_pack)) {
        Head new = { .form = FORM, .version = language_of_game(), .shown = game_now(),
            .program = program, .data = game_data, .state_bytes = (u32)state };

        memcpy(new.mark, MARK, sizeof new.mark);
        if (sound_state_save(file + sizeof(Head) + state))
            new.sound_bytes = (u32)sound;
        new.print = print_of(file + sizeof(Head), state + new.sound_bytes);
        memcpy(file, &new, sizeof new);
        nshvc_save_write(FILE_NAME, file, (u32)(sizeof new + state + new.sound_bytes));
        look();                         /* waits for the file: only what stands in it is saved */
        written = there == QUICK_SAVE_GOOD && memcmp(&head, &new, sizeof head) == 0;
    }
    free(file);
    return written;
}

/* Puts the game in place of the one that runs, if all of it is good. */
static bool take(u8 *file, size_t bytes)
{
    Head h;
    u8 *state = file + sizeof h;
    void *sound;

    memcpy(&h, file, sizeof h);
    if (judge(&h, (int)bytes) != QUICK_SAVE_GOOD || (h.sound_bytes != 0 && h.sound_bytes != sound_state_size()))
        return false;
    if (bytes != sizeof h + h.state_bytes + h.sound_bytes || print_of(state, h.state_bytes + h.sound_bytes) != h.print)
        return false;
    sound = h.sound_bytes != 0 ? state + h.state_bytes : NULL;
    if ((sound != NULL && !sound_state_good(sound)) || !kept_load(state, link_unpack))
        return false;
    flow_loaded();
    language_loaded(h.version == 1);
    SaveCheckSlots();                   /* the four slots are those of now */
    video_show_all();
    sound_go_on_from(sound);
    session_game_is_other();
    return true;
}

bool quick_save_load(void)
{
    size_t most = sizeof(Head) + kept_size() + sound_state_size() + 1;
    u8 *file = malloc(most);
    int bytes = file != NULL ? nshvc_save_read(FILE_NAME, file, (u32)most) : -1;
    bool taken = bytes >= (int)sizeof(Head) && take(file, (size_t)bytes);

    free(file);
    return taken;
}
