/* Bringing an object to rest: its colours, its attack and its speed. */
#include "som.h"

enum { FIRST_ENEMY = 0x600 };

/* Bit 7 of $5C: only the three heroes have plain records. Bit 6 comes out as
   the overflow flag. */
static bool enemies_apart(bool *overflow)
{
    u8 mode = rd8(boss_flags);
    *overflow = (mode & 0x40) != 0;
    return (mode & 0x80) != 0;
}

/*
 * @routine C1:CA4F ObjectColoursRestOfY
 * WHAT IT DOES: Puts back the plain colours of the object whose record is in Y.
 * HOW: Changes the registers about and calls ObjectColoursRest.
 * WAITS: no.
 * Entry: A, only handed through; the record's offset. Exit: overflow, bit 6 of $5C.
 */
bool ObjectColoursRestOfY(u8 a, u16 object)
{
    return ObjectColoursRest(a, object, object).v;
}

/*
 * @routine C1:CA58 ObjectDropAttack
 * WHAT IT DOES: Ends an object's attack if one is under way.
 * HOW: Bit 7 of the action says so. While bit 7 of $5C is set, only heroes are
 * looked at.
 * WAITS: no.
 * Entry: A, not looked at; the record's offset. Exit: overflow, bit 6 of $5C or
 * that of the sum in ObjectStartRecharge.
 */
bool ObjectDropAttack(u8 a, u16 object)
{
    bool overflow;

    (void)a;
    if (enemies_apart(&overflow) && object >= FIRST_ENEMY) {
        return overflow;
    }
    if (rd8(object_deed + object) & 0x80) {
        return ObjectStartRecharge(object).v;
    }
    return overflow;
}

/*
 * @routine C1:CA6C ObjectBringToRest
 * WHAT IT DOES: Stops all an object is doing: attack, moving colours, speed, forced frame.
 * HOW: While bit 7 of $5C is set, a record past the heroes only has its moving
 * colours turned off. Otherwise an attack under way or a charged weapon starts
 * the recharging again, the plain colours are put back and the fields are
 * cleared. Setting the running facing to $FF makes the animation start anew.
 * WAITS: no.
 * Entry: A and Y, handed through; the record's offset. Exit: A, Y and overflow
 * as ObjectColoursRest leaves them, the low byte of A $FF.
 */
struct r_a16_y16_v ObjectBringToRest(u16 a, u16 object, u16 y)
{
    bool overflow;

    if (enemies_apart(&overflow) && object >= FIRST_ENEMY) {
        wr8(part_cycle_flags + object, 0);
        wr8(palette_cycle_flags + object, 0);
        return (struct r_a16_y16_v){ a, y, overflow };
    }
    if (rd8(object_deed + object) & 0x80) {
        (void)ObjectStartRecharge(object);
    }
    u8 left = rd8(hero_charge_step + object);
    left |= rd8(hero_charge_level + object);
    if (left != 0) {
        left = ObjectStartRecharge(object).a;
    }
    struct r_a16_y16_v rest = ObjectColoursRest(W(HI(a), left), object, y);
    wr8(object_rise + object, 0);
    wr8(object_forced_time + object, 0);
    wr8(object_speed_x + object, 0);
    wr8(object_speed_y + object, 0);
    wr8(object_slant + object, 0);
    wr8(object_walking + object, 0);
    wr8(object_animated + object, 0xFF);
    rest.a = W(HI(rest.a), 0xFF);
    return rest;
}

/*
 * @routine C1:CAAC ObjectColoursRest
 * WHAT IT DOES: Puts back an object's plain colours if some of them are moving.
 * HOW: Two movements are told apart, that of the whole palette and that of a
 * few colours, which come back from the object's own colour number. While bit 7
 * of $5C is set, the first is only looked at for heroes.
 * WAITS: no.
 * Entry: A and Y, handed through; the record's offset. Exit: A and Y as the
 * copying leaves them, overflow bit 6 of $5C.
 */
struct r_a16_y16_v ObjectColoursRest(u16 a, u16 object, u16 y)
{
    struct r_a16_y16_v left = { a, y, false };

    if (!enemies_apart(&left.v) || object < FIRST_ENEMY) {
        u8 whole = rd8(palette_cycle_flags + object);
        left.a = W(HI(left.a), whole);
        if (whole & 0x80) {
            struct r_a16_y16 put = ObjectRestoreColours(object);
            left.a = put.a;
            left.y = put.y;
        }
    }
    u8 part = rd8(part_cycle_flags + object);
    left.a = W(HI(left.a), part);
    if (part & 0x80) {
        struct r_a16_y16 put = EffectColoursLoad(rd8(object_colours + object), object);
        left.a = put.a;
        left.y = put.y;
    }
    return left;
}

/*
 * @routine C1:CACD ObjectStartRecharge
 * WHAT IT DOES: Takes back an object's charged attack and starts its recharging.
 * HOW: The time is 50 and half of what the number at $E189 of the record lacks of 100.
 * WAITS: no.
 * Entry: the record's offset. Exit: the time, and the overflow of its last sum.
 */
struct r_a8_v ObjectStartRecharge(u16 object)
{
    wr8(hero_charge_step + object, 0);
    wr8(hero_charge_level + object, 0);
    wr8(actor_charge + object, 0);
    u8 time = (u8)(0x64 - rd8(actor_agility + object));
    time = (u8)((time >> 1) + 0x32);
    wr8(object_recharge + object, time);
    wr8(hero_run_and_figure + object, 0);
    return (struct r_a8_v){ time, (time & 0x80) != 0 };
}
