/*
 * script_run.h: the scripts of enemies, heroes who act by themselves, and people.
 *
 * Each kind of actor has a script (data.object_kinds[kind].script, a place in SET_ACTOR_SCRIPTS). It is a row of commands
 * (sprite/script_commands.h): tests, jumps, counters, choices of targets, until one gives the actor an order. The
 * order stands in a->order and a->order_values, and ObjectObeyScript carries it out.
 */
#ifndef SOM_SCRIPT_RUN_H
#define SOM_SCRIPT_RUN_H

#include "system/state.h"

/* a->order. What goes with it is in a->order_values. */
typedef enum ActorOrder {
    ORDER_NONE = 0x00,          /* the script was started over: nothing this time */
    ORDER_STAND = 0x01,
    ORDER_STRIKE = 0x02,
    ORDER_CHARGE_TOO = 0x03,    /* the same as ORDER_CHARGE; no script gives it */
    ORDER_VANISH = 0x04,
    ORDER_CHARGE = 0x06,        /* begins to charge the weapon */
    ORDER_END_CHARGE = 0x07,    /* gives the charge up */
    ORDER_POSE = 0x40,          /* [0] the animation */
    ORDER_CALL = 0x43,          /* [0] the kind of actor that is called */
    ORDER_CAST = 0x44,          /* [0] the animation; the spell in a->spell */
    ORDER_TURN_INTO = 0x81,     /* [1] the kind it turns into */
    ORDER_NOTHING = 0x82,       /* two bytes that nothing looks at; no script gives it */
    ORDER_SOUND = 0xC0,         /* three bytes for sound_send_short, [2] the side it is heard from; no script gives it */
    ORDER_WALK = 0xC1           /* [0] SIDE_ bits, [1] the animation, [2] the length, 0 for a turn on the spot */
} ActorOrder;

enum { SIDE_RIGHT = 1, SIDE_LEFT = 2, SIDE_DOWN = 4, SIDE_UP = 8 };

/* Two mistakes of the original make a script depend on where it is run from. Who asks for an actor's turn says so. */
typedef struct ScriptCall {
    bool after_animation;       /* run from ObjectAnimateNextDeed, not from ObjectAnimate: see walk_on_marks */
    bool nobody_on_screen;      /* the test for being on the screen fails for everybody. The original compares with sign
                                   after an older sum's overflow: for a hero this is bit 6 of g.party_gathering, for
                                   others what ObjectTurnRules and the animation before left (`v` in the reference).
                                   ActorScriptTargetMonster then judges the distance of actor 3 the wrong way round */
} ScriptCall;

/* The command to walk on the way one is moving was to tell left from right and up from down by the sign of the speed,
   but tests the speed against a number the big enemies' arithmetic left behind: where the two have a bit in common the
   way is left or up, else right or down. So an ordinary enemy who walks on after a step to the left often turns to the
   right. Which of four numbers it is follows from who has his turn: a hero 3; on a map with fights the enemies 1, 2, 1;
   on others the nine objects 2, 2, 2, 3, 3, 3, 2, 2, 2; and one less after an animation. */
enum {
    MARK_GUARD_HEIGHT,          /* 0xFF when half the height of the last guard's box laid out is negative, else 0 */
    MARK_PRODUCT_LOW,           /* bits 8 to 15 of the last product, quotient or place across */
    MARK_PRODUCT_MIDDLE,        /* bits 24 to 31 of the last one that has them, or bits 8 to 15 of a place down */
    MARK_PRODUCT_HIGH,          /* bits 40 to 47 of the last one that has them, or a hero's speed down */
    MARK_PRODUCT_REST,          /* bits 0 to 7 of the number of MARK_PRODUCT_LOW; not for this command, but for ActorOwnLoss */
    WALK_ON_MARKS
};
extern u8 walk_on_marks[WALK_ON_MARKS];     /* never cleared, not by a restart either */

/* For the big enemies' arithmetic: what a product or a quotient leaves behind. Give it the original's number, as a u32 or
   u64 also when it is negative. */
static inline void walk_on_mark_low(u32 number)
{
    walk_on_marks[MARK_PRODUCT_REST] = (u8)number;
    walk_on_marks[MARK_PRODUCT_LOW] = (u8)(number >> 8);
}
static inline void walk_on_mark_word(u32 number)            /* of two 16-bit numbers, or a 32-bit quotient */
{
    walk_on_mark_low(number);
    walk_on_marks[MARK_PRODUCT_MIDDLE] = (u8)(number >> 24);
}
static inline void walk_on_mark_long(uint64_t number)       /* of two 32-bit numbers */
{
    walk_on_mark_word((u32)number);
    walk_on_marks[MARK_PRODUCT_HIGH] = (u8)(number >> 40);
}

/* An actor's speed as the original has it: the size, and bit 7 to the left or upwards. */
static inline u8 walk_on_speed(int speed) { return (u8)(speed < 0 ? 0x80 | -speed : speed); }

/* Runs the script until it gives an order; one that gives none within 256 commands is started over. While a
   hero with a player runs (animation 2), the others only follow and their scripts stand still. */
void ActorScriptRun(Actor *a, ScriptCall call);

/* Starts the script of a kind from its beginning. A hero in a grave condition begins with the common script for it,
   and his values are worked out again. The kind need not be the one in his record. */
void ActorScriptStart(Actor *a, u8 kind);

/* Breaks in with one of the common scripts, after which the actor's own goes on where it was. */
typedef enum CommonScript {
    SCRIPT_HERO_SENT = 0,       /* the ring menu sends a hero against an enemy */
    SCRIPT_HERO_AILING = 1,
    SCRIPT_ENEMY_AILING = 2
} CommonScript;
void ActorScriptInterrupt(Actor *a, CommonScript which);

#endif
