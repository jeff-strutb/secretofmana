/* art.c: see art.h. */
#include "plus/art.h"

#include <string.h>

#include "data/data.h"
#include "engine/flight_load.h"
#include "engine/object_tiles.h"
#include "plus/data_work.h"

enum { NAME = 32 };

/* A pack: its name, its bytes, and then runs. */
typedef struct Pack { char name[NAME]; u32le size; } Pack;
static const char *const names[] = {
#define PLUS_ALWAYS(name) [PLUS_##name] = #name,
#define PLUS_FIXED(name) [PLUS_##name] = #name,
#include "plus/features.inc"
#undef PLUS_ALWAYS
#undef PLUS_FIXED
};

static u8 *american_copy(int part) { return data_copy(false, part, &(u32){ 0 }); }

/* ---- packs ---- */

const ArtRun *plus_next_run(const char *name, const ArtRun *before)
{
    u32 packs;
    const u8 *at = data_art(&packs);

    for (u32 i = 0; i < packs; i++) {
        const Pack *pack = (const Pack *)(const void *)at;
        const u8 *run = (const u8 *)(pack + 1);

        at = run + pack->size;
        if (strncmp(pack->name, name, NAME) != 0 || (before != NULL && (const u8 *)before >= at))
            continue;
        if (before != NULL && (const u8 *)before >= run)
            run = (const u8 *)(before + 1) + (before->bytes + 3) / 4 * 4;
        if (run < at)
            return (const ArtRun *)(const void *)run;
    }
    return NULL;
}

/* Puts a run where it belongs. A picture that is the same in both languages is so in the Japanese copy too. */
static void put_run(const ArtRun *run)
{
    const u8 *bytes = (const u8 *)(run + 1);
    u32 size;
    u8 *there = american_copy((int)run->part) + run->at;
    u8 *in_japanese = data_copy(true, (int)run->part, &size);

    if (in_japanese != NULL && run->at + run->bytes <= size + DATA_TABLE_ROOM && memcmp(in_japanese + run->at, there, run->bytes) == 0)
        memcpy(in_japanese + run->at, bytes, run->bytes);
    memcpy(there, bytes, run->bytes);
}

/* Calls `put` with each run of the packs of this name. */
static void each_run(const char *name, void (*put)(const ArtRun *run))
{
    for (const ArtRun *run = plus_next_run(name, NULL); run != NULL; run = plus_next_run(name, run))
        put(run);
}

/* The contents of a pack that belongs to no part. */
static const u8 *own_pack(const char *name) { return (const u8 *)(plus_next_run(name, NULL) + 1); }

const u16le *plus_shades(int set)
{
    enum { SHADES = 3 };

    return (const u16le *)(const void *)own_pack("SHADES") + set * SHADES;
}

const u16le *plus_weapon_colours(const Actor *a)
{
    enum { WEAPONS = 72, COLOURS = 5 };

    if (!plus(PLUS_POLISHED_WEAPONS) || !actor_is_hero(a) || a->weapon_in_hand >= WEAPONS
        || a->colours != data.weapons[a->weapon_in_hand].colours)
        return NULL;
    return (const u16le *)(const void *)own_pack("WEAPON_COLOURS") + a->weapon_in_hand * COLOURS;
}

u8 plus_kind_of_field(u8 kind)
{
    enum { FIRST = 0xC0, KINDS = 48 };

    return kind >= FIRST && kind < FIRST + KINDS ? own_pack("WORLD_KINDS")[kind - FIRST] : kind;
}

/* ---- the second looks of weapons ---- */

/* The kinds of weapon that have one, by Actor.shape. */
enum { AXE = 2, WHIP = 4, BOW = 5, BOOMERANG = 6, LOOKS = BOW - AXE + 1, LOOK_TILES = 64 };
static u32 look_tiles;                      /* the first tile of the first of them; each has 64 */

static void put_looks(void)
{
    enum { BYTES = LOOKS * LOOK_TILES * PACKED_TILE };
    u32 offset;

    memcpy(plus_take_room(false, SET_HELD_TILES, BYTES, &offset), own_pack("SECOND_LOOKS"), BYTES);
    look_tiles = offset / PACKED_TILE;
}

bool plus_second_look(const Actor *a)
{
    static const u8 weapons[] = { 0x14, 0x15, 0x17, 0x18, 0x1D, 0x20, 0x22, 0x28, 0x29, 0x2A, 0x2C, 0x30, 0x33 };

    for (int i = 0; i < COUNT(weapons) && plus(PLUS_POLISHED_WEAPONS) && actor_is_hero(a); i++)
        if (a->weapon_in_hand == weapons[i])
            return true;
    return false;
}

int plus_look_tile(const Actor *a, int tile)
{
    return plus_second_look(a) ? (int)look_tiles + (a->shape - AXE) * LOOK_TILES : tile;
}

bool plus_threw_it(const Actor *a)
{
    return plus(PLUS_POLISHED_WEAPONS) && actor_is_hero(a) && a->effect == EFFECT_NONE && a->missiles_fly && a->shape == BOOMERANG
        && a->missiles[0].wait == 0;
}

/* ---- the ground of a flight ---- */

static u16 moving_ground;                   /* where a copy of the tiles that move begins, in SET_FLIGHT_GROUND */

static void keep_moving_ground(void)
{
    enum { TILE = 64, TILES = 64 };
    u32 offset;
    u8 *room = plus_take_room(false, SET_FLIGHT_GROUND, TILES * TILE, &offset);

    memcpy(room, american_copy(DATA_SET_PART(FLIGHT_GROUND)) + GROUND_TILES_MOVING * TILE, TILES * TILE);
    moving_ground = (u16)offset;
}

const u8 *plus_art_moving_ground(void) { return data_at(SET_FLIGHT_GROUND, moving_ground); }

/* ---- all of it ---- */

void plus_put_art(void)
{
    if (plus(PLUS_ENHANCED_WORLD_MAP))
        keep_moving_ground();
    for (int feature = 0; feature < COUNT(names); feature++)
        if (plus((PlusFeature)feature))
            each_run(names[feature], put_run);
    if (plus(PLUS_POLISHED_WEAPONS))
        put_looks();
}
