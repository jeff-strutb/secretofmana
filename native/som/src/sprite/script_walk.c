/* The scripts of actors: walking towards somebody, away from him, or just on. */
#include "sprite/script_commands.h"

KEEP u8 walk_on_marks[WALK_ON_MARKS];

/* The order to walk to some sides; the animation and the length are at `rest` in the script. */
static ScriptEnd order_walk(Actor *a, u8 sides, const u8 *rest)
{
    a->order = ORDER_WALK;
    a->order_values[0] = sides;
    a->order_values[1] = rest[0];
    a->order_values[2] = rest[1];
    return REST;
}

static u8 sides_of(ActorDirection direction, u8 way)
{
    if (way == WAY_STRAIGHT)
        return direction.main_side;
    return way == WAY_SLANTING ? direction.both_sides : direction.sides;
}

/* The target a command names, first or second, while it is on the screen. */
static const Actor *target_of(const Actor *a, const ScriptStep *step)
{
    return step->command->which == 0 ? ActorTargetFirst(a) : ActorTargetSecond(a);
}

/*
 * @routine C1:19FE ActorScriptWalkToFirst
 * @routine C1:1A40 ActorScriptWalkToSecond
 * @routine C1:1B0E ActorScriptWalkToFirstStraight
 * @routine C1:1B98 ActorScriptWalkToFirstSlanting
 * WHAT IT DOES: Commands 0xE4, 0xE5, 0xBE and 0xFD: walks towards a target: one of eight ways, straight along the longer gap, or
 * always on a slant. Without a target the script goes on.
 */
ScriptEnd script_walk_to(Actor *a, const ScriptStep *step)
{
    const Actor *target = target_of(a, step);

    if (target == NULL)
        return GO_ON;
    return order_walk(a, sides_of(ActorDirectionTo(target, a), step->command->low), step->own);
}

/*
 * @routine C1:1A82 ActorScriptWalkFromFirst
 * @routine C1:1AC8 ActorScriptWalkFromSecond
 * @routine C1:1B51 ActorScriptWalkFromFirstStraight
 * @routine C1:1BDC ActorScriptWalkFromFirstSlanting
 * WHAT IT DOES: Commands 0xE6, 0xE7, 0xBF and 0xFE: the same away from a target.
 */
ScriptEnd script_walk_from(Actor *a, const ScriptStep *step)
{
    const Actor *target = target_of(a, step);

    if (target == NULL)
        return GO_ON;
    return order_walk(a, sides_of(ActorDirectionTo(a, target), step->command->low), step->own);
}

/*
 * @routine C1:1C8E ActorScriptWalk
 * WHAT IT DOES: Command 0xE0: walks to the sides the script gives.
 */
ScriptEnd script_walk(Actor *a, const ScriptStep *step)
{
    return order_walk(a, step->own[0], step->own + 1);
}

/* Which of walk_on_marks an actor's turn finds: see script_run.h. */
static u8 mark_met(const Actor *a, ScriptCall call)
{
    int number = actor_number(a);
    int mark;

    if (number < HEROES)
        mark = MARK_PRODUCT_HIGH;
    else if (g.map_has_fights)
        mark = number == HEROES + 1 ? MARK_PRODUCT_MIDDLE : MARK_PRODUCT_LOW;
    else
        mark = number >= 6 && number < 9 ? MARK_PRODUCT_HIGH : MARK_PRODUCT_MIDDLE;
    return walk_on_marks[mark - (call.after_animation ? 1 : 0)];
}

/*
 * @routine C1:1C24 ActorScriptWalkOn
 * WHAT IT DOES: Command 0xE3: walks on the way the actor is moving, or facing if it stands still. An original mistake often
 * makes that another way: see walk_on_marks.
 */
ScriptEnd script_walk_on(Actor *a, const ScriptStep *step)
{
    u8 mark = mark_met(a, step->call);
    u8 sides = 0;

    if (a->speed_x != 0)
        sides |= walk_on_speed(a->speed_x) & mark ? SIDE_LEFT : SIDE_RIGHT;
    if (a->speed_y != 0)
        sides |= walk_on_speed(a->speed_y) & mark ? SIDE_UP : SIDE_DOWN;
    return order_walk(a, sides != 0 ? sides : ActorFacingDirection(a), step->own);
}

/*
 * @routine C1:2534 ActorScriptWalkAhead
 * WHAT IT DOES: Walks on the way the actor faces, with animation 0 and a length of 5.
 */
void ActorScriptWalkAhead(Actor *a)
{
    static const u8 rest[] = { 0, 5 };

    order_walk(a, ActorFacingDirection(a), rest);
}
