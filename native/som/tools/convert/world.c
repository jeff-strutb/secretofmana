/* world.c: the map of the world, and the pictures and colours of the flight over it. All of it lies at the same places in both
   versions. */
#include "convert.h"

#include <string.h>

enum {
    FIELDS = 512,                               /* the world is so many fields each way */
    KINDS = 0xC0,                               /* kinds of field; a byte from here on begins a run */
    GROUND_TILES = 256, PALETTE_BYTES = 15 * 15 * 2, NEAR_COLUMNS = 224, FAR_COLUMNS = 160, COLUMN = 16,
    TILES_BYTES = 0x1000                        /* 128 tiles of 16 colours */
};
#define ROW_STARTS ((Place)0xC68000)
#define ROW_BANKS ((Place)0xC67FC0)
#define GROUND ((Place)0xC60000)
#define GROUND_ROWS ((Place)0xC67D80)
#define PALETTES ((Place)0xC67E00)
#define PALETTES_OTHER ((Place)0xC64840)
#define HORIZON_TILES ((Place)0xC62000)
#define HORIZON_NEAR ((Place)0xC65700)
#define HORIZON_FAR ((Place)0xC64A00)
#define CREATURE ((Place)0xC63000)
#define MARKS ((Place)0xC2AECC)

/* The upper byte of the tile words in each of the far layer's rows: palettes 3, 2 and 1. */
static const uint8_t near_looks[COLUMN];
static const uint8_t far_looks[COLUMN] = { 12, 12, 12, 12, 12, 12, 12, 8, 8, 8, 8, 4, 4, 4, 4, 4 };
/* Which plane each tile of the marks has its picture in: the third is the goal, of colour 2. */
static const uint8_t mark_planes[] = { 0, 0, 1, 0, 0 };

/* A byte below $C0 is a field. One from $C0 on says in its low six bits how often the next one comes, less one. */
static Bytes unpack_row(const Source *rom, Place at)
{
    const Place start = at;
    Bytes fields = { 0 };

    while (fields.count < FIELDS) {
        const unsigned value = u8_at(rom, at++);

        if (value < KINDS) {
            put8(&fields, value);
            continue;
        }
        const unsigned field = u8_at(rom, at++);
        if (field >= KINDS)
            stop("%06llX: a run of the field %02X, which is none", (unsigned long long)at - 1, field);
        for (unsigned left = (value & 0x3F) + 1; left > 0; left--)
            put8(&fields, field);
    }
    if (fields.count != FIELDS)
        stop("%06llX: a row of the world with %zu fields", (unsigned long long)start, fields.count);
    return fields;
}

/* The rows of the world, unpacked. A word for each says where its packed form starts, a bit whether that is in the
   second bank; one row runs on from the first bank into it. */
static void world_fields(const Source *rom, Part *s)
{
    for (int row = 0; row < FIELDS; row++) {
        const Place bank = 0xC6 | (u8_at(rom, ROW_BANKS + (row >> 3)) >> (row & 7) & 1);
        Bytes made = unpack_row(rom, bank << 16 | u16_at(rom, ROW_STARTS + 2 * row));

        set_item(s, row);
        set_add(s, made.data, made.count, NOWHERE);
    }
}

/* 64 dots a tile, two to a byte with the left one in the low half. The high half of all dots of a tile is the same: half
   a byte for each tile, the first in the low half. */
static void flight_ground(const Source *rom, Part *s)
{
    for (int tile = 0; tile < GROUND_TILES; tile++) {
        const unsigned rows = u8_at(rom, GROUND_ROWS + tile / 2), high = (tile & 1 ? rows >> 4 : rows & 0x0F) << 4;
        const uint8_t *pairs = bytes_at(rom, GROUND + 32 * tile, 32);
        uint8_t dots[64];

        for (int i = 0; i < 32; i++) {
            dots[2 * i] = (uint8_t)((pairs[i] & 0x0F) | high);
            dots[2 * i + 1] = (uint8_t)(pairs[i] >> 4 | high);
        }
        set_add(s, dots, sizeof dots, NOWHERE);
    }
}

/* A layer's picture, column by column from the top down: tile numbers, which here become whole tile words. */
static void horizon(const Source *rom, const char *set, Place first, int columns, const uint8_t *looks)
{
    const uint8_t *numbers = bytes_at(rom, first, COLUMN * columns);
    Bytes made = { 0 };

    for (int i = 0; i < COLUMN * columns; i++) {
        put8(&made, numbers[i]);
        put8(&made, looks[i % COLUMN]);
    }
    set_add(out_set(set, NULL), made.data, made.count, NOWHERE);
}

/* Five tiles of a byte a row; they become tiles of 16 colours with one plane in use. */
static void world_marks(const Source *rom, Part *s)
{
    for (int tile = 0; tile < COUNT(mark_planes); tile++) {
        const uint8_t *rows = bytes_at(rom, MARKS + 8 * tile, 8);
        uint8_t made[32] = { 0 };

        for (int row = 0; row < 8; row++)
            made[2 * row + mark_planes[tile]] = rows[row];
        set_add(s, made, sizeof made, NOWHERE);
    }
}

void walk_world(const Source *rom)
{
    world_fields(rom, out_set("WORLD_FIELDS", NULL));
    flight_ground(rom, out_set("FLIGHT_GROUND", NULL));
    Part *palettes = out_set("FLIGHT_PALETTES", NULL);
    set_stretch(palettes, PALETTES, PALETTES + PALETTE_BYTES);
    set_stretch(palettes, PALETTES_OTHER, PALETTES_OTHER + PALETTE_BYTES);
    set_stretch(out_set("FLIGHT_HORIZON_TILES", NULL), HORIZON_TILES, HORIZON_TILES + TILES_BYTES);
    horizon(rom, "FLIGHT_HORIZON_NEAR", HORIZON_NEAR, NEAR_COLUMNS, near_looks);
    horizon(rom, "FLIGHT_HORIZON_FAR", HORIZON_FAR, FAR_COLUMNS, far_looks);
    set_stretch(out_set("FLIGHT_CREATURE", NULL), CREATURE, CREATURE + TILES_BYTES);
    world_marks(rom, out_set("WORLD_MARKS", NULL));
}
