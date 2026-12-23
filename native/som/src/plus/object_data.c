/* object_data.c: "New Game +": people and monsters on the maps, in the copies of the data. */
#include "plus/data_work.h"

#include <string.h>

#include "engine/object_appear.h"
#include "engine/objects.h"

enum { NEW = -1 };
typedef struct ObjectRow {
    PlusFeature feature;
    u16 map;
    s16 place;
    MapObject object;
} ObjectRow;
static const ObjectRow object_rows[] = {
#define OBJECT(name, map, place, ...) { PLUS_##name, map, place, { __VA_ARGS__ } },
#include "plus/objects.inc"
#undef OBJECT
};

static MapObjects *maps(void)
{
    u32 size;

    return (MapObjects *)(void *)data_copy(false, DATA_SET_PART(MAP_OBJECTS), &size);
}

/* The objects of a map, moved behind all others, where one more has room; that one is returned. */
static MapObject *add_object(int map)
{
    MapObjects *list = &maps()[map];
    MapObject *all = (MapObject *)(void *)(maps() + MAPS);
    u32 offset;
    u8 *room = plus_take_room(false, SET_MAP_OBJECTS, (u32)((list->count + 1) * (int)sizeof(MapObject)), &offset);
    MapObject *now = memcpy(room, &all[list->first], list->count * sizeof(MapObject));

    list->first = (u16)(now - all);
    list->count++;
    return &now[list->count - 1];
}

/* Another frozen enemy: one that moves, throws fire and calls more of its kind. The frames are those of a small one that walks. */
static void make_snowman(void)
{
    enum { SNOWMAN = 0x54, OWN = 2, STANDS_IN = 0x43FF, BLOW = 0x4A, WAYS = 3 };
    static const u8 script[] = {
        0x26, 0x0A, 0xE0, 0x02, 0x09, 0x00,                                             /* ten more can come; it turns up */
        0x5F, 0x80, 0x8D, 0x17, 0x01, 0x8A, 0xF5, 0x02, 0x87, 0xED, SNOWMAN, 0x1F, 0x01, 0x82, 0x01, 0xEC,      /* one, if there are few */
        0x2C, 0x03, 0x09, 0x9B, 0x2C, 0x07, 0x05, 0x88, 0x5F, 0x80, 0x85, 0xE3, 0x2B, 0x00, 0x01, 0x8B,         /* a leap, */
        0x15, 0x03, 0x85, 0xE3, 0x0C, 0x00, 0x01, 0x83, 0xE3, 0x19, 0x00, 0x01, 0x82, 0x01, 0xDF,               /* or a walk */
        0x2C, 0xFF, 0x05, 0x8F, 0x5F, 0x80, 0x8C, 0xFF, 0xE1, 0x6A, 0xC1, 0xE9, 0x00, 0x0C, 0xC0, 0x01, 0x82, 0x01, 0xEB,   /* a fire */
        0x01, 0xFC, 0x00
    };
    static const u8 throws[] = { 0xFD, 0xFF };
    static const u16 frames[] = {       /* places of links in the set */
        0x5FA, 0x5FC, 0x5FE, 0x600, 0x606, 0x5FA, 0x5FC, 0x5FE, 0x600, 0x606, 0x66C, 0x030, 0x032
    };
    ObjectKind *kind = &PLUS_TABLE(ObjectKind, false, object_kinds)[SNOWMAN];
    u32 size, at;
    const u8 *set = data_copy(false, DATA_SET_PART(ENEMY_FRAMES), &size);
    const u16le *own = (const u16le *)(const void *)(set + kind->enemy_list);
    u16le *links = (u16le *)(void *)plus_take_room(false, SET_ENEMY_FRAMES, (OWN + COUNT(frames) + 1) * sizeof(u16le), &at);

    memcpy(links, own, OWN * sizeof(u16le));
    for (int i = 0; i < COUNT(frames); i++)
        links[OWN + i] = *(const u16le *)(const void *)(set + frames[i]);
    links[OWN + COUNT(frames)] = STANDS_IN;
    kind->enemy_list = (u16)at;

    memcpy(plus_take_room(false, SET_ACTOR_SCRIPTS, sizeof script, &at), script, sizeof script);
    kind->script = (u16)at;

    memcpy(plus_take_room(false, SET_OBJECT_ANIMATIONS, sizeof throws, &at), throws, sizeof throws);
    u16 steps = (u16)at;
    links = (u16le *)(void *)plus_take_room(false, SET_OBJECT_ANIMATIONS, WAYS * sizeof(u16le), &at);
    for (int i = 0; i < WAYS; i++)
        links[i] = steps;
    kind->action_list = (u16)at;
    kind->blow_sound = BLOW;
}

/* The small one of the people stands on the ground when he is seen from the side. */
static void make_small_snowman(void)
{
    enum { SMALL_SNOWMAN = 0xEF, SIDE = 2 };
    static const u8 stands[] = { 0xA7, 0x3C, 0x00, 0xFF };
    u32 size, at;

    memcpy(plus_take_room(false, SET_OBJECT_ANIMATIONS, sizeof stands, &at), stands, sizeof stands);
    u8 *set = data_copy(false, DATA_SET_PART(OBJECT_ANIMATIONS), &size);
    ((u16le *)(void *)(set + PLUS_TABLE(ObjectKind, false, object_kinds)[SMALL_SNOWMAN].animation_list))[SIDE] = (u16)at;
}

void plus_put_objects(void)
{
    for (int i = 0; i < COUNT(object_rows); i++) {
        const ObjectRow *row = &object_rows[i];

        if (plus(row->feature)) {
            MapObject *all = (MapObject *)(void *)(maps() + MAPS);
            MapObject *to = row->place == NEW ? add_object(row->map) : &all[maps()[row->map].first + row->place];

            *to = row->object;
        }
    }
    if (plus(PLUS_FARMABLE_SWORD_ORB))
        make_snowman();
    if (plus(PLUS_FROSTY_THE_FRIENDLY_ALCHEMIST))
        make_small_snowman();
}
