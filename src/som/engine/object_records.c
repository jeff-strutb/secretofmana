/* The records of the objects behind the heroes, emptied and given their room for pictures. */
#include "som.h"

enum { RECORD = 0x200 };

/*
 * @routine C0:E1A2 ObjectSetPalettePlacesFar
 * WHAT IT DOES: Door for other banks to the routine that gives the three objects
 * of a map with few objects their places in the palettes.
 * HOW: A call and a far return.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void ObjectSetPalettePlacesFar(void)
{
    ObjectSetPalettePlaces();
}

/*
 * @routine C0:E1A8 ObjectRecordsClear
 * WHAT IT DOES: Empties all object records but the heroes' and the table of the
 * map's objects, and gives each record its own room for pictures.
 * HOW: The records from $E600 to $F7FF are cleared from the end, every word
 * twice, for no reason that shows; then $C800 to $CB3F. Each record then gets
 * where its lists of tiles to send lie ($6E, $6C) and its first tiles in the
 * sprites' pictures ($8A, $86), the latter turned over with the bits in $98.
 * There are three records with much room when bit 7 of $ED is set, else nine with
 * little.
 * WAITS: no.
 * Entry: nothing. Exit: the address of the map's object list in $0D.
 */
void ObjectRecordsClear(void)
{
    enum { RECORDS_BYTES = 0x1200, PLACES_BYTES = 0x100, KEPT_BYTES = 0x40, LARGE = 3, SMALL = 9 };
    static const struct { u16 body, held; } large_tiles[LARGE] = {
        { 0x0A40, 0x08C8 }, { 0x0C68, 0x08EC }, { 0x0EA0, 0x0920 }
    };

    wr16(scratch_n, rd16(map_object_list));
    for (u16 i = RECORDS_BYTES; i != 0; i -= 2) {
        wr16(first_enemy_state + i - 2, 0);
        wr16(first_enemy_state + i - 2, 0);
    }
    for (u16 i = PLACES_BYTES; i != 0; i -= 2) {
        wr16(place_table + i - 2, 0);
        wr16(place_table + 256 + i - 2, 0);
        wr16(place_table + 512 + i - 2, 0);
    }
    for (u16 i = KEPT_BYTES; i != 0; i -= 2) {
        wr16(empty_tiles + i - 2, 0);
    }

    if (rd8(map_has_fights) & 0x80) {
        for (u16 i = 0; i < LARGE; i++) {
            wr16(first_enemy_body_tiles + i * RECORD, (u16)(0x0E60 + i * 0x60));
        }
        for (u16 i = 0; i < LARGE; i++) {
            wr16(first_enemy_held_tiles + i * RECORD, (u16)(0x0D60 + i * 0x50));
        }
        for (u16 i = 0; i < LARGE; i++) {
            wr16(first_enemy_body_tile + i * RECORD, large_tiles[i].body ^ rd16(object_tiles_flip));
            wr16(first_enemy_held_tile + i * RECORD, large_tiles[i].held ^ rd16(object_tiles_flip));
        }
        ObjectSetPalettePlaces();
        return;
    }

    for (u16 i = 0; i < SMALL; i++) {
        wr16(first_enemy_body_tiles + i * RECORD, (u16)(0x0E60 + i * 0x20));
    }
    /* two bodies of 8 tiles side by side, then the next row but one */
    u16 tile = 0x0840 ^ rd16(object_tiles_flip);
    wr16(first_enemy_body_tile, tile);
    bool carry = false;
    for (u16 i = 1; i < SMALL; i++) {
        tile = add16(tile, i & 1 ? 0x08 : 0x18, &carry);
        wr16(first_enemy_body_tile + i * RECORD, tile);
    }
}

/*
 * @routine C0:E2A8 ObjectSetPalettePlaces
 * WHAT IT DOES: Gives the first three objects behind the heroes the places of
 * their colours in the sprites' palettes.
 * HOW: $F8 of the record gets colour 1 of palettes 5, 6 and 7, $FA room for five
 * colours each in palette 4. With a value in $98 the other half of the palettes
 * is used.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void ObjectSetPalettePlaces(void)
{
    enum { OBJECTS = 3, OTHER_HALF = 0x80 };

    u16 place = 0x00A2;
    if (rd16(object_tiles_flip) != 0) {
        place ^= OTHER_HALF;
    }
    for (u16 i = 0; i < OBJECTS; i++) {
        wr16(first_enemy_colours_at + i * RECORD, place);
        place += 0x20;
    }
    place = 0x0082;
    if (rd16(object_tiles_flip) != 0) {
        place ^= OTHER_HALF;
    }
    for (u16 i = 0; i < OBJECTS; i++) {
        wr16(first_enemy_few_colours_at + i * RECORD, place);
        place += 0x0A;
    }
}
