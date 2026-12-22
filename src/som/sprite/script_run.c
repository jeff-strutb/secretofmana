/* Actor scripts: starting them, breaking in on them, and running them each time round. */
#include "som.h"

enum { ORDER_STAND = 0x01, ORDER_07 = 0x07, ORDER_POSE = 0x40, ORDER_WALK = 0xC1 };
enum { FIRST_RECORD = 0xE000, RECORD_SIZE = 0x0200, HEROES = 3, HEROES_END = 0xE600 };
enum { FLAG_FOLLOWING = 0x02 };                 /* in the script flags */
enum { SCRIPT_STACK = 0x0150, SCRIPT_STACK_DEPTH = 16 };
enum { KIND_RECORD_SIZE = 0x10, HERO_KINDS = 0x80 };
enum { GO_ON = 0xFF, REST = 0x00 };

/* An actor's offset is given in several forms; the scripts use the one from $E000 on. */
static u16 record_of(u16 actor)
{
    return (u16)((actor & 0x1FFF) | FIRST_RECORD);
}

/* Puts an actor's script at the start of the one for its kind, or `skip` bytes into it. */
static void start_script(u16 actor, u16 kind, u16 skip)
{
    u16 product;

    wr16(actor_first_target + actor, 0xFFFF);
    wr16(WRMPYA, W(kind, KIND_RECORD_SIZE));
    product = rd16(RDMPYL);
    wr16(actor_script_pos + actor, (u16)(rd16(kind_script + product) + skip));
    wr16(actor_script_counters + actor, 0);
    wr16(actor_script_flags + actor, 0);
    wr8(spark_steps_left + actor, 0);
    wr8(actor_script_depth + actor, 0);
}

/* True if a player's hero has the look and the state in which the others only follow. */
static bool player_leads(void)
{
    for (u8 left = HEROES; left != 0; left--) {
        struct r_a16_x16 hero = ActorOfPlayer(LO(HEROES - left));

        if (hero.x == 0) {
            continue;
        }
        if (rd8(hero_animation_now + hero.x) == 0x02 && rd8(effect_pictures_step + hero.x) == 0) {
            return true;
        }
    }
    return false;
}

/* True if one of the three heroes is in a condition that forbids it. */
static bool hero_in_trouble(void)
{
    u16 hero = FIRST_RECORD;

    for (u16 left = HEROES; left != 0; left--) {
        if ((rd16(actor_condition + hero) & 0xC57B) != 0) {
            return true;
        }
        hero = (u16)(hero + RECORD_SIZE);
    }
    return false;
}

/*
 * @routine C1:2457 ActorScriptHeroFollows
 * WHAT IT DOES: Keeps a hero's script from running while a player's hero has pose number 2:
 * the hero is given order 7, and from the second time on order 1.
 * HOW: It asks that no hero has any of the conditions $C57B, and that the hero of one of the
 * three players has 2 at $11 and 0 at $1C of his record. The hero's script is then put back
 * to its start, and a flag remembers that the first time is over. If not, the flag is cleared.
 * WAITS: no.
 * Entry: X, saved and not used; the hero's record. Exit: 0 if the hero has got his order,
 * $FF if his script is to run.
 */
u8 ActorScriptHeroFollows(u16 given, u16 hero)
{
    u8 flags;

    (void)given;
    if (hero_in_trouble() || !player_leads()) {
        flags = rd8(actor_script_flags + hero);
        wr8(actor_script_flags + hero, LO(flags & ~FLAG_FOLLOWING));
        return GO_ON;
    }
    flags = rd8(actor_script_flags + hero);
    (void)ActorScriptRestartKind(rd8(actor_kind + hero), hero);
    wr8(actor_order + hero, (flags & FLAG_FOLLOWING) != 0 ? ORDER_STAND : ORDER_07);
    flags = rd8(actor_script_flags + hero);
    wr8(actor_script_flags + hero, flags | FLAG_FOLLOWING);
    return REST;
}

/*
 * @routine C1:24D7 ActorScriptTurnRound
 * WHAT IT DOES: Turns a walk or a pose round to the opposite side while the actor has
 * condition bit 7.
 * HOW: Only for orders $C1 and $40. Of the four direction bits the pair for up and down and
 * the pair for left and right are each flipped if a bit of the pair is set.
 * WAITS: no.
 * Entry: the actor's record. Exit: nothing.
 */
void ActorScriptTurnRound(u16 actor)
{
    u8 order = rd8(actor_order + actor);
    u8 sides, flip = 0;

    if (order != ORDER_WALK && order != ORDER_POSE) {
        return;
    }
    if ((rd8(actor_condition + actor) & 0x80) == 0) {
        return;
    }
    sides = rd8(actor_order_way + actor);
    if ((sides & 0x0C) != 0) {
        flip = 0x0C;
        sides = rd8(actor_order_way + actor);
    }
    if ((sides & 0x03) != 0) {
        flip |= 0x03;
        sides = rd8(actor_order_way + actor);
    }
    wr8(actor_order_way + actor, sides ^ flip);
}

/*
 * @routine C1:251A ActorScriptStep
 * WHAT IT DOES: Carries out one command of an actor's script.
 * HOW: The command's byte is the number of a routine in the table at C1:2257.
 * WAITS: no.
 * Entry: the actor's record; the overflow flag, which two of the tests look at. Exit: A as
 * the command leaves it, low byte 0 if the script is to rest; the actor's record.
 */
struct r_a16_y16 ActorScriptStep(u16 actor, bool v)
{
    u16 at = rd16(actor_script_pos + actor);
    u16 command = (u16)((rd16(actor_scripts + at) & 0x00FF) << 1);

    return ActorScriptCommandTable(command, command, command, actor, v);
}

/*
 * @routine C1:2534 ActorScriptWalkAhead
 * WHAT IT DOES: Gives the actor a walk of five steps the way it looks, for a spell that
 * cannot be cast.
 * HOW: Order $C1 with the direction of the actor's facing, pose 0 and length 5.
 * WAITS: no.
 * Entry: the actor's record. Exit: nothing.
 */
void ActorScriptWalkAhead(u16 actor)
{
    wr8(actor_order + actor, ORDER_WALK);
    wr8(actor_order_way + actor, ActorFacingDirection(actor));
    wr8(actor_order_pose + actor, 0);
    wr8(actor_order_length + actor, 5);
}

/*
 * @routine C1:2552 ActorScriptRun
 * WHAT IT DOES: Runs an actor's script until it has an order for the actor.
 * HOW: A hero may get his order without his script. Else command after command is carried
 * out until one lets the script rest; after 256 of them the script is taken for a runaway and
 * started again. Then the order may be turned round, and a copy of it is kept.
 * WAITS: no.
 * Entry: the actor's record, with or without $E000; the overflow flag. Exit: the record from
 * $E000 on.
 */
u16 ActorScriptRun(u16 given, bool v)
{
    u16 actor = record_of(given);

    if (actor >= HEROES_END || ActorScriptHeroFollows(given, actor) != REST) {
        u8 steps = 0;                           /* 256 of them */

        for (;;) {
            struct r_a16_y16 done = ActorScriptStep(actor, v);

            actor = done.y;
            if (LO(done.a) == REST) {
                break;
            }
            steps--;
            if (steps == 0) {
                (void)ActorScriptRestart(done.a, actor);
                break;
            }
        }
    }
    ActorScriptTurnRound(actor);
    wr8(actor_order_last + actor, rd8(actor_order + actor));
    return actor;
}

/*
 * @routine C1:2599 ActorScriptHeroValues
 * WHAT IT DOES: Has a hero's values worked out again as his script starts.
 * HOW: Only for kinds $80 to $82, the heroes.
 * WAITS: no.
 * Entry: the actor's kind, the actor's record. Exit: A and Y as the call leaves them; for any
 * other kind the kind plus $80 in A's low byte, and the record.
 */
struct r_a16_y16 ActorScriptHeroValues(u16 kind, u16 actor)
{
    u8 hero = LO(kind + 0x80);

    if (hero < HEROES) {
        return StatusDoorActorUpdate(actor, actor);
    }
    return (struct r_a16_y16){ W(HI(kind), hero), actor };
}

/*
 * @routine C1:25B6 ActorScriptStart
 * WHAT IT DOES: Starts the script for an actor's kind.
 * HOW: The script's offset is in the 16-byte record of the kind, found with the hardware
 * multiplication. Targets, counters, flags and the stack of return offsets are cleared. A hero
 * in one of the conditions $5760 goes to the script for that first. His values are then
 * worked out again.
 * WAITS: no.
 * Entry: the kind, the actor's record with or without $E000. Exit: A and Y as the last call
 * leaves them.
 */
struct r_a16_y16 ActorScriptStart(u16 kind, u16 given)
{
    u16 actor = record_of(given);

    start_script(actor, kind, 0);
    if ((u16)(kind - HERO_KINDS) < HEROES && (rd16(actor_condition + actor) & 0x5760) != 0) {
        (void)ActorScriptInterrupt(1, actor);
    }
    return ActorScriptHeroValues(kind, actor);
}

/*
 * @routine C1:263C ActorScriptRestartKind
 * WHAT IT DOES: Puts an actor's script back to its beginning, behind the first three bytes.
 * HOW: As starting it, but the script's first command, which is for the first time alone, is
 * left out, and nothing else is done.
 * WAITS: no.
 * Entry: the kind, the actor's record with or without $E000. Exit: 0, and the record from
 * $E000 on.
 */
struct r_a16_y16 ActorScriptRestartKind(u16 kind, u16 given)
{
    u16 actor = record_of(given);

    start_script(actor, kind, 3);
    return (struct r_a16_y16){ 0, actor };
}

/*
 * @routine C1:2698 ActorScriptInterrupt
 * WHAT IT DOES: Sends an actor's script to one of the common scripts, from which it comes back
 * to where it was.
 * HOW: Puts the script's offset on the actor's stack of return offsets and takes the new one
 * from a table. If the stack is full after that, the script starts again from its beginning.
 * WAITS: no.
 * Entry: the number of the common script, the actor's record with or without $E000. Exit: A's
 * high byte is that of the new offset, or 0 after a fresh start; the record from $E000 on.
 */
struct r_a16_y16 ActorScriptInterrupt(u16 number, u16 given)
{
    u16 actor = record_of(given);
    u16 slot = (u16)(SCRIPT_STACK + ((rd16(actor_script_depth + actor) << 1) & 0x00FF));
    u16 to;
    u8 depth;

    wr16(AT(0x7E, slot) + actor, rd16(actor_script_pos + actor));
    to = rd16(common_scripts + LO(number << 1));
    wr16(actor_script_pos + actor, to);
    depth = LO(rd8(actor_script_depth + actor) + 1);
    if (depth >= SCRIPT_STACK_DEPTH) {
        return ActorScriptRestartKind(rd8(actor_kind + actor), actor);
    }
    wr8(actor_script_depth + actor, depth);
    return (struct r_a16_y16){ W(HI(to), depth), actor };
}
