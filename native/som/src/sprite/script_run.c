/* The scripts of actors: starting one, breaking in on it, and running it each time round. */
#include "sprite/script_run.h"

#include "data/data.h"
#include "engine/objects.h"
#include "menu/actor_values.h"
#include "sprite/script_commands.h"

enum { STEPS_AT_MOST = 256 };       /* commands in one turn: a script that has given no order by then is a runaway */
enum { FIRST_COMMAND = 3 };         /* its bytes: it is for the first time alone, and left out when a script starts over */
enum { RETURNS = 16 };              /* the last place is filled but not kept */

static void script_begin(Actor *a, u8 kind)
{
    a->turn_targets[0] = ACTOR_NOBODY;
    a->turn_targets[1] = ACTOR_NOBODY;
    a->script_at = data_at(SET_ACTOR_SCRIPTS, data.object_kinds[kind].script);
    for (int i = 0; i < 4; i++)
        a->script_counters[i] = 0;
    a->charge_ordered = false;
    a->follows = false;
    a->script_depth = 0;
}

/*
 * @routine C1:263C ActorScriptRestartKind
 * WHAT IT DOES: Puts an actor's script back to its beginning, behind the first three bytes.
 * HOW: They are a call for the first time alone. But eight scripts begin with a longer command, and these start over inside
 * it: the seven for chests (kinds 0xF9 to 0xFF) at a byte that starts them over again, so that such a chest does nothing any
 * more; for the one of kinds 0x54 and 0x83 see script_if_off_screen.
 */
static void ActorScriptRestartKind(Actor *a)
{
    script_begin(a, a->kind);
    a->script_at += FIRST_COMMAND;
}

/*
 * @routine C1:0100 ActorScriptRestart
 * WHAT IT DOES: Starts the actor's script from its beginning and lets the actor do nothing this time.
 * HOW: It serves the 40 commands that stand for nothing, and a call or a return that goes too deep.
 */
ScriptEnd ActorScriptRestart(Actor *a, const ScriptStep *step)
{
    (void)step;
    ActorScriptRestartKind(a);
    a->order = ORDER_NONE;
    return REST;
}

/*
 * @routine C1:02B7 ActorScriptCall
 * WHAT IT DOES: Command 0xFF: calls another piece of script.
 */
ScriptEnd ActorScriptCall(Actor *a, const ScriptStep *step)
{
    a->script_returns[a->script_depth] = a->script_at;
    a->script_at = data_at(SET_ACTOR_SCRIPTS, data_u16(step->own));
    if (a->script_depth + 1 >= RETURNS)
        return ActorScriptRestart(a, step);
    a->script_depth++;
    return GO_ON;
}

/*
 * @routine C1:02F8 ActorScriptReturn
 * WHAT IT DOES: Command 0: goes back behind the call that led here. Without one the script starts from its beginning.
 */
ScriptEnd ActorScriptReturn(Actor *a, const ScriptStep *step)
{
    if (a->script_depth == 0)
        return ActorScriptRestart(a, step);
    a->script_depth--;
    a->script_at = a->script_returns[a->script_depth];
    return GO_ON;
}

/*
 * @routine C1:2698 ActorScriptInterrupt
 * @routine C1:0024 ActorDoorScriptInterrupt
 * WHAT IT DOES: Sends an actor's script to one of the common scripts, from which it comes back to where it was.
 * HOW: As a call. If that goes too deep, the script starts from its beginning, but the order stays.
 */
void ActorScriptInterrupt(Actor *a, CommonScript which)
{
    a->script_returns[a->script_depth] = a->script_at;
    a->script_at = data_at(SET_ACTOR_SCRIPTS, data.common_scripts[which]);
    if (a->script_depth + 1 >= RETURNS)
        ActorScriptRestartKind(a);
    else
        a->script_depth++;
}

/*
 * @routine C1:25B6 ActorScriptStart
 * @routine C1:0020 ActorDoorScriptStart
 * @routine C1:2599 ActorScriptHeroValues
 * WHAT IT DOES: Starts the script for a kind of actor; for a hero his values are then worked out again.
 */
void ActorScriptStart(Actor *a, u8 kind)
{
    enum { FIRST_HERO_KIND = 0x80 };
    enum {
        AILMENTS_FIRST = AILMENT_FROZEN | AILMENT_PETRIFIED | AILMENT_BALLOON | AILMENT_TINY | AILMENT_BARREL
            | AILMENT_MOOGLE | AILMENT_ON_FIRE
    };
    bool hero = kind >= FIRST_HERO_KIND && kind < FIRST_HERO_KIND + HEROES;

    script_begin(a, kind);
    if (hero && (a->condition & AILMENTS_FIRST))
        ActorScriptInterrupt(a, SCRIPT_HERO_AILING);
    if (hero)
        StatusActorUpdate(a);
}

/* ---- one command ---- */

/*
 * @routine C1:01F7 ActorScriptSkipJump
 * @routine C1:0213 ActorScriptSkipJumpAt1
 * @routine C1:021B ActorScriptSkipJumpAt2
 * @routine C1:022E ActorScriptSkipJumpAt4
 * @routine C1:0239 ActorScriptSkipJumpAt5
 * WHAT IT DOES: Goes on behind a jump that is not wanted: one byte when its top bit is set, otherwise two.
 */
static void ActorScriptSkipJump(Actor *a)
{
    a->script_at += *a->script_at & 0x80 ? 1 : 2;
}

/*
 * @routine C1:0245 ActorScriptTakeJump
 * @routine C1:0285 ActorScriptJumpAt1
 * @routine C1:028D ActorScriptJumpAt2
 * @routine C1:02A0 ActorScriptJumpAt4
 * @routine C1:02AB ActorScriptJumpAt5
 * WHAT IT DOES: Jumps by the distance the script is at.
 * HOW: It counts from the byte behind it: seven bits with sign, or fifteen, the high ones first.
 */
static void ActorScriptTakeJump(Actor *a)
{
    const u8 *at = a->script_at;
    int distance, bytes;

    if (at[0] & 0x80) {
        distance = at[0] & 0x7F;
        distance -= distance & 0x40 ? 0x80 : 0;
        bytes = 1;
    } else {
        distance = at[0] << 8 | at[1];
        distance -= distance & 0x4000 ? 0x8000 : 0;
        bytes = 2;
    }
    a->script_at = at + bytes + distance;
}

/*
 * @routine C1:251A ActorScriptStep
 * @routine C1:0111 ActorScriptAdvanceStop
 * @routine C1:0121 ActorScriptAdvance1
 * @routine C1:012B ActorScriptAdvance2
 * @routine C1:014B ActorScriptAdvance4
 * WHAT IT DOES: Carries out one command of an actor's script.
 */
static ScriptEnd ActorScriptStep(Actor *a, ScriptCall call)
{
    const ScriptCommand *command = &script_commands[*a->script_at];
    ScriptStep step = { command, a->script_at + 1, call };

    a->script_at += 1 + command->own_bytes;
    if (command->test == NULL)
        return command->deed(a, &step);
    if (command->test(a, &step))
        ActorScriptSkipJump(a);
    else
        ActorScriptTakeJump(a);
    return GO_ON;
}

/* ---- a turn ---- */

/* Whether the hero of a player runs. */
static bool player_runs(void)
{
    enum { ANIMATION_RUNS = 2, PLAYERS = 3 };

    for (int player = 0; player < PLAYERS; player++) {
        const Actor *hero = ActorOfPlayer(player);

        if (hero != NULL && hero->animation == ANIMATION_RUNS && hero->deed == DEED_NONE)
            return true;
    }
    return false;
}

static bool hero_in_trouble(void)
{
    enum {
        TROUBLES = AILMENTS_DOWN | AILMENT_SLOWED | AILMENT_ASLEEP | AILMENT_FROZEN | AILMENT_PETRIFIED | AILMENT_BALLOON
            | AILMENT_BARREL | AILMENT_ON_FIRE | AILMENT_DEAD
    };

    for (int i = 0; i < HEROES; i++) {
        if (g.actors[i].condition & TROUBLES)
            return true;
    }
    return false;
}

/*
 * @routine C1:2457 ActorScriptHeroFollows
 * WHAT IT DOES: Keeps a hero's script from running while the hero of a player runs and nobody is in trouble. The first
 * time he gives up a charge that is under way, then he stands, and his script is put back to its start. True if he follows.
 */
static bool ActorScriptHeroFollows(Actor *hero)
{
    bool followed = hero->follows;

    if (hero_in_trouble() || !player_runs()) {
        hero->follows = false;
        return false;
    }
    ActorScriptRestartKind(hero);
    hero->order = followed ? ORDER_STAND : ORDER_END_CHARGE;
    hero->follows = true;
    return true;
}

/*
 * @routine C1:24D7 ActorScriptTurnRound
 * WHAT IT DOES: Turns a walk round to the opposite side while the actor is confused.
 * HOW: The pair of bits for up and down and the pair for left and right are each turned over if a bit of the pair is set. An
 * original mistake: the same is done to the animation of an order to pose, which stands in the same place.
 */
static void ActorScriptTurnRound(Actor *a)
{
    enum { ALONG = SIDE_DOWN | SIDE_UP, ACROSS = SIDE_RIGHT | SIDE_LEFT };
    u8 sides = a->order_values[0];

    if ((a->order != ORDER_WALK && a->order != ORDER_POSE) || !(a->condition & AILMENT_CONFUSED))
        return;
    if (sides & ALONG)
        a->order_values[0] ^= ALONG;
    if (sides & ACROSS)
        a->order_values[0] ^= ACROSS;
}

/*
 * @routine C1:2552 ActorScriptRun
 * @routine C1:0028 ActorDoorScriptRun
 * WHAT IT DOES: Runs an actor's script until it has an order for the actor.
 */
void ActorScriptRun(Actor *a, ScriptCall call)
{
    if (!actor_is_hero(a) || !ActorScriptHeroFollows(a)) {
        int steps = 0;

        while (steps < STEPS_AT_MOST && ActorScriptStep(a, call) == GO_ON)
            steps++;
        if (steps == STEPS_AT_MOST)
            ActorScriptRestart(a, NULL);
    }
    ActorScriptTurnRound(a);
}
