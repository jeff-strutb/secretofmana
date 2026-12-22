/* The commands that set up one step of a great enemy's script, and the spells such a step can cast. */
#include "som.h"

enum {
    HERO_RECORDS = 0xE000, ENEMY_RECORDS = 0xE600,
    SCRIPT_BANK = 0xC2, STEP_END = 0xFF, MIRROR_ACROSS = 0x0040, MIRROR_DOWN = 0x0080
};

/* What the upper byte of a spell command says: whom the spell is for. */
enum { FOR_ALL = 0x01, FOR_ENEMIES = 0x02 };

/* A word of the step's commands, which the pointer in $0230 gives. */
static u16 command_word(u16 at)
{
    return rd16(rd24(setup_script_at) + at);
}

/* A byte of them. */
static u8 command_byte(u16 at)
{
    return rd8(rd24(setup_script_at) + at);
}

/* A command with one word that goes to a place in the enemy's record. */
static struct r_x16_y16 set_word(u32 place, u16 at)
{
    u16 self = rd16(actor_now);

    wr16(place + self, command_word(at));
    return (struct r_x16_y16){ self, (u16)(at + 2) };
}

/* Sets and clears bits of the flags in $98: those not in `keep` go, those in `turn` change over. */
static u16 change_flags(u16 keep, u16 turn)
{
    u16 self = rd16(actor_now);

    wr16(actor_look + self, (u16)((rd16(actor_look + self) & keep) ^ turn));
    return self;
}

/* Reads a signed byte of the commands into a word of work RAM whose upper byte is 0 already. */
static void read_signed(u32 word, u16 at)
{
    u8 low = command_byte(at);

    wr8(word, low);
    if (low & 0x80) {
        wr8(word + 1, 0xFF);
    }
}

/*
 * Lists as a spell's targets those of three actors that are in play and have not fallen. `records` is the
 * first one's record and `number` its number as a target.
 */
static struct r_x16_y16 list_targets(u16 self, u16 records, u8 number)
{
    u16 record;
    u16 i;

    wr16(strike_hero, 0);
    wr16(target_tried, 0);
    do {
        i = rd16(target_tried);
        record = (u16)((u16)((u16)(i << 8 | i >> 8) << 1) + records);
        if ((rd16(actor_in_use + record) & 0x00FF) == 1 && !(rd16(actor_conditions + record) & 0x8000)) {
            u16 place = rd16(actor_now);

            place = (u16)(place + rd16(strike_hero));
            wr8(actor_targets + place, (u8)(rd8(target_tried) + number));
            (void)inc16(strike_hero);
            self = rd16(actor_now);
        }
        (void)inc16(target_tried);
    } while (rd16(target_tried) < 3);
    wr8(actor_target_count + self, rd8(strike_hero));
    return (struct r_x16_y16){ self, record };
}

/*
 * @routine C2:33BE EnemyMakeSpellActor
 * WHAT IT DOES: Makes the actor that shows an enemy's spell flying or striking.
 * HOW: It starts at the enemy's place plus the distance in $0295 and $0297, less half the enemy's height. Its
 * routine and its animation come from two tables by the spell's number; it keeps the enemy's record in $B0,
 * the target's in $B2, the spell in $B4, the animation in $B6 and the target's number in $B8. Then the
 * spell's own routine for the colours is called. With no free actor nothing is made.
 * WAITS: no.
 * Entry: spell, its number; self, the enemy's record; target, the character's number; the distance across in
 * $0295, down in $0297. Exit: what the loading of the colours hands back, or the maker's 9 if none was made.
 */
u16 EnemyMakeSpellActor(u16 spell, u16 self, u16 target)
{
    struct r_x16_c made;
    u16 place;
    u16 flags;
    u16 animation;

    wr16(actor_scratch_5, spell);
    wr16(actor_scratch_6, target);
    place = rd16(actor_map_x + self);
    wr16(actor_scratch_1, (u16)(place + rd16(actor_scratch_1)));
    wr16(actor_scratch_3, (u16)(rd16(actor_altitude + self) >> 1));
    place = rd16(actor_map_y + self);
    place = (u16)(place + rd16(actor_scratch_2));
    wr16(actor_scratch_2, (u16)(place - rd16(actor_scratch_3)));
    wr16(actor_scratch_3, self);
    wr16(actor_scratch_4, (u16)(((target & 0x0003) << 9) + HERO_RECORDS));
    flags = (u16)((rd16(actor_look + self) & 0x0003) | 0xAA20);
    made = ActorMake(rd16(spell_actor_routines + (u16)(rd16(actor_scratch_5) << 1)), flags);
    if (made.c) {
        return made.x;
    }
    (void)rd16(actor_scratch_7);
    wr16(actor_map_x + made.x, rd16(actor_scratch_1));
    wr16(actor_map_y + made.x, rd16(actor_scratch_2));
    wr16(actor_owner + made.x, rd16(actor_scratch_3));
    wr16(actor_script_place + made.x, rd16(actor_scratch_4));
    wr16(actor_attack_choice + made.x, rd16(actor_scratch_6));
    spell = rd16(actor_scratch_5);
    wr16(actor_start_routine + made.x, spell);
    EffectUnpackPieces(spell);
    animation = rd16(spell_actor_animations + (u16)(rd16(actor_scratch_5) << 1));
    wr16(actor_move_choice + made.x, animation);
    return EffectColorsCopy(animation, 0x0F);
}

/*
 * @routine C2:377A EnemySetUpStep
 * WHAT IT DOES: Sets up a step of the script.
 * HOW: The step already playing is left as it is. Else the kind's table of steps ($76) gives the row of
 * commands; everything a step can set is cleared first, then the commands are done one by one up to $FF.
 * WAITS: no.
 * Entry: step, its number; self, the enemy's record. Exit: the enemy's record.
 */
u16 EnemySetUpStep(u16 step, u16 self)
{
    static const u32 cleared[] = {
        actor_move_routine, actor_speed_x_part, actor_speed_x, actor_speed_y_part, actor_speed_y, actor_rise_part, actor_rise,
        actor_step_time, actor_step_routine, actor_step_condition, actor_step_flags,
    };
    u16 at = 0;
    u16 i;

    if (step == rd16(actor_step + self)) {
        return self;
    }
    wr16(actor_step + self, step);
    wr16(setup_script_at + 1, SCRIPT_BANK << 8);
    wr16(setup_script_at, rd16(actor_step_table + self));
    wr16(setup_script_at, command_word((u16)(step << 1)));
    for (i = 0; i < sizeof cleared / sizeof cleared[0]; i++) {
        wr16(cleared[i] + self, 0);
    }
    for (;;) {
        u16 command = (u16)(command_word(at) & 0x00FF);
        struct r_x16_y16 next;

        if (command == STEP_END) {
            return self;
        }
        next = EnemyDoCommand(command, (u16)(at + 1));
        self = next.x;
        at = next.y;
    }
}

/*
 * @routine C2:37C7 EnemyDoCommand
 * WHAT IT DOES: Does one command of a step.
 * HOW: A table of routines, one for each command.
 * WAITS: as the command does.
 * Entry: command, its number; at, the place after it in the row. Exit: the enemy's record, and the place of
 * the next command.
 */
struct r_x16_y16 EnemyDoCommand(u16 command, u16 at)
{
    u16 index = (u16)(command << 1);

    return EnemyCommandTable(index, index, at);
}

/*
 * @routine C2:37F8 EnemyCommandAnimation
 * WHAT IT DOES: Command 0: starts an animation.
 * HOW: The word after the command is the animation's number.
 * WAITS: no.
 * Entry: at, the place in the row. Exit: the enemy's record, and the next command's place.
 */
struct r_x16_y16 EnemyCommandAnimation(u16 at)
{
    u16 self = rd16(actor_now);

    ActorSetAnimation(command_word(at), self);
    return (struct r_x16_y16){ self, (u16)(at + 2) };
}

/*
 * @routine C2:3802 EnemyCommandSpeed
 * WHAT IT DOES: Command 1: sets the speed.
 * HOW: Six words: the speed across and down, each a fraction and a whole number, and the two at $C4 and $C6.
 * WAITS: no.
 * Entry: at, the place in the row. Exit: the enemy's record, and the next command's place.
 */
struct r_x16_y16 EnemyCommandSpeed(u16 at)
{
    static const u32 places[] = { actor_speed_x_part, actor_speed_x, actor_speed_y_part, actor_speed_y, actor_rise_part, actor_rise };
    u16 self = rd16(actor_now);
    u16 i;

    for (i = 0; i < sizeof places / sizeof places[0]; i++) {
        wr16(places[i] + self, command_word(at));
        at = (u16)(at + 2);
    }
    return (struct r_x16_y16){ self, at };
}

/*
 * @routine C2:382F EnemyCommandMovement
 * WHAT IT DOES: Command 2: sets the routine that moves the enemy each frame.
 * HOW: The word goes to $90 of the record.
 * WAITS: no.
 * Entry: at, the place in the row. Exit: the enemy's record, and the next command's place.
 */
struct r_x16_y16 EnemyCommandMovement(u16 at)
{
    return set_word(actor_move_routine, at);
}

/*
 * @routine C2:3839 EnemyCommandStepRoutine
 * WHAT IT DOES: Command 3: sets a routine that runs in every frame of the step.
 * HOW: The word goes to $48 of the record.
 * WAITS: no.
 * Entry: at, the place in the row. Exit: the enemy's record, and the next command's place.
 */
struct r_x16_y16 EnemyCommandStepRoutine(u16 at)
{
    return set_word(actor_step_routine, at);
}

/*
 * @routine C2:3843 EnemyCommandCondition
 * WHAT IT DOES: Command 4: sets the routine that says when the step is over.
 * HOW: The word goes to $4A of the record.
 * WAITS: no.
 * Entry: at, the place in the row. Exit: the enemy's record, and the next command's place.
 */
struct r_x16_y16 EnemyCommandCondition(u16 at)
{
    return set_word(actor_step_condition, at);
}

/*
 * @routine C2:384D EnemyCommandTime
 * WHAT IT DOES: Command 5: sets how many frames the step lasts at most.
 * HOW: The word goes to $14 of the record.
 * WAITS: no.
 * Entry: at, the place in the row. Exit: the enemy's record, and the next command's place.
 */
struct r_x16_y16 EnemyCommandTime(u16 at)
{
    return set_word(actor_step_time, at);
}

/*
 * @routine C2:3857 EnemyCommandMirrorAcross
 * WHAT IT DOES: Command 6: shows the enemy mirrored left to right.
 * HOW: Sets bit $40 of the flags in $98.
 * WAITS: no.
 * Entry: nothing. Exit: the enemy's record.
 */
u16 EnemyCommandMirrorAcross(void)
{
    return change_flags((u16)~MIRROR_ACROSS, MIRROR_ACROSS);
}

/*
 * @routine C2:3866 EnemyCommandMirrorDown
 * WHAT IT DOES: Command 7: shows the enemy upside down.
 * HOW: Sets bit $80 of the flags in $98.
 * WAITS: no.
 * Entry: nothing. Exit: the enemy's record.
 */
u16 EnemyCommandMirrorDown(void)
{
    return change_flags((u16)~MIRROR_DOWN, MIRROR_DOWN);
}

/*
 * @routine C2:3875 EnemyCommandTurnAcross
 * WHAT IT DOES: Command 8: turns the enemy round, left to right.
 * HOW: Changes bit $40 of the flags in $98 over.
 * WAITS: no.
 * Entry: nothing. Exit: the enemy's record.
 */
u16 EnemyCommandTurnAcross(void)
{
    return change_flags(0xFFFF, MIRROR_ACROSS);
}

/*
 * @routine C2:3881 EnemyCommandTurnDown
 * WHAT IT DOES: Command 9: turns the enemy over.
 * HOW: Changes bit $80 of the flags in $98 over.
 * WAITS: no.
 * Entry: nothing. Exit: the enemy's record.
 */
u16 EnemyCommandTurnDown(void)
{
    return change_flags(0xFFFF, MIRROR_DOWN);
}

/*
 * @routine C2:388D EnemyCommandPlainAcross
 * WHAT IT DOES: Command 10: shows the enemy as it is drawn, not mirrored left to right.
 * HOW: Clears bit $40 of the flags in $98.
 * WAITS: no.
 * Entry: nothing. Exit: the enemy's record.
 */
u16 EnemyCommandPlainAcross(void)
{
    return change_flags((u16)~MIRROR_ACROSS, 0);
}

/*
 * @routine C2:3899 EnemyCommandPlainDown
 * WHAT IT DOES: Command 11: shows the enemy the right way up.
 * HOW: Clears bit $80 of the flags in $98.
 * WAITS: no.
 * Entry: nothing. Exit: the enemy's record.
 */
u16 EnemyCommandPlainDown(void)
{
    return change_flags((u16)~MIRROR_DOWN, 0);
}

/*
 * @routine C2:38A5 EnemyCommandSetE3
 * WHAT IT DOES: Command 12: sets the word at $1E3 of the record.
 * HOW: What that word is for does not show here.
 * WAITS: no.
 * Entry: at, the place in the row. Exit: the enemy's record, and the next command's place.
 */
struct r_x16_y16 EnemyCommandSetE3(u16 at)
{
    return set_word(actor_object_kind, at);
}

/*
 * @routine C2:38AF EnemyCommandShadow
 * WHAT IT DOES: Command 13: sets the size of the shadow, 0 for none.
 * HOW: The word goes to $A7 of the record, where the shadow looks each frame.
 * WAITS: no.
 * Entry: at, the place in the row. Exit: the enemy's record, and the next command's place.
 */
struct r_x16_y16 EnemyCommandShadow(u16 at)
{
    return set_word(actor_shadow_size, at);
}

/*
 * @routine C2:38B9 EnemyCommandSpell
 * WHAT IT DOES: Command 14: gets a spell ready, which is let go when the step is over.
 * HOW: The low byte of the word is the spell, the upper one says whom it is for. The word at $80 is the sign
 * that a spell waits.
 * WAITS: no.
 * Entry: at, the place in the row. Exit: the enemy's record, and the next command's place.
 */
struct r_x16_y16 EnemyCommandSpell(u16 at)
{
    u16 self = rd16(actor_now);
    u16 spell = command_word(at);

    at = (u16)(at + 2);
    self = EnemyPrepareSpell(spell, self, at).x;
    wr16(actor_spell_waits + self, 1);
    return (struct r_x16_y16){ self, at };
}

/*
 * @routine C2:38CB EnemyCommandSpellActor
 * WHAT IT DOES: Command 15: sends off a spell's picture at once, aimed at the character the enemy looks at.
 * HOW: Three bytes: the spell's number, and how far from the enemy it starts, across and down, with signs. If
 * the enemy is mirrored the distance across is turned round.
 * WAITS: no.
 * Entry: at, the place in the row. Exit: the enemy's record, and the next command's place.
 */
struct r_x16_y16 EnemyCommandSpellActor(u16 at)
{
    u16 self = rd16(actor_now);
    u16 target;

    wr8(actor_scratch_1 + 1, 0);
    wr8(actor_scratch_2 + 1, 0);
    wr8(actor_scratch_3 + 1, 0);
    wr8(actor_scratch_3, command_byte(at));
    read_signed(actor_scratch_1, (u16)(at + 1));
    read_signed(actor_scratch_2, (u16)(at + 2));
    at = (u16)(at + 3);
    target = rd16(actor_nearest_hero + self);
    if (rd16(actor_look + self) & MIRROR_ACROSS) {
        wr16(actor_scratch_1, (u16)((rd16(actor_scratch_1) ^ 0xFFFF) + 1));
    }
    (void)EnemyMakeSpellActor(rd16(actor_scratch_3), self, target);
    return (struct r_x16_y16){ rd16(actor_now), at };
}

/*
 * @routine C2:390F EnemyCommandCall
 * WHAT IT DOES: Command 16: runs a routine once.
 * HOW: The word is the routine's address in bank C2.
 * WAITS: as that routine does.
 * Entry: at, the place in the row. Exit: the enemy's record, and the next command's place.
 */
struct r_x16_y16 EnemyCommandCall(u16 at)
{
    u16 self = rd16(actor_now);

    EnemyRunCalled(command_word(at), self);
    return (struct r_x16_y16){ rd16(actor_now), (u16)(at + 2) };
}

/*
 * @routine C2:391D EnemyRunCalled
 * WHAT IT DOES: Runs the routine a command has named.
 * HOW: Jumps to it through $0233.
 * WAITS: as that routine does.
 * Entry: routine, its address in bank C2; self, the enemy's record. Exit: nothing.
 */
void EnemyRunCalled(u16 routine, u16 self)
{
    wr16(command_pointer, routine);
    EnemyCommandCallJump(rd16(command_pointer), self);
}

/*
 * @routine C2:3922 EnemyCommandSetAny
 * WHAT IT DOES: Command 17: sets any word of the enemy's record.
 * HOW: Two words, the place in the record and what goes there.
 * WAITS: no.
 * Entry: at, the place in the row. Exit: the enemy's record, and the next command's place.
 */
struct r_x16_y16 EnemyCommandSetAny(u16 at)
{
    u16 self = rd16(actor_now);
    u16 place = command_word(at);
    u16 word;

    wr16(command_pointer, (u16)(place + rd16(actor_now)));
    word = command_word((u16)(at + 2));
    wr16(AT(0x7E, rd16(command_pointer)), word);
    return (struct r_x16_y16){ self, (u16)(at + 4) };
}

/*
 * @routine C2:3934 EnemyCommandMessage
 * WHAT IT DOES: Command 18: asks for a message.
 * HOW: The word goes to the message routine.
 * WAITS: no.
 * Entry: at, the place in the row. Exit: the enemy's record, and the next command's place.
 */
struct r_x16_y16 EnemyCommandMessage(u16 at)
{
    (void)ActorAskForMessage(command_word(at));
    return (struct r_x16_y16){ rd16(actor_now), (u16)(at + 2) };
}

/*
 * @routine C2:3940 EnemyCommandWeapon
 * WHAT IT DOES: Command 19: gives the enemy another weapon, with the values that go with it.
 * HOW: The low byte of the word goes to the routine in bank C0 that works an actor's values out.
 * WAITS: as that routine does.
 * Entry: at, the place in the row. Exit: the enemy's record, and the next command's place.
 */
struct r_x16_y16 EnemyCommandWeapon(u16 at)
{
    u16 weapon = command_word(at);

    StatusDoorActorSetKind((u8)weapon, rd16(actor_now));
    return (struct r_x16_y16){ rd16(actor_now), (u16)(at + 2) };
}

/*
 * @routine C2:394F EnemyCommandSound
 * WHAT IT DOES: Command 20: plays a sound.
 * HOW: The low byte of the word is the sound; the order's last word is 15.
 * WAITS: as the handing over does.
 * Entry: at, the place in the row. Exit: the enemy's record, and the next command's place.
 */
struct r_x16_y16 EnemyCommandSound(u16 at)
{
    SoundActorEffect((u8)command_word(at), 0x000F);
    return (struct r_x16_y16){ rd16(actor_now), (u16)(at + 2) };
}

/*
 * @routine C2:395C EnemyCommandGoOnAt
 * WHAT IT DOES: Command 21: goes on with the commands somewhere else.
 * HOW: The word is the address of the other row in the same bank.
 * WAITS: no.
 * Entry: at, the place in the row. Exit: 0, the place in the new row.
 */
u16 EnemyCommandGoOnAt(u16 at)
{
    wr16(setup_script_at, command_word(at));
    return rd16(word_zero);
}

/*
 * @routine C2:3963 ActorAskForMessage
 * WHAT IT DOES: Hands a message over unless messages are turned off.
 * HOW: The top bit of $0362 turns them off.
 * WAITS: no.
 * Entry: message. Exit: what the message routine hands back, or the message itself if they are off.
 */
u16 ActorAskForMessage(u16 message)
{
    u16 off = rd16(actor_messages_off);

    if (off & 0x8000) {
        return message;
    }
    return EffectDoorObjectOrder(message, off);
}

/*
 * @routine C2:396D EnemyPrepareSpell
 * WHAT IT DOES: Writes a spell and its targets into an enemy's record.
 * HOW: The spell goes to $170, the number of targets to $176 and the targets' numbers to $178 and on.
 * Characters are targets 1 to 3, enemies 4 to 6. The upper byte of the word says who: without $02 the
 * characters, one (the one the enemy looks at) or with $01 all that are in play and up; with $02 the enemies,
 * the caster alone or with $01 all of them.
 * WAITS: no.
 * Entry: spell, with whom it is for in the upper byte; self, the enemy's record; y, anything. Exit: the
 * enemy's record; and y, or the record of the last actor looked at.
 */
struct r_x16_y16 EnemyPrepareSpell(u16 spell, u16 self, u16 y)
{
    u8 whom;

    wr16(actor_scratch_1, spell);
    wr8(actor_spell + self, rd8(actor_scratch_1));
    wr8(cast_spell_spirit + self, 0);
    wr8(actor_targets + self, 0);
    wr8(actor_targets + 1 + self, 0);
    wr8(actor_targets + 2 + self, 0);
    whom = rd8(actor_scratch_1 + 1);
    if (whom & FOR_ALL) {
        if (whom & FOR_ENEMIES) {
            return list_targets(self, ENEMY_RECORDS, 4);
        }
        return list_targets(self, HERO_RECORDS, 1);
    }
    wr8(actor_target_count + self, 1);
    if (whom & FOR_ENEMIES) {
        wr8(actor_targets + self, (u8)(rd8(actor_now_number) + 4));
    } else {
        wr8(actor_targets + self, (u8)(rd8(actor_nearest_hero + self) + 1));
    }
    return (struct r_x16_y16){ self, y };
}
