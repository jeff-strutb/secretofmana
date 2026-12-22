/* The three heroes' turn in each frame: counters, colours, then their steps. */
#include "som.h"

/*
 * @routine C0:EB06 ObjectUpdateParty
 * WHAT IT DOES: Gives the three heroes their turn, lets the two that are not
 * led follow, and goes on to the other objects.
 * HOW: Three calls with work RAM as the data bank.
 * WAITS: no.
 * Entry: y is only handed on. Exit: a (its high byte is wanted) and y as the
 * last call leaves them.
 */
struct r_a16_y16 ObjectUpdateParty(u8 y)
{
    u16 along = ObjectUpdateHeroes(y);
    struct r_a8_y16 followed = ObjectFollowLeader(along);
    return ObjectUpdateOthers(followed.a, followed.y);
}

/*
 * @routine C0:EB18 ObjectUpdateHeroes
 * WHAT IT DOES: Runs the counters of all three heroes, after looking whether
 * the party has come together if it is doing so.
 * HOW: $4E is not zero while the heroes walk onto one spot.
 * WAITS: no.
 * Entry: y is only handed on. Exit: y as the last hero's turn leaves it.
 */
u16 ObjectUpdateHeroes(u8 y)
{
    enum { RECORD = 0x200, END = 3 * RECORD };
    u16 along = y;

    if (rd8(party_gathering) != 0) {
        ObjectGatherParty();
    }
    for (u16 who = 0; who < END; who += RECORD) {
        along = ObjectUpdateHero(who, along);
    }
    ObjectUpdateHeroNothing();
    return along;
}

/*
 * @routine C0:EB35 ObjectUpdateHeroNothing
 * WHAT IT DOES: Nothing: the way out shared by the two routines around it.
 * HOW: Returns.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void ObjectUpdateHeroNothing(void)
{
}

/*
 * @routine C0:EB36 ObjectUpdateHero
 * WHAT IT DOES: Runs one hero's counters: the weapon's recharging, the moving
 * colours, the stun after a blow and the pause after it.
 * HOW: Left out when the hero is hidden, absent or has bit 7 in his state. The
 * recharging stands still while bits 5 or 7 of $1C are set. A hero in a special
 * state ($60) is handled elsewhere. When the counter at $0A runs out, his
 * action, its blocking and his speeds are cleared; without it the pause at $62
 * goes down, unless bit 7 of $64 is set. Bit 6 of $F1 stops both.
 * WAITS: no.
 * Entry: x the record's offset, y only handed on. Exit: y as the last call
 * leaves it.
 */
u16 ObjectUpdateHero(u16 x, u16 y)
{
    if (rd8(object_hidden + x) != 0) {
        ObjectUpdateHeroNothing();
        return y;
    }
    u8 state = rd8(object_state + x);
    if (state == 0 || (state & 0x80)) {
        ObjectUpdateHeroNothing();
        return y;
    }

    if (rd8(object_missiles_fly + x) != 0) {
        struct r_x16_y16 went = WeaponMissilesStep(x);
        x = went.x;
        y = went.y;
    }
    u8 recharge = rd8(object_recharge + x);
    if (recharge != 0) {
        wr8(scratch_a, recharge);
        if (!(rd8(object_deed + x) & 0xA0)) {
            recharge = (u8)(rd8(scratch_a) - 1);
            wr8(object_recharge + x, recharge);
            y = StatusRechargeStep(recharge, x);
        }
    }
    u8 cycle = rd8(palette_cycle_flags + x);
    if (cycle & 0x80) {
        y = EffectCyclePalette(cycle, x, y);
    }
    cycle = rd8(part_cycle_flags + x);
    if (cycle & 0x80) {
        y = EffectCyclePart(cycle, x, y);
    }
    if (rd8(object_effect + x) != 0) {
        return ObjectEffectMove(x, y);
    }

    if (rd8(hold_marks) & 0x40) {
        return y;
    }
    u8 stun = rd8(object_stun + x);
    if (stun != 0) {
        stun--;
        wr8(object_stun + x, stun);
        if (stun == 0) {
            wr8(object_animation + x, 0);
            wr8(object_event_waits + x, 0);
            wr8(object_speed_x + x, 0);
            wr8(object_speed_y + x, 0);
            wr8(object_rise + x, 0);
            wr8(object_order_done + x, 0);
            wr8(object_walk_length + x, 0);
        }
        return y;
    }
    if (!(rd8(object_order_done + x) & 0x80)) {
        u8 pause = rd8(object_walk_length + x);
        if (pause != 0) {
            wr8(object_walk_length + x, (u8)(pause - 1));
        }
    }
    return y;
}
