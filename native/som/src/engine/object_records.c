/* object_records.c: the records of the objects behind the heroes: emptied, given their room for pictures and colours, a spare one, a
 * second object like the first. */
#include "engine/object_appear.h"

#include <string.h>

#include "engine/objects.h"
#include "engine/views.h"

enum { OTHER_HALF_TILES = 0x0800, OTHER_HALF_COLOURS = 0x40 };      /* turned over while g.object_palettes_swapped */

/* Its missiles, the kind of them, and its lists of sprites and tiles lie apart from the record and stay. */
static void empty(Actor *a)
{
    Actor before = *a;

    *a = (Actor){ .shot_shape = before.shot_shape };
    memcpy(a->missiles, before.missiles, sizeof a->missiles);
    memcpy(a->body_tiles, before.body_tiles, sizeof a->body_tiles);
    memcpy(a->held_tiles, before.held_tiles, sizeof a->held_tiles);
    a->boss.pieces = before.boss.pieces;
    a->few_colours_at = g.sprite_palettes;      /* on a map without fights the few colours of all objects go there */
}

/*
 * @routine C0:E2A8 ObjectSetPalettePlaces
 * @routine C0:E1A2 ObjectSetPalettePlacesFar
 * WHAT IT DOES: Gives the three enemies the places of their colours: a palette each, the last three, and five colours each in the one
 * before; on a map with swapped palettes in the other half.
 */
void ObjectSetPalettePlaces(void)
{
    enum { OWN = 0x51, FEW = 0x41, PALETTE = 16, FEW_COLOURS = 5 };
    int half = g.object_palettes_swapped ? OTHER_HALF_COLOURS : 0;

    for (int i = 0; i < ENEMIES; i++) {
        g.actors[HEROES + i].colours_at = (u8)((OWN ^ half) + i * PALETTE);
        g.actors[HEROES + i].few_colours_at = &g.sprite_palettes[(FEW ^ half) + i * FEW_COLOURS];
    }
}

/*
 * @routine C0:E1A8 ObjectRecordsClear
 * WHAT IT DOES: Empties all object records but the heroes' and the table of the map's objects, and gives each record its own room for
 * pictures: three large ones on a map with fights, else nine small ones.
 */
void ObjectRecordsClear(void)
{
    static const struct { u16 body, held; } large_tiles[ENEMIES] = {
        { 0x0A40, 0x08C8 }, { 0x0C68, 0x08EC }, { 0x0EA0, 0x0920 }
    };
    u16 half = g.object_palettes_swapped ? OTHER_HALF_TILES : 0;

    for (int i = HEROES; i < ACTORS; i++) {
        empty(&g.actors[i]);
    }
    memset(g.places, 0, sizeof g.places);

    if (g.map_has_fights) {
        for (int i = 0; i < ENEMIES; i++) {
            g.actors[HEROES + i].body_tile = large_tiles[i].body ^ half;
            g.actors[HEROES + i].held_tile = large_tiles[i].held ^ half;
        }
        ObjectSetPalettePlaces();
        return;
    }

    /* two bodies of 8 tiles side by side, then the next row but one */
    u16 tile = 0x0840 ^ half;

    for (int i = 0; i < ACTORS - HEROES; i++) {
        g.actors[HEROES + i].body_tile = tile;
        tile += i & 1 ? 0x18 : 0x08;
    }
}

/*
 * @routine C2:A2E8 ObjectClearRecord
 * WHAT IT DOES: Clears what an object's record holds of movement, counts and marks.
 */
void ObjectClearRecord(Actor *a)
{
    a->speed_x = 0;
    a->speed_y = 0;
    a->rise = 0;
    a->stun = 0;
    a->plane = 0;
    a->facing = FACING_UP;
    a->animation = 0;
    a->frame_time = 0;
    a->slant = 0;
    a->script_next = NULL;
    a->script_start = NULL;
    a->charge_step = 0;
    a->charge_level = 0;
    a->charge_wait = 0;
    a->deed = DEED_NONE;
    a->runs = false;
    a->buttons = 0;
    a->screen_x = 0;
    a->screen_y = 0;
    a->player = 0;
    a->blocked = 0;
    a->detour_and_hits = 0;
    a->set_animation = 0;
    a->pace = 0;
    a->pace_count = 0;
    a->tremble_time = 0;
    a->forced_frame = 0;
    a->forced_time = 0;
    a->event_waits = false;
    a->asleep = false;
    a->scriptless = false;
    a->stays = false;
    a->lift = 0;
    a->colour_pace = 0;
    a->ground = 0;
    a->ground_event = 0;
    a->tile_calls = false;
    a->tile_new = 0;
    a->tile = 0;
    a->ground_seen = 0;
    a->near_marks = 0;
    a->effect_colours = 0;
    memset(a->gaps, 0, sizeof a->gaps);
    a->hit_by = 0;
    a->effect = EFFECT_NONE;
    a->missiles_fly = false;
    a->effect_tiles_new = false;
    a->body_pieces = 0;
    a->held_pieces = 0;
    a->palette_cycle.flags = 0;
    a->palette_cycle.first = 0;
    a->part_cycle.flags = 0;
    a->part_cycle.first = 0;
    a->spell_waits = false;
    a->spell_kind = 0;
    a->animated = ANIMATE_ANEW;
}

/*
 * @routine C2:A360 ObjectFindSpare
 * WHAT IT DOES: Looks for a record another object can be put in: from the last of the three enemies' one that is not in use, or whose
 * object, not the one that asks, is more than 32 dots outside the screen. NULL: there is none, or the map has no fights.
 */
Actor *ObjectFindSpare(const Actor *asks)
{
    enum { MARGIN = 32, WIDTH = 256, HEIGHT = 224 };

    if (!g.map_has_fights) {
        return NULL;
    }
    for (int i = HEROES + ENEMIES - 1; i >= HEROES; i--) {
        Actor *a = &g.actors[i];

        if (a->state == ACTOR_FREE) {
            return a;
        }
        if (a != asks && !ViewsOthersSee(a, MARGIN) && (a->screen_x < -MARGIN - view.x || a->screen_x >= WIDTH + MARGIN + view.x
                          || a->screen_y < -MARGIN - view.y || a->screen_y >= HEIGHT + MARGIN + view.y)) {
            return a;
        }
    }
    return NULL;
}

/*
 * @routine C2:A39F ObjectCopyRecord
 * WHAT IT DOES: Makes a second object like the first, at rest. It keeps the room for pictures of its own record, and of the first one's
 * tile word it takes the priority and the turning. The size of the shadow is still that of the object before it.
 */
void ObjectCopyRecord(Actor *copy, const Actor *from)
{
    enum { PRIORITY_AND_FLIPS = 0xF000 };
    Actor before = *copy;

    *copy = *from;
    memcpy(copy->missiles, before.missiles, sizeof copy->missiles);
    copy->shot_shape = before.shot_shape;
    memcpy(copy->body_tiles, before.body_tiles, sizeof copy->body_tiles);
    memcpy(copy->held_tiles, before.held_tiles, sizeof copy->held_tiles);
    copy->boss.pieces = before.boss.pieces;
    copy->held_tile = before.held_tile;
    copy->flips = before.flips;
    copy->shadow_size = before.shadow_size;
    copy->body_tile = (from->body_tile & PRIORITY_AND_FLIPS) | (before.body_tile & (u16)~PRIORITY_AND_FLIPS);

    copy->animated = ANIMATE_ANEW;
    copy->part_cycle.flags = 0;
    copy->palette_cycle.flags = 0;
    copy->body_pieces = 0;
    copy->held_pieces = 0;
    copy->deed = DEED_NONE;
    copy->stun = 0;
    copy->order_done = false;
    copy->walk_length = 0;
}
