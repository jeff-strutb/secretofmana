/* Actor scripts: a place kept to see whether the actor has moved, who is on the screen, and
   whether a hero's weapon is charged as far as it should be. */
#include "som.h"

/* The part of the screen an actor counts as being on. */
enum { SCREEN_LEFT = 0x0008, SCREEN_RIGHT = 0x00F8, SCREEN_TOP = 0x0008, SCREEN_BOTTOM = 0x00D8 };

/* The compiler's signed compare: the sign of the difference against the overflow flag. It is
   made after a CMP, which does not set that flag, so `v` is whatever was left in it. */
static bool below(u16 value, u16 limit, bool v)
{
    return (((u16)(value - limit) & 0x8000) != 0) != v;
}

static bool above(u16 value, u16 limit, bool v)
{
    return value != limit && !below(value, limit, v);
}

/* True if the actor stands where it stood when the place was kept. */
static bool still_there(u16 actor)
{
    u16 across = rd16(actor_x + actor);
    u16 line;

    if (across != rd16(actor_kept_x + actor)) {
        return false;
    }
    line = ActorSeenLineSelf(actor);
    return line == rd16(actor_kept_line + actor);
}

/* True if the actor a script command names is on the screen. */
static bool on_screen(u16 given, u16 actor, bool v)
{
    u16 who = ActorScriptFindValue(given, actor) & 0xFE00;
    u16 across = rd16(actor_x + who);
    u16 line;

    if (below(across, SCREEN_LEFT, v) || above(across, SCREEN_RIGHT, v)) {
        return false;
    }
    line = ActorSeenLineOther(who);
    return !below(line, SCREEN_TOP, v) && !above(line, SCREEN_BOTTOM, v);
}

/*
 * @routine C1:214D ActorScriptIfMoved
 * WHAT IT DOES: Script command $9D. Tests that the actor has moved since the script last kept
 * its place.
 * HOW: Compares the place across, then the line on the screen, with those kept. If both are
 * the same the script jumps.
 * WAITS: no.
 * Entry: the actor's record. Exit: $FFFF, the script goes on.
 */
u16 ActorScriptIfMoved(u16 actor)
{
    return still_there(actor) ? ActorScriptJumpAt1(actor) : ActorScriptSkipJumpAt1(actor);
}

/*
 * @routine C1:2168 ActorScriptIfNotMoved
 * WHAT IT DOES: Script command $9E. Tests that the actor stands where the script last kept
 * its place.
 * HOW: Compares the place across, then the line on the screen, with those kept. If one
 * differs the script jumps.
 * WAITS: no.
 * Entry: the actor's record. Exit: $FFFF, the script goes on.
 */
u16 ActorScriptIfNotMoved(u16 actor)
{
    return still_there(actor) ? ActorScriptSkipJumpAt1(actor) : ActorScriptJumpAt1(actor);
}

/*
 * @routine C1:2183 ActorScriptKeepPlace
 * WHAT IT DOES: Script command $9F. Keeps the actor's place, to test later whether it moved.
 * HOW: Stores the place across and the line on the screen, which is the place down less the
 * height.
 * WAITS: no.
 * Entry: the actor's record. Exit: $FFFF, the script goes on with its next command.
 */
u16 ActorScriptKeepPlace(u16 actor)
{
    wr16(actor_kept_x + actor, rd16(actor_x + actor));
    wr16(actor_kept_line + actor, ActorSeenLineSelf(actor));
    return ActorScriptAdvance1(actor);
}

/*
 * @routine C1:2194 ActorScriptIfOnScreen
 * WHAT IT DOES: Script command $5F. Tests that the actor named in the script is on the
 * screen: 8 to $F8 across and 8 to $D8 down.
 * HOW: Finds the actor's record from a value in it and compares its place, signed. If it is
 * outside the script jumps. Original bug: the signed compares look at the overflow flag,
 * which a compare does not set, so with that flag left set by older sums the answers turn
 * round.
 * WAITS: no.
 * Entry: X, not used; the actor's record; the overflow flag. Exit: $FFFF, the script goes on.
 */
u16 ActorScriptIfOnScreen(u16 given, u16 actor, bool v)
{
    return on_screen(given, actor, v) ? ActorScriptSkipJumpAt2(actor) : ActorScriptJumpAt2(actor);
}

/*
 * @routine C1:21DD ActorScriptIfOffScreen
 * WHAT IT DOES: Script command $60. Tests that the actor named in the script is not on the
 * screen.
 * HOW: As the test for being on it, bug and all, with the two ways exchanged.
 * WAITS: no.
 * Entry: X, not used; the actor's record; the overflow flag. Exit: $FFFF, the script goes on.
 */
u16 ActorScriptIfOffScreen(u16 given, u16 actor, bool v)
{
    return on_screen(given, actor, v) ? ActorScriptJumpAt2(actor) : ActorScriptSkipJumpAt2(actor);
}

/*
 * @routine C1:2226 ActorScriptIfChargeWanted
 * WHAT IT DOES: Script command $F2. Tests whether a hero's weapon is charged as far as the
 * player has set for him. With 0 in the script the test holds if it is, with any other number
 * if it is not.
 * HOW: The charge wanted is kept for each hero, and compared with the one for his next
 * strike. If the test does not hold the script jumps.
 * WAITS: no.
 * Entry: the hero's record. Exit: $FFFF, the script goes on.
 */
u16 ActorScriptIfChargeWanted(u16 hero)
{
    u8 wanted = rd8(hero_charge_wanted + ((hero & 0x0600) >> 9));
    u16 at = rd16(actor_script_pos + hero);
    u8 short_of_it = rd8(actor_script_byte_1 + at);
    bool charged = wanted <= rd8(actor_strike_charge + hero);

    return charged == (short_of_it == 0) ? ActorScriptSkipJumpAt2(hero) : ActorScriptJumpAt2(hero);
}
