/* The scripts of held things and effects: which frame is shown and for how long. */
#include "som.h"

enum { EFFECT = 0xE0, CASTING = 0x80, ON_TARGET = 0xC0, SHOTS = 0xE0 };
enum { KIND_TRAIL = 4, KIND_BRIEF = 5 };        /* kinds of spell picture in $E110 */

/*
 * @routine C1:818F EffectScriptStep
 * WHAT IT DOES: One frame of the script of the effect an object is under.
 * HOW: The kind is in the top three bits of $E060: $80 a hero casting, $E0 shots on their way, $C0 a
 * spell on its target. Others have no script.
 * WAITS: as the spell rule does that a finished script calls.
 * Entry: the effect's byte in the low half of a, the object's record, y. Exit: those as they are left.
 */
struct r_a16_x16_y8 EffectScriptStep(u16 a, u16 who, u8 y)
{
    struct r_a16_x16_y8 end = { a & 0xFFE0, who, y };

    wr8(object_new_frame + who, 0);
    switch (LO(a) & EFFECT) {
    case CASTING:
        return EffectScriptCasting(end.a, who, y);
    case SHOTS: {
        struct r_a16_y8 stepped = EffectScriptShots(end.a, who, y);
        end.a = stepped.a;
        end.y = stepped.y;
        break;
    }
    case ON_TARGET:
        return EffectScriptOnTarget(end.a, who, y);
    default:
        break;
    }
    return end;
}

/*
 * @routine C1:81AF EffectScriptOnTarget
 * WHAT IT DOES: One frame of a spell on its target; when its script is over the spell takes effect and the
 * target is given back to itself.
 * HOW: Kind 5 stands still while $E114 is not 0. At the end the effect is cleared, the rule for the spell
 * is called, the target's speeds, state and scripts are put back and so is its weapon. $E121 with 6 in it
 * sends the party through the kept door, if there is one, and clears $E0.
 * WAITS: as C1:E76D does.
 * Entry: the high byte of a, the target's record, y. Exit: those as they are left.
 */
struct r_a16_x16_y8 EffectScriptOnTarget(u16 a, u16 who, u8 y)
{
    enum { THROUGH_DOOR = 6, GO_TO_DOOR = 0x0800 };
    struct r_a16_x16_y8 end = { a, who, y };

    if (rd8(shot_kind + who) == KIND_BRIEF) {
        u8 held = rd8(object_held_motion + who);
        if (held != 0) {
            end.a = W(HI(a), held);
            return end;
        }
    }
    struct r_a16_y8_c script = EffectScriptFrame(a, who, y);
    if (!script.c) {
        end.a = script.a;
        end.y = script.y;
        return end;
    }

    u8 what = rd8(object_used_item + who);
    wr8(object_effect + who, 0);
    wr8(object_new_frame + who, 0);
    wr8(object_held_pieces + who, 0);
    struct r_a16_v restored = MagicTargetRestore(who);
    struct r_a16_x16_y16_c_v ended = MagicWeaponBack(restored.a, who, who);
    end.a = W(HI(ended.a), what);
    end.x = ended.x;
    end.y = (u8)ended.y;
    if (what == THROUGH_DOOR) {
        u16 door = rd16(door_kept);
        end.a = door;
        if (door != 0) {
            struct r_a16_y16_v gone = EventStartFar(door | GO_TO_DOOR, ended.y, ended.v);
            end.a = gone.a;
            end.y = (u8)gone.y;
        }
        wr8(leave_way_and_facing, 0);
    }
    return end;
}

/*
 * @routine C1:8245 EffectScriptCasting
 * WHAT IT DOES: One frame of a hero's casting; when the script is over the spell sets out.
 * HOW: EffectScriptFrame, and at the end MagicSpellRelease.
 * WAITS: no.
 * Entry: the high byte of a, the caster's record, y. Exit: those as they are left.
 */
struct r_a16_x16_y8 EffectScriptCasting(u16 a, u16 who, u8 y)
{
    struct r_a16_y8_c script = EffectScriptFrame(a, who, y);
    struct r_a16_x16_y8 end = { script.a, who, script.y };

    if (script.c) {
        struct r_a16_x16_y16_c_v released = MagicSpellRelease(who);
        end.a = released.a;
        end.x = released.x;
        end.y = (u8)released.y;
    }
    return end;
}

/*
 * @routine C1:824E EffectScriptShots
 * WHAT IT DOES: One frame of the pictures of a spell's shots on their way.
 * HOW: A script that has ended starts over at once; the first and the second script address ($E0FC and
 * $E0FE) serve that. The shots of kind 4 move here, by the frames: a start of the script sets their points
 * anew, and each frame turns them on.
 * WAITS: as MagicTrailTurn does.
 * Entry: the high byte of a, the caster's record, y. Exit: a and y as they are left.
 */
struct r_a16_y8 EffectScriptShots(u16 a, u16 who, u8 y)
{
    for (;;) {
        struct r_a16_y8_c script = EffectScriptFrame(a, who, y);
        a = script.a;
        y = script.y;
        if (!script.c) {
            break;
        }
        u16 again = rd16(object_effect_script_start + who);
        wr16(object_effect_script + who, again);
        u8 kind = rd8(shot_kind + who);
        a = W(HI(again), kind);
        if (kind == KIND_TRAIL) {
            struct r_a16_y8 aimed = MagicTrailAim(who);
            a = aimed.a;
            y = aimed.y;
        }
    }
    u8 kind = rd8(shot_kind + who);
    if (kind == KIND_TRAIL) {
        return MagicTrailTurn(who, y);
    }
    struct r_a16_y8 end = { W(HI(a), kind), y };
    return end;
}

/*
 * @routine C1:8276 EffectScriptFrame
 * WHAT IT DOES: Counts the current frame's time down and takes the next frame from the script.
 * HOW: The script is in bank $D1. Bytes from $80 on are orders and are carried out first, as many as
 * there are. A frame has two bytes: time in the low three bits (4 and more count as 0) and the two that
 * turn the picture over, then the frame's number, $FF for no picture. A spell on its target moves only for
 * one frame of its script: its speeds, which the orders have set, are taken over into the effect's own
 * and cleared. Coming here means that something new is to be drawn, which $E00C says.
 * WAITS: no.
 * Entry: the high byte of a, the object's record, y. Exit: junk in a, y as the orders leave it; the carry
 * is set when the script is over.
 */
struct r_a16_y8_c EffectScriptFrame(u16 a, u16 who, u8 y)
{
    enum { SCRIPT_BANK = 0xD1, ORDER = 0x80, TIMES = 4, NO_PICTURE = 0xFF };
    struct r_a16_y8_c end = { a, y, false };

    wr8(scratch_c, SCRIPT_BANK);
    u8 left = rd8(object_frame_time + who);
    if (left != 0) {
        left--;
        wr8(object_frame_time + who, left);
        end.a = W(HI(a), left);
        return end;
    }

    wr16(scratch_a, rd16(object_effect_script + who));
    for (;;) {
        u8 order = rd8(rd24(scratch_a));
        if (!(order & ORDER)) {
            break;
        }
        struct r_y8_c_drop done = EffectScriptOrder(order, who, end.y);
        end.y = done.y;
        if (done.drop) {
            end.a = W(rd8(scratch_b), 0);
            end.c = done.c;
            return end;
        }
        if (!done.c) {
            break;
        }
    }

    if (rd8(object_effect + who) == ON_TARGET) {
        wr16(object_free_speed_x + who, rd16(object_speed_x + who));
        wr16(object_free_pause + who, rd16(object_pace + who));
        wr16(object_speed_x + who, 0);
        wr16(object_pace + who, 0);
    }
    wr16(object_effect_script + who, (u16)(rd16(scratch_a) + 2));
    inc8(object_new_frame + who);

    u16 step = rd16(rd24(scratch_a));
    wr8(object_flags + who, (u8)(LO(step) << 1));
    u8 time = step & 7;
    if (time >= TIMES) {
        time = 0;
    }
    wr8(object_frame_time + who, time);
    if (HI(step) == NO_PICTURE) {
        wr8(object_new_frame + who, 0);
        wr8(object_held_pieces + who, 0);
        end.a = W(time, NO_PICTURE);
        return end;
    }
    end.a = (u16)(HI(step) << 1);
    wr16(object_frame_offset + who, end.a);
    wr8(object_held_shift + who, 0);
    return end;
}

/*
 * @routine C1:82F6 EffectScriptOver
 * WHAT IT DOES: Ends the work on a script that is over, past the routine that was at it.
 * HOW: The original pulls that routine's return address into Y and returns with the carry set, so that
 * the one before it goes on.
 * WAITS: no.
 * Entry: the address that was pulled. Exit: its low byte in y, the carry set.
 */
struct r_y8_c EffectScriptOver(u16 back_to)
{
    struct r_y8_c end = { (u8)back_to, true };
    return end;
}

/*
 * @routine C1:82F9 EffectScriptOrder
 * WHAT IT DOES: Carries out one order of an effect's script.
 * HOW: $FF ends the script, or goes back to where a part of it was called from: $E05D says so and $E05E
 * has the place. Orders below $B0 have one byte, below $F0 two, below $F8 three, the others four; each
 * group has its routine, which moves the script's address at $00 on.
 * WAITS: no.
 * Entry: the order, the object's record, y; the script's address at $00. Exit: y as it is left, the carry
 * set; drop when the script is over and the caller's caller goes on.
 */
struct r_y8_c_drop EffectScriptOrder(u8 order, u16 who, u8 y)
{
    enum { END = 0xFF, TWO_BYTES = 0xB0, THREE_BYTES = 0xF0, FOUR_BYTES = 0xF8, FRAME_GOES_ON = 0x8294 };
    struct r_y8_c_drop end = { y, true, false };

    if (order == END) {
        wr8(object_frame_time + who, 0);
        if (rd8(object_steps_away + who) == 0) {
            struct r_y8_c over = EffectScriptOver(FRAME_GOES_ON);
            end.y = over.y;
            end.c = over.c;
            end.drop = true;
            return end;
        }
        wr8(object_steps_away + who, 0);
        wr16(scratch_a, rd16(object_target + who));
    } else if (order < TWO_BYTES) {
        end.y = (u8)ObjectOrderShort(order, who, y, false).y;
    } else if (order < THREE_BYTES) {
        end.y = (u8)ObjectOrderPair(order, who, false).y;
    } else if (order < FOUR_BYTES) {
        end.y = (u8)ObjectOrderMiddle(order, who).y;
    } else {
        end.y = (u8)ObjectOrderLong(order, who).y;
    }
    return end;
}
