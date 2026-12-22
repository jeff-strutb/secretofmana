/* Spell effects: a whole effect from its start to its end.
 *
 * The record of a running effect is $2E bytes:
 *     +0 up to four parts of 8 bytes: the target's number, the part's own record, the routine
 *        that moves the part and the one that ends it; the last is for the pictures
 *     +32 and +34 place of the start, line and across   +36 direction   +37 which effect
 *     +38 a flag from the direct page   +39 how many targets   +40 the caster's record
 *     +42 how many frames at most   +44 not 0 if the effect is to be shown once more
 */
#include "som.h"

enum { RECORD_SIZE = 0x2E, PARTS = 4, PART_SIZE = 8 };
enum { UPWARD = 0xC0, DOWNWARD = 0x40, RIGHTWARD = 0x00, LEFTWARD = 0x80 };
enum { BACKWARD = 0x0080, ALONG_LINES = 0x0040 };

/*
 * @routine C1:397D EffectDirection
 * WHAT IT DOES: Gives an effect the direction its caster looks in.
 * HOW: Bit 6 stands for up and down, bit 7 for up or left.
 * WAITS: no.
 * Entry: the actor's record. Exit: the two bits.
 */
u8 EffectDirection(u16 actor)
{
    switch (rd8(actor_facing + actor)) {
    case 0:
        return UPWARD;
    case 1:
        return DOWNWARD;
    case 2:
        return RIGHTWARD;
    default:
        return LEFTWARD;
    }
}

/*
 * @routine C1:39A1 EffectKeepVideoMemory
 * WHAT IT DOES: Saves the part of video memory that the effects draw over.
 * HOW: Takes $380 bytes and puts six blocks of tiles on the list of transfers, from the table
 * at DC:FC6A.
 * WAITS: with every transfer record taken, until the vertical blank has sent some.
 * Entry: nothing. Exit: nothing.
 */
void EffectKeepVideoMemory(void)
{
    enum { KEPT_BYTES = 0x0380, BLOCKS = 6, SAVE_LIST = 0xFC6A };
    u16 memory = EffectMemoryTake(KEPT_BYTES);

    wr16(effect_kept_tiles, memory);
    EffectSendPictures(BLOCKS, memory, SAVE_LIST);
}

/*
 * @routine C1:39BA EffectRestoreVideoMemory
 * WHAT IT DOES: Brings back the part of video memory that the effects drew over.
 * HOW: The same six blocks of tiles the other way, from the table at DC:FC7C.
 * WAITS: with every transfer record taken, until the vertical blank has sent some.
 * Entry: nothing. Exit: nothing.
 */
void EffectRestoreVideoMemory(void)
{
    enum { BLOCKS = 6, RESTORE_LIST = 0xFC7C };

    EffectSendPictures(BLOCKS, rd16(effect_kept_tiles), RESTORE_LIST);
}

/*
 * @routine C1:39CD EffectOpen
 * WHAT IT DOES: Gets everything ready for a spell effect and fills in its record.
 * HOW: Opens the work RAM, the picture registers, the palettes, the list of transfers and the
 * effects' own vertical blank, and saves video memory. The spell decides which of the seven
 * effects it is; for any other the record is given back. Up to three targets are taken over,
 * and the effect starts 20 dots in front of the caster.
 * WAITS: no.
 * Entry: the caster's record. Exit: the effect's record, or 0 if the spell has no effect.
 */
u16 EffectOpen(u16 actor)
{
    enum { VARIABLES = 0x0238, COLOURS = 0x0600, COLOURS_LENGTH = 0x0018, TO_COLOURS = 2 };
    enum { FLAG = 0x08, IN_FRONT = 20 };
    u16 record, effect, distance, direction;
    u8 number, target;

    EffectMemoryOpen(VARIABLES);
    EffectRegistersOpen();
    EffectQueueOpen(EffectPalettesOpen());
    record = EffectQueueTakeRecord(TO_COLOURS);
    wr16(record_head + 4 + record, 0);
    wr16(record_head + 10 + record, 0);
    wr16(record_head + 2 + record, COLOURS);
    wr16(record_head + 5 + record, COLOURS_LENGTH);
    (void)EffectQueueAdd(record);
    EffectBlankTake();
    EffectKeepVideoMemory();

    effect = EffectMemoryTakeFilled(0, RECORD_SIZE);
    wr8(effect_palette_flag + effect, rd8(object_tiles_flip + 1) & FLAG);
    switch (rd8(actor_spell + actor)) {
    case 0x0C:
        number = 0;
        break;
    case 0x0D:
        number = 1;
        break;
    case 0x24:
        number = 2;
        break;
    case 0x25:
        number = 3;
        break;
    case 0x10:
        number = 4;
        break;
    case 0x1F:
        number = 5;
        break;
    case 0x28:
        number = 6;
        break;
    default:
        EffectMemoryGive(effect);
        return 0;
    }
    wr8(effect_number + effect, number);
    wr8(effect_heading + effect, EffectDirection(actor));

    target = rd8(actor_spell_target_1 + actor);
    wr8(record_head + effect, (u8)(target - 1));
    inc8(effect_target_count + effect);
    target = rd8(actor_spell_target_2 + actor);
    if (target != 0) {
        wr8(record_head + 8 + effect, (u8)(target - 1));
        inc8(effect_target_count + effect);
        target = rd8(actor_spell_target_3 + actor);
        if (target != 0) {
            wr8(actor_facing + effect, (u8)(target - 1));
            inc8(effect_target_count + effect);
        }
    }

    wr16(actor_y + effect, rd16(actor_x + actor));
    wr16(actor_x + effect, rd16(actor_y + actor));
    wr16(effect_caster + effect, actor);
    direction = rd16(effect_heading + effect);
    distance = (direction & BACKWARD) != 0 ? (u16)-IN_FRONT : IN_FRONT;
    if ((direction & ALONG_LINES) != 0) {
        wr16(actor_x + effect, (u16)(distance + rd16(actor_x + effect)));
    } else {
        wr16(actor_y + effect, (u16)(distance + rd16(actor_y + effect)));
    }
    return effect;
}

/*
 * @routine C1:3AC5 EffectClose
 * WHAT IT DOES: Ends a showing of a spell effect, and the effect with it unless it is to be
 * shown once more.
 * HOW: Calls the routine that ends each of the four parts and clears the part. If the effect
 * asks for another showing its record is kept. Else the record is given back, video memory is
 * brought back and the vertical blank goes to the game again. The routines are reached with
 * a return to their address in the effect's record.
 * WAITS: for a vertical blank or two at the end of the effect, and as the parts' ends do.
 * Entry: the effect's record, or 0 if there was no effect. Exit: the record for another
 * showing, or 0.
 */
u16 EffectClose(u16 effect)
{
    u16 part, routine;

    if (effect != 0) {
        part = effect;
        for (u16 left = PARTS; left != 0; left--) {
            routine = rd16(record_head + 6 + part);
            if (routine != 0) {
                EffectPartCloseJump(routine, rd16(record_head + 2 + part), effect);
            }
            wr16(record_head + 4 + part, 0);
            wr16(record_head + 2 + part, 0);
            wr16(record_head + 6 + part, 0);
            part = (u16)(part + PART_SIZE);
        }
        if (rd16(effect_once_more + effect) != 0) {
            return effect;
        }
        EffectMemoryGive(effect);
        (void)EffectWaitBlank();
    }
    EffectRestoreVideoMemory();
    (void)EffectWaitBlank();
    EffectBlankGive();
    return 0;
}

/* Moves every part of an effect on by a frame; whether all of them are over. */
static bool step_parts(u16 effect)
{
    u16 over = 0x00FF;
    u16 part = effect;
    u16 routine, answer;

    for (u16 left = PARTS; left != 0; left--) {
        routine = rd16(record_head + 4 + part);
        answer = 0;
        if (routine != 0) {
            answer = EffectPartStepJump(routine, rd16(record_head + 2 + part));
        }
        over &= answer ^ 0x00FF;
        part = (u16)(part + PART_SIZE);
    }
    (void)EffectWaitBlank();
    return (over & 0x00FF) != 0;
}

/*
 * @routine C1:3B3C EffectRun
 * WHAT IT DOES: Shows a whole spell effect, from the opening to the end; the game stands still
 * meanwhile.
 * HOW: The effect's own start fills in the four parts of the record. Each frame the parts are
 * moved on; a part answers with a low byte of $FF while it has more to show and 0 when it is
 * over. It ends when all are, or after as many frames as the start asked for, 0 meaning
 * 65536. An effect that asks for it is started once more. For a spell without an effect all
 * that was opened is closed at once.
 * WAITS: for a vertical blank each frame.
 * Entry: the caster's record, of which bits 9 to 12 count. Exit: nothing.
 */
void EffectRun(u16 caster)
{
    enum { ACTORS = 0xE000, WHICH = 0x1E00 };
    u16 effect = EffectOpen((u16)((caster & WHICH) + ACTORS));
    u16 number, frames;

    if (effect == 0) {
        (void)EffectClose(0);
        return;
    }
    do {
        (void)EffectWaitBlank();
        number = rd16(effect_number + effect) & 0x00FF;
        EffectDoorOpenTable((u16)(number << 1), effect);
        frames = rd16(effect_frames_most + effect);
        (void)EffectWaitBlank();
        while (!step_parts(effect)) {
            frames--;
            if (frames == 0) {
                break;
            }
        }
    } while (EffectClose(effect) != 0);
}
