/* weapon_touch.c: what a weapon touches: the fields of the map that it changes, and the boxes of two objects. */
#include "engine/weapon_touch.h"

#include "engine/object_orders.h"
#include "engine/object_walk.h"
#include "plus/plus.h"

/* TileGround.edge of a field on which a weapon does something */
enum {
    EDGE_KIND = 0xF0, EDGE_NUMBER = 0x0F,
    EDGE_CHANGES = 0xC0, EDGE_HAS_EVENT = 0xF0
};

/*
 * @routine C1:D285 ObjectAskSound
 * @routine C1:D28F ObjectAskSoundFar
 * WHAT IT DOES: Asks for the sound of something an object did, heard from the side on which it stands.
 */
void ObjectAskSound(Actor *a, u8 sound)
{
    if (g.object_sound & 0x80)
        return;
    g.object_sound = sound;
    ObjectSoundSide(a);
}

/* Whether a weapon of this shape changes a field: kinds 0 to 7 want that very shape, 8 to 11 one out of a group, and the rest are
   changed by none. In a "New Game +" any weapon changes the first twelve but for what only the sword can, or if the player likes it so
   only those of kind 8 besides its own. */
static bool shape_fits(int kind, u8 shape)
{
    enum { SWORD = 1, WEAK = 8, KINDS = 12 };

    if (plus(PLUS_ALL_WEAPONS_DESTROY_OBSTACLES) && (plus(PLUS_ONLY_WEAK_OBSTACLES) ? kind == WEAK : kind < KINDS && kind != SWORD))
        return true;
    switch (kind) {
    case 8:
        return shape == 1 || shape == 2;
    case 9:
        return shape == 3 || shape == 4;
    case 10:
        return shape >= 5;
    case 11:
        return shape < 3;
    default:
        return kind < 8 && shape == kind;
    }
}

/* The line on the screen of a field that has changed. A slip of the original: on the first layer too it is the height of the second one
   that brings a line above the picture round the map. */
static u8 line_on_screen(s16 line, u8 plane)
{
    int from_top = line - (plane & PLANE_SECOND ? g.map_second_scroll_y : g.map_scroll_y);

    return (u8)(from_top < 0 ? from_top + g.map_second_wrap_height : from_top);
}

/*
 * @routine C1:D293 MapStrikeField
 * WHAT IT DOES: Looks at the field of the map that a hero's weapon reaches. One that this weapon can change becomes another, with a
 * sound, and is to be drawn anew; one with an event asks for it.
 * HOW: In four of five frames one of the corners of a square of 16 dots around the middle of the weapon's box is looked at.
 */
int MapStrikeField(Actor *hero)
{
    enum { CORNER = 8, SILENT_FIELD = 0xC1, FIRST_SOUND = 0xD8 };

    int corner = g.frame_turn;
    if (corner == 3)
        return NO_FIELD_EVENT;
    s8 across = (s8)(hero->strike_box.x + (corner == 0 || corner == 2 ? -CORNER : CORNER));
    s8 down = (s8)(hero->strike_box.y + (corner == 0 || corner == 1 ? -CORNER : CORNER));

    int column = place_after(hero->x, across, g.map_wrap_width) / 16;
    s16 line = place_after(hero->y, down, g.map_wrap_height);
    u8 *field = hero->plane & PLANE_SECOND ? &g.map_second_fields[line / 16][column] : &g.map_fields[line / 16][column];
    const TileGround *ground = ground_of_tile(hero->plane, *field);
    int number = ground->edge & EDGE_NUMBER;

    if ((ground->edge & EDGE_KIND) == EDGE_HAS_EVENT)
        return hero->player != 0 ? ground->other << 4 | number : NO_FIELD_EVENT;
    if ((ground->edge & EDGE_KIND) != EDGE_CHANGES || !shape_fits(number, hero->shape))
        return NO_FIELD_EVENT;

    *field = ground->other;
    g.changed_field_layer = hero->plane & PLANE_SECOND ? 0x80 : 0x01;
    g.changed_field_line = line_on_screen(line, hero->plane);
    if (*field != SILENT_FIELD)
        ObjectAskSound(hero, (u8)(FIRST_SOUND + number));
    return NO_FIELD_EVENT;
}

/* Whether two boxes are too far apart in one direction to touch. All of it in single bytes, as the original has it. */
static bool apart_one_way(s8 met, u8 met_size, s8 weapon, u8 weapon_size, u8 distance, bool turned)
{
    s8 between = (s8)(turned ? met - weapon : weapon - met);
    s8 off = (s8)(between + distance);

    if (between < 0 && off < 0)
        off = (s8)-off;
    return (u8)off >= (u8)(met_size + weapon_size) >> 1;
}

/*
 * @routine C1:D42A ObjectBoxesApart
 * WHAT IT DOES: Whether a box of one object and a box of another do not touch.
 * HOW: Across and then down: the way between the middles of the boxes, added to that between the objects, against half of both sizes.
 */
bool ObjectBoxesApart(Box met, Box weapon, u8 apart_x, u8 apart_y, bool turned_x, bool turned_y)
{
    return apart_one_way(met.x, met.w, weapon.x, weapon.w, apart_x, turned_x)
        || apart_one_way(met.y, met.h, weapon.y, weapon.h, apart_y, turned_y);
}
