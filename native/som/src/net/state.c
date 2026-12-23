/* state.c: see state.h. */
#include "net/state.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "data/data.h"
#include "net/names.h"
#include "net/squeeze.h"
#include "save/save.h"
#include "system/flow.h"
#include "system/print.h"
#include "system/state.h"

/* ---- the parts ---- */

enum { PARTS = 3 };
typedef struct Part { void *at; size_t bytes; } Part;

static Part part_of(int i)
{
    size_t bytes;
    void *at;

    if (i == 1)
        return (Part){ &flow_rounds, sizeof flow_rounds };
    at = i == 0 ? kept_memory(&bytes) : save_memory(&bytes);
    return (Part){ at, bytes };
}

size_t state_bytes(void)
{
    size_t bytes = 0;

    for (int i = 0; i < PARTS; i++)
        bytes += part_of(i).bytes;
    return bytes;
}

void state_take(u8 *to)
{
    for (int i = 0; i < PARTS; i++) {
        const Part part = part_of(i);

        memcpy(to, part.at, part.bytes);
        to += part.bytes;
    }
}

void state_put(const u8 *from)
{
    for (int i = 0; i < PARTS; i++) {
        const Part part = part_of(i);

        memcpy(part.at, from, part.bytes);
        from += part.bytes;
    }
}

/* ---- for another machine ---- */

/* A pointer into the program: this in the two highest bits, which no place in the game's data has (kept.c), then the name's number and the bytes behind it. */
enum { BEHIND_BITS = 22 };
static const u64 BY_NAME = 3ull << 62, NUMBER = (1ull << 40) - 1, BEHIND = (1ull << BEHIND_BITS) - 1;

static bool pack_link(LinkWord *word)
{
    const void *at = (const void *)(uintptr_t)*word;
    const Name *name;
    u32 in_data, behind;

    if (!names_there() || *word == 0 || data_holds(at, &in_data))
        return link_pack(word);
    name = name_at(at, &behind);
    if (name == NULL || behind > BEHIND)
        return false;
    *word = BY_NAME | name->number << BEHIND_BITS | behind;
    return true;
}

static bool unpack_link(LinkWord *word)
{
    const Name *name;
    u32 behind = (u32)(*word & BEHIND);

    if ((*word & BY_NAME) != BY_NAME)
        return (!names_there() || *word == 0 || *word >> 62 == 1) && link_unpack(word);
    name = name_of(*word >> BEHIND_BITS & NUMBER);
    if (name == NULL || behind > name->bytes)
        return false;
    *word = (uintptr_t)name_place(name) + behind;
    return true;
}

/* The bytes that are squeezed: the variables one after the other in the order of their numbers, each with its number and size before it, or without
   names all of them as they lie; then what kept.h needs for its KEPT_VIEWS, and the other parts. */
static const u8 *take_out(const u8 *from, void *to, size_t bytes)
{
    memcpy(to, from, bytes);
    return from + bytes;
}

static u8 *put_in(u8 *to, const void *from, size_t bytes)
{
    memcpy(to, from, bytes);
    return to + bytes;
}

static size_t in_copy(const Name *name)
{
    size_t bytes;

    return (size_t)((u8 *)name_place(name) - (u8 *)kept_memory(&bytes));
}

size_t state_row_bytes(void)
{
    size_t kept, whole = kept_size() + state_bytes();

    (void)kept_memory(&kept);
    whole -= kept;                      /* counted twice */
    for (int i = 0; names_there() && i < names_kept(); i++)
        whole += sizeof(u64) + sizeof(u32) + name_kept(i)->bytes;
    return names_there() ? whole - kept : whole;
}

u8 *state_pack(size_t *bytes)
{
    const size_t whole = state_row_bytes();
    size_t kept;
    u8 *copy = malloc(kept_size()), *row = malloc(whole), *squeezed = malloc(squeeze_most(whole)), *to = row;

    if (copy == NULL || row == NULL || squeezed == NULL)
        exit(EXIT_FAILURE);
    (void)kept_memory(&kept);
    *bytes = 0;
    if (kept_save(copy, pack_link)) {
        if (!names_there())
            to = put_in(to, copy, kept);
        for (int i = 0; names_there() && i < names_kept(); i++) {
            const Name *name = name_kept(i);

            to = put_in(to, &name->number, sizeof name->number);
            to = put_in(to, &name->bytes, sizeof name->bytes);
            to = put_in(to, copy + in_copy(name), name->bytes);
        }
        to = put_in(to, copy + kept, kept_size() - kept);
        for (int i = 1; i < PARTS; i++)
            to = put_in(to, part_of(i).at, part_of(i).bytes);
        *bytes = squeeze(row, (size_t)(to - row), squeezed);
    }
    free(copy);
    free(row);
    if (*bytes != 0)
        return squeezed;
    free(squeezed);
    return NULL;
}

/* The kept variables from the row into a copy of them; NULL: they are not this game's. */
static const u8 *take_kept(const u8 *from, u8 *copy, size_t kept)
{
    if (!names_there())
        return take_out(from, copy, kept);
    for (int i = 0; i < names_kept(); i++) {
        const Name *name = name_kept(i);
        u64 number;
        u32 bytes;

        from = take_out(from, &number, sizeof number);
        from = take_out(from, &bytes, sizeof bytes);
        if (number != name->number || bytes != name->bytes) {
            fprintf(stderr, "net: variable %d of the state is another one there\n", i);
            return NULL;
        }
        from = take_out(from, copy + in_copy(name), bytes);
    }
    return from;
}

bool state_unpack(const u8 *from, size_t bytes)
{
    const size_t whole = state_row_bytes();
    size_t kept;
    u8 *copy = calloc(1, kept_size()), *row = malloc(whole);
    const u8 *at;
    bool good = false;

    if (copy == NULL || row == NULL)
        exit(EXIT_FAILURE);
    (void)kept_memory(&kept);
    if (unsqueeze(from, bytes, row, whole) && (at = take_kept(row, copy, kept)) != NULL) {
        at = take_out(at, copy + kept, kept_size() - kept);
        good = kept_load(copy, unpack_link);
        for (int i = 1; good && i < PARTS; i++)
            at = take_out(at, part_of(i).at, part_of(i).bytes);
        if (!good)
            fprintf(stderr, "net: a pointer of the state has no place here\n");
    }
    free(copy);
    free(row);
    return good;
}

/* ---- to compare ---- */

u32 state_print(void)
{
    struct {
        s32 x, y, state, hit_points, facing, deed, animation, player;
    } seen[ACTORS + 1];

    memset(seen, 0, sizeof seen);
    for (int i = 0; i < ACTORS; i++) {
        const Actor *a = &g.actors[i];

        seen[i].x = a->x;
        seen[i].y = a->y;
        seen[i].state = a->state;
        seen[i].hit_points = a->hit_points;
        seen[i].facing = a->facing;
        seen[i].deed = (s32)a->deed;
        seen[i].animation = a->animation;
        seen[i].player = a->player;
    }
    seen[ACTORS].x = g.map_number;
    seen[ACTORS].y = (s32)g.event_state;
    seen[ACTORS].state = g.map_scroll_x;
    seen[ACTORS].hit_points = g.map_scroll_y;
    seen[ACTORS].facing = g.frame_counter;
    seen[ACTORS].deed = (s32)g.party_money;
    return print_of(seen, sizeof seen);
}
