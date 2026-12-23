/* object_kind.c: what an object takes from the map and from its kind: the ground under it, values, colours. */
#include <string.h>

#include "engine/object_animate.h"
#include "engine/object_ground.h"
#include "engine/object_walk.h"
#include "plus/fashion.h"
#include "plus/plus.h"

/*
 * @routine C1:DF37 ObjectLookUpGround
 * @routine C1:DF22 ObjectLookUpGroundFar
 * WHAT IT DOES: Looks up the tile of the map on which an object stands, and what follows from it: its level is added to the object's
 * plane, and it gives the priority of the object's picture.
 */
void ObjectLookUpGround(Actor *a)
{
    enum { LEVEL = 0x03, PRIORITY_SHIFT = 8 };
    u8 tile = map_tile_at(a->plane, a->x / 16, a->y / 16);
    u16 flags = ground_of_tile(a->plane, tile)->flags;

    a->plane |= flags & LEVEL;
    a->priority = (u8)((flags & GROUND_PRIORITY) >> PRIORITY_SHIFT);
    a->tile = tile;
}

/* A list of links out of a set. */
static const u16le *links_at(DataSet set, u16 link)
{
    return (const u16le *)data_at(set, link);
}

/*
 * @routine C1:DFD3 ObjectCopyKindValues
 * @routine C1:DFCF ObjectCopyKindValuesFar
 * WHAT IT DOES: Copies the values of an object's kind into its record. Not in which set its frames lie: that stays, also when it has
 * become another kind.
 */
void ObjectCopyKindValues(Actor *a)
{
    enum { TILES_UNIT = 64 };
    const ObjectKind *kind = &data.object_kinds[a->kind];

    a->body_traits = kind->traits;
    a->person_list = links_at(SET_PERSON_FRAMES, kind->person_list);
    a->enemy_list = links_at(SET_ENEMY_FRAMES, kind->enemy_list);
    a->height = kind->height;
    a->has_shadow = kind->has_shadow != 0;
    a->animation_list = links_at(SET_OBJECT_ANIMATIONS, kind->animation_list);
    a->kind_action_list = links_at(SET_OBJECT_ANIMATIONS, kind->action_list);
    a->frame_list_first = (const FrameEntry *)data_at(SET_OBJECT_ANIMATIONS, kind->frame_list_first);
    a->frame_list_second = (const FrameEntry *)data_at(SET_OBJECT_ANIMATIONS, kind->frame_list_second);
    a->action_list = a->kind_action_list;
    a->body_source = data_item(SET_BODY_TILES, kind->tiles, TILES_UNIT);
}

/*
 * @routine C1:E022 ObjectLoadColours
 * @routine C1:E01E ObjectLoadColoursFar
 * WHAT IT DOES: Loads the 15 colours of an object, those shown and the plain ones that are kept.
 * HOW: The set of colours has the number of the kind, and its colours stop moving. A poisoned hero has a set of his own instead; in a
 * "New Game +" only his skin and hair are others.
 */
void ObjectLoadColours(Actor *a)
{
    enum { POISONED_SET = 231, COLOURS = 15, FIRST_HERO_KIND = 0x80 };
    const bool dressed = actor_is_hero(a) && plus(PLUS_FUNCTIONAL_FASHION);
    const bool poisoned = actor_is_hero(a) && (a->condition & AILMENT_POISONED);
    u16 colours[COLOURS];
    int set = a->kind;

    if (poisoned && !dressed) {
        set = POISONED_SET + actor_number(a);
    } else {
        a->palette_cycle.flags = 0;
    }
    for (int i = 0; i < COLOURS; i++)
        colours[i] = data.object_colour_sets[set * COLOURS + i];
    if (dressed && a->kind >= FIRST_HERO_KIND && a->kind < FIRST_HERO_KIND + HEROES)
        plus_dress(colours, a->kind - FIRST_HERO_KIND, a->armour);
    if (dressed && poisoned)
        plus_look_poisoned(colours, actor_number(a));
    memcpy(&g.sprite_palettes[a->colours_at], colours, sizeof colours);
    memcpy(&g.sprite_palettes_plain[a->colours_at], colours, sizeof colours);
}
