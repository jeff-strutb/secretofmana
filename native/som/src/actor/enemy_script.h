/*
 * enemy_script.h: the great enemies that play scripts, and the form of those scripts.
 *
 * SET_ENEMY_SCRIPTS holds, as the converter leaves them:
 *   a script     bytes: the numbers of steps, 0xFF at the end
 *   a step       a row of commands: a byte (EnemyCommand), then its operands, 0xFF at the end
 *   step table   for each step of a kind the offset of its row, u16le
 * SET_ENEMY_KINDS holds an EnemyKind for each kind of great enemy; data.enemy_descriptions has their offsets.
 */
#ifndef SOM_ACTOR_ENEMY_SCRIPT_H
#define SOM_ACTOR_ENEMY_SCRIPT_H

#include "actor/boss_fields.h"
#include "data/data.h"
#include "system/state.h"

/* What a step can order. Routines are numbers (data_routine_name). No step of either version uses 7 to 9 and 11 to 13. */
typedef enum EnemyCommand {
    COMMAND_ANIMATION,                  /* u16 animation */
    COMMAND_SPEED,                      /* boss.speed_x, speed_y and rise: s32le each */
    COMMAND_MOVEMENT,                   /* u16 ActorRoutine that moves it each frame */
    COMMAND_STEP_ROUTINE,               /* u16 ActorRoutine run in each frame of the step */
    COMMAND_CONDITION,                  /* u16 ActorTest that says when the step is over */
    COMMAND_TIME,                       /* u16 frames the step lasts at most */
    COMMAND_MIRROR_ACROSS,
    COMMAND_MIRROR_DOWN,
    COMMAND_TURN_ACROSS,
    COMMAND_TURN_DOWN,
    COMMAND_PLAIN_ACROSS,
    COMMAND_PLAIN_DOWN,
    COMMAND_WEAPON_IN_HAND,             /* u16 weapon, without its values (EnemyCommandSetE3) */
    COMMAND_SHADOW,                     /* u16 size, 0 for none */
    COMMAND_SPELL,                      /* u8 spell, u8 SpellWhom: let go when the step is over */
    COMMAND_SPELL_ACTOR,                /* u8 spell, s8 across, s8 down from the enemy: its picture goes off at once */
    COMMAND_CALL,                       /* u16 ActorRoutine, run once */
    COMMAND_SET_FIELD,                  /* u16 BossField, u16 value: ActorSetField */
    COMMAND_MESSAGE,                    /* u8 number, u8 order: ActorAskForMessage */
    COMMAND_WEAPON,                     /* u16 weapon, with the values that go with it */
    COMMAND_SOUND,                      /* u16 sound */
    COMMAND_GO_ON_AT,                   /* u16 offset of the row to go on with */
    ENEMY_COMMANDS,
    COMMAND_END = 0xFF
} EnemyCommand;

/* What a kind of great enemy is made from. Routines are numbers, 0 for none; scripts are offsets. */
typedef struct EnemyKind {
    u16le look;                         /* how it is made and drawn */
    u16le flags;                        /* boss.flags */
    u16le start_routine;                /* ActorRoutine */
    u16le move_choice, attack_choice, struck_choice;    /* ActorChoice */
    u16le first_script, struck_script;
    u16le step_table;
    u16le shadow_size;
    u16le vanish_routine;               /* ActorRoutine */
    s16le burst_offset;
    u16le end_routines[6];              /* ActorTest: its own end, all 0 for the common one */
} EnemyKind;

/* boss.mood */
enum { MOOD_ATTACK, MOOD_MOVE, MOOD_STRUCK };

Actor *EnemyMakeFromDescription(int kind);  /* NULL when no actor is free */
bool EnemyUpdate(Actor *a);                 /* their state routine; true when the enemy is over */
void EnemySetUpStep(Actor *a, int step);    /* enemy_commands.c: carries out the commands of a step */

/* For a routine that a step calls: the script goes on one step further. (The reference counts script_place_next up.) */
void EnemySkipNextStep(Actor *a);

bool EnemyHasFallen(const Actor *a);        /* it has no hit points left */

/* conditions for the end of a step, named by the data */
bool EnemyMayGoOn(Actor *a);                /* nothing is shown over it any more, or it has waited long enough */
bool EnemyStepUntilStrike(Actor *a);        /* the mark in boss.second_mark, which it clears */
bool EnemyStepUntilLanded(Actor *a);        /* it has come down to the ground */

/* ---- spells and messages (enemy_commands.c) ---- */
typedef enum SpellWhom { FOR_ONE_HERO, FOR_ALL_HEROES, FOR_ITSELF, FOR_ALL_ENEMIES } SpellWhom;
/* Writes a spell and its targets into an enemy's record; the hero is the one in boss.nearest_hero. */
void EnemyPrepareSpell(Actor *a, int spell, SpellWhom whom);

/* An order for the screen as a whole, not carried out while g.actor_messages_off: 0x8B shakes it down and 0x8C across, 0x8A
   ends that, 0xBC with a number shakes it for a time. */
void ActorAskForMessage(u8 order, u8 number);

#endif
