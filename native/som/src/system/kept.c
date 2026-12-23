/*
 * kept.c: the marked variables (kept.h) as a whole: for the engine, and for a file.
 *
 * Where they begin and end the linker says, under a name of its own on each kind of system.
 */
#include "system/types.h"

#include <string.h>

#include "data/data.h"
#include "nshvc/nshvc.h"

#if defined(__APPLE__)
#define BEGIN_OF(name) __asm__("section$start$__DATA$" name)
#define END_OF(name) __asm__("section$end$__DATA$" name)
#else
#define HIDDEN __attribute__((visibility("hidden")))
#define BEGIN_OF(name) __asm__("__start_" name) HIDDEN
#define END_OF(name) __asm__("__stop_" name) HIDDEN
#endif
extern u8 kept_begin[] BEGIN_OF("som_kept"), kept_end[] END_OF("som_kept");
extern u8 here_begin[] BEGIN_OF("som_here"), here_end[] END_OF("som_here");
extern const KeptLinks links_begin[] BEGIN_OF("som_link"), links_end[] END_OF("som_link");

static size_t kept_bytes(void) { return (size_t)(kept_end - kept_begin); }

void *kept_memory(size_t *bytes)
{
    *bytes = kept_bytes();
    return kept_begin;
}

bool kept_holds(const void *at) { return (const u8 *)at >= kept_begin && (const u8 *)at < kept_end; }

void kept_open(void)
{
    nshvc_ahead_keep(kept_begin, kept_bytes(), "the game's state");
    nshvc_ahead_keep(here_begin, (size_t)(here_end - here_begin), "the run's own state");
}

/* ---- the pointers ---- */

/* In a file a pointer is one of these with a place in its lower bits, or 0. The program lies as a whole wherever the system puts it, so its
   places count from the kept variables, before them or behind. */
enum { KIND_AT = 62 };
static const u64 IN_DATA = 1ull << KIND_AT, IN_PROGRAM = 2ull << KIND_AT, PLACE = (1ull << KIND_AT) - 1;
enum { PROGRAM_MOST = 1 << 28 };            /* bytes to either side: more than any build has */

bool link_pack(LinkWord *word)
{
    const u8 *at = (const u8 *)(uintptr_t)*word;
    s64 from_kept = (s64)((uintptr_t)at - (uintptr_t)kept_begin);
    u32 in_data;

    if (at == NULL)
        return true;
    if (data_holds(at, &in_data))
        *word = IN_DATA | in_data;
    else if (from_kept > -PROGRAM_MOST && from_kept < PROGRAM_MOST)
        *word = IN_PROGRAM | (u64)(from_kept + PROGRAM_MOST);
    else
        return false;
    return true;
}

bool link_unpack(LinkWord *word)
{
    u64 place = *word & PLACE;

    if (*word == 0)
        return true;
    if ((*word & ~PLACE) == IN_DATA && place < data_size())
        *word = (uintptr_t)data_from_start((u32)place);
    else if ((*word & ~PLACE) == IN_PROGRAM && place < 2 * (u64)PROGRAM_MOST)
        *word = (uintptr_t)kept_begin + (uintptr_t)place - PROGRAM_MOST;
    else
        return false;
    return true;
}

static bool is_view_link(u64 word)
{
    const u8 *at = (const u8 *)(uintptr_t)word;
    u32 in_data;

    return data_holds(at, &in_data) || kept_holds(at);
}

static size_t view_words(void)
{
    size_t words = 0;

    for (const KeptLinks *l = links_begin; l < links_end; l++)
        words += l->views ? l->times * (l->each / sizeof(LinkWord)) : 0;
    return words;
}

/* Every pointer of a copy of the kept variables. Behind the copy each word of a KEPT_VIEWS has a byte that says whether it was one. The
   places between the entries, where a build has any, are 0. */
static bool turn_links(u8 *copy, bool pack, LinkTurn turn)
{
    u8 *is_link = copy + kept_bytes();

    for (const KeptLinks *l = links_begin; l < links_end; l++) {
        if (l->first == NULL)
            continue;
        for (u32 i = 0; i < l->times; i++) {
            LinkWord *words = (LinkWord *)(void *)(copy + ((u8 *)l->first - kept_begin) + (size_t)i * l->apart);

            for (u32 w = 0; w < l->each / sizeof(LinkWord); w++) {
                if (l->views && pack)
                    *is_link = is_view_link(words[w]);
                if (l->views && !*is_link++)
                    continue;
                if (!turn(&words[w]))
                    return false;
            }
        }
    }
    return true;
}

size_t kept_size(void) { return kept_bytes() + view_words(); }

bool kept_save(u8 *to, LinkTurn pack)
{
    memcpy(to, kept_begin, kept_bytes());
    return turn_links(to, true, pack);
}

bool kept_load(u8 *from, LinkTurn unpack)
{
    if (!turn_links(from, false, unpack))
        return false;
    memcpy(kept_begin, from, kept_bytes());
    return true;
}
