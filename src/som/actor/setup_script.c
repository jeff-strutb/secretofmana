/* The setup scripts: what a boss's fight, or the map, needs before it starts.
 * A script stands in bank C1: a byte that names the command, then its operands, words mostly, and
 * $FF at the end. The place in the script is kept in $0230.
 */
#include "som.h"

enum { SCRIPT_BANK = 0xC1, SCRIPT_END = 0xFF };

/* The next word of the script. */
static u16 script_word(void)
{
    u16 word = rd16(rd24(setup_script_at));

    inc16(setup_script_at);
    inc16(setup_script_at);
    return word;
}

/*
 * @routine C2:21B7 ActorSetupRun
 * WHAT IT DOES: Runs a setup script from its first command to its end.
 * HOW: Steps over each command's byte before the command is run, so that it finds its operands.
 * WAITS: no.
 * Entry: script, its address in bank C1; index, what the low byte of X held. Exit: the low byte of X
 * as the last command left it.
 */
u16 ActorSetupRun(u16 script, u8 index)
{
    wr16(setup_script_at, script);
    wr16(setup_script_at + 2, SCRIPT_BANK);
    for (;;) {
        u8 command = rd8(rd24(setup_script_at));

        if (command == SCRIPT_END) {
            return index;
        }
        inc16(setup_script_at);
        index = ActorSetupCommand(command);
    }
}

/*
 * @routine C2:21D2 ActorSetupCommand
 * WHAT IT DOES: Runs one command of a setup script.
 * HOW: Jumps through the table of 31 commands.
 * WAITS: as the command does.
 * Entry: command, 0 to 30. Exit: the low byte of X as the command left it.
 */
u8 ActorSetupCommand(u8 command)
{
    u16 index = (u16)(command << 1);

    return ActorSetupCommandTable(index, (u8)index);
}

/*
 * @routine C2:2218 ActorSetupColors
 * WHAT IT DOES: Commands 0 and 1: puts a list of colors into one of the 16 sets.
 * HOW: Operands: the number of the colors, the number of the set.
 * WAITS: no.
 * Entry: nothing. Exit: the low byte of X.
 */
u8 ActorSetupColors(void)
{
    u16 colors = script_word();
    u16 set = script_word();

    return EffectColorsLoad(colors, set);
}

/*
 * @routine C2:222A ActorSetupNothingFirst
 * WHAT IT DOES: Commands 2 and 3: nothing.
 * HOW: Returns.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void ActorSetupNothingFirst(void)
{
}

/*
 * @routine C2:222B ActorSetupActor
 * WHAT IT DOES: Command 4: brings an actor into play.
 * HOW: Operands: the actor's flags, the address of its state routine.
 * WAITS: no.
 * Entry: nothing. Exit: the low byte of the new record's address.
 */
u8 ActorSetupActor(void)
{
    u16 flags = script_word();
    u16 routine = script_word();

    return (u8)ActorMake(routine, flags).x;
}

/*
 * @routine C2:223C ActorSetupNothingSecond
 * WHAT IT DOES: Commands 5 and 6: nothing.
 * HOW: Returns.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void ActorSetupNothingSecond(void)
{
}

/*
 * @routine C2:223D ActorSetupClearActors
 * WHAT IT DOES: Command 7: clears the actors' records and the sprite table.
 * HOW: Goes on in the routine that does it.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void ActorSetupClearActors(void)
{
    ActorClearMemory();
}

/*
 * @routine C2:2240 ActorSetupMusic
 * WHAT IT DOES: Command 8: starts a piece of music.
 * HOW: The operand is a word; its low byte is the number the sound program gets.
 * WAITS: as the sound program does.
 * Entry: nothing. Exit: nothing.
 */
void ActorSetupMusic(void)
{
    SoundActorOrderOne((u8)script_word());
}

/*
 * @routine C2:2249 ActorSetupPictureToRam
 * WHAT IT DOES: Commands 9 to 17: unpacks a picture into work RAM.
 * HOW: The operand is the picture's number in the table at D0:BC52.
 * WAITS: no.
 * Entry: nothing. Exit: the low byte of X.
 */
u8 ActorSetupPictureToRam(void)
{
    return (u8)ActorUnpackToRam(script_word());
}

/*
 * @routine C2:2252 ActorSetupPictureToVram
 * WHAT IT DOES: Command 18: unpacks a picture straight into video RAM.
 * HOW: The operand is the picture's number in the table at D0:BC52.
 * WAITS: no.
 * Entry: nothing. Exit: the low byte of X.
 */
u8 ActorSetupPictureToVram(void)
{
    return ActorUnpackToVram(script_word());
}

/*
 * @routine C2:225B ActorSetupPutWord
 * WHAT IT DOES: Command 19: writes a word into work RAM.
 * HOW: Operands: the address in bank 7E, the word. The address passes through $0233.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void ActorSetupPutWord(void)
{
    u16 word;

    wr16(command_pointer, script_word());
    word = script_word();
    wr16(AT(0x7E, rd16(command_pointer)), word);
}

/*
 * @routine C2:226C ActorSetupSkipFirst
 * WHAT IT DOES: Command 20: nothing any more; its operand is stepped over.
 * HOW: Goes on in an empty routine.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void ActorSetupSkipFirst(void)
{
    (void)script_word();
    ActorSetupEmpty();
}

/*
 * @routine C2:2275 ActorSetupSkipSecond
 * WHAT IT DOES: Command 21: nothing any more; its operand is stepped over.
 * HOW: Goes on in the same empty routine.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void ActorSetupSkipSecond(void)
{
    (void)script_word();
    ActorSetupEmpty();
}

/*
 * @routine C2:227E ActorSetupPlacedActor
 * WHAT IT DOES: Command 22: brings an actor into play and puts it where the map's list says.
 * HOW: Operands as those of command 4; the rest is done by ActorPlaceFromMap.
 * WAITS: as the routine that loads the enemy's data does.
 * Entry: nothing. Exit: the low byte of X.
 */
u8 ActorSetupPlacedActor(void)
{
    u16 flags = script_word();
    u16 routine = script_word();

    return ActorPlaceFromMap(ActorMake(routine, flags).x);
}

/*
 * @routine C2:23DA ActorSetupBoss
 * WHAT IT DOES: Command 25: brings a boss into play and puts it where the map's list says.
 * HOW: The operand is the boss's number; its record is filled from the table at D0:BC34.
 * WAITS: as the routine that loads the enemy's data does.
 * Entry: nothing. Exit: the low byte of X.
 */
u8 ActorSetupBoss(void)
{
    return ActorPlaceFromMap(EnemyMakeFromDescription(script_word()));
}

/*
 * @routine C2:23E7 ActorSetupTurnPicture
 * WHAT IT DOES: Command 26: unpacks a picture into the high bytes of video RAM, as mode 7 wants its dots.
 * HOW: The operand is the picture's number in the table at D0:BC52.
 * WAITS: no.
 * Entry: nothing. Exit: the low byte of X.
 */
u8 ActorSetupTurnPicture(void)
{
    return ActorUnpackTurnPicture(script_word());
}

/*
 * @routine C2:2459 ActorSetupCall
 * WHAT IT DOES: Command 28: runs a routine of this bank.
 * HOW: Reads the operand and takes the first of the two steps over it; the rest is in ActorSetupJump.
 * WAITS: as the routine does.
 * Entry: nothing. Exit: nothing.
 */
void ActorSetupCall(void)
{
    u16 routine = rd16(rd24(setup_script_at));

    inc16(setup_script_at);
    ActorSetupJump(routine);
}

/*
 * @routine C2:245D ActorSetupJump
 * WHAT IT DOES: Goes to the routine a setup script names.
 * HOW: Takes the second step over the operand, then jumps through $0233. The scripts name one routine,
 * C2:8F20 (C2:8F16 in the Japanese version), which unpacks one of two mode 7 pictures.
 * WAITS: as the routine does.
 * Entry: routine, its address in bank C2. Exit: nothing.
 */
void ActorSetupJump(u16 routine)
{
    inc16(setup_script_at);
    wr16(command_pointer, routine);
    ActorSetupRoutineJump(rd16(command_pointer));
}

/*
 * @routine C2:2464 ActorSetupTwicePackedPicture
 * WHAT IT DOES: Command 29: unpacks a picture that is packed twice into video RAM.
 * HOW: The operand is the picture's number in the table at D0:BC52.
 * WAITS: no.
 * Entry: nothing. Exit: the low byte of X.
 */
u8 ActorSetupTwicePackedPicture(void)
{
    return ActorUnpackTwiceToVram(script_word());
}

/*
 * @routine C2:246D ActorSetupTwicePackedTurnPicture
 * WHAT IT DOES: Command 30: unpacks a picture that is packed twice into the high bytes of video RAM.
 * HOW: The operand is the picture's number in the table at D0:BC52.
 * WAITS: no.
 * Entry: nothing. Exit: the low byte of X.
 */
u8 ActorSetupTwicePackedTurnPicture(void)
{
    return ActorUnpackTwiceTurnPicture(script_word());
}

/*
 * @routine C2:272C ActorSetupEmpty
 * WHAT IT DOES: Nothing; commands 20 and 21 end here.
 * HOW: Returns.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void ActorSetupEmpty(void)
{
}

/*
 * @routine C2:8F20 ActorSetupFightPicture
 * WHAT IT DOES: The routine the setup scripts name: unpacks one of two mode 7 pictures.
 * HOW: Picture $19 while the word at $E6B6 is 0, else $18.
 * WAITS: as the unpacking does.
 * Entry: nothing. Exit: nothing.
 */
void ActorSetupFightPicture(void)
{
    (void)ActorUnpackTurnPicture(rd16(first_enemy_own_word) == 0 ? 0x0019 : 0x0018);
}
