/* The three heroes: what state they are in, and putting them at rest. */
#include "som.h"

enum { HERO = 0x0200, HEROES_END = 0x0600 };    /* size of a record; the heroes' come first */

/*
 * @routine C2:AFD0 PartyChangeBackAll
 * WHAT IT DOES: Gives back their own looks to all three heroes, where one is due.
 * HOW: One after the other.
 * WAITS: no.
 * Entry: nothing. Exit: a: what the last hero's turn left there.
 */
u8 PartyChangeBackAll(void)
{
    (void)PartyChangeBack(0);
    (void)PartyChangeBack(HERO);
    return PartyChangeBack(2 * HERO);
}

/*
 * @routine C2:AFE3 PartyChangeBack
 * WHAT IT DOES: Takes the ailment of bit 2 of $E191 off a hero and loads its look again.
 * HOW: Only a hero in play who has none of the ailments $C1 there. While an effect is on it the look is left
 * to that. What it was doing is broken off, unless that is $20, and $FF in $E030 makes the animation
 * start anew.
 * WAITS: no.
 * Entry: the hero's record. Exit: a: the last byte looked at, or what the loading left there.
 */
u8 PartyChangeBack(u16 who)
{
    enum { CHANGED = 0x04, WORSE = 0xC1 };

    u8 state = rd8(object_state + who);
    if (state == 0 || state & 0x80) {
        return state;
    }
    u8 ailments = rd8(actor_condition_now + 1 + who);
    if (ailments & WORSE || !(ailments & CHANGED)) {
        return ailments;
    }
    wr8(actor_condition_now + 1 + who, ailments ^ CHANGED);
    u8 effect = rd8(object_effect + who);
    if (effect != 0) {
        return effect;
    }
    u8 act = rd8(object_deed + who);
    if (act != 0 && act != 0x20) {
        wr8(object_deed + who, 0);
        wr8(object_animation + who, 0);
    }
    wr8(object_animated + who, 0xFF);
    return LO(ObjectLoadLookFar(who).a);
}

/*
 * @routine C2:B01E PartyClearCharge
 * WHAT IT DOES: Takes away an actor's charge and what it was about to do; for a hero the figure of the
 * recharge gauge is set back too.
 * HOW: The figure has 16 bytes a hero at $0A50. It is left alone while the weapon still recharges.
 * The last two words overlap by a byte.
 * WAITS: no.
 * Entry: a register to keep the high byte of, the actor's record. Exit: that high byte, or 0 if the figure
 * was set back.
 */
u16 PartyClearCharge(u16 kept, u16 who)
{
    wr8(object_charges_alone + who, 0);
    wr8(hero_charge_step + who, 0);
    wr8(hero_charge_level + who, 0);
    wr8(actor_charge + who, 0);
    if (who >= HEROES_END) {
        return kept;
    }
    u8 recharge = rd8(object_recharge + who);
    if (recharge != 0) {
        return W(HI(kept), recharge);
    }
    u16 figure = (u16)(W(LO(who), HI(who)) << 3);
    wr16(recharge_tiles + 6 + figure, 0x2817);
    wr16(recharge_tiles + figure, 0);
    wr16(recharge_tiles + 2 + figure, 0);
    wr16(recharge_tiles + 3 + figure, 0);
    return 0;
}

/*
 * @routine C2:B053 PartyHalt
 * WHAT IT DOES: Stops the three heroes, unless an effect is still on one of them.
 * HOW: Looks at the heroes in play, the last first. If none is under an effect, all speeds are cleared
 * and so is $E01D of each.
 * WAITS: no.
 * Entry: nothing. Exit: carry set if an effect is on and nothing was done.
 */
bool PartyHalt(void)
{
    for (int who = 2 * HERO; who >= 0; who -= HERO) {
        u8 state = rd8(object_state + (u32)who);
        if (state != 0 && !(state & 0x80) && rd8(object_effect + (u32)who) != 0) {
            return true;
        }
    }
    wr16(object_speed_x, 0);
    wr16(girl_speed_x, 0);
    wr16(sprite_child_speed_x, 0);
    wr16(object_rise, 0);
    wr16(girl_rise, 0);
    wr16(sprite_child_rise, 0);
    wr8(hero_buttons, 0);
    wr8(girl_buttons, 0);
    wr8(sprite_child_buttons, 0);
    return false;
}

/*
 * @routine C2:B59D PartyCanLeadAlone
 * WHAT IT DOES: Tells whether a hero is free to be led: in play, well enough, and nobody leads it yet.
 * HOW: The number of the hero, 0, 2 or 4, is the high byte of its record's offset. None of $C1 of $E191 and
 * none of $60 of $E190 may be set, and $E02C and $E08C must both be zero. The x register the original
 * saves goes through both ends as a parameter; nothing comes of it.
 * WAITS: no.
 * Entry: twice the hero's number. Exit: carry clear if it is free.
 */
bool PartyCanLeadAlone(u8 hero)
{
    u16 who = W(hero, 0);
    u8 state = rd8(object_state + who);
    if (state == 0 || state & 0x80) {
        return PartyCannotLead(0);
    }
    if (rd8(actor_condition_now + 1 + who) & 0xC1) {
        return PartyCannotLead(0);
    }
    if (rd8(actor_condition_now + who) & 0x60) {
        return PartyCannotLead(0);
    }
    u8 led = rd8(object_player + who);
    led |= rd8(object_player_waits + who);
    if (led != 0) {
        return PartyCannotLead(0);
    }
    PartyCanLeadEnd(0);
    return false;
}

/*
 * @routine C2:B5C4 PartyCannotLead
 * WHAT IT DOES: The end of the two questions when the answer is no.
 * HOW: Sets the carry flag and goes on into the common end.
 * WAITS: no.
 * Entry: the saved x register. Exit: carry set.
 */
bool PartyCannotLead(u8 saved)
{
    PartyCanLeadEnd(saved);
    return true;
}

/*
 * @routine C2:B5C5 PartyCanLeadEnd
 * WHAT IT DOES: The common end of the two questions.
 * HOW: Puts the saved x register back, which the C does not need.
 * WAITS: no.
 * Entry: the saved x register. Exit: nothing.
 */
void PartyCanLeadEnd(u8 saved)
{
    (void)saved;
}

/*
 * @routine C2:B5C9 PartyCanLeadAiling
 * WHAT IT DOES: The same question with less asked: in play, nobody leads it, and only bit 7 of $E191 counts.
 * HOW: As PartyCanLeadAlone.
 * WAITS: no.
 * Entry: twice the hero's number. Exit: carry clear if it is free, the number in the high byte of a.
 */
struct r_a16_c PartyCanLeadAiling(u8 hero)
{
    u16 who = W(hero, 0);
    struct r_a16_c end;

    u8 last = rd8(object_state + who);
    bool no = last == 0 || last & 0x80;
    if (!no) {
        last = rd8(object_player + who);
        last |= rd8(object_player_waits + who);
        no = last != 0;
    }
    if (!no) {
        last = rd8(actor_condition_now + 1 + who);
        no = last & 0x80;
    }
    end.a = W(hero, last);
    if (no) {
        end.c = PartyCannotLead(0);
    } else {
        PartyCanLeadEnd(0);
        end.c = false;
    }
    return end;
}
