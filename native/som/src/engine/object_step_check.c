/* object_step_check.c: whether an object may take its step on the map, and sliding along slanting edges and round corners. */
#include "engine/object_walk.h"

#include "engine/objects.h"

enum { BASE_HEIGHT = 8 };       /* of the ground an object takes up, 4 dots up and 4 down from its place */

/* What stops an object. The four slanting edges are named by the solid half of their tile, and have the numbers they have in
   the ground's data. A corner is that of a wall the object can slip round. */
typedef enum Stop {
    STOP_WALL = 0,
    SOLID_LOWER_LEFT = 4, SOLID_UPPER_RIGHT = 5, SOLID_UPPER_LEFT = 6, SOLID_LOWER_RIGHT = 7,
    CORNER_SAME_SIGN = 8,       /* round it with the step aside of the same sign as the step */
    CORNER_OTHER_SIGN = 9       /* and of the other one */
} Stop;

/* One look at the ground along a side of an object. */
typedef struct Probe {
    const ObjectStep *step;
    int column, row;            /* the field looked at */
    int x, y;                   /* the point in it where the side begins, 0 to 15 */
    Stop stop;                  /* what was found */
} Probe;

/* The slanting edge of a field's tile, a Stop; 0 when it has none. */
static int edge_at(const Probe *p)
{
    enum { SLANTING = 0x10, KIND = 0xF0, WHICH = 0x07 };
    u8 plane = p->step->plane;
    u8 edge = ground_of_tile(plane, map_tile_at(plane, p->column, p->row))->edge;

    return (edge & KIND) == SLANTING ? edge & WHICH : 0;
}

/* Level 3 is a wall for all, 1 and 2 for one on the other level. */
static bool is_wall(const Probe *p)
{
    enum { WALL = 3 };
    u8 plane = p->step->plane;
    u8 level = ground_of_tile(plane, map_tile_at(plane, p->column, p->row))->flags & GROUND_PLANE;

    return level == WALL || (level != 0 && level < WALL && ((level ^ plane) & PLANE_LEVEL) == WALL);
}

/* Stopped, and this is why. */
static bool stopped_by(Probe *p, Stop stop)
{
    p->stop = stop;
    return true;
}

/* The same, but a corner seen before goes first. */
static bool stopped_unless_corner(Probe *p, Stop stop)
{
    if (p->stop < CORNER_SAME_SIGN)
        p->stop = stop;
    return true;
}

/* The answer for the field in which the side begins. */
typedef enum Look { LOOK_ON, LOOK_FREE, LOOK_STOPPED } Look;

static Look look_stopped(Probe *p, Stop stop)
{
    p->stop = stop;
    return LOOK_STOPPED;
}

/* The field with the right end of the upper or lower side; `left` is where the side ends, below 0 in the next field. */
static Look look_right_end(Probe *p, int left)
{
    bool up = p->step->down < 0;
    bool straight = p->step->across == 0;
    int x = p->x, y = p->y;

    if (is_wall(p)) {
        if (!straight || x >= 8)
            return look_stopped(p, STOP_WALL);
        p->stop = up ? CORNER_SAME_SIGN : CORNER_OTHER_SIGN;
        return LOOK_ON;
    }
    switch (edge_at(p)) {
    case 0:
        break;
    case SOLID_LOWER_LEFT:
        return x <= y || left <= y ? look_stopped(p, SOLID_LOWER_LEFT) : LOOK_FREE;
    case SOLID_UPPER_RIGHT:
        if (!up && straight && x < 2)
            return LOOK_FREE;
        if (x >= y)
            return look_stopped(p, SOLID_UPPER_RIGHT);
        break;
    case SOLID_UPPER_LEFT:
        return 15 - x >= y || left < 0 || 15 - left >= y ? look_stopped(p, SOLID_UPPER_LEFT) : LOOK_FREE;
    case SOLID_LOWER_RIGHT:
        if (up && straight && x < 2)
            return LOOK_FREE;
        if (15 - x <= y)
            return look_stopped(p, SOLID_LOWER_RIGHT);
        break;
    default:                    /* the other slanting marks close nothing */
        return LOOK_FREE;
    }
    return left < 0 ? LOOK_ON : LOOK_FREE;
}

/*
 * @routine C1:BC37 ObjectProbeLeftwards
 * WHAT IT DOES: Tells if the ground along the upper or lower side of an object is closed.
 * HOW: Goes from its right end field by field to the left, as far as it is wide. A wall under only its right or left 8 dots,
 * while it goes straight up or down, is a corner it can slip round. In a tile with a slanting edge the ends of the object
 * are held against the diagonal; a tile that is solid at the side the object comes from stops it at once. Going straight, a
 * dot or two in the very tip of the solid half do not count.
 */
static bool ObjectProbeLeftwards(Probe *p)
{
    bool up = p->step->down < 0;
    bool straight = p->step->across == 0;
    int left = p->x - p->step->width;

    p->stop = STOP_WALL;
    switch (look_right_end(p, left)) {
    case LOOK_FREE:
        return false;
    case LOOK_STOPPED:
        return true;
    case LOOK_ON:
        break;
    }

    /* On to the fields further left, till one has something in it. */
    for (int rest = -left; ; rest -= 16) {
        if (rest < 0)
            return p->stop != STOP_WALL;
        p->column = p->column > 0 ? p->column - 1 : g.layer_1_tiles_x - 1;
        left = 15 - rest;
        if (is_wall(p)) {
            if (!straight || p->stop != STOP_WALL || left < 8)
                return stopped_by(p, STOP_WALL);
            return stopped_by(p, up ? CORNER_OTHER_SIGN : CORNER_SAME_SIGN);
        }
        if (edge_at(p) != 0)
            break;
    }

    int edge = edge_at(p);
    switch (edge) {
    case SOLID_LOWER_LEFT:
    case SOLID_UPPER_LEFT:
        if (left < 0)
            return stopped_by(p, (Stop)edge);
        if (up && straight && left >= 14)
            return false;
        if (edge == SOLID_LOWER_LEFT ? left <= p->y : 15 - left >= p->y)
            return stopped_by(p, (Stop)edge);
        return false;
    case SOLID_UPPER_RIGHT:
    case SOLID_LOWER_RIGHT:
        return stopped_unless_corner(p, (Stop)edge);
    default:
        return false;
    }
}

/* The field with the lower end of the left or right side; `top` is where the side ends, below 0 in the field above. */
static Look look_lower_end(Probe *p, int top)
{
    bool to_left = p->step->across < 0;
    bool straight = p->step->down == 0;
    int x = p->x, y = p->y;

    if (is_wall(p)) {
        if (!straight || y >= 8)
            return look_stopped(p, STOP_WALL);
        p->stop = to_left ? CORNER_SAME_SIGN : CORNER_OTHER_SIGN;
        return LOOK_ON;
    }
    switch (edge_at(p)) {
    case 0:
        break;
    case SOLID_LOWER_LEFT:
        if (!to_left && straight && y < 4)
            return LOOK_FREE;
        if (y >= x)
            return look_stopped(p, SOLID_LOWER_LEFT);
        break;
    case SOLID_UPPER_RIGHT:
        return y <= x || top <= x ? look_stopped(p, SOLID_UPPER_RIGHT) : LOOK_FREE;
    case SOLID_UPPER_LEFT:
        return 15 - x >= y || top < 0 || 15 - top >= x ? look_stopped(p, SOLID_UPPER_LEFT) : LOOK_FREE;
    case SOLID_LOWER_RIGHT:
        if (to_left && straight && y < 4)
            return LOOK_FREE;
        if (15 - x <= y)
            return look_stopped(p, SOLID_LOWER_RIGHT);
        break;
    default:                    /* the other slanting marks close nothing */
        return LOOK_FREE;
    }
    return top < 0 ? LOOK_ON : LOOK_FREE;
}

/*
 * @routine C1:BE15 ObjectProbeUpwards
 * WHAT IT DOES: Tells if the ground along the left or right side of an object is closed.
 * HOW: As ObjectProbeLeftwards, from the lower end 8 dots up, which reaches into one more field at the most. Going straight, up
 * to four dots in the tip of a solid half do not count; in the field above, which the side always enters at its lowest line,
 * going straight away from a solid upper half is always free.
 */
static bool ObjectProbeUpwards(Probe *p)
{
    bool to_left = p->step->across < 0;
    bool straight = p->step->down == 0;
    int top = p->y - BASE_HEIGHT;

    p->stop = STOP_WALL;
    switch (look_lower_end(p, top)) {
    case LOOK_FREE:
        return false;
    case LOOK_STOPPED:
        return true;
    case LOOK_ON:
        break;
    }

    /* On to the field above. */
    p->row = p->row > 0 ? p->row - 1 : g.layer_1_tiles_y - 1;
    top += 15;
    if (is_wall(p)) {
        if (!straight || p->stop != STOP_WALL || top < 8)
            return stopped_by(p, STOP_WALL);
        return stopped_by(p, to_left ? CORNER_OTHER_SIGN : CORNER_SAME_SIGN);
    }
    int edge = edge_at(p);
    switch (edge) {
    case 0:
        return p->stop != STOP_WALL;
    case SOLID_UPPER_RIGHT:
        if ((to_left && straight) || top > p->x)
            return false;
        return stopped_by(p, SOLID_UPPER_RIGHT);
    case SOLID_UPPER_LEFT:
        if ((!to_left && straight) || 15 - top < p->x)
            return false;
        return stopped_by(p, SOLID_UPPER_LEFT);
    case SOLID_LOWER_LEFT:
    case SOLID_LOWER_RIGHT:
        return stopped_unless_corner(p, (Stop)edge);
    default:
        return false;
    }
}

/* What came of an object that is stopped: it stays, goes on with a part aside beside its step, or only aside. */
typedef enum Slide { STAYS, SLIDES_BESIDE, SLIDES_ONLY_ASIDE } Slide;

/* The object is stopped by `stop`: turns its step `way` into one aside, if it can slide. Along a slanting edge it keeps both,
   round a corner it only goes aside. same_forward and same_back are the edges along which the step aside has the same sign,
   going forward and going back. */
static Slide turn_step(Stop stop, s8 *way, s8 *aside, Stop same_forward, Stop same_back)
{
    bool back = *way < 0;
    bool same = stop == CORNER_SAME_SIGN || stop == (back ? same_back : same_forward);
    bool other = stop == CORNER_OTHER_SIGN || stop == (back ? SOLID_UPPER_LEFT : SOLID_LOWER_RIGHT);

    if (!same && !other) {
        *way = 0;
        return STAYS;
    }
    *aside = (s8)(same ? *way : -*way);
    if (stop < CORNER_SAME_SIGN)
        return SLIDES_BESIDE;
    *way = 0;
    return SLIDES_ONLY_ASIDE;
}

static bool across_is_closed(const ObjectStep *step, Stop *stop);
static bool up_down_is_closed(const ObjectStep *step, Stop *stop);

/*
 * @routine C1:BBFB ObjectCheckSlanting
 * WHAT IT DOES: Takes as much of a slanting step as the ground allows.
 * HOW: Both parts together, then only the part across, then only the one up or down. What cannot be taken is set to 0. True
 * if nothing is left of the step.
 */
static bool ObjectCheckSlanting(ObjectStep *step)
{
    Stop why;
    s8 down = step->down;

    if (!across_is_closed(step, &why) && !up_down_is_closed(step, &why))
        return false;
    step->down = 0;
    if (!across_is_closed(step, &why))
        return false;
    step->down = down;
    step->across = 0;
    if (!up_down_is_closed(step, &why))
        return false;
    step->down = 0;
    return true;
}

/* Whether the ground at the side ahead of a step to the left or right is closed, half its width and the step away, from 4
   dots below its place upwards. The step down it already has goes in as it did in the original, a sum below 0
   read as a direction and a length: a step up of n dots, more than 4, looks 132 - n dots up instead of n - 4. */
static bool across_is_closed(const ObjectStep *step, Stop *stop)
{
    enum { MISREAD = 128 };
    int half = step->width / 2;
    int down = step->down + BASE_HEIGHT / 2;
    int x = place_after(step->from_x, step->across < 0 ? step->across - half : step->across + half, g.map_wrap_width);
    int y = place_after(step->from_y, down < 0 ? -(down + MISREAD) : down, g.map_wrap_height);
    Probe p = { .step = step, .column = x / 16, .row = y / 16, .x = x % 16, .y = y % 16 };
    bool closed = ObjectProbeUpwards(&p);

    *stop = p.stop;
    return closed;
}

/* Whether the ground at the side ahead of a step up or down is closed, 4 dots and the step away, from its right end
   leftwards. */
static bool up_down_is_closed(const ObjectStep *step, Stop *stop)
{
    int away = BASE_HEIGHT / 2;
    int x = place_after(step->from_x, step->width / 2 + step->across, g.map_wrap_width);
    int y = place_after(step->from_y, step->down < 0 ? step->down - away : step->down + away, g.map_wrap_height);
    Probe p = { .step = step, .column = x / 16, .row = y / 16, .x = x % 16, .y = y % 16 };
    bool closed = ObjectProbeLeftwards(&p);

    *stop = p.stop;
    return closed;
}

/*
 * @routine C1:B9EA ObjectCheckAcross
 * WHAT IT DOES: Tells if an object can go on to the left or right, and else turns its step into one up or down where it can
 * slide. True if it is stopped.
 * HOW: Stopped at a slanting edge it gets a step down of the same length beside the one it has, and both are checked; at a
 * corner it gets the step down alone.
 */
static bool ObjectCheckAcross(ObjectStep *step, bool *aside_down)
{
    Stop stop;

    if (!across_is_closed(step, &stop))
        return false;
    Slide slide = turn_step(stop, &step->across, &step->down, SOLID_UPPER_RIGHT, SOLID_LOWER_LEFT);
    if (slide == STAYS)
        return true;
    *aside_down = true;
    return slide == SLIDES_ONLY_ASIDE ? up_down_is_closed(step, &stop) : ObjectCheckSlanting(step);
}

/*
 * @routine C1:BAE2 ObjectCheckUpDown
 * WHAT IT DOES: Tells if an object can go on up or down, and else turns its step into one across where it can slide. True if
 * it is stopped.
 * HOW: As ObjectCheckAcross.
 */
static bool ObjectCheckUpDown(ObjectStep *step, bool *aside_across)
{
    Stop stop;

    if (!up_down_is_closed(step, &stop))
        return false;
    Slide slide = turn_step(stop, &step->down, &step->across, SOLID_LOWER_LEFT, SOLID_UPPER_RIGHT);
    if (slide == STAYS)
        return true;
    *aside_across = true;
    return slide == SLIDES_ONLY_ASIDE ? across_is_closed(step, &stop) : ObjectCheckSlanting(step);
}

/*
 * @routine C1:BBE3 ObjectCheckEdges
 * WHAT IT DOES: Tells if an object's step is stopped by what lies ahead of it.
 * HOW: A step in one direction may slide; a slanting one is tried in its parts. No step at all counts as stopped.
 */
static bool ObjectCheckEdges(ObjectStep *step, bool *aside_across, bool *aside_down)
{
    if (step->across == 0)
        return step->down == 0 || ObjectCheckUpDown(step, aside_across);
    if (step->down != 0)
        return ObjectCheckSlanting(step);
    return ObjectCheckAcross(step, aside_down);
}

/* Only the low four bits of a step's size count where the field its middle comes to is looked for. */
static int low_part(int step)
{
    return step < 0 ? -(-step & 0x0F) : step & 0x0F;
}

/*
 * @routine C1:B93E ObjectCheckStep
 * WHAT IT DOES: Tells if an object is stopped on its way, and lets it slide where it can. False: it is stopped.
 * HOW: Looks first at the tile its middle would come to. The last tiles, which have an event, are only for the hero a player
 * leads, or for the others too where the tile says so; some tiles are closed to all but the heroes. While an event runs, or
 * the hero acts, they are closed to these too (the first kind only while the map is not being left). On a tile that leads
 * from one level to the other nothing else is looked at. Then come the edges.
 */
bool ObjectCheckStep(ObjectStep *step, bool *aside_across, bool *aside_down)
{
    const Actor *a = step->a;
    bool hero = actor_is_hero(a);
    bool busy = g.event_state != EVENT_NONE || a->deed != DEED_NONE;
    int column = place_after(step->from_x, low_part(step->across), g.map_wrap_width) / 16;
    int row = place_after(step->from_y, low_part(step->down), g.map_wrap_height) / 16;
    u8 tile = map_tile_at(step->plane, column, row);
    u16 flags = ground_of_tile(step->plane, tile)->flags;

    if (tile >= g.event_field_first) {
        if (!hero)
            return false;
        if (a->player == 0) {
            if (!(flags & GROUND_EVENT_FOR_ALL))
                return false;
        } else if (g.leave_state == 0 && busy) {
            return false;
        }
    }
    if (flags & GROUND_HEROES_ONLY) {
        if (!hero || busy)
            return false;
    } else if (flags & GROUND_BETWEEN_PLANES) {
        return true;
    }
    step->ground = &object_no_ground;       /* what one that flies and comes after it finds, when this one is stopped */
    return !ObjectCheckEdges(step, aside_across, aside_down);
}
