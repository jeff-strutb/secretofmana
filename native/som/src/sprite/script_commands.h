/*
 * script_commands.h: the commands of the actors' scripts, for the files that carry them out.
 *
 * SET_ACTOR_SCRIPTS holds the scripts as they were: a byte for the command, its own bytes, and for a test the jump that
 * is taken when it does not hold. A jump counts from the byte behind it: one byte with bit 7 set and seven bits with
 * sign, or two bytes, the high one first, fifteen bits with sign. Changed by the converter is only the place a call
 * leads to: u16le, an offset in the set. So all bytes stay where they were, and the jumps are right.
 */
#ifndef SOM_SCRIPT_COMMANDS_H
#define SOM_SCRIPT_COMMANDS_H

#include "sprite/actor_sight.h"
#include "sprite/script_run.h"

typedef struct ScriptCommand ScriptCommand;

/* A command being carried out. a->script_at has already moved on behind the command's own bytes. */
typedef struct ScriptStep {
    const ScriptCommand *command;
    const u8 *own;              /* its own bytes, behind the command's number */
    ScriptCall call;
} ScriptStep;

/* Does the test hold? The script goes on then, and jumps if not. */
typedef bool (*ScriptTest)(Actor *a, const ScriptStep *step);

/* GO_ON: the next command follows at once. REST: the script stops here until the actor's next turn. */
typedef enum ScriptEnd { REST, GO_ON } ScriptEnd;
typedef ScriptEnd (*ScriptDeed)(Actor *a, const ScriptStep *step);

/* A line of the table of 256 commands: a test or a deed, and what tells it from the others of its family. */
struct ScriptCommand {
    ScriptTest test;
    ScriptDeed deed;
    u8 own_bytes;               /* how many bytes of its own follow the number, a test's jump not counted */
    u8 which;                   /* counter 0 to 3, target 0 or 1, or the group that is searched */
    u8 low, high;               /* the nearest and the farthest ring that count, or what the family says */
};
extern const ScriptCommand script_commands[256];

/* The actor with a number that stands in a script or is remembered as a target. Others than 0 to 11 end the run with a
   message: no script has one. */
Actor *script_actor(int number);

/* ---- in script_run.c ---- */

ScriptEnd ActorScriptRestart(Actor *a, const ScriptStep *step);     /* from its beginning, and nothing this time */
ScriptEnd ActorScriptCall(Actor *a, const ScriptStep *step);
ScriptEnd ActorScriptReturn(Actor *a, const ScriptStep *step);

/* ---- in script_values.c ---- */

bool script_if_bits_clear(Actor *a, const ScriptStep *step);        /* own bytes: whose value, which one, a number */
bool script_if_bits_set(Actor *a, const ScriptStep *step);
bool script_if_at_least(Actor *a, const ScriptStep *step);
bool script_if_at_most(Actor *a, const ScriptStep *step);
bool script_if_word_bits_clear(Actor *a, const ScriptStep *step);   /* the same with a number of two bytes */
bool script_if_word_bits_set(Actor *a, const ScriptStep *step);
bool script_if_word_at_least(Actor *a, const ScriptStep *step);
bool script_if_word_at_most(Actor *a, const ScriptStep *step);
ScriptEnd script_set_bits(Actor *a, const ScriptStep *step);
ScriptEnd script_keep_bits(Actor *a, const ScriptStep *step);
ScriptEnd script_set_value(Actor *a, const ScriptStep *step);
bool script_if_on_screen(Actor *a, const ScriptStep *step);         /* own byte: who */
bool script_if_off_screen(Actor *a, const ScriptStep *step);
bool script_if_moved(Actor *a, const ScriptStep *step);
bool script_if_not_moved(Actor *a, const ScriptStep *step);
ScriptEnd script_keep_place(Actor *a, const ScriptStep *step);
bool script_if_charge_wanted(Actor *a, const ScriptStep *step);     /* own byte: 0 for charged far enough, else for not */

/* ---- in script_orders.c ---- */

ScriptEnd script_order_plain(Actor *a, const ScriptStep *step);     /* the order is in `which`, its values are its own bytes */
ScriptEnd script_order_sound(Actor *a, const ScriptStep *step);
ScriptEnd script_strike(Actor *a, const ScriptStep *step);
ScriptEnd script_strike_plain(Actor *a, const ScriptStep *step);
ScriptEnd script_strike_with(Actor *a, const ScriptStep *step);     /* own byte: the charge */
ScriptEnd script_order_charge(Actor *a, const ScriptStep *step);
ScriptEnd script_end_charge(Actor *a, const ScriptStep *step);
ScriptEnd script_set_charge(Actor *a, const ScriptStep *step);
ScriptEnd script_charge_from_counter(Actor *a, const ScriptStep *step);
ScriptEnd script_swap_weapon(Actor *a, const ScriptStep *step);
ScriptEnd script_cast_on_second(Actor *a, const ScriptStep *step);  /* own bytes: animation, spell */
ScriptEnd script_cast_on_side(Actor *a, const ScriptStep *step);
ScriptEnd script_chest_spring(Actor *a, const ScriptStep *step);

/* ---- in script_walk.c ---- */

/* How a way to walk is taken from the direction of a target. */
typedef enum WalkWay { WAY_OF_EIGHT, WAY_STRAIGHT, WAY_SLANTING } WalkWay;

ScriptEnd script_walk(Actor *a, const ScriptStep *step);            /* own bytes: sides, animation, length */
ScriptEnd script_walk_to(Actor *a, const ScriptStep *step);         /* own bytes: animation, length; low: a WalkWay */
ScriptEnd script_walk_from(Actor *a, const ScriptStep *step);
ScriptEnd script_walk_on(Actor *a, const ScriptStep *step);
void ActorScriptWalkAhead(Actor *a);        /* a little the way it looks, for a spell that cannot be cast */

/* Whose value the first byte of a command on values means; below SELF it is an actor's number. */
enum { WHOSE_SELF = 0x80, WHOSE_FIRST_TARGET = 0x81, WHOSE_SECOND_TARGET = 0x82, WHOSE_PARTY = 0xFF /* no actor's: the
                                   hero's fighting way */ };

/* What the second byte means: all the values that the scripts of the two versions speak of. tools/formats/scripts_1.py
   has the same list and lets no other pass. */
typedef enum ScriptField {
    FIELD_KIND = 0x00,
    FIELD_LEVEL = 0x01,
    FIELD_HIT_POINTS = 0x02,            /* also its low byte alone; the high one is the next */
    FIELD_HIT_POINTS_HIGH = 0x03,
    FIELD_HIT_POINTS_MOST_LOW = 0x04,
    FIELD_MAGIC_POINTS = 0x06,
    FIELD_CONDITION = 0x10,
    FIELD_CONDITION_HIGH = 0x11,
    FIELD_WEAPON_AILMENTS = 0x19,
    FIELD_WEAPON_MAGIC_LEFT = 0x1D,
    FIELD_GUARDED_AILMENTS = 0x2A,
    FIELD_GUARDED_AILMENTS_HIGH = 0x2B,
    FIELD_FIRST_TARGET = 0x2C,
    FIELD_WEAPON_MAGIC = 0x2E,          /* and in the high digit the sure criticals */
    FIELD_SHIELDS = 0x31,
    FIELD_WALL_COUNT = 0x38,
    FIELD_EVADE_MAGIC_TIME = 0x3B,
    FIELD_WALL_POINTS = 0x3D,
    FIELD_CHEST_OUTCOME = 0x48,
    FIELD_WEAPON_TYPE = 0x64,           /* and in bit 7 whether it is the second weapon */
    FIELD_NAME = 0x67,
    FIELD_RECHARGE = 0x6D,
    FIELD_FIGHTING_WAY = 0x73           /* only with WHOSE_PARTY */
} ScriptField;

#endif
