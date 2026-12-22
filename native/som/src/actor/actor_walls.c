/* actor_walls.c: what stands in a big enemy's way, and in that of the characters: the walls of the map, and each other. */
#include "actor/actor_move.h"

#include "actor/actor.h"
#include "actor/actor_drawing.h"
#include "data/data.h"
#include "sprite/script_run.h"

enum { TOO_HIGH = 64 };         /* from this height on it passes over the characters */

typedef struct HalfSize { u8 w, h; } HalfSize;

/* Half the width and height of a body, by its size number. */
static HalfSize body_half_size(int size)
{
    return (HalfSize){ data.actor_half_sizes[size * 2], data.actor_half_sizes[size * 2 + 1] };
}

static bool near_enough(int a, int b, int reach)
{
    int apart = (s16)(a - b);

    return (apart < 0 ? -apart : apart) <= reach;
}

/* Whether an actor's body, at its feet, and that of a character are no further apart than their half sizes together. */
static bool bodies_overlap(const Actor *a, const Actor *hero)
{
    HalfSize own = body_half_size(a->boss.body_size);
    HalfSize his = body_half_size((hero->shadow_size & 3) + 1);

    walk_on_mark_low((u16)hero->x);
    walk_on_marks[MARK_PRODUCT_MIDDLE] = 0;
    return near_enough(whole(a->boss.place_x), hero->x, own.w + his.w)
        && near_enough(whole(a->boss.place_y) + a->boss.feet, hero->y, own.h + his.h);
}

/* It can stand in a character's way. */
static bool is_in_the_way(const Actor *a)
{
    return (a->boss.look & LOOK_SOLID) && (u16)whole(a->boss.altitude) < TOO_HIGH;
}

static bool is_in_play(const Actor *hero) { return hero->state == 1 && hero->effect_done == 0; }

/* ---- the characters who walk into one ---- */

/*
 * @routine C2:12A2 ActorStopHero
 * @routine C2:12E2 ActorBarHero
 * WHAT IT DOES: If a character's body overlaps the actor's, notes which of his two speeds lead further in.
 * HOW: A speed counts when its sign agrees with that of the way from the character to the actor; to stand still counts as
 * right and down.
 */
static void stop_hero(const Actor *a, Actor *hero)
{
    enum { STOPPED_ACROSS = 1, STOPPED_DOWN = 2 };

    if (!is_in_play(hero))
        return;
    walk_on_marks[MARK_PRODUCT_HIGH] = walk_on_speed(hero->speed_y);
    if (!bodies_overlap(a, hero))
        return;
    if (((s16)(whole(a->boss.place_x) - hero->x) < 0) == (hero->speed_x < 0))
        hero->met_flags |= STOPPED_ACROSS;
    if (((s16)(whole(a->boss.place_y) + a->boss.feet - hero->y) < 0) == (hero->speed_y < 0))
        hero->met_flags |= STOPPED_DOWN;
}

/*
 * @routine C2:0363 ActorBarHeroes
 * @routine C2:125B ActorStopHeroes
 * WHAT IT DOES: Lets the first three actors keep the characters from walking through them: those that are solid, less than
 * 64 dots high in the air and have a body.
 */
void ActorBarHeroes(void)
{
    for (int i = HEROES; i < HEROES + ENEMIES; i++) {
        const Actor *a = &g.actors[i];

        if (a->state == 0 || !is_in_the_way(a) || a->boss.body_size == 0)
            continue;
        for (int hero = 0; hero < HEROES; hero++)
            stop_hero(a, &g.actors[hero]);
    }
}

/*
 * @routine C2:17A9 ActorMeetsHero
 * WHAT IT DOES: Tells whether the actor's body and a character's overlap, and notes the character's number if so.
 */
bool ActorMeetsHero(Actor *a, int hero)
{
    if (!bodies_overlap(a, &g.actors[hero]))
        return false;
    a->boss.touches |= (u16)(hero << 4);
    return true;
}

/*
 * @routine C2:1723 ActorTouchesHero
 * WHAT IT DOES: Tells whether an actor would stand in one of the three characters. The first one met ends the search.
 */
bool ActorTouchesHero(Actor *a)
{
    if (!is_in_the_way(a))
        return false;
    for (int hero = 0; hero < HEROES; hero++) {
        const Actor *who = &g.actors[hero];

        if (is_in_play(who) && !(who->condition & AILMENT_DEAD) && ActorMeetsHero(a, hero))
            return true;
    }
    return false;
}

/* ---- the map ---- */

/*
 * The number of the tile at a place, 16 dots a field and 128 fields a row. An edge of an actor can lie off the map, which the
 * original does not look at. To the left it takes a field of the last column 31 rows down; above, for one on the first layer, a
 * field in the last rows of the second, which it has behind the first; above for one on the second layer a byte of what the
 * tiles are, which it has behind that. In between it has the records of the map's turning pictures and moving tiles, which only
 * an actor on the second layer finds: with its left edge off the map from row 97 on. Their bytes are not kept here, and it gets
 * tile 0. One kind of enemy stands on that layer, in two maps where it has 32 and 120 rows; it begins in row 18 and in row 45.
 */
static u8 tile_at(bool second_layer, u16 across, u16 down)
{
    enum { FIELDS = MAP_FIELDS * MAP_FIELDS, FIRST_GROUNDS = 0x7800, SECOND_GROUNDS = 0x7C00 };
    int row_start = (down >> 4 & 0xFF) * MAP_FIELDS;
    int at = row_start + (across >> 4);

    walk_on_mark_low((u32)row_start);
    if (!second_layer && at >= FIELDS) {
        second_layer = true;
        at -= FIELDS;
    }
    if (at >= SECOND_GROUNDS)
        return ((const u8 *)g.map_second_tile_grounds)[at - SECOND_GROUNDS];
    if (at >= FIRST_GROUNDS)
        return ((const u8 *)g.map_tile_grounds)[at - FIRST_GROUNDS];
    if (at >= FIELDS)
        return 0;
    return second_layer ? g.map_second_fields[at / MAP_FIELDS][at % MAP_FIELDS]
                        : g.map_fields[at / MAP_FIELDS][at % MAP_FIELDS];
}

/* The original also takes the second layer when the leader has 128 new frames that are not drawn yet, a byte behind his plane:
   each is taken back as it is drawn. */
static const TileGround *ground_at(const Actor *a, int across, int down)
{
    enum { ON_SECOND = 2 };
    bool second_layer = a->boss.look & ON_SECOND;
    u8 tile = tile_at(second_layer, (u16)across, (u16)down);

    return second_layer ? &g.map_second_tile_grounds[tile] : &g.map_tile_grounds[tile];
}

/*
 * @routine C2:16B6 ActorTryWall
 * @routine C2:1706 ActorNoteBarredSide
 * WHAT IT DOES: Tells whether one edge of an actor lies in a wall, and notes the side if so.
 * HOW: The two low bits say on which of two levels a field and the actor are. Together they must not make 3: a field of
 * the other level is a wall, as is one with both bits. One whose edge has the high digit 1 is one too. Which of the sides
 * noted before stay beside the new one is in a table.
 */
static bool try_wall(Actor *a, int across, int down, int side)
{
    enum { LEVELS = 3, EDGE_KIND = 0xF0, EDGE_WALL = 0x10 };
    const TileGround *ground = ground_at(a, across, down);

    if (((ground->flags | a->plane) & LEVELS) != LEVELS && (ground->edge & EDGE_KIND) != EDGE_WALL)
        return false;
    a->boss.touches |= (u16)side;
    a->boss.barred_side = (u16)((a->boss.barred_side & data.barred_side_keep[side >> 1]) | side);
    return true;
}

/*
 * @routine C2:15B7 ActorTouchesWall
 * @routine C2:1683 ActorNoteSquare
 * WHAT IT DOES: Tells whether an actor would stand outside the map or in a wall, and which side is barred.
 * HOW: Outside the map's width and height is barred at once. The level of the field under its feet is noted as the
 * actor's. One that meets walls is then tried on its right, left, lower and upper edge; the first edge in a wall ends the
 * search.
 */
bool ActorTouchesWall(Actor *a)
{
    enum { RIGHT = 1, BELOW = 2, LEFT = 4, ABOVE = 8, LEVELS = 3 };
    u16 across = (u16)whole(a->boss.place_x);
    u16 down = (u16)(whole(a->boss.place_y) + a->boss.feet);
    int half_w, half_h;

    actor_look_seen = a->boss.look;
    if (across >= g.map_wrap_width || down >= g.map_wrap_height)
        return true;
    a->plane = (u8)(ground_at(a, across, down)->flags & LEVELS);
    if (!(a->boss.look & LOOK_MEETS_WALLS))
        return false;
    half_w = data.wall_half_sizes[a->boss.body_size * 2];
    half_h = data.wall_half_sizes[a->boss.body_size * 2 + 1];
    return try_wall(a, across + half_w, down, RIGHT) || try_wall(a, across - half_w, down, LEFT)
        || try_wall(a, across, down + half_h, BELOW) || try_wall(a, across, down - half_h, ABOVE);
}

/* ---- slipping ---- */

/* Two dots along one way, taken back if it is barred there too. */
static void try_step(Actor *a, s32 *place, int dots)
{
    set_whole(place, (s16)(whole(*place) + dots));
    if (ActorTouchesWall(a) || ActorTouchesHero(a))
        set_whole(place, (s16)(whole(*place) - dots));
}

/*
 * @routine C2:152B ActorSlideDown
 * WHAT IT DOES: Lets an actor that is barred across slip two dots along what bars it: up if it was last barred from
 * below, else down.
 */
void ActorSlideDown(Actor *a)
{
    enum { BELOW = 2 };

    try_step(a, &a->boss.place_y, a->boss.barred_side & BELOW ? -2 : 2);
}

/*
 * @routine C2:1571 ActorSlideAcross
 * WHAT IT DOES: Lets an actor that is barred up or down slip two dots along what bars it: left if it was last barred on the
 * right, else right.
 */
void ActorSlideAcross(Actor *a)
{
    enum { RIGHT = 1 };

    try_step(a, &a->boss.place_x, a->boss.barred_side & RIGHT ? -2 : 2);
}
