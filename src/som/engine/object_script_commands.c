/* Animation: the commands between an animation's steps, and what follows on its end. */
#include "som.h"

enum { FIRST_ENEMY = 0x600 };

/*
 * @routine C0:F8B3 ObjectChooseDeed
 * WHAT IT DOES: Lets an object choose what to do next, if it may.
 * HOW: Not while $52, $FF, $F1 or bit 2 of $E8 is set, and not for a record with bit 7
 * in its state. A hero must not be hidden or have bit 7 of $E191 set; while the party
 * gathers (bit 7 of $4E) he only has bit 7 of $E067 and the rest of it cleared. Any other
 * object must not have bit 7 of $E044 set or be the one at $3A. The choice is made by
 * the object's script.
 * WAITS: no.
 * Entry: x the record's offset, y and v only handed on. Exit: x, y and v as the script
 * leaves them, or as given; for a hero v is bit 6 of $4E once that was read.
 */
struct r_x16_y16_v ObjectChooseDeed(u16 who, u16 y, bool v)
{
    struct r_x16_y16_v same = { who, y, v };
    u8 busy = rd8(logo_stage);

    busy |= rd8(leave_state);
    busy |= rd8(hold_marks);
    if (busy != 0 || (rd8(map_arrival_kind) & 4) || (rd8(object_state + who) & 0x80)) {
        return same;
    }
    if (who < FIRST_ENEMY) {
        if (rd8(object_hidden + who) != 0 || (rd8(actor_condition_now + 1 + who) & 0x80)) {
            return same;
        }
        u8 gathering = rd8(party_gathering);
        same.v = (gathering & 0x40) != 0;
        if (gathering & 0x80) {
            wr8(object_walking + who, 0);
            return same;
        }
    } else {
        if ((rd8(object_place_flags + who) & 0x80) || who == rd16(event_object)) {
            return same;
        }
    }
    return ObjectObeyScript(who, same.v);
}

/*
 * @routine C0:F8EE ObjectAnimateNextDeed
 * WHAT IT DOES: An animation is over: the object chooses its next deed and is animated anew.
 * HOW: The choice is left out for a hero a player leads, for an object under an effect
 * and for one whose last order is not carried out. $FF in the note of the running
 * animation makes the next one start from its first step. The routine that called for
 * the command is left for good, as the animation is done from its start.
 * WAITS: no.
 * Entry: x the record's offset, y and v only handed on. Exit: a, x, y, c and v as the
 * animation leaves them.
 */
struct r_a16_x16_y16_c_v ObjectAnimateNextDeed(u16 who, u16 y, bool v)
{
    struct r_x16_y16_v chosen = { who, y, v };

    wr8(object_animated + who, 0xFF);
    u8 busy = rd8(object_player + who);
    busy |= rd8(object_effect + who);
    if (busy == 0 && (rd8(object_order_done + who) & 0x80)) {
        walk_test_place -= 2;       /* one call deeper than from ObjectAnimate */
        chosen = ObjectChooseDeed(who, y, v);
        walk_test_place += 2;
    }
    return ObjectAnimateBody(chosen.x, chosen.y, chosen.v);
}

/* The return address of the one call of ObjectScriptCommand, at C0:F5A7. Pulled to leave its caller, it
   stays in A. */
enum { CALLED_FROM = 0xF5A9 };

/* The script goes on where $00 now points. */
static struct r_a16_x16_y16_c_v_drop go_on(u16 a, u16 who, u16 y, bool v)
{
    return (struct r_a16_x16_y16_c_v_drop){ a, who, y, true, v, false };
}

/* The command is done: past its one byte. */
static struct r_a16_x16_y16_c_v_drop past_command(u16 a, u16 who, u16 y, bool v)
{
    inc16(scratch_a);
    return go_on(a, who, y, v);
}

/* The object stays at this command until its next turn; nothing more is animated now. */
static struct r_a16_x16_y16_c_v_drop stay_here(u16 who, u16 y, bool c, bool v)
{
    wr16(object_script_next + who, rd16(scratch_a));
    return (struct r_a16_x16_y16_c_v_drop){ CALLED_FROM, who, y, c, v, true };
}

/* The end of a script. */
static struct r_a16_x16_y16_c_v_drop end_of_script(u16 who, u16 y, bool v)
{
    enum { STRIKES = 0x20, EVENT_POSE = 0x30, STRIKES_CHARGED = 0x80 };

    wr8(object_frame_time + who, 0);
    if (rd8(object_steps_away + who) != 0) {
        wr8(object_steps_away + who, 0);
        u16 back = rd16(object_target + who);
        wr16(scratch_a, back);
        return go_on(back, who, y, v);
    }

    u8 deed = rd8(object_deed + who);
    if (deed != 0) {
        if (deed & STRIKES_CHARGED) {
            wr8(hero_charge_step + who, 0);
            wr8(hero_charge_level + who, 0);
        }
        if ((deed & STRIKES_CHARGED) || deed == STRIKES) {
            if (rd8(object_missiles_fly + who) == 0) {
                wr8(actor_charge + who, 0);
                u8 lacking = (u8)(100 - rd8(actor_agility + who));
                u8 recharge = (u8)((lacking >> 1) + 50);
                v = recharge >= 0x80;
                wr8(object_recharge + who, recharge);
            }
        } else if (deed == EVENT_POSE && rd8(event_state) != 0) {
            u16 start = rd16(object_script_start + who);
            wr16(scratch_a, start);
            return go_on(start, who, y, v);
        }
        wr8(object_deed + who, 0);
        wr8(object_animation + who, 0);
        wr8(object_forced_time + who, 0);
        wr8(object_event_waits + who, 0);
        wr8(object_speed_x + who, 0);
        wr8(object_speed_y + who, 0);
        wr8(object_rise + who, 0);
    }
    struct r_a16_x16_y16_c_v next = ObjectAnimateNextDeed(who, y, v);
    return (struct r_a16_x16_y16_c_v_drop){ next.a, next.x, next.y, next.c, next.v, true };
}

/*
 * @routine C0:F90B ObjectScriptCommand
 * WHAT IT DOES: Carries out one command in an animation's script.
 * HOW: $FF ends the script: back from steps somewhere else ($E05D); again from the start for
 * deed $30 while an event runs; else the deed is over, after a blow the weapon recharges for
 * 50 frames and half of what the agility lacks to 100 (unless shots are still under way),
 * and the next deed is chosen. $FE holds the object while any of the ailments $7B lasts.
 * $FB lets its shots fly. $FC holds it while bit 6 of its effect or one of the two lowest
 * bits of its condition is set. $FD holds it under an effect; when that is the gathering of
 * power the spell is let go and the script ends here. The rest are orders by length: below
 * $B0 one byte, below $F0 two, below $F8 three, then four. After one of one byte the object
 * may be gone; then nothing more is animated.
 * WAITS: no.
 * Entry: a the command, x the record's offset, y and v handed on, $00 the 24-bit pointer to
 * the command. Exit: c set when the script goes on at $00; drop when the caller is to return
 * at once, with all as it is left. a and y are what the command left there; for an object
 * that stays at its command a is the return address that was pulled.
 */
struct r_a16_x16_y16_c_v_drop ObjectScriptCommand(u16 a, u16 who, u16 y, bool v)
{
    enum { SHOOT = 0xFB, HOLD_BY_EFFECT = 0xFC, LET_SPELL_GO = 0xFD, HOLD_BY_AILMENT = 0xFE, END = 0xFF };
    enum { TWO_BYTES = 0xB0, THREE_BYTES = 0xF0, FOUR_BYTES = 0xF8 };
    enum { GATHERS_POWER = 0x20 };

    u8 command = LO(a);
    if (command == END) {
        return end_of_script(who, y, v);
    }
    if (command == HOLD_BY_AILMENT) {
        if (rd8(actor_condition_now + who) & 0x7B) {
            return stay_here(who, y, true, v);
        }
        return past_command(W(HI(a), 0), who, y, v);
    }
    if (command == SHOOT) {
        struct r_a16_y16_v shot = ObjectShoot(a, who, y, v);
        return past_command(shot.a, who, shot.y, shot.v);
    }
    if (command == HOLD_BY_EFFECT) {
        if ((rd8(object_effect + who) & 0x40) || (rd8(actor_condition_now + who) & 0x03)) {
            return stay_here(who, y, true, v);
        }
        return past_command(W(HI(a), 0), who, y, v);
    }
    if (command == LET_SPELL_GO) {
        u8 effect = rd8(object_effect + who);
        if (effect == 0) {
            return past_command(W(HI(a), 0), who, y, v);
        }
        if (effect != GATHERS_POWER) {
            return stay_here(who, y, effect > GATHERS_POWER, v);
        }
        wr16(object_script_next + who, rd16(scratch_a));
        struct r_a16_x16_y16_c_v gone = MagicSpellLetGo(CALLED_FROM, who, y, true);
        return (struct r_a16_x16_y16_c_v_drop){ gone.a, gone.x, gone.y, gone.c, gone.v, true };
    }
    if (command < TWO_BYTES) {
        struct r_a16_y16_c_v done = ObjectOrderShort(command, who, y, v);
        u8 state = rd8(object_state + who);
        if (state == 0) {
            return stay_here(who, done.y, done.c, done.v);
        }
        return go_on(W(HI(done.a), state), who, done.y, done.v);
    }
    if (command < THREE_BYTES) {
        struct r_a16_y16_v done = ObjectOrderPair(command, who, v);
        return go_on(done.a, who, done.y, done.v);
    }
    if (command < FOUR_BYTES) {
        struct r_a16_y16 done = ObjectOrderMiddle(command, who);
        return go_on(done.a, who, done.y, v);
    }
    struct r_a16_y16_v done = ObjectOrderLong(command, who);
    return go_on(done.a, who, done.y, done.v);
}
