/* object_look.c: what an object looks like by the weapon in its hand: its shape, its frame lists, the tiles and colours of what it
 * holds. */
#include "engine/object_animate.h"

#include "engine/effect_pictures.h"
#include "engine/object_tiles.h"
#include "plus/art.h"
#include "plus/plus.h"

enum { WEAPON_SHAPES = 8 };

/* The shape whose held things an object shows: a weapon that comes back when it is thrown has a shape of its own for them. */
static u8 held_shape(const Actor *a)
{
    enum { FIRST_THROWN = 4, SHAPE_OF_THROWN = 18 };

    return a->shot_shape < FIRST_THROWN ? a->shape : (u8)(a->shot_shape + SHAPE_OF_THROWN);
}

/*
 * @routine C0:EA41 ObjectSetShape
 * @routine C0:EA3D ObjectSetShapeFar
 * WHAT IT DOES: Fills in what depends on the weapon an object has in its hand: the few colours, unless it has other ones already, its
 * shape, its lists of frames and what is held in each.
 * HOW: A hero has animations for his deeds, shifts of what is held and a list of frames for each shape, an enemy one of two lists.
 */
void ObjectSetShape(Actor *a)
{
    enum { DEED_LINKS = 40 * 3, FRAMES = 256 };
    const WeaponRecord *weapon = &data.weapons[a->weapon_in_hand];

    if (a->colours == 0) {
        a->colours = weapon->colours;
    }
    if (plus(PLUS_SPELLS_CANCEL_CHARGING)) {
        a->charge_step = 0;
        a->charge_level = 0;
    }
    a->shape = weapon->type;
    a->shot_shape = weapon->second_shape;

    u8 look = held_shape(a);

    a->held_list = plus_look_frames(a, (const u16le *)data_at(SET_HELD_FRAMES, data.shape_held_table[look].frames));
    if (!actor_is_hero(a)) {
        a->frame_list = a->second_in_hand ? a->frame_list_second : a->frame_list_first;
        return;
    }
    a->action_list = a->kind_action_list + a->shape * DEED_LINKS;
    a->shift_list = data.hero_held_shifts + (look < WEAPON_SHAPES ? look : 0) * FRAMES
                  + (actor_number(a) == SPRITE_CHILD ? WEAPON_SHAPES * FRAMES : 0);
    a->frame_list = (const FrameEntry *)data_at(SET_OBJECT_ANIMATIONS, data.shape_frame_lists[look]);
}

/*
 * @routine C0:EA19 ObjectLoadLook
 * @routine C0:E9F4 ObjectLoadLookFar
 * WHAT IT DOES: Sets an object's look anew: its shape, then the tiles and colours of what it holds.
 */
void ObjectLoadLook(Actor *a)
{
    enum { TILES = 64 };

    a->held_pieces = 0;
    a->new_frame = 0;
    ObjectSetShape(a);
    ObjectTilesUnpack(a, 0, data_item(SET_HELD_TILES, (u32)plus_look_tile(a, data.shape_held_table[held_shape(a)].tile),
        PACKED_TILE), TILES);
    EffectColoursOfWeapon(a);
}

/*
 * @routine C0:E9F8 ObjectLoadPartyLooks
 * WHAT IT DOES: Loads the looks of the three heroes.
 */
void ObjectLoadPartyLooks(void)
{
    for (int i = 0; i < HEROES; i++) {
        ObjectLoadLook(&g.actors[i]);
    }
}
