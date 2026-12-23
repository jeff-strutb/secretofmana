/* art.c: see art.h. */
#include "plus/art.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "data/data.h"
#include "engine/flight_load.h"
#include "engine/object_tiles.h"
#include "plus/data_work.h"

enum { NAME = 32 };

/* A pack: its name, its bytes, and then runs. */
typedef struct Pack { char name[NAME]; u32le size; } Pack;
static const char *const names[] = {
#define PLUS_PART(english, in_japanese)
#define PLUS_ALWAYS(name) [PLUS_##name] = #name,
#define PLUS_FIXED(name) [PLUS_##name] = #name,
#define PLUS_ART(name) [PLUS_##name] = #name,
#define PLUS_SWITCH(name, english, in_japanese) [PLUS_##name] = #name,
#include "plus/features.inc"
#undef PLUS_PART
#undef PLUS_ALWAYS
#undef PLUS_FIXED
#undef PLUS_ART
#undef PLUS_SWITCH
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

    if (in_japanese != NULL && run->at + run->bytes <= size && memcmp(in_japanese + run->at, there, run->bytes) == 0)
        memcpy(in_japanese + run->at, bytes, run->bytes);
    memcpy(there, bytes, run->bytes);
}

/* Calls `put` with each run of the packs of this name. */
static void each_run(const char *name, void (*put)(const ArtRun *run))
{
    for (const ArtRun *run = plus_next_run(name, NULL); run != NULL; run = plus_next_run(name, run))
        put(run);
}

static struct { u32 at; u16 colour; } wanted;

static void find_colour(const ArtRun *run)
{
    if (run->part == DATA_TABLE_PART(ring_icon_colors) && wanted.at >= run->at && wanted.at < run->at + run->bytes)
        wanted.colour = data_u16((const u8 *)(run + 1) + wanted.at - run->at);
}

u16 plus_icon_colour(int number)
{
    wanted.at = (u32)number * sizeof(u16le);
    wanted.colour = data.ring_icon_colors[number];
    if (!plus(PLUS_FUNCTIONAL_FASHION))
        each_run(names[PLUS_FUNCTIONAL_FASHION], find_colour);
    return wanted.colour;
}

/* ---- the second looks of weapons ---- */

/* The kinds of weapon that have one, by Actor.shape. */
enum { AXE = 2, WHIP = 4, BOW = 5, BOOMERANG = 6, LOOKS = BOOMERANG - AXE + 1, LOOK_TILES = 64, LOOK_BYTES = LOOK_TILES * PACKED_TILE };
static u32 look_tiles;                      /* the first tile of the first of them; each has 64 */
static u16 whip_list;                       /* the links of the second whips' frames, in SET_HELD_FRAMES */

static u8 *held_tiles(int tile) { return american_copy(DATA_SET_PART(HELD_TILES)) + tile * PACKED_TILE; }
static int tile_of_kind(int shape) { return data.shape_held_table[shape].tile; }

/* What a run changes among the tiles of a kind, it changes in the second look of that kind. */
static void put_look(const ArtRun *run)
{
    for (int shape = AXE; shape <= BOOMERANG; shape++) {
        const int first = tile_of_kind(shape) * PACKED_TILE;

        for (int i = 0; i < (int)run->bytes; i++) {
            const int place = (int)run->at + i - first;

            if (place >= 0 && place < LOOK_BYTES && shape != WHIP && shape != BOW)
                held_tiles((int)look_tiles + (shape - AXE) * LOOK_TILES)[place] = ((const u8 *)(run + 1))[i];
        }
    }
}

/* The run is a table of places, counted from its start, and what is there. */
static void put_whip_frames(const ArtRun *run)
{
    enum { FRAMES = 256 };
    u32 offset;
    u8 *room = plus_take_room(false, SET_HELD_FRAMES, run->bytes, &offset);
    u16le *links = (u16le *)(void *)room;

    memcpy(room, run + 1, run->bytes);
    for (int i = 0; i < FRAMES; i++)
        links[i] = (u16)(links[i] + offset);
    whip_list = (u16)offset;
}

/* Each second look is that of its kind but for what the pack changes. The better bows shoot what imps strike with. */
static void put_looks(void)
{
    enum { FORK = 384, FORK_TILES = 22 };
    u32 offset;

    plus_take_room(false, SET_HELD_TILES, LOOKS * LOOK_BYTES, &offset);
    look_tiles = offset / PACKED_TILE;
    for (int shape = AXE; shape <= BOOMERANG; shape++)
        memcpy(held_tiles((int)look_tiles + (shape - AXE) * LOOK_TILES), held_tiles(tile_of_kind(shape)), LOOK_BYTES);
    memcpy(held_tiles((int)look_tiles + (BOW - AXE + 1) * LOOK_TILES - FORK_TILES), held_tiles(FORK), FORK_TILES * PACKED_TILE);
    each_run("SECOND_LOOKS", put_look);
    each_run("WHIP_FRAMES", put_whip_frames);
}

bool plus_second_look(const Actor *a)
{
    static const u8 weapons[] = { 0x14, 0x15, 0x17, 0x18, 0x1D, 0x20, 0x22, 0x28, 0x29, 0x2A, 0x2C, 0x30, 0x33, 0x3B };

    for (int i = 0; i < COUNT(weapons) && plus(PLUS_POLISHED_WEAPONS) && actor_is_hero(a); i++)
        if (a->weapon_in_hand == weapons[i])
            return true;
    return false;
}

int plus_look_tile(const Actor *a, int tile)
{
    return plus_second_look(a) ? (int)look_tiles + (a->shape - AXE) * LOOK_TILES : tile;
}

const u16le *plus_look_frames(const Actor *a, const u16le *frames)
{
    return plus_second_look(a) && a->shape == WHIP ? (const u16le *)(const void *)data_at(SET_HELD_FRAMES, whip_list) : frames;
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
