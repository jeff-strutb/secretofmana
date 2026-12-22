/* A spell on its target: how it lands, what is put aside meanwhile, and the end. */
#include "som.h"

enum { FIRST_ENEMY = 0x600 };
enum { NUMBER = 0x40, ON_TARGET = 0xC0 };       /* kinds of effect in $E060 */
enum { LANDS = 0x80 };                          /* in $E108: a spell waits to be shown */

/*
 * @routine C1:81F2 MagicTargetRestore
 * WHAT IT DOES: The picture of a spell on its target is over: the spell takes effect and the target goes on
 * where it was.
 * HOW: The rule for a landing spell works it out from the caster in $E10C. With 1 in the low byte of
 * $E118 a routine is called instead that does nothing. C1:CA4F sees to the cycles of the colours. Then what
 * MagicTargetBegin put aside comes back: what the target was at, its speeds, its colours' cycle and the
 * place its script was called from.
 * WAITS: no.
 * Entry: the target's record. Exit: the last word put back, the overflow flag as C1:CA4F leaves it.
 */
struct r_a16_v MagicTargetRestore(u16 target)
{
    u16 caster = rd16(object_spell_caster + target);
    u8 a;

    if (rd8(object_free_x + target) == 1) {
        a = rd8(object_used_item + target);
        StatusDoorNothing();
    } else {
        a = StatusDoorPairTouch(target, caster);
    }
    struct r_a16_v end;
    end.v = ObjectColoursRestOfY(a, target);
    wr8(object_deed + target, rd8(second_shot_x + target));
    wr8(object_steps_away + target, rd8(second_shot_x + 1 + target));
    wr8(object_rise + target, 0xFF);
    wr16(part_cycle_flags + target, rd16(object_part_cycle_kept + target));
    wr16(part_cycle_last + target, rd16(second_shot_wait + target));
    wr16(object_speed_x + target, rd16(third_shot_wait + target));
    wr16(object_rise + target, rd16(second_shot_heading + target));
    end.a = rd16(second_shot_y + target);
    wr16(object_target + target, end.a);
    return end;
}

/*
 * @routine C1:87C2 MagicTargetBegin
 * WHAT IT DOES: Starts the picture of a spell on its target.
 * HOW: $E108 is cleared. Nothing more with bit 7 of $F1 set or for the actor an event has in hand. Kind,
 * spell and power, left at $E109 to $E10B when the spell landed, choose picture, colours, list of frames
 * and script. What the target was at is put aside in $E122 to $E135, the target stops and is marked
 * busy, and the effect's own place and speeds are cleared. Kind 7 becomes kind 0 with $FFC0 as its place, 64
 * dots up.
 * WAITS: no.
 * Entry: the high byte of a, x, the target's record, carry and overflow. Exit: when nothing is begun the high
 * byte of a, x and overflow as they came, the low byte of a the flag that stopped it ($F1 or $D0), and
 * the carry set if a compare with a record found the actor in hand; else
 * the last colour, the record, the place in the palettes, the carry set for kinds from 7 on.
 */
struct r_a16_x16_y16_c_v MagicTargetBegin(u16 a, u16 x, u16 target, bool c, bool v)
{
    enum { KIND_FROM_ABOVE = 7, BUSY = 0x40 };
    struct r_a16_x16_y16_c_v end = { a, x, target, c, v };

    wr8(object_used_item + target, 0);
    wr8(object_spell_waits + target, 0);
    u8 halted = rd8(hold_marks);
    if (halted & 0x80) {
        end.a = W(HI(a), halted);
        return end;
    }
    u8 event = rd8(event_state);
    if (event != 0) {
        u16 held = target < FIRST_ENEMY ? rd16(led_hero) : rd16(event_object);
        if (target == held) {
            end.a = W(HI(a), event);
            end.c = true;
            return end;
        }
    }

    wr8(shot_kind + target, rd8(object_spell_kind + target));
    u8 power = rd8(object_spell_power + target);
    u16 spell = W(power, rd8(object_spell_number + target));
    struct r_x16_v opened = EffectPictureOfSpell(spell, target);
    target = opened.x;
    struct r_a16_c_v found = EffectSpellLook(spell, opened.v);
    u16 look = found.a;

    wr8(object_effect_colours + target, rd8(spell_cast_script + look));
    wr8(object_effect + target, ON_TARGET);
    wr8(second_shot_x + target, rd8(object_deed + target));
    wr8(second_shot_x + 1 + target, rd8(object_steps_away + target));
    wr8(object_deed + target, BUSY);
    wr8(object_held_motion + target, 0);
    wr8(object_steps_away + target, 0);
    wr8(object_frame_time + target, 0);
    wr8(object_new_frame + target, 0);
    wr8(object_held_shift + target, 0);
    wr8(object_held_pieces + target, 0);
    wr16(object_part_cycle_kept + target, rd16(part_cycle_flags + target));
    wr16(second_shot_wait + target, rd16(part_cycle_last + target));
    wr16(second_shot_y + target, rd16(object_target + target));
    wr16(third_shot_wait + target, rd16(object_speed_x + target));
    wr16(second_shot_heading + target, rd16(object_rise + target));
    wr16(object_effect_script + target, rd16(spell_look_target_script + look));
    wr16(object_held_list + target, rd16(spell_look_frames + look));
    wr16(part_cycle_flags + target, 0);
    wr16(object_speed_x + target, 0);
    wr16(object_rise + target, 0);
    wr16(object_free_x + target, 0);
    wr16(object_free_y + target, 0);
    wr16(object_free_speed_x + target, 0);
    wr16(object_free_pause + target, 0);

    u8 kind = rd8(shot_kind + target);
    if (kind == KIND_FROM_ABOVE) {
        wr8(shot_kind + target, 0);
        wr8(object_free_y + target, 0xC0);
        wr8(object_free_y + 1 + target, 0xFF);
    }
    struct r_a16_y16 loaded = EffectColoursLoad(rd8(object_effect_colours + target), target);
    end.a = loaded.a;
    end.x = target;
    end.y = loaded.y;
    end.c = kind >= KIND_FROM_ABOVE;
    end.v = found.v;
    return end;
}

/*
 * @routine C1:8D09 MagicSpellLandNext
 * WHAT IT DOES: A spell that was thrown back lands on the one it was thrown at.
 * HOW: MagicSpellLand with the target from A.
 * WAITS: no.
 * Entry: the new target, the caster's record. Exit: as MagicSpellLand.
 */
struct r_a16_y16_c_v MagicSpellLandNext(u16 target, u16 who)
{
    return MagicSpellLand(target, who, target);
}

/*
 * @routine C1:8D12 MagicSpellLand
 * WHAT IT DOES: A spell reaches one of its targets.
 * HOW: Enemies count only with bit 7 of $ED set, and a target has to be in play. The fighting rules say
 * whether the spell is thrown back. If not, kind, spell and power go to $E109 to $E10B of the target and
 * the caster to $E10C, and the picture starts at once if the target is under no effect, has a number over
 * its head, or is under another spell, which is then ended early. Any other effect ends first; bit 7 of
 * $E108 keeps the spell waiting till then.
 * WAITS: no.
 * Entry: the high byte of a, the caster's record, the target's. Exit: junk in a, y as it is left, the
 * overflow flag. When the spell is thrown back a is the new target and the carry is set if the answer of the
 * rules has bit 7; the carry is clear in all other cases.
 */
struct r_a16_y16_c_v MagicSpellLand(u16 a, u16 who, u16 target)
{
    u8 fight = rd8(map_has_fights);
    struct r_a16_y16_c_v end = { a, target, false, (fight & 0x40) != 0 };

    if (!(fight & 0x80) && target >= FIRST_ENEMY) {
        return end;
    }
    u8 state = rd8(object_state + target);
    if (state == 0 || (state & 0x80)) {
        end.a = W(HI(a), state);
        return end;
    }

    (void)rd16(object_chain_shown + who);         /* read and never used */
    struct r_a8_x16 rule = StatusDoorPairExtra(who, target);
    if (rule.a != 0) {
        end.a = rule.x;
        end.c = rule.a >= 0x80;
        return end;
    }

    wr8(object_spell_waits + target, LANDS);
    wr8(object_spell_number + target, rd8(object_cast_spell + who));
    wr8(object_spell_kind + target, rd8(shot_kind + who));
    wr8(object_spell_power + target, rd8(object_cast_power + who));
    u8 effect = rd8(object_effect + target);
    if (effect == ON_TARGET) {
        end.v = MagicTargetRestore(target).v;
    } else if (effect != 0 && effect != NUMBER) {
        wr16(object_spell_caster + target, who);
        end.a = who;
        return end;
    }
    wr16(object_spell_caster + target, who);
    struct r_a16_x16_y16_c_v begun = MagicTargetBegin(who, who, target, false, end.v);
    end.a = begun.a;
    end.y = begun.y;
    end.v = begun.v;
    return end;
}

/*
 * @routine C1:8D80 MagicShotsMove
 * WHAT IT DOES: One frame of a spell's shots; when the last has landed the caster is given back to himself.
 * HOW: As long as one of the kinds at $E110, $E120 and $E130 is not 0 the shots move. After that the
 * colours' cycle is stopped; if a spell waits for the caster himself its picture begins, else his weapon
 * comes back. An enemy without bit 7 of $ED has none to come back.
 * WAITS: no.
 * Entry: the caster's record and y. Exit: y as it is left.
 */
u16 MagicShotsMove(u16 who, u16 y)
{
    u8 kinds = rd8(shot_kind + who);

    kinds |= rd8(second_shot_kind + who);
    kinds |= rd8(third_shot_kind + who);
    if (kinds != 0) {
        return MagicShotsFly(who, y);
    }
    wr8(part_cycle_flags + who, 0);
    u8 pending = rd8(object_spell_waits + who);
    if (pending & LANDS) {
        return MagicTargetBegin(pending, who, who, false, false).y;
    }
    wr8(object_effect + who, 0);
    if (who >= FIRST_ENEMY && !(rd8(map_has_fights) & 0x80)) {
        MagicWeaponBackNothing();
        return y;
    }
    return MagicWeaponBack(pending, who, y).y;
}

/*
 * @routine C1:8DAB MagicWeaponBack
 * WHAT IT DOES: After an effect puts the picture and the colours of the held weapon back.
 * HOW: C0:E9F4 opens the tiles out again. For an enemy with bit 7 of $5C set it is only marked.
 * WAITS: no.
 * Entry: the high byte of a, the object's record, y. Exit: junk in a, the record, y, carry and overflow as
 * they are left; for a marked enemy the carry is set and the overflow flag is bit 6 of $5C.
 */
struct r_a16_x16_y16_c_v MagicWeaponBack(u16 a, u16 who, u16 y)
{
    struct r_a16_x16_y16_c_v end = { a, who, y, true, false };

    if (who >= FIRST_ENEMY) {
        u8 other = rd8(boss_flags);
        if (other & 0x80) {
            end.a = W(HI(a), MagicWeaponBackMark(who));
            end.v = (other & 0x40) != 0;
            return end;
        }
    }
    struct r_a16_y16_c_v drawn = ObjectLoadLookFar(who);
    end.a = drawn.a;
    end.x = rd16(object_now);
    end.y = drawn.y;
    end.c = drawn.c;
    end.v = drawn.v;
    MagicWeaponBackNothing();
    return end;
}

/*
 * @routine C1:8DBE MagicWeaponBackNothing
 * WHAT IT DOES: Nothing: the shared end of the routines before it.
 * HOW: Returns.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MagicWeaponBackNothing(void)
{
}

/*
 * @routine C1:8DBF MagicWeaponBackMark
 * WHAT IT DOES: Marks an enemy as done with its effect.
 * HOW: 2 goes to $E001 of its record.
 * WAITS: no.
 * Entry: the enemy's record. Exit: that 2.
 */
u8 MagicWeaponBackMark(u16 who)
{
    enum { DONE = 2 };

    wr8(object_effect_done + who, DONE);
    return DONE;
}
