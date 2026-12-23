/* enemy_script.c: the great enemies' state routine: it picks scripts of moves and attacks and plays them step by step. */
#include "actor/enemy_script.h"

#include "actor/actor.h"
#include "actor/actor_aim.h"
#include "actor/actor_companions.h"
#include "actor/actor_defeat.h"
#include "actor/routines.h"

/* boss.state. From ENEMY_ENDS on, an enemy may have a list of routines of its own. */
enum { ENEMY_STARTS, ENEMY_CHOOSES, ENEMY_READS, ENEMY_PLAYS, ENEMY_ENDS, ENEMY_ENDS_SPARKS, ENEMY_ENDS_VANISH };

enum { SCRIPT_END = 0xFF, NO_STEP = 0xFF, STEP_UNBROKEN = 0x0001 /* boss.step_flags */ };
enum { KINDS = 15, OWN_ENDS = COUNT(((EnemyKind *)0)->end_routines) };

/*
 * @routine C2:3438 EnemyMakeFromDescription
 * WHAT IT DOES: Makes a great enemy and fills in what is particular to its kind.
 */
Actor *EnemyMakeFromDescription(int number)
{
    static KEEP ActorTest own_ends[KINDS][OWN_ENDS];
    KEPT_LINK(own_ends);
    const EnemyKind *kind = (const EnemyKind *)data_at(SET_ENEMY_KINDS, data.enemy_descriptions[number]);
    Actor *a = ActorMake(EnemyUpdate, kind->look);

    if (a == NULL)
        return NULL;
    a->boss.flags = kind->flags;
    a->boss.start_routine = actor_routine(data_routine_name(kind->start_routine));
    a->boss.move_choice = actor_choice(data_routine_name(kind->move_choice));
    a->boss.attack_choice = actor_choice(data_routine_name(kind->attack_choice));
    a->boss.struck_choice = actor_choice(data_routine_name(kind->struck_choice));
    a->boss.first_script = data_at(SET_ENEMY_SCRIPTS, kind->first_script);
    a->boss.struck_script = data_at(SET_ENEMY_SCRIPTS, kind->struck_script);
    a->boss.step_table = data_at(SET_ENEMY_SCRIPTS, kind->step_table);
    a->boss.shadow_size = kind->shadow_size;
    a->boss.vanish_routine = actor_routine(data_routine_name(kind->vanish_routine));
    a->boss.burst_offset = (u16)kind->burst_offset;
    a->lift = (s16)-kind->burst_offset;
    for (int i = 0; i < OWN_ENDS; i++)
        own_ends[number][i] = actor_test(data_routine_name(kind->end_routines[i]));
    a->boss.end_routines = own_ends[number][0] != NULL ? own_ends[number] : NULL;
    return a;
}

/*
 * @routine C2:34B0 EnemyHasFallen
 * WHAT IT DOES: Tells whether an actor has fallen.
 */
bool EnemyHasFallen(const Actor *a)
{
    return (a->condition & AILMENT_DEAD) != 0;
}

/*
 * @routine C2:34B9 EnemyMayGoOn
 * WHAT IT DOES: Tells whether an enemy that waits for something may go on: when no number waits for it or is shown over it,
 * and after 60 frames in any case.
 */
bool EnemyMayGoOn(Actor *a)
{
    enum { WAITS_AT_MOST = 60 };

    return a->boss.frames >= WAITS_AT_MOST || (a->show_number == 0 && a->effect != EFFECT_NUMBER);
}

/*
 * @routine C2:36B8 EnemyStepUntilStrike
 * WHAT IT DOES: A step's condition: the enemy has its second mark, which is cleared.
 */
bool EnemyStepUntilStrike(Actor *a)
{
    return ActorTakeSecondMark(a);
}

/*
 * @routine C2:3766 EnemyStepUntilLanded
 * WHAT IT DOES: A step's condition: the enemy has come down to the ground. It then stands on it and moves no more.
 */
bool EnemyStepUntilLanded(Actor *a)
{
    if (whole(a->boss.altitude) > 0)
        return false;
    a->boss.altitude = 0;
    a->boss.move_routine = NULL;
    return true;
}

static void start_script(Actor *a, const u8 *script)
{
    a->boss.script = script;
    a->boss.script_place = 0;
}

void EnemySkipNextStep(Actor *a)
{
    a->boss.script_place++;
}

/*
 * @routine C2:3617 EnemyChooseAttack
 * WHAT IT DOES: Asks the enemy's kind for an attack; NULL if there is none now.
 */
static const u8 *choose_attack(Actor *a)
{
    return a->boss.attack_choice != NULL ? a->boss.attack_choice(a) : NULL;
}

/*
 * @routine C2:35CC EnemyChooseScript
 * WHAT IT DOES: Decides whether the enemy moves or attacks next, and with which script. After an attack its wait starts
 * again; once the wait is over the kind is asked for an attack, and if it finds none, or the wait still runs, for a move.
 */
static const u8 *choose_script(Actor *a)
{
    if (a->boss.mood == MOOD_ATTACK) {
        ActorSetAttackWait(a);
        a->boss.rested = 0;
    }
    if (a->boss.rested >= a->boss.pause) {
        const u8 *attack;

        a->boss.mood = MOOD_ATTACK;
        attack = choose_attack(a);
        if (attack != NULL)
            return attack;
    }
    a->boss.mood = MOOD_MOVE;
    return a->boss.move_choice(a);
}

/*
 * @routine C2:362D EnemyStepIsDone
 * WHAT IT DOES: Tells whether the step being played is over, and lets a blow break in.
 * HOW: In this order: the step's own condition. A blow, though while it attacks only one that fells it: the script for a
 * struck enemy takes the place of the running one, and the wait for the next attack is dropped. An enemy struck before that has
 * fallen goes to its end. The step's time. The wait for the next attack is over, if the step may be broken off. With neither
 * condition nor time the end of the animation counts.
 */
static bool step_is_done(Actor *a)
{
    if (a->boss.step_condition != NULL && a->boss.step_condition(a))
        return true;
    if (a->boss.mood == MOOD_STRUCK) {
        if (EnemyHasFallen(a)) {
            a->boss.state = ENEMY_ENDS;
            return false;
        }
    } else if (ActorWasStruck(a) && (a->boss.mood != MOOD_ATTACK || EnemyHasFallen(a))) {
        a->boss.mood = MOOD_STRUCK;
        a->boss.pause = 0;
        start_script(a, a->boss.struck_choice != NULL ? a->boss.struck_choice(a) : a->boss.struck_script);
        return true;
    }
    if (a->boss.step_time != 0 && a->boss.frames >= a->boss.step_time)
        return true;
    if (a->boss.step_condition != NULL)
        return false;
    if (a->boss.mood != MOOD_ATTACK && !(a->boss.step_flags & STEP_UNBROKEN) && a->boss.rested >= a->boss.pause)
        return true;
    return a->boss.step_time == 0 && a->boss.animation_runs == 0;
}

/*
 * @routine C2:3594 EnemyPlayStep
 * @routine C2:35B9 EnemyLetSpellGo
 * @routine C2:36B3 EnemyRunStepRoutine
 * WHAT IT DOES: One frame of a step: its own routine, then the question whether it is over. When it is, a spell that was got
 * ready in it is let go.
 */
static void play_step(Actor *a)
{
    if (a->boss.step_routine != NULL)
        a->boss.step_routine(a);
    if (!step_is_done(a))
        return;
    if (a->boss.spell_waits != 0) {
        g.spell_caster = a;
        a->boss.spell_waits = 0;
    }
    a->boss.state--;
}

/*
 * @routine C2:3551 EnemyNextScript
 * @routine C2:3561 EnemyReadStep
 * WHAT IT DOES: Takes the next step of the script and plays its first frame. At the script's end another is chosen, but an
 * enemy that has been struck and has fallen goes to its end instead.
 */
static void read_step(Actor *a)
{
    int step;

    while (a->boss.state == ENEMY_CHOOSES || a->boss.script[a->boss.script_place] == SCRIPT_END) {
        a->boss.state = ENEMY_CHOOSES;
        if (a->boss.mood == MOOD_STRUCK && EnemyHasFallen(a)) {
            a->boss.state = ENEMY_ENDS;
            EnemyDefeatBegin(a);
            return;
        }
        start_script(a, choose_script(a));
        a->boss.state = ENEMY_READS;
    }
    step = a->boss.script[a->boss.script_place];
    a->boss.script_place++;                     /* before the step is set up: its commands may skip one more */
    EnemySetUpStep(a, step);
    a->boss.frames = 0;
    a->boss.state++;
    play_step(a);
}

/*
 * @routine C2:3512 EnemyStart
 * @routine C2:35BF EnemyRunStartRoutine
 * WHAT IT DOES: First frame of a great enemy: its shadow, its kind's own start, and its first script. It is in the mood to
 * move.
 */
static void EnemyStart(Actor *a)
{
    ActorSetAttackWait(a);
    a->boss.rested = 0;
    a->boss.step = NO_STEP;
    if (a->boss.shadow_size != 0)
        ActorMakeShadow(a, a->boss.shadow_size);
    if (a->boss.start_routine != NULL)
        a->boss.start_routine(a);
    start_script(a, a->boss.first_script);
    a->boss.state = ENEMY_READS;
    a->boss.spell_waits = 0;
    a->boss.step_time = 0;
    a->boss.step_routine = NULL;
    a->boss.step_condition = NULL;
    a->boss.mood = MOOD_MOVE;
    read_step(a);
}

/*
 * @routine C2:34D8 EnemyUpdate
 * WHAT IT DOES: The state routine of the great enemies. From the state ENEMY_ENDS on, one that has routines of its own for its
 * end goes through those.
 */
bool EnemyUpdate(Actor *a)
{
    if (a->boss.state >= ENEMY_ENDS && a->boss.end_routines != NULL)
        return a->boss.end_routines[a->boss.state - ENEMY_ENDS](a);
    switch (a->boss.state) {
    case ENEMY_STARTS:
        EnemyStart(a);
        return false;
    case ENEMY_CHOOSES:
    case ENEMY_READS:
        read_step(a);
        return false;
    case ENEMY_PLAYS:
        play_step(a);
        return false;
    case ENEMY_ENDS:
        return EnemyDefeatBegin(a);
    case ENEMY_ENDS_SPARKS:
        return EnemyDefeatSparks(a);
    case ENEMY_ENDS_VANISH:
        return EnemyDefeatVanishOwn(a);
    }
    return false;
}
