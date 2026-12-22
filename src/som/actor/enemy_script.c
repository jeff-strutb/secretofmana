/* The great enemies' state routine: it picks scripts of moves and attacks and plays them step by step. */
#include "som.h"

enum { SCRIPT_BANK = 0xC2 };

/* The states in $94. From STATE_ENDING on, an enemy may have a list of routines of its own ($4C). */
enum { STATE_READ = 2, STATE_ENDING = 4 };

/* What the enemy is about, in $82. */
enum { MOOD_ATTACK = 0, MOOD_MOVE = 1, MOOD_STRUCK = 2 };

enum { FALLEN = 0x8000, SCRIPT_END = 0xFF, NO_STEP = 0xFF, HELD_BUTTON = 0x0080, TEXT_RUNS = 0x0020 };

/* The next word of the enemy's description, which the pointer in $020C gives. */
static u16 description_word(u16 at)
{
    return rd16(rd24(actor_scratch_pointer) + at);
}

/*
 * @routine C2:3438 EnemyMakeFromDescription
 * WHAT IT DOES: Makes a great enemy and fills in what is particular to its kind.
 * HOW: A table gives the kind's description in bank C2. Its first word holds the flags the actor is made
 * with, the others go to the places of the record in a fixed order: among them the routines at $B4 (start),
 * $B6 (choice of move), $B8 (choice of attack), $BA (script when struck) and $78, the first script $BC, the
 * script $BE, the table of steps $76, the shadow $A7 and the list $4C. The word for $62 also goes to $45 with
 * its sign turned.
 * WAITS: no.
 * Entry: kind, the number of the description. Exit: the new actor's record.
 */
u16 EnemyMakeFromDescription(u16 kind)
{
    static const u32 places[] = {
        actor_flags, actor_start_routine, actor_move_choice, actor_attack_choice, actor_struck_choice, actor_first_script,
        actor_struck_script, actor_step_table, actor_shadow_size, actor_vanish_routine, actor_burst_offset, actor_end_routines,
    };
    u16 at = 0;
    u16 made;
    u16 i;

    wr16(actor_scratch_pointer + 1, SCRIPT_BANK << 8);
    wr16(actor_scratch_pointer, rd16(enemy_descriptions + (u16)(kind << 1)));
    made = ActorMake(at_EnemyUpdate, description_word(at)).x;
    for (i = 0; i < sizeof places / sizeof places[0]; i++) {
        u16 word;

        at = (u16)(at + 2);
        word = description_word(at);
        wr16(places[i] + made, word);
        if (places[i] == actor_burst_offset) {
            wr16(actor_height + made, (u16)((word ^ rd16(word_ones)) + 1));
        }
    }
    return made;
}

/*
 * @routine C2:34B0 EnemyHasFallen
 * WHAT IT DOES: Tells whether an actor has fallen.
 * HOW: The top bit of $190.
 * WAITS: no.
 * Entry: self, the actor's record. Exit: true if it has.
 */
bool EnemyHasFallen(u16 self)
{
    return (rd16(actor_conditions + self) & FALLEN) != 0;
}

/*
 * @routine C2:34B9 EnemyMayGoOn
 * WHAT IT DOES: Tells whether an enemy that waits for something may go on.
 * HOW: True after 60 frames in any case; before that only if the byte at $175 is 0 and the one at $60 is not
 * $40.
 * WAITS: no.
 * Entry: self, the enemy's record. Exit: true if it may.
 */
bool EnemyMayGoOn(u16 self)
{
    if (rd16(actor_frames + self) >= 60) {
        return true;
    }
    if ((rd16(actor_number_waits + self) & 0x00FF) != 0) {
        return false;
    }
    return (rd16(actor_effect + self) & 0x00FF) != 0x0040;
}

/*
 * @routine C2:34D8 EnemyUpdate
 * WHAT IT DOES: The state routine of the great enemies.
 * HOW: Up to state 3 the state picks a routine from the common table. From state 4 on, the enemy's end, one
 * that has a list of its own ($4C) goes through that instead. What a routine of such a list leaves in the
 * carry is this routine's answer.
 * WAITS: no.
 * Entry: self, the enemy's record. Exit: true when the enemy is over.
 */
bool EnemyUpdate(u16 self)
{
    if (rd16(actor_state + self) >= STATE_ENDING) {
        u16 list = rd16(actor_end_routines + self);

        if (list != 0) {
            u16 step;
            u16 routine;

            wr16(actor_scratch_pointer, list);
            wr16(actor_scratch_pointer + 2, SCRIPT_BANK);
            step = (u16)(rd16(actor_state + self) - STATE_ENDING);
            wr16(actor_scratch_pointer, rd16(rd24(actor_scratch_pointer) + (u16)(step << 1)));
            routine = rd16(actor_scratch_pointer);
            return EnemyDeathOwnStateJump(routine, (step & 0x8000) != 0);
        }
    }
    return EnemyStateTable((u16)(rd16(actor_state + self) << 1));
}

/*
 * @routine C2:3512 EnemyStart
 * WHAT IT DOES: First frame of a great enemy.
 * HOW: Sets the wait between attacks and a step number no step has, makes the shadow if the description asks
 * for one, runs the kind's own start routine, and begins the first script. The enemy is in the mood to move.
 * WAITS: no.
 * Entry: nothing. Exit: true when it is over.
 */
bool EnemyStart(void)
{
    u16 self = rd16(actor_now);
    u16 shadow;

    ActorSetAttackWait(self);
    wr16(actor_rested + self, 0);
    wr16(actor_step + self, NO_STEP);
    shadow = rd16(actor_shadow_size + self);
    if (shadow != 0) {
        ActorMakeShadow(shadow, self);
    }
    EnemyRunStartRoutine();
    self = rd16(actor_now);
    wr16(actor_owner + self, rd16(actor_first_script + self));
    wr16(actor_script_place + self, 0);
    wr16(actor_state + self, STATE_READ);
    wr16(actor_spell_waits + self, 0);
    wr16(actor_step_time + self, 0);
    wr16(actor_step_routine + self, 0);
    wr16(actor_step_condition + self, 0);
    wr16(actor_mood + self, MOOD_MOVE);
    return EnemyReadStep();
}

/*
 * @routine C2:3551 EnemyNextScript
 * WHAT IT DOES: Chooses the next script and starts it.
 * HOW: The choice gives the script's address for $B0; $B2 is the place in it. If the enemy turns out to be
 * finished the choice goes straight to its end, and this routine does no more; the end's first step always
 * answers that the enemy goes on.
 * WAITS: no.
 * Entry: nothing. Exit: true when the enemy is over.
 */
bool EnemyNextScript(void)
{
    struct r_a16_drop next = EnemyChooseScript(rd16(actor_now));
    u16 self;

    if (next.drop) {
        return false;
    }
    self = rd16(actor_now);
    wr16(actor_owner + self, next.a);
    wr16(actor_script_place + self, 0);
    (void)inc16(actor_state + self);
    return EnemyReadStep();
}

/*
 * @routine C2:3561 EnemyReadStep
 * WHAT IT DOES: Takes the next step of the script.
 * HOW: A script is a row of step numbers with $FF at the end. A step is set up and then played from the next
 * state on; at the end the state goes back by one and another script is chosen.
 * WAITS: no.
 * Entry: nothing. Exit: true when the enemy is over.
 */
bool EnemyReadStep(void)
{
    u16 self = rd16(actor_now);
    u16 at;
    u16 step;

    wr16(setup_script_at + 1, SCRIPT_BANK << 8);
    wr16(setup_script_at, rd16(actor_owner + self));
    at = rd16(actor_script_place + self);
    step = (u16)(rd16(rd24(setup_script_at) + at) & 0x00FF);
    if (step == SCRIPT_END) {
        (void)dec16(actor_state + self);
        return EnemyNextScript();
    }
    wr16(script_place_next, (u16)(at + 1));
    self = EnemySetUpStep(step, self);
    wr16(actor_script_place + self, rd16(script_place_next));
    wr16(actor_frames + self, 0);
    (void)inc16(actor_state + self);
    return EnemyPlayStep();
}

/*
 * @routine C2:3594 EnemyPlayStep
 * WHAT IT DOES: One frame of a step.
 * HOW: Runs the step's own routine ($48) if it has one, then asks whether the step is done. When it is, a
 * spell that was got ready in it ($80) is let go, and the state goes back to reading.
 * WAITS: no.
 * Entry: nothing. Exit: false, the enemy goes on.
 */
bool EnemyPlayStep(void)
{
    u16 self = rd16(actor_now);
    u16 routine = rd16(actor_step_routine + self);

    if (routine != 0) {
        (void)EnemyRunStepRoutine(routine, self);
    }
    if (EnemyStepIsDone(rd16(actor_now))) {
        self = rd16(actor_now);
        if (rd16(actor_spell_waits + self) != 0) {
            EnemyLetSpellGo();
            self = rd16(actor_now);
            wr16(actor_spell_waits + self, 0);
        }
        (void)dec16(actor_state + self);
    }
    return false;
}

/*
 * @routine C2:35B9 EnemyLetSpellGo
 * WHAT IT DOES: Announces that the enemy now running casts the spell it has got ready.
 * HOW: Its record's address in $0360 is the announcement.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EnemyLetSpellGo(void)
{
    wr16(spell_caster, rd16(actor_now));
}

/*
 * @routine C2:35BF EnemyRunStartRoutine
 * WHAT IT DOES: Runs the start routine of the enemy's kind, if it has one.
 * HOW: Jumps to the address in $B4 of the record through $020C.
 * WAITS: as that routine does.
 * Entry: nothing. Exit: nothing.
 */
void EnemyRunStartRoutine(void)
{
    u16 self = rd16(actor_now);
    u16 routine = rd16(actor_start_routine + self);

    if (routine != 0) {
        wr16(actor_scratch_pointer, routine);
        EnemyKindStartJump(rd16(actor_scratch_pointer), self);
    }
}

/*
 * @routine C2:35CC EnemyChooseScript
 * WHAT IT DOES: Decides whether the enemy moves or attacks next, and with which script.
 * HOW: One that was struck and has fallen goes to its end instead, and the caller stops too. After an attack
 * the wait starts again. Once the wait is over the kind's attack routine is asked; if that finds no attack,
 * or the wait still runs, its move routine is.
 * WAITS: no.
 * Entry: self, the enemy's record. Exit: the script's address, and whether the caller is to stop at once.
 */
struct r_a16_drop EnemyChooseScript(u16 self)
{
    u16 waited;
    u16 routine;

    if (rd16(actor_mood + self) == MOOD_STRUCK && EnemyHasFallen(self)) {
        wr16(actor_state + self, STATE_ENDING);
        return (struct r_a16_drop){ EnemyDefeatBegin().a, true };
    }
    self = rd16(actor_now);
    if (rd16(actor_mood + self) == MOOD_ATTACK) {
        ActorSetAttackWait(self);
        wr16(actor_rested + self, 0);
    }
    waited = rd16(actor_rested + self);
    if (waited >= rd16(actor_pause + self)) {
        struct r_a16_c attack;

        wr16(actor_mood + self, MOOD_ATTACK);
        attack = EnemyChooseAttack(self, true);
        if (!attack.c) {
            return (struct r_a16_drop){ attack.a, false };
        }
        self = rd16(actor_now);
    }
    wr16(actor_mood + self, MOOD_MOVE);
    routine = rd16(actor_move_choice + self);
    if (routine == 0) {
        return (struct r_a16_drop){ 0, false };
    }
    wr16(actor_scratch_pointer, routine);
    return (struct r_a16_drop){ EnemyKindMoveJump(rd16(actor_scratch_pointer), self), false };
}

/*
 * @routine C2:3617 EnemyChooseAttack
 * WHAT IT DOES: Asks the enemy's kind for an attack.
 * HOW: Jumps to the address in $B8 of the record through $020C.
 * WAITS: as that routine does.
 * Entry: self, the enemy's record; none, the answer of a kind without such a routine. Exit: the script's
 * address, and true if there is no attack now.
 */
struct r_a16_c EnemyChooseAttack(u16 self, bool none)
{
    u16 routine = rd16(actor_attack_choice + self);

    if (routine == 0) {
        return (struct r_a16_c){ 0, none };
    }
    wr16(actor_scratch_pointer, routine);
    return EnemyKindAttackJump(rd16(actor_scratch_pointer), self);
}

/*
 * @routine C2:3622 EnemyRunStruckRoutine
 * WHAT IT DOES: Runs the routine a kind has for being struck.
 * HOW: Jumps to the address in $BA of the record through $020C. Nothing is known to call this; the step's end
 * goes to the same address in another way.
 * WAITS: as that routine does.
 * Entry: self, the enemy's record. Exit: nothing.
 */
void EnemyRunStruckRoutine(u16 self)
{
    u16 routine = rd16(actor_struck_choice + self);

    if (routine != 0) {
        wr16(actor_scratch_pointer, routine);
        EnemyKindStruckJump(rd16(actor_scratch_pointer), self);
    }
}

/*
 * @routine C2:362D EnemyStepIsDone
 * WHAT IT DOES: Tells whether the step being played is over, and lets a blow break in.
 * HOW: In this order: the step's own condition ($4A). A blow, or the enemy's fall while it attacks: the
 * script for a struck enemy takes the place of the running one, from the routine at $BA or else straight from
 * $BE, and the wait for the next attack is dropped. A struck enemy that has fallen goes to its end. The
 * step's time ($14) is up. The wait for the next attack is over and the step may be broken off (bit 0 of $7C
 * clear). With neither condition nor time the end of the animation counts. The routine at $BA
 * hands back the script.
 * WAITS: no.
 * Entry: self, the enemy's record. Exit: true if the step is over.
 */
bool EnemyStepIsDone(u16 self)
{
    u16 condition = rd16(actor_step_condition + self);

    if (condition != 0 && EnemyRunStepRoutine(condition, self).c) {
        return true;
    }
    if (rd16(actor_mood + self) == MOOD_STRUCK) {
        if (EnemyHasFallen(self)) {
            wr16(actor_state + self, STATE_ENDING);
            return false;
        }
    } else if (ActorWasStruck(self) && (rd16(actor_mood + self) != MOOD_ATTACK || EnemyHasFallen(self))) {
        u16 routine;
        u16 script;

        wr16(actor_mood + self, MOOD_STRUCK);
        wr16(actor_pause + self, 0);
        routine = rd16(actor_struck_choice + self);
        if (routine != 0) {
            script = EnemyRunStepRoutine(routine, self).a;
            self = rd16(actor_now);
        } else {
            script = rd16(actor_struck_script + self);
        }
        wr16(actor_owner + self, script);
        wr16(actor_script_place + self, 0);
        return true;
    }
    if (rd16(actor_step_time + self) != 0) {
        u16 played = rd16(actor_frames + self);

        if (played >= rd16(actor_step_time + self)) {
            return true;
        }
    }
    if (rd16(actor_step_condition + self) != 0) {
        return false;
    }
    if (rd16(actor_mood + self) != MOOD_ATTACK && !(rd16(actor_step_flags + self) & 0x0001)) {
        u16 waited = rd16(actor_rested + self);

        if (waited >= rd16(actor_pause + self)) {
            return true;
        }
    }
    if (rd16(actor_step_time + self) != 0) {
        return false;
    }
    return rd16(actor_animation_runs + self) == 0;
}

/*
 * @routine C2:36B3 EnemyRunStepRoutine
 * WHAT IT DOES: Runs a routine a step or a kind has named.
 * HOW: Jumps to it through $0230.
 * WAITS: as that routine does.
 * Entry: routine, its address in bank C2; self, the enemy's record. Exit: the routine's yes or no, and
 * the script a routine of the kind $BA has chosen.
 */
struct r_a16_c EnemyRunStepRoutine(u16 routine, u16 self)
{
    wr16(setup_script_at, routine);
    return EnemyStepRoutineJump(rd16(setup_script_at), self);
}

/*
 * @routine C2:36B8 EnemyStepUntilStrike
 * WHAT IT DOES: A step's condition: the enemy has the mark in $35.
 * HOW: The routine it calls looks at the mark and clears it.
 * WAITS: no.
 * Entry: self, the enemy's record. Exit: true if the mark was there.
 */
bool EnemyStepUntilStrike(u16 self)
{
    return ActorTakeSecondMark(self);
}

/*
 * @routine C2:3766 EnemyStepUntilLanded
 * WHAT IT DOES: A step's condition: the enemy has come down to the ground.
 * HOW: At height 0 or below the height is set to 0 with its fraction and the movement routine is taken away.
 * WAITS: no.
 * Entry: self, the enemy's record. Exit: true if it is down.
 */
bool EnemyStepUntilLanded(u16 self)
{
    u16 height = rd16(actor_altitude + self);

    if (height != 0 && !(height & 0x8000)) {
        return false;
    }
    wr16(actor_altitude_part + self, 0);
    wr16(actor_altitude + self, 0);
    wr16(actor_move_routine + self, 0);
    return true;
}
