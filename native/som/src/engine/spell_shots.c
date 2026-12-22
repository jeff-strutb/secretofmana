/*
 * spell_shots.c: the shots of a spell between caster and target.
 *
 * Up to three fly by themselves, each to its own target. A trail has three points instead, which are set in turn, each
 * nearer to the first shot's target; behind him come the second's and the third's.
 */
#include "engine/spells.h"

#include "data/data.h"
#include "engine/held_pictures.h"
#include "engine/objects.h"

/* The line on the screen at which an object is, with its height over the ground taken away. */
static int line_of(const Actor *a)
{
    return a->screen_y - (a->height + a->lift);
}

/* A distance to go, at most 30 dots either way. */
static int at_most_30(int distance)
{
    if (distance < -30)
        return -30;
    return distance > 30 ? 30 : distance;
}

/* The trail is at its target, or the target is out of play: the spell lands and the next target follows. One who throws it
   back is replaced by the one it is thrown at, and there are no others after him. */
static void trail_lands(Actor *caster)
{
    Shot *shots = caster->shots;
    Actor *thrown_at = MagicSpellLand(caster, shots[0].target);

    if (thrown_at != NULL) {
        shots[0].target = thrown_at;
        shots[1].target = NULL;
        shots[2].target = NULL;
    } else if (shots[1].target == NULL) {
        shots[0].kind = shots[1].kind = shots[2].kind = 0;
    } else {
        shots[0].target = shots[1].target;
        shots[1].target = shots[2].target;
        shots[2].target = NULL;
    }
}

/*
 * @routine C1:8952 MagicTrailPoint
 * WHAT IT DOES: Sets the next of the three points of a trailing spell, nearer to its target, and lets the spell land once a
 * point is there.
 * HOW: It is the point before it plus the way to the target, at most 30 dots each way.
 */
static void MagicTrailPoint(Actor *caster)
{
    enum { NEAR = 8 };
    Shot *shots = caster->shots;
    int next = caster->trail.next_point;
    const Shot *from = &shots[(next + SPELL_SHOTS - 1) % SPELL_SHOTS];
    const Actor *target = shots[0].target;
    /* the original forgets to clear a carry here: the point's line is taken a dot too low, unless the caster's height puts him
       over the upper edge of the screen */
    int carry = (u16)caster->screen_y >= (u16)(caster->height + caster->lift);
    int across = target->screen_x - (from->x + caster->screen_x);
    int down = line_of(target) - (line_of(caster) + from->y + carry);

    shots[next].x = from->x + at_most_30(across);
    shots[next].y = from->y + at_most_30(down);
    caster->trail.next_point = (next + 1) % SPELL_SHOTS;

    /* to the left and upwards it is near at 8 dots too */
    bool near = across >= -NEAR && across < NEAR && down >= -NEAR && down < NEAR;

    if (near || !actor_in_play(target))
        trail_lands(caster);
}

/*
 * @routine C1:894D MagicTrailAim
 * WHAT IT DOES: The script of a trailing spell starts over: one more point is set, and MagicTrailTurn sets two more while it
 * runs.
 */
void MagicTrailAim(Actor *caster)
{
    caster->trail.frames_left = 5;
    MagicTrailPoint(caster);
}

/*
 * @routine C1:8A61 MagicTrailPrepare
 * WHAT IT DOES: Prepares a spell that comes at its target as a trail of three points, one behind the other: the first where
 * the effect is, the others 12 and 30 dots before it.
 * HOW: The original means to drop a second or third target that is the same as the first, but clears a byte that it sets
 * again at once: so a single target is hit three times.
 */
void MagicTrailPrepare(Actor *caster)
{
    enum { FIRST_GAP = 12, SECOND_GAP = 30 };
    Shot *shots = caster->shots;
    int way = caster->facing == FACING_UP || (caster->facing & FACES_LEFT) ? -1 : 1;

    caster->trail = (Trail){ .part = { { .first = 4 }, { .first = 2, .count = 1, .count_next = 1 }, { .count = 1, .count_next = 1 } } };
    MagicTrailTilesEmpty(caster);

    shots[1].x = caster->free_x;
    shots[2].x = caster->free_x;
    shots[0].y = shots[1].y;
    if (caster->facing == FACING_UP || caster->facing == FACING_DOWN) {
        shots[1].y = shots[0].y + way * FIRST_GAP;
        shots[2].y = shots[0].y + way * SECOND_GAP;
    } else {
        shots[1].x = shots[0].x + way * FIRST_GAP;
        shots[2].x = shots[0].x + way * SECOND_GAP;
    }
}

/*
 * @routine C1:8B26 MagicTrailTurn
 * WHAT IT DOES: One frame of a trailing spell: the pieces of its three pictures go on through the 16 places, and a new point
 * is set twice in a script.
 * HOW: How many pieces go on is handed from picture to picture, so that all do the same one after the other. Nothing happens
 * while the first has none.
 */
void MagicTrailTurn(Actor *caster)
{
    enum { PLACES_FOR_PIECES = 16 };
    Trail *trail = &caster->trail;

    if (trail->part[0].count == 0)
        return;
    for (int i = 0; i < SPELL_SHOTS; i++)
        trail->part[i].first = (trail->part[i].first + trail->part[i].count) % PLACES_FOR_PIECES;
    trail->part[2].count = trail->part[2].count_next;
    trail->part[2].count_next = trail->part[1].count;
    trail->part[1].count = trail->part[1].count_next;
    trail->part[1].count_next = trail->part[0].count;

    if (trail->frames_left == 0)
        return;
    trail->frames_left--;
    if (trail->frames_left == 0 || trail->frames_left == 2)
        MagicTrailPoint(caster);
}

/* The way of a shot to its target, brought to the first eighth of the circle: the quarter it is in, and there the longer and
   the shorter of the two distances. */
typedef struct WayToGo {
    u8 quarter;                         /* 0, 64, 128 or 192 */
    bool steep;                         /* it is in the second eighth of the quarter */
    int longer, shorter;
} WayToGo;

static WayToGo way_to_go(int across, int down)
{
    WayToGo way;
    int along, aside;                   /* along the side the quarter begins with, and away from it */

    if (across >= 0 && down >= 0) {
        way.quarter = 0x00;
        along = across;
        aside = down;
    } else if (down >= 0) {
        way.quarter = 0x40;
        along = down;
        aside = -across;
    } else if (across < 0) {
        way.quarter = 0x80;
        along = -across;
        aside = -down;
    } else {
        way.quarter = 0xC0;
        along = -down;
        aside = across;
    }
    way.steep = aside >= along;
    way.longer = way.steep ? aside : along;
    way.shorter = way.steep ? along : aside;
    return way;
}

/* The dots a shot goes one way in this frame: its speed times a sine, in eighths of a dot with what was left over. */
static int dots_along(u8 speed, u16 sine, bool back, u8 *rest)
{
    int eighths = (speed * (sine / 2) >> 8) + *rest;

    *rest = eighths & 0x0F;             /* a bit too much is kept: a whole dot can count twice */
    return back ? -(eighths >> 3) : eighths >> 3;
}

/*
 * @routine C1:8E93 MagicShotSteer
 * WHAT IT DOES: Turns a shot towards its target and moves it. False when it is there: less than 24 dots away both ways.
 * HOW: Below speed 0x20 it flies straight on. It takes the target's heading when it is at most 4 steps of 256 off to one side
 * or 5 to the other, else turns by 3 to 7 steps, more the nearer the target is. Only the low byte of the longer distance is
 * looked at, so that at 256 to 279 dots a shot is there, too.
 */
static bool MagicShotSteer(const Actor *caster, Shot *shot)
{
    enum { REACHED = 24, STEERS_FROM = 0x20, CLOSE = 5, TURN_LEAST = 3, SLOPE_MOST = 16 };
    const Actor *target = shot->target;
    WayToGo way = way_to_go(target->screen_x - (shot->x + caster->screen_x),
                            line_of(target) - (line_of(caster) + shot->y));
    u8 distance = (u8)way.longer;

    if (distance < REACHED)
        return false;

    if (shot->speed >= STEERS_FROM) {
        u8 slope = (u8)(way.shorter * 16 / distance);
        u8 aim = data.slope_angles[slope > SLOPE_MOST ? SLOPE_MOST : slope];
        int turn = (0xFF - distance) >> 5;

        if (turn < TURN_LEAST)
            turn = TURN_LEAST;
        aim = (way.steep ? aim ^ 0x3F : aim) | way.quarter;

        int off = (s8)(aim - shot->heading);

        if (off >= CLOSE)
            off = turn;
        else if (off < -CLOSE)
            off = -turn;
        shot->heading += off;
    }

    /* the sine and the cosine within the quarter; in the second and the fourth they change places */
    int at = (shot->heading & 0x3F) * 4;
    u16 sine = data.quarter_sine[at], cosine = data.quarter_sine[256 - at];
    bool changed = shot->heading & 0x40;
    bool left = ((shot->heading ^ shot->heading << 1) & 0x80) != 0;

    shot->x += dots_along(shot->speed, changed ? sine : cosine, left, &shot->rest_x);
    shot->y += dots_along(shot->speed, changed ? cosine : sine, (shot->heading & 0x80) != 0, &shot->rest_y);
    return true;
}

/*
 * @routine C1:8DDE MagicShotFly
 * WHAT IT DOES: One frame of the flight of one shot: it waits for its time, then flies faster and faster. When its target is
 * reached the spell lands and the shot is gone, or it flies on to the one the spell is thrown at. When the target is out of
 * play the shot is gone.
 */
static void MagicShotFly(Actor *caster, Shot *shot)
{
    if (shot->kind == 0)
        return;
    if (shot->wait != 0) {
        shot->wait--;
        return;
    }
    if (shot->speed < shot->top_speed)
        shot->speed += 2;
    if (shot->target == NULL || !actor_in_play(shot->target)) {     /* a boss's spell has no target when all heroes have fallen */
        shot->kind = 0;
        return;
    }
    if (MagicShotSteer(caster, shot))
        return;

    Actor *thrown_at = MagicSpellLand(caster, shot->target);

    if (thrown_at != NULL)
        shot->target = thrown_at;
    else
        shot->kind = 0;
}

/*
 * @routine C1:8DC5 MagicShotsFly
 * WHAT IT DOES: One frame of the flight of a spell's three shots. A trail is moved with its script instead.
 */
void MagicShotsFly(Actor *caster)
{
    if (caster->shots[0].kind == SPELL_TRAIL)
        return;
    for (int i = 0; i < SPELL_SHOTS; i++)
        MagicShotFly(caster, &caster->shots[i]);
}
