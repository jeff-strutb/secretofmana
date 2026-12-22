/* The colours of an object: putting a set of them in place, and the moving ones that mark a hero. */
#include "engine/object_orders.h"

#include "data/data.h"

enum { OBJECT_COLOURS = 15 };           /* a palette without its first, which is not shown */

/* The sets that mark the heroes, three for each, and the one a hero's colours stop at. */
enum { MARK_SETS = 0x57, MARK_SETS_EACH = 3, MARK_STOPPED = 0x8D };

/*
 * @routine C1:D8F3 ObjectRestoreColours
 * WHAT IT DOES: Puts back all 15 colours of an object as they were loaded and stops their movement.
 */
void ObjectRestoreColours(Actor *a)
{
    a->palette_cycle.flags = 0;
    for (int i = 0; i < OBJECT_COLOURS; i++) {
        g.sprite_palettes[a->colours_at + i] = g.sprite_palettes_plain[a->colours_at + i];
    }
}

/*
 * @routine C1:D90D ObjectShowColourSet
 * @routine C1:CA49 ObjectColoursPutRow
 * WHAT IT DOES: Gives an object all 15 colours of another set. The plain ones, to come back to, stay as they are.
 */
void ObjectShowColourSet(const Actor *a, u8 set)
{
    for (int i = 0; i < OBJECT_COLOURS; i++) {
        g.sprite_palettes[a->colours_at + i] = data.object_colour_sets[set * OBJECT_COLOURS + i];
    }
}

/*
 * @routine C1:C9F1 ObjectColoursStopSpecial
 * WHAT IT DOES: The moving colours that mark a hero stand still, at a set of their own. He stays marked.
 */
void ObjectColoursStopSpecial(Actor *a)
{
    if (a->palette_cycle.flags & CYCLE_MARKS_HERO) {
        a->palette_cycle.flags = CYCLE_MARKS_HERO;
        ObjectShowColourSet(a, MARK_STOPPED);
    }
}

/*
 * @routine C1:CA04 ObjectColoursMarkHero
 * WHAT IT DOES: Starts the moving colours that mark a hero: back and forth through three sets of his own.
 */
void ObjectColoursMarkHero(Actor *hero)
{
    u8 first = (u8)(MARK_SETS + actor_number(hero) * MARK_SETS_EACH);

    hero->palette_cycle = (ColourCycle){
        .flags = CYCLE_RUNS | CYCLE_MARKS_HERO | CYCLE_BACK_AND_FORTH,
        .first = first,
        .last = first + MARK_SETS_EACH - 1,
        .now = first + 1
    };
    ObjectShowColourSet(hero, first);
}

/* The other half of ObjectColoursMarkHero: a hero who is marked gets his plain colours back. */
void ObjectColoursUnmarkHero(Actor *a)
{
    if (actor_is_hero(a) && (a->palette_cycle.flags & CYCLE_MARKS_HERO)) {
        ObjectRestoreColours(a);
    }
}
