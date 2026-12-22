/* draw_order.c: the order in which objects are drawn, so that the nearer ones cover the others. */
#include "engine/object_life.h"
#include "engine/objects.h"

/* Goes in after the last one that does not stand further down. Above the screen counts as far below it. */
static void insert(Actor **list, u8 *count, Actor *a)
{
    int at = (*count)++;

    for (; at > 0 && (u16)a->screen_y < (u16)list[at - 1]->screen_y; at--) {
        list[at] = list[at - 1];
    }
    list[at] = a;
}

/*
 * @routine C0:E8D7 ObjectSortDrawOrder
 * WHAT IT DOES: Sorts all objects in use into two lists by how far down the screen they stand, one for each value of bit 0 of
 * their plane. Of two at the same height the one with the higher number comes first.
 */
void ObjectSortDrawOrder(void)
{
    int records = g.map_has_fights && !g.boss_in_play ? HEROES + ENEMIES : ACTORS;

    g.draw_list_0_count = 0;
    g.draw_list_1_count = 0;
    for (int i = records - 1; i >= 0; i--) {
        Actor *a = &g.actors[i];

        if (a->state == ACTOR_FREE) {
            continue;
        }
        if (a->plane & 1) {
            insert(g.draw_list_1, &g.draw_list_1_count, a);
        } else {
            insert(g.draw_list_0, &g.draw_list_0_count, a);
        }
    }
}
