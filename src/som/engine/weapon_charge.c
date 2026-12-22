/* Striking with the weapon, and charging it up for a stronger blow. */
#include "som.h"

enum { HERO_2 = 0x200, HERO_3 = 0x400 };

/* What a hero does, at $E01C of his record. */
enum { STRIKES = 0x20, STRIKES_CHARGED = 0x80 };

/* The offset of a hero's record from the bit that stands for him: 1, 2 or 4. */
static u16 record_of(u8 hero_bit)
{
    return (u16)((hero_bit & 0x06) << 8);
}

/*
 * @routine C0:B21C WeaponLetGo
 * WHAT IT DOES: What happens to a hero's charge once the button is not held: with a level reached he
 * strikes with it, else the charge is dropped.
 * HOW: Left alone while $E060 is $40. A step without a full level is only dropped when the hero
 * does nothing else, and his gauge is emptied then.
 * WAITS: no.
 * Entry: a the hero's bit, 1, 2 or 4. Exit: a the last byte worked on.
 */
u8 WeaponLetGo(u8 a)
{
    u16 hero = record_of(a);
    u8 state = rd8(object_effect + hero);
    if (state == 0x40) {
        return state;
    }
    if (rd8(actor_charge + hero) != 0) {
        wr8(scratch_a, 0);
        return WeaponStrikeCharged(hero, 0, false).a;
    }
    state = rd8(object_deed + hero);
    if (state != 0) {
        return state;
    }
    if (rd8(hero_charge_step + hero) == 0) {
        return 0;
    }
    wr8(hero_charge_step + hero, 0);
    return WeaponEmptyGauge(hero).a;
}

/*
 * @routine C0:B24A WeaponStrikeCharged
 * WHAT IT DOES: Lets an actor strike the charged blow.
 * HOW: Only when he is free: $E060, $E061 and $E01C of his record 0. He is stopped, his
 * animation is chosen, and his moving colours end. Bit 7 of $00 is moved out into the
 * carry, which tells the choice that the target is known already.
 * WAITS: no.
 * Entry: x the record's offset, y and v only handed on. Exit: a the last byte worked on, x the
 * record's offset, y and v as the last call leaves them.
 */
struct r_a8_x16_y16_v WeaponStrikeCharged(u16 x, u16 y, bool v)
{
    u8 busy = rd8(object_effect + x);
    busy |= rd8(object_missiles_fly + x);
    busy |= rd8(object_deed + x);
    if (busy != 0) {
        return (struct r_a8_x16_y16_v){ busy, x, y, v };
    }

    wr8(object_animated + x, 0xFF);
    wr8(object_deed + x, STRIKES_CHARGED);
    wr8(object_pace + x, 0);
    wr8(hero_buttons + x, 0);
    wr8(object_speed_x + x, 0);
    wr8(object_speed_y + x, 0);
    u8 known = rd8(scratch_a);
    wr8(scratch_a, (u8)(known << 1));
    struct r_a8_x16_y16_v chosen = ObjectChooseAttack(x, (known & 0x80) != 0);
    wr8(object_animation + chosen.x, chosen.a);
    struct r_a8_y16_v rest = WeaponEndHeroColours(chosen.x, chosen.y, chosen.v);
    return (struct r_a8_x16_y16_v){ rest.a, chosen.x, rest.y, rest.v };
}

/*
 * @routine C0:B287 WeaponStrikeChargedFar
 * WHAT IT DOES: Door for other banks to the charged blow, against a target already chosen.
 * HOW: $FF at $00 says that the target is known.
 * WAITS: no.
 * Entry: x the record's offset, y and v only handed on. Exit: x, y and v as that routine's.
 */
struct r_x16_y16_v WeaponStrikeChargedFar(u16 x, u16 y, bool v)
{
    wr8(scratch_a, 0xFF);
    struct r_a8_x16_y16_v struck = WeaponStrikeCharged(x, y, v);
    return (struct r_x16_y16_v){ struck.x, struck.y, struck.v };
}

/*
 * @routine C0:B295 WeaponStrikeFar
 * WHAT IT DOES: Door for other banks to the plain blow.
 * HOW: A near call and a far return.
 * WAITS: no.
 * Entry: x the record's offset, y and v only handed on. Exit: x, y and v as that routine's.
 */
struct r_x16_y16_v WeaponStrikeFar(u16 x, u16 y, bool v)
{
    struct r_a8_x16_y16_v struck = WeaponStrike(x, y, v);
    return (struct r_x16_y16_v){ struck.x, struck.y, struck.v };
}

/*
 * @routine C0:B29F WeaponStrikeByHero
 * WHAT IT DOES: Lets a player's hero strike the plain blow.
 * HOW: Bits 1 and 2 of the hero's bit are the high byte of his record's offset.
 * WAITS: no.
 * Entry: a the hero's bit, 1, 2 or 4. Exit: a the last byte worked on.
 */
u8 WeaponStrikeByHero(u8 a)
{
    return WeaponStrike(record_of(a), 0, false).a;
}

/*
 * @routine C0:B2A7 WeaponStrike
 * WHAT IT DOES: Lets an actor strike the plain blow.
 * HOW: Only when $E01C and $E061 of his record are 0. He is stopped, his animation is
 * chosen, by the frame counter alone (0 or 1) when bit 1 of $E191 is set, and his moving
 * colours end. If his weapon is still recharging the gauge is emptied, otherwise the
 * charge begins at step 1.
 * WAITS: no.
 * Entry: x the record's offset, y and v only handed on. Exit: a the last byte worked on, x the
 * record's offset, y and v as the last call leaves them.
 */
struct r_a8_x16_y16_v WeaponStrike(u16 x, u16 y, bool v)
{
    u8 busy = rd8(object_deed + x);
    busy |= rd8(object_missiles_fly + x);
    if (busy != 0) {
        return (struct r_a8_x16_y16_v){ busy, x, y, v };
    }

    wr8(object_animated + x, 0xFF);
    wr8(object_deed + x, STRIKES);
    wr8(object_pace + x, 0);
    wr8(object_speed_x + x, 0);
    wr8(object_speed_y + x, 0);
    struct r_a8_x16_y16_v chosen = { 0, x, y, v };
    if (rd8(actor_condition_now + 1 + x) & 0x02) {
        chosen.a = (rd8(frame_counter) >> 1) & 1;
    } else {
        chosen = ObjectChooseAttack(x, false);
    }
    wr8(object_animation + chosen.x, chosen.a);
    struct r_a8_y16_v rest = WeaponEndHeroColours(chosen.x, chosen.y, chosen.v);

    if (rd8(object_recharge + chosen.x) != 0) {
        struct r_a8_y16 emptied = WeaponEmptyGauge(chosen.x);
        return (struct r_a8_x16_y16_v){ emptied.a, chosen.x, emptied.y, rest.v };
    }
    wr8(hero_charge_step + chosen.x, 1);
    return (struct r_a8_x16_y16_v){ 1, chosen.x, rest.y, rest.v };
}

/*
 * @routine C0:B2F6 WeaponEmptyGauge
 * WHAT IT DOES: Empties the picture of a hero's gauge.
 * HOW: His 16 bytes at $0A50: tiles $17 and $28 for the two figures at 6, and the first five
 * bytes 0, the fourth of them written twice.
 * WAITS: no.
 * Entry: x the record's offset. Exit: a 0, y the offset of his 16 bytes.
 */
struct r_a8_y16 WeaponEmptyGauge(u16 x)
{
    u16 gauge = (u16)(W(LO(x), HI(x)) << 3);
    wr16(recharge_tiles + 6 + gauge, 0x2817);
    wr16(recharge_tiles + gauge, 0);
    wr16(recharge_tiles + 2 + gauge, 0);
    wr16(recharge_tiles + 3 + gauge, 0);
    return (struct r_a8_y16){ 0, gauge };
}

/*
 * @routine C0:B313 WeaponEndHeroColours
 * WHAT IT DOES: Ends the moving colours that mark a hero, if he has them.
 * HOW: The far routine is called with the carry set and work RAM as the data bank.
 * WAITS: no.
 * Entry: x the record's offset, y and v only handed on. Exit: a, y and v as that routine leaves
 * them.
 */
struct r_a8_y16_v WeaponEndHeroColours(u16 x, u16 y, bool v)
{
    struct r_a16_y16_v ended = ObjectColoursMarkHero(0x007E, x, y, true, v);
    return (struct r_a8_y16_v){ LO(ended.a), ended.y, ended.v };
}

/*
 * @routine C0:B31F WeaponRestoreParty
 * WHAT IT DOES: Gives the heroes their usual look back before the B button is obeyed.
 * HOW: A far call with work RAM as the data bank; the routine there ends the state that bit 2 of $E191 of
 * a hero's record stands for and loads his look anew.
 * WAITS: no.
 * Entry: nothing. Exit: a as that routine leaves it.
 */
u8 WeaponRestoreParty(void)
{
    return PartyChangeBackAll();
}

/*
 * @routine C0:B32A WeaponChargeUnled
 * WHAT IT DOES: Charges the weapon of a hero whom no player leads.
 * HOW: Calls the common routine and forgets its answer.
 * WAITS: no.
 * Entry: a the hero's bit, 1, 2 or 4. Exit: nothing.
 */
void WeaponChargeUnled(u8 a)
{
    (void)WeaponCharge(a);
}

/* The level a hero charges to; 0 for none. */
static u8 charge_goal(u16 hero)
{
    if (rd8(object_player + hero) != 0) {
        wr8(object_charges_alone + hero, 0);
        return rd8(actor_weapon_skill + hero);
    }
    u8 goal;
    if (hero == 0) {
        goal = rd8(hero_charge_wanted);
    } else if (hero == HERO_2) {
        goal = rd8(hero_charge_wanted + 1);
    } else {
        goal = rd8(hero_charge_wanted + 2);
    }
    if (goal == 0) {
        wr8(object_charges_alone + hero, 0);
    }
    return goal;
}

enum {
    CHARGE_STEPS = 0x2C,        /* steps of the gauge to a level */
    LAST_TILE = 0x40,           /* a part's last picture at level 0: the gauge goes on at once */
    SOUND_STEP = 0xA7,
    SOUND_LEVEL = 0xA8
};

/* The gauge's two pairs of colours for the level at $02, or for the end. */
static void choose_colours(u16 gauge)
{
    if (rd8(scratch_a) != 0) {
        u16 colour = rd16(recharge_colours + 40);
        wr16(recharge_tiles + 8 + gauge, colour);
        wr16(recharge_tiles + 10 + gauge, colour);
        colour = rd16(recharge_colours + 42);
        wr16(recharge_tiles + 12 + gauge, colour);
        wr16(recharge_tiles + 14 + gauge, colour);
        return;
    }
    u16 row = (u16)(rd8(scratch_c) << 2) & 0x3F;
    u8 level = rd8(scratch_c);
    wr8(scratch_c, level >> 1);
    if (level & 1) {
        wr16(recharge_tiles + 8 + gauge, rd16(recharge_colours + 4 + row));
        wr16(recharge_tiles + 12 + gauge, rd16(recharge_colours + 6 + row));
        u16 below = rd16(recharge_colours + row);
        wr16(recharge_tiles + 10 + gauge, below);
        wr16(recharge_tiles + 14 + gauge, below);
    } else {
        wr16(recharge_tiles + 10 + gauge, rd16(recharge_colours + 4 + row));
        wr16(recharge_tiles + 14 + gauge, rd16(recharge_colours + 6 + row));
        u16 below = 0;
        if (row != 0) {
            below = rd16(recharge_colours + row);
        }
        wr16(recharge_tiles + 8 + gauge, below);
        wr16(recharge_tiles + 12 + gauge, below);
    }
}

/* One step of the charge: the step and level, their sounds and the gauge's
   tiles. Hands back the tile of the part that fills up. */
static u8 charge_step(u16 hero, u16 gauge)
{
    u16 before = rd16(hero_charge_step + hero);
    u16 turned = W(LO(before), HI(before));
    wr16(scratch_c, turned);
    wr16(scratch_d, turned);

    u8 step = (u8)(LO(before) + 1);
    u8 level = HI(before);
    if (step > CHARGE_STEPS) {
        ObjectAskSoundIfPlayer(SOUND_LEVEL, hero);
        level++;
        wr8(scratch_c, level);
        step = 0;
        if (level >= rd8(scratch_b)) {
            step = CHARGE_STEPS;
            inc8(scratch_a);
        }
    }
    wr16(hero_charge_step + hero, W(level, step));
    if ((step & 3) == 1) {
        ObjectAskSoundIfPlayer(SOUND_STEP, hero);
    }

    wr8(WRDIVL, rd8(scratch_e));
    wr8(WRDIVH, 0);
    wr8(WRDIVB, 9);
    wr8(actor_charge + hero, level);
    wr8(recharge_tiles + 6 + gauge, (u8)(rd8(scratch_c) + 0x18));
    wr8(recharge_tiles + 7 + gauge, (u8)(rd8(actor_weapon_skill + hero) + 0x28));

    u16 part = (u8)(LO(gauge) + rd8(RDDIVL));
    bool carry = false;
    u8 tile = (u8)(rd8(scratch_d) << 3);
    tile = add8(tile, rd8(scratch_d), &carry);
    tile = add8(tile, 0x38, &carry);
    tile = add8(tile, rd8(RDMPYL), &carry);
    wr8(recharge_tiles + part, tile);

    u8 view = rd8(map_screen_mode);
    if (!(view & 4) && (view & 2) && hero != 0) {
        u8 set = hero == HERO_2 ? 0x48 : 0x90;
        wr8(recharge_tiles + part, (u8)(set + rd8(recharge_tiles + part)));
    }
    return tile;
}

/*
 * @routine C0:B330 WeaponCharge
 * WHAT IT DOES: Charges a hero's weapon while the button is held, and shows his gauge.
 * HOW: A level takes $2C steps, one in two frames. A led hero may go as far as his skill with the
 * weapon, the others to the level set for them at $CC7D; with 0, or while the hero is busy or his
 * weapon recharges, nothing happens. The step is at $E01A, the level at $E01B and $E19B. The
 * step divided by nine says which of the gauge's five tiles changes and how full it is; there
 * are nine pictures for each level, and after number $40, the last one of level 0, a second step
 * follows at once. A new level and every fourth step have a sound. The gauge's four colours are kept in
 * two pairs, shown by turns from frame to frame, at $060C, or at $DE0C while bit 5 of $1D04 is set.
 * WAITS: no.
 * Entry: a the hero's bit, 1, 2 or 4. Exit: a the last byte worked on.
 */
u8 WeaponCharge(u8 a)
{
    u16 hero = HERO_3;
    u16 gauge = 0x20;
    if (a & 1) {
        hero = 0;
        gauge = 0;
    } else if (a & 2) {
        hero = HERO_2;
        gauge = 0x10;
    }

    u8 goal = charge_goal(hero);
    if (goal == 0) {
        return 0;
    }
    wr8(scratch_b, goal);
    u8 busy = rd8(actor_condition_now + 1 + hero) & 0x02;
    busy |= rd8(object_deed + hero);
    busy |= rd8(object_missiles_fly + hero);
    busy |= rd8(object_recharge + hero);
    if (busy != 0) {
        return busy;
    }

    if (dec8(hero_charge_wait + hero) & 0x80) {
        wr8(scratch_a, 0);
        wr8(hero_charge_wait + hero, 1);
        u16 end = W(rd8(scratch_b), CHARGE_STEPS);
        if (end != rd16(hero_charge_step + hero)) {
            bool again;
            do {
                again = false;
                if (charge_step(hero, gauge) == LAST_TILE) {
                    end = W(rd8(scratch_b), CHARGE_STEPS);
                    again = end != rd16(hero_charge_step + hero);
                }
            } while (again);
            choose_colours(gauge);
        }
    }

    u16 to = gauge >> 1;
    if (rd16(frame_counter) & 1) {
        gauge += 4;
    }
    bool aside = (rd16(text_status) & 0x0020) != 0;
    wr16((aside ? (map_colours + 12) : (screen_palettes + 12)) + to, rd16(recharge_tiles + 8 + gauge));
    u16 last = rd16(recharge_tiles + 10 + gauge);
    wr16((aside ? (map_colours + 14) : (screen_palettes + 14)) + to, last);
    return LO(last);
}
