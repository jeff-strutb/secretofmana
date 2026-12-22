/* enemy_commands.c: the commands that set up one step of a great enemy's script, and the spells such a step can cast. */
#include "actor/enemy_script.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "actor/actor.h"
#include "actor/actor_tiles.h"
#include "actor/color_sets.h"
#include "actor/holder_enemy.h"
#include "actor/magic_shows.h"
#include "actor/routines.h"
#include "audio/orders.h"
#include "engine/object_orders.h"
#include "engine/objects.h"
#include "menu/actor_values.h"

/*
 * @routine C2:33BE EnemyMakeSpellActor
 * WHAT IT DOES: Makes the actor that shows an enemy's spell flying or striking, x and y from the enemy, less half its height.
 */
void EnemyMakeSpellActor(Actor *caster, int spell, int target, int x, int y)
{
    enum { SPELL_LOOK = LOOK_STORE_TILES | LOOK_HELPER | LOOK_ANIMATED | 0x0200 | LOOK_OWN_LINE, SPELL_SET = 15 };
    ActorTest routine = actor_test(data_routine_name(data.spell_actor_routines[spell]));
    Actor *a = ActorMake(routine, (caster->boss.look & LOOK_SCROLLS) | SPELL_LOOK);
    MagicShowOwn *own;

    if (a == NULL)
        return;
    set_whole(&a->boss.place_x, (s16)(whole(caster->boss.place_x) + x));
    set_whole(&a->boss.place_y, (s16)(whole(caster->boss.place_y) + y - ((u16)whole(caster->boss.altitude) >> 1)));
    a->boss.owner = caster;
    own = magic_own(a);
    own->target = &g.actors[target & 3];                        /* 4, all of them, begins with the first */
    own->aim = (u8)target;
    own->spell = (u8)spell;
    EffectUnpackPieces(spell);
    own->first_colours = (u8)data.spell_actor_animations[spell];
    EffectColorsCopy(own->first_colours, SPELL_SET);
}

/*
 * @routine C2:3963 ActorAskForMessage
 * WHAT IT DOES: Gives an order that counts for the screen as a whole, unless these are turned off.
 */
void ActorAskForMessage(u8 order, u8 number)
{
    if (g.actor_messages_off)
        return;
    ObjectColoursOrder(&g.actors[BOY], order, number);          /* such an order does not look at the object */
}

/* Lists as a spell's targets those of three actors that are in play and have not fallen. */
static void list_targets(Actor *a, int first)
{
    a->spell_target_count = 0;
    for (int i = first; i < first + 3; i++) {
        if (g.actors[i].state == ACTOR_IN_PLAY && !(g.actors[i].condition & AILMENT_DEAD))
            a->spell_targets[a->spell_target_count++] = (u8)(i + 1);
    }
}

/*
 * @routine C2:396D EnemyPrepareSpell
 * WHAT IT DOES: Writes a spell and its targets into an enemy's record.
 */
void EnemyPrepareSpell(Actor *a, int spell, SpellWhom whom)
{
    a->spell = (u8)spell;
    a->spell_spirit = 0;
    memset(a->spell_targets, 0, sizeof(a->spell_targets));
    switch (whom) {
    case FOR_ALL_HEROES:
        list_targets(a, BOY);
        return;
    case FOR_ALL_ENEMIES:
        list_targets(a, HEROES);
        return;
    case FOR_ONE_HERO:
        a->spell_targets[0] = (u8)(a->boss.nearest_hero + 1);
        break;
    case FOR_ITSELF:
        a->spell_targets[0] = (u8)(actor_number(a) + 1);
        break;
    }
    a->spell_target_count = 1;
}

/*
 * @routine C2:3922 EnemyCommandSetAny
 * WHAT IT DOES: Sets a value of the enemy that has no command of its own.
 */
void ActorSetField(Actor *a, BossField field, u16 value)
{
    switch (field) {
    case BOSS_FIELD_IN_PLAY:
        a->state = (u8)value;
        a->effect_done = (u8)(value >> 8);
        break;
    case BOSS_FIELD_PLACE_X:
        set_whole(&a->boss.place_x, (s16)value);
        break;
    case BOSS_FIELD_PLACE_Y:
        set_whole(&a->boss.place_y, (s16)value);
        break;
    case BOSS_FIELD_SPEED_X:
        set_whole(&a->boss.speed_x, (s16)value);
        break;
    case BOSS_FIELD_ALTITUDE:
        set_whole(&a->boss.altitude, (s16)value);
        break;
    case BOSS_FIELD_FLAGS:
        a->boss.flags = value;
        break;
    case BOSS_FIELD_STEP:
        a->boss.step = value;
        break;
    case BOSS_FIELD_STEP_FLAGS:
        a->boss.step_flags = value;
        break;
    case BOSS_FIELD_MODE:
        a->boss.mode = value;
        break;
    case BOSS_FIELD_MOOD:
        a->boss.mood = value;
        break;
    case BOSS_FIELD_ANIMATION_RUNS:
        a->boss.animation_runs = value;
        break;
    case BOSS_FIELD_FEET:
        a->boss.feet = (s16)value;
        break;
    case BOSS_FIELD_SHADOW_SIZE:
        a->boss.shadow_size = value;
        break;
    case BOSS_FIELD_NEAREST_HERO:
        a->boss.nearest_hero = value;
        break;
    case BOSS_FIELD_HOLDER_SIGNAL:
        holder_own(a)->signal = value;
        break;
    case BOSS_FIELD_FAMILY_AND_ELEMENTS:
        a->family = (u8)value;
        a->elements = (u8)(value >> 8);
        break;
    case BOSS_FIELDS:
        break;
    }
}

/*
 * @routine C2:38CB EnemyCommandSpellActor
 * WHAT IT DOES: Sends off a spell's picture at once, aimed at the character the enemy looks at. If the enemy is mirrored the
 * distance across is turned round.
 */
static void send_spell_actor(Actor *a, const u8 *operands)
{
    int x = (s8)operands[1];

    EnemyMakeSpellActor(a, operands[0], a->boss.nearest_hero, a->boss.look & LOOK_MIRROR_ACROSS ? -x : x, (s8)operands[2]);
}

/*
 * @routine C2:3802 EnemyCommandSpeed
 * WHAT IT DOES: Sets the speed across, down and up.
 */
static void set_speed(Actor *a, const u8 *operands)
{
    const s32le *speeds = (const s32le *)operands;

    a->boss.speed_x = speeds[0];
    a->boss.speed_y = speeds[1];
    a->boss.rise = speeds[2];
}

/*
 * @routine C2:38A5 EnemyCommandSetE3
 * WHAT IT DOES: Puts another weapon into the enemy's hand, without its values. The high byte tells the weapon's type and
 * whether it is the second one.
 */
static void put_weapon_in_hand(Actor *a, u16 word)
{
    a->weapon_in_hand = (u8)word;
    a->weapon_type = word >> 8 & 0x7F;
    a->second_in_hand = word >> 15;
}

static _Noreturn void no_such_command(const Actor *a, int command)
{
    fprintf(stderr, "enemy scripts: step %d of enemy %d of the map has the command %d, which does not exist\n",
            a->boss.step, actor_number(a) - HEROES, command);
    exit(EXIT_FAILURE);
}

/*
 * @routine C2:37C7 EnemyDoCommand
 * @routine C2:37F8 EnemyCommandAnimation
 * @routine C2:382F EnemyCommandMovement
 * @routine C2:3839 EnemyCommandStepRoutine
 * @routine C2:3843 EnemyCommandCondition
 * @routine C2:384D EnemyCommandTime
 * @routine C2:3857 EnemyCommandMirrorAcross
 * @routine C2:3866 EnemyCommandMirrorDown
 * @routine C2:3875 EnemyCommandTurnAcross
 * @routine C2:3881 EnemyCommandTurnDown
 * @routine C2:388D EnemyCommandPlainAcross
 * @routine C2:3899 EnemyCommandPlainDown
 * @routine C2:38AF EnemyCommandShadow
 * @routine C2:38B9 EnemyCommandSpell
 * @routine C2:390F EnemyCommandCall
 * @routine C2:391D EnemyRunCalled
 * @routine C2:3934 EnemyCommandMessage
 * @routine C2:3940 EnemyCommandWeapon
 * @routine C2:394F EnemyCommandSound
 * @routine C2:395C EnemyCommandGoOnAt
 * WHAT IT DOES: Does one command of a step and hands back where the next one is.
 */
static const u8 *do_command(Actor *a, const u8 *at)
{
    const u8 *operands = at + 1;
    u16 word = 0;

    if (*at < COMMAND_MIRROR_ACROSS || (*at > COMMAND_PLAIN_DOWN && *at < ENEMY_COMMANDS))
        word = data_u16(operands);
    switch (*at) {
    case COMMAND_ANIMATION:
        ActorSetAnimation(a, word);
        return operands + 2;
    case COMMAND_SPEED:
        set_speed(a, operands);
        return operands + 3 * sizeof(s32);
    case COMMAND_MOVEMENT:
        a->boss.move_routine = actor_routine(data_routine_name(word));
        return operands + 2;
    case COMMAND_STEP_ROUTINE:
        a->boss.step_routine = actor_routine(data_routine_name(word));
        return operands + 2;
    case COMMAND_CONDITION:
        a->boss.step_condition = actor_test(data_routine_name(word));
        return operands + 2;
    case COMMAND_TIME:
        a->boss.step_time = word;
        return operands + 2;
    case COMMAND_MIRROR_ACROSS:
        a->boss.look |= LOOK_MIRROR_ACROSS;
        return operands;
    case COMMAND_MIRROR_DOWN:
        a->boss.look |= LOOK_MIRROR_DOWN;
        return operands;
    case COMMAND_TURN_ACROSS:
        a->boss.look ^= LOOK_MIRROR_ACROSS;
        return operands;
    case COMMAND_TURN_DOWN:
        a->boss.look ^= LOOK_MIRROR_DOWN;
        return operands;
    case COMMAND_PLAIN_ACROSS:
        a->boss.look &= (u16)~LOOK_MIRROR_ACROSS;
        return operands;
    case COMMAND_PLAIN_DOWN:
        a->boss.look &= (u16)~LOOK_MIRROR_DOWN;
        return operands;
    case COMMAND_WEAPON_IN_HAND:
        put_weapon_in_hand(a, word);
        return operands + 2;
    case COMMAND_SHADOW:
        a->boss.shadow_size = word;
        return operands + 2;
    case COMMAND_SPELL:
        EnemyPrepareSpell(a, operands[0], (SpellWhom)operands[1]);
        a->boss.spell_waits = 1;
        return operands + 2;
    case COMMAND_SPELL_ACTOR:
        send_spell_actor(a, operands);
        return operands + 3;
    case COMMAND_CALL: {
        ActorRoutine routine = actor_routine(data_routine_name(word));

        if (routine != NULL)
            routine(a);
        return operands + 2;
    }
    case COMMAND_SET_FIELD:
        ActorSetField(a, (BossField)word, data_u16(operands + 2));
        return operands + 4;
    case COMMAND_MESSAGE:
        ActorAskForMessage(operands[1], operands[0]);
        return operands + 2;
    case COMMAND_WEAPON:
        StatusActorSetWeapon(a, (u8)word);
        return operands + 2;
    case COMMAND_SOUND:
        SoundPlayEffect((u8)word, true, 0);
        return operands + 2;
    case COMMAND_GO_ON_AT:
        return data_at(SET_ENEMY_SCRIPTS, word);
    }
    no_such_command(a, *at);
}

/*
 * @routine C2:377A EnemySetUpStep
 * WHAT IT DOES: Sets up a step of the script: everything a step can set is cleared first, then the commands of its row are
 * done one by one. The step already playing is left as it is.
 */
void EnemySetUpStep(Actor *a, int step)
{
    const u8 *at;

    if (step == a->boss.step)
        return;
    a->boss.step = (u16)step;
    at = data_at(SET_ENEMY_SCRIPTS, ((const u16le *)a->boss.step_table)[step]);
    a->boss.move_routine = NULL;
    a->boss.speed_x = 0;
    a->boss.speed_y = 0;
    a->boss.rise = 0;
    a->boss.step_time = 0;
    a->boss.step_routine = NULL;
    a->boss.step_condition = NULL;
    a->boss.step_flags = 0;
    while (*at != COMMAND_END)
        at = do_command(a, at);
}
