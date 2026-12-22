/* The orders between the steps of an object's animation: speed, sounds, colours, effects. */
#include "som.h"

enum {
    FIRST_ENEMY = 0x600,
    FACES_LEFT = 0x80,
    BACKWARDS = 0x80,           /* a speed is seven bits and a sign */
    CYCLE_ONCE = 0xA0,          /* moving colours: round in one direction */
    COLOURS_READY = 0x01,       /* of $E2, what the vertical blank is to do */
    FLICKER = 0x04,
    TINT = 0x10
};

/* A number with sign, as a speed: size and sign bit. */
static u8 as_speed(u8 number)
{
    return number & 0x80 ? (u8)-number | BACKWARDS : number;
}

/* The same for a number of four bits. */
static u8 digit_as_speed(u8 digit)
{
    return digit < 8 ? digit : (u8)((digit ^ 0x87) + 1) & 0x87;
}

/* A speed of nothing backwards is no speed. */
static u8 plain_zero(u8 speed)
{
    return speed == BACKWARDS ? 0 : speed;
}

/*
 * @routine C1:D48D ObjectOrderLong
 * WHAT IT DOES: Orders of four bytes in an animation: $F8 sets the speed across and down and the third
 * speed, $F9 plays a sound from the side where the object is. $FA and more do nothing but are passed.
 * HOW: The bytes behind the order go to $0C to $0E and $00 is moved past them. The speed across is
 * turned round for an object that looks to the other side. $F9 has only two bytes behind it, so $00 goes
 * back by one.
 * WAITS: no.
 * Entry: a the order, x the record, $00 the 24-bit pointer to the order. Exit: a the last byte worked on,
 * its high byte that of the moved pointer, y 2, v from the sum of the pointer.
 */
struct r_a16_y16_v ObjectOrderLong(u8 order, u16 x)
{
    wr16(scratch_m, rd16(rd24(scratch_a) + 1));
    wr16(scratch_n, rd16(rd24(scratch_a) + 2));
    u16 at = rd16(scratch_a);
    wr16(scratch_a, (u16)(at + 4));
    struct r_a16_y16_v result = { W(HI((u16)(at + 4)), order), 2, at >= 0x7FFC && at < 0x8000 };

    if (order == 0xF8) {
        wr8(object_rise + x, rd8(scratch_o));
        wr8(scratch_p, rd8(object_facing + x) & FACES_LEFT);
        u8 speed = as_speed(rd8(scratch_n));
        speed ^= rd8(scratch_p);
        wr8(object_speed_x + x, plain_zero(speed));
        u8 down = plain_zero(as_speed(rd8(scratch_m)));
        wr8(object_speed_y + x, down);
        result.a = W(HI(result.a), down);
    } else if (order == 0xF9) {
        wr8(sound_order, 2);
        wr8(sound_order + 1, rd8(scratch_m));
        u8 loudness = rd8(scratch_n);
        wr8(sound_order + 2, loudness);
        u8 side = ObjectSoundSide(x, loudness == 0);
        wr8(sound_order + 3, side);
        result.a = W(HI(result.a), side);
        dec16(scratch_a);
        SoundOrderDoor();
    }
    return result;
}

/*
 * @routine C1:D503 ObjectSoundSide
 * WHAT IT DOES: The side from which an object's sound is heard, for an order in its animation.
 * HOW: Two digits, both the object's place across the screen in sixteenths. For the second digit
 * the record of the object's partner ($10C) is fetched, but then the own record is read again, so both
 * ways come to the same.
 * WAITS: no.
 * Entry: x the record, z the loudness was 0. Exit: a the side, also in $119.
 */
u8 ObjectSoundSide(u16 x, bool z)
{
    if (z) {
        return ObjectSoundSideOwn(x);
    }
    wr8(object_sound_digit, rd8(object_screen_x + x) & 0xF0);
    (void)rd16(object_spell_caster + x);
    return ObjectSoundSideJoin(rd8(object_screen_x + x));
}

/*
 * @routine C1:D517 ObjectSoundSideOwn
 * WHAT IT DOES: The side from which an object's sound is heard.
 * HOW: The high digit of its place across the screen goes to $118, and again as the low digit.
 * WAITS: no.
 * Entry: x the record. Exit: a the side, also in $119.
 */
u8 ObjectSoundSideOwn(u16 x)
{
    u8 side = rd8(object_screen_x + x) & 0xF0;
    wr8(object_sound_digit, side);
    return ObjectSoundSideJoin(side);
}

/*
 * @routine C1:D51F ObjectSoundSideJoin
 * WHAT IT DOES: Puts the two digits of a sound's side together.
 * HOW: The high digit of what is given becomes the low one beside the high digit in $118.
 * WAITS: no.
 * Entry: a a place across the screen, $118 the other digit. Exit: a the side, also in $119.
 */
u8 ObjectSoundSideJoin(u8 place)
{
    u8 side = place >> 4;
    side |= rd8(object_sound_digit);
    wr8(object_sound_side, side);
    return side;
}

/* The speeds across and down out of the two digits of the byte behind an order. Hands back the speed
   down before nothing backwards is made nothing. */
static u8 set_digit_speeds(u16 x)
{
    wr8(scratch_p, rd8(object_facing + x) & FACES_LEFT);
    u8 across = digit_as_speed(rd8(scratch_m) & 0x0F);
    across ^= rd8(scratch_p);
    wr8(object_speed_x + x, plain_zero(across));
    u8 down = digit_as_speed(rd8(scratch_m) >> 4);
    wr8(object_speed_y + x, plain_zero(down));
    return down;
}

/*
 * @routine C1:D52A ObjectOrderMiddle
 * WHAT IT DOES: Orders of three bytes in an animation: $F0 sets three speeds, $F1 goes through steps
 * somewhere else and comes back, $F2 to $F7 colour the screen for a while.
 * HOW: The word behind the order goes to $0C and $00 is moved past it. $F0 has a speed in each of three
 * digits. $F1 counts $05D up, keeps the pointer in $05E and takes the word for the new one. The others
 * give the picture a fixed colour: the first byte is the colour, bit 7 of the second takes it away
 * instead of adding, the rest of it is the length in $105A.
 * WAITS: no.
 * Entry: a the order, x the record, $00 the 24-bit pointer to the order. Exit: a the last byte worked on,
 * its high byte that of the moved pointer; after $F1 the new pointer. y 1.
 */
struct r_a16_y16 ObjectOrderMiddle(u8 order, u16 x)
{
    enum { MAIN_SCREENS = 0xF8, TINTED_LAYERS = 0x23, TAKE_AWAY = 0x80 };

    wr16(scratch_m, rd16(rd24(scratch_a) + 1));
    u16 at = (u16)(rd16(scratch_a) + 3);
    wr16(scratch_a, at);
    struct r_a16_y16 result = { W(HI(at), TINT), 1 };

    if (order == 0xF0) {
        u8 digit = rd8(scratch_n) & 0x0F;
        wr8(object_rise + x, digit < 8 ? digit : (u8)((digit ^ 0xF7) + 1));
        result.a = W(HI(at), plain_zero(set_digit_speeds(x)));
    } else if (order == 0xF1) {
        inc8(object_steps_away + x);
        wr16(object_target + x, rd16(scratch_a));
        result.a = rd16(scratch_m);
        wr16(scratch_a, result.a);
    } else {
        wr8(TS, rd8(map_sub_screens) & MAIN_SCREENS);
        wr8(CGADSUB, (rd8(scratch_n) & TAKE_AWAY) | TINTED_LAYERS);
        wr8(COLDATA, rd8(scratch_m));
        wr8(colour_end_count, (u8)((rd8(scratch_n) & 0x7F) + 1));
        set8(screen_effects, TINT);
    }
    return result;
}

/*
 * @routine C1:D5C0 ObjectOrderShort
 * WHAT IT DOES: Orders of one byte in an animation.
 * HOW: Moves $00 past the order and has it carried out.
 * WAITS: no.
 * Entry: a the order, below $B0, x the record, y and v handed through, $00 the pointer to the order.
 * Exit: a, y, c and v as the order leaves them.
 */
struct r_a16_y16_c_v ObjectOrderShort(u8 order, u16 x, u16 y, bool v)
{
    u16 at = inc16(scratch_a);
    return ObjectDoShortOrder(W(HI(at), order), x, y, v);
}

/* What an order hands back. */
static struct r_a16_y16_c_v left(u16 a, u16 y, bool c, bool v)
{
    return (struct r_a16_y16_c_v){ a, y, c, v };
}

/* Orders $8F to $AA: speeds out of a list, four bytes for each order, $80 for one that stays. */
static struct r_a16_y16_c_v set_listed_speeds(u8 order, u16 x)
{
    enum { STAYS = 0x80 };

    u16 entry = (u16)((order - 0x8F) * 4);
    wr8(scratch_p, rd8(object_facing + x) & FACES_LEFT);
    u8 high = 0;
    u8 across = rd8(ready_speeds + entry);
    if (across != STAYS) {
        across ^= rd8(scratch_p);
        across = plain_zero(across);
        wr8(object_speed_x + x, across);
        high = across;
        u8 slanted = rd8(object_slant + x);
        if (slanted != 0) {
            high = (u8)(slanted << 1);
            if (across != 0 && (slanted & 0x80)) {
                across ^= BACKWARDS;
            }
            wr8(object_speed_y + x, across);
        }
    }
    u8 down = rd8(ready_speeds + 1 + entry);
    if (down != STAYS) {
        wr8(object_speed_y + x, down);
    }
    u8 third = rd8(ready_speeds + 2 + entry);
    if (third != STAYS) {
        wr8(object_rise + x, third);
    }
    return left(W(high, third), entry, third >= STAYS, false);
}

/* Orders that light or clear bits in $00E of the record. */
static struct r_a16_y16_c_v add_flags(u16 a, u16 x, u16 y, bool v, u8 flags)
{
    flags |= rd8(object_look_flags + x);
    wr8(object_look_flags + x, flags);
    return left(W(HI(a), flags), y, true, v);
}

/*
 * @routine C1:D5CB ObjectDoShortOrder
 * WHAT IT DOES: Carries out an order below $B0.
 * HOW: $80 puts the object's own colours back; for a record past the heroes, while bit 7 of $5C is set,
 * it only notes the order in $100. Below that and $81: the few colours of the weapon. $82, $83: the
 * colours in $069. $84 to $87 light bit 1, 0, 6 or 5 of $00E, $88 puts out its upper four bits. $89 ends
 * the object. $8A to $8C stop the shaking of the screen or start it down or across. $8D lets the object's
 * colours glow, as order $C0 with them. $8E does nothing. $8F to $AA set the speeds from the list at
 * $C700; on a slanted walk the speed across counts down as well. From $AB on the number of the order
 * goes to $036 and $037.
 * WAITS: no.
 * Entry: a the order in the low byte, x the record, y and v handed through. Exit: a, y, c and v as the
 * order leaves them.
 */
struct r_a16_y16_c_v ObjectDoShortOrder(u16 a, u16 x, u16 y, bool v)
{
    enum { SHAKE_DOWN = 0xE0, SHAKE_ACROSS = 0x60, GLOW = 0xC0 };

    u8 order = LO(a);
    if (order >= 0xAB) {
        u8 number = (u8)(order - 0xAB);
        wr8(object_pace + x, number);
        wr8(object_pace_count + x, number);
        return left(W(HI(a), number), y, true, false);
    }
    if (order >= 0x8F) {
        return set_listed_speeds(order, x);
    }

    struct r_a16_y16 coloured;
    switch (order) {
    case 0x80: {
        u8 mode = rd8(boss_flags);
        v = (mode & 0x40) != 0;
        if ((mode & 0x80) && x >= FIRST_ENEMY) {
            wr8(palette_cycle_flags + x, order);
            return left(a, y, true, v);
        }
        coloured = ObjectRestoreColours(x);
        return left(coloured.a, coloured.y, !(mode & 0x80), v);
    }
    case 0x82:
    case 0x83:
        wr8(part_cycle_flags + x, 0);
        coloured = EffectColoursLoad(rd8(object_colours + x), x);
        return left(coloured.a, coloured.y, true, v);
    case 0x84:
    case 0x85:
        (void)add_flags(a, x, y, v, (u8)(order - 0x83) ^ 3);
        wr8(object_tremble_time + x, 0x10);
        return left(W(HI(a), 0x10), y, true, false);
    case 0x86:
        return add_flags(a, x, y, v, 0x40);
    case 0x87:
        return add_flags(a, x, y, v, 0x20);
    case 0x88: {
        u8 flags = rd8(object_look_flags + x) & 0x0F;
        wr8(object_look_flags + x, flags);
        return left(W(HI(a), flags), y, true, v);
    }
    case 0x89:
        wr8(object_state + x, 0);
        wr8(object_asleep + x, 0);
        return left(a, y, false, v);
    case 0x8A:
        wr8(screen_shake, 0);
        return left(a, y, true, v);
    case 0x8B:
        wr8(screen_shake, SHAKE_DOWN);
        return left(W(HI(a), SHAKE_DOWN), y, true, v);
    case 0x8C:
        wr8(screen_shake, SHAKE_ACROSS);
        return left(W(HI(a), SHAKE_ACROSS), y, true, v);
    case 0x8D:
        wr8(object_colour_pace + x, 0);
        wr8(scratch_m, rd8(object_colours + x));
        return ObjectDoPairOrder(W(HI(a), GLOW), x, y, v);
    case 0x8E:
        return left(a, y, true, v);
    default: {
        u16 record = (u16)((rd16(actor_weapon_in_hand + x) & 0xFF) << 2);
        wr16(scratch_m, record);
        record = (u16)((record << 2) - rd16(scratch_m));     /* 12 bytes for each weapon */
        u8 colours = rd8(weapon_colours + record);
        wr8(object_colours + x, colours);
        wr8(part_cycle_flags + x, 0);
        coloured = EffectColoursLoad(colours, x);
        return left(coloured.a, coloured.y, true, false);
    }
    }
}

/*
 * @routine C1:D6DC ObjectOrderPair
 * WHAT IT DOES: Orders of two bytes in an animation.
 * HOW: The byte behind the order goes to $0C, $00 is moved past it and the order is carried out.
 * WAITS: no.
 * Entry: a the order, $B0 to $EF, x the record, v handed through, $00 the 24-bit pointer to the order.
 * Exit: a, y and v as the order leaves them; y is 1 where the order does not use it.
 */
struct r_a16_y16_v ObjectOrderPair(u8 order, u16 x, bool v)
{
    wr8(scratch_m, rd8(rd24(scratch_a) + 1));
    u16 at = (u16)(rd16(scratch_a) + 2);
    wr16(scratch_a, at);
    struct r_a16_y16_c_v done = ObjectDoPairOrder(W(HI(at), order), x, 1, v);
    return (struct r_a16_y16_v){ done.a, done.y, done.v };
}

/* The four bytes of moving colours: flags, first set, set shown now, last set. */
enum { CYCLE_FIRST = 1, CYCLE_NOW = 2, CYCLE_LAST = 3 };

/* Moving colours from one set to another, both in the byte behind the order. Hands back the flags, and
   in c whether the first set is not below the last: then its number is taken for the flags, which can
   not be meant. */
static struct r_a16_c start_cycle(u32 cycle, u8 sets, u8 last)
{
    wr8(cycle + CYCLE_LAST, last);
    u8 flags = sets >> 4;
    wr8(cycle + CYCLE_FIRST, flags);
    bool above = flags >= rd8(cycle + CYCLE_LAST);
    if (!above) {
        flags = CYCLE_ONCE;
    }
    wr8(cycle, flags);
    return (struct r_a16_c){ flags, above };
}

/* Colours that move between a set and the next one, at one of four phases. Hands back the overflow of
   the first sum. */
static bool start_glow(u32 cycle, u8 order)
{
    u8 phase = (order & 3) + 1;
    u8 set = rd8(scratch_m);
    u8 now = (u8)(phase + set);
    wr8(cycle + CYCLE_NOW, now);
    bool v = ((phase ^ now) & (set ^ now) & 0x80) != 0;
    set = rd8(scratch_m);
    wr8(cycle + CYCLE_FIRST, set);
    wr8(cycle + CYCLE_LAST, (u8)(set + 1));
    wr8(cycle, ((order & 4) >> 2) | 0x80);
    return v;
}

/* Orders $D1 and $D2: the speed down or across, a number with sign. */
static struct r_a16_y16_c_v set_one_speed(u16 a, u16 x, u16 y)
{
    u8 number = rd8(scratch_m);
    u8 high = HI(a);
    bool v = (number & 0x40) != 0;
    if (number & 0x80) {
        high = plain_zero(as_speed(rd8(scratch_m)));
        wr8(scratch_m, high);
    }
    if (LO(a) == 0xD1) {
        u8 down = rd8(scratch_m);
        wr8(object_speed_y + x, down);
        return left(W(high, down), y, true, v);
    }
    u8 turned = rd8(object_facing + x) & FACES_LEFT;
    turned ^= rd8(scratch_m);
    wr8(object_speed_x + x, plain_zero(turned));
    return left(W(high, plain_zero(turned)), y, turned >= 0x80, v);
}

/* Order $D4: the object whose record is in $05E is put where this one is and starts an animation. */
static struct r_a16_y16_c_v place_partner(u16 a, u16 x, bool v)
{
    u16 partner = rd16(object_target + x);
    u8 action = rd8(object_effect + partner);
    if (action != 0 && action != 0x40) {
        return left(W(HI(a), action), partner, action >= 0x40, v);
    }
    wr16(object_x + partner, rd16(object_x + x));
    wr16(object_y + partner, rd16(object_y + x));
    wr16(object_speed_x + partner, 0);
    wr8(object_animation + partner, rd8(scratch_m));
    wr8(object_deed + partner, 0x40);
    wr8(object_order_done + partner, 0x80);
    wr8(object_animated + partner, 0xFF);
    return left(0x00FF, partner, true, v);
}

/*
 * @routine C1:D6EF ObjectDoPairOrder
 * WHAT IT DOES: Carries out an order from $B0 on, with the byte behind it in $0C.
 * HOW: $B0 gives the whole object the colour set of that number, $B1 a few of its colours and keeps the
 * number, $B2 and $B3 do so without keeping it. $B4 lets all its colours move from the set in the high
 * digit to that in the low one, $BA the few. $B5 starts a flicker of the screen, $B6 and $B7 ask for a
 * change of colours at the vertical blank. $B9 sets the pace of moving colours, $BC the shaking of the
 * screen. $C0 to $C7 let the few colours move between the set and the next, $C8 to $CF all of them, at
 * the phase in bits 0 and 1 and the way in bit 2. $D0 sets the speeds across and down from two digits,
 * $D1 the one down, $D2 the one across, $D3 the third. $D4 puts the object's partner ($05E) where the
 * object is and starts the animation of that number for him, unless he is busy. The rest does nothing.
 * For a record past the heroes, while bit 7 of $5C is set, $B0, $B4 and $C8 to $CF only note order and
 * number in the record. An oversight: where the first set is not below the last one, $B4 and $BA take
 * its number for the flags.
 * WAITS: no.
 * Entry: a the order in the low byte, x the record, y and v handed through, $0C the byte behind the order.
 * Exit: a, y, c and v as the order leaves them.
 */
struct r_a16_y16_c_v ObjectDoPairOrder(u16 a, u16 x, u16 y, bool v)
{
    u8 order = LO(a);
    if (order >= 0xD0) {
        switch (order) {
        case 0xD0: {
            u8 down = set_digit_speeds(x);
            return left(W(HI(a), plain_zero(down)), y, down >= 0x80, v);
        }
        case 0xD1:
        case 0xD2:
            return set_one_speed(a, x, y);
        case 0xD3: {
            u8 third = rd8(scratch_m);
            wr8(object_rise + x, third);
            return left(W(HI(a), third), y, true, v);
        }
        case 0xD4:
            return place_partner(a, x, v);
        default:
            return left(a, y, true, v);
        }
    }
    if (order >= 0xC8) {
        u8 mode = rd8(boss_flags);
        if ((mode & 0x80) && x >= FIRST_ENEMY) {
            wr8(palette_cycle_flags + x, order);
            u8 set = rd8(scratch_m);
            wr8(palette_cycle_first + x, set);
            return left(W(HI(a), set), y, true, (mode & 0x40) != 0);
        }
        (void)start_glow(palette_cycle_flags + x, order);
        struct r_a16_y16_c_v whole = ObjectShowColourSet(x);
        return left(whole.a, whole.y, whole.c, whole.v);
    }
    if (order >= 0xC0) {
        v = start_glow(part_cycle_flags + x, order);
        wr8(object_colour_pace + x, 0);
        struct r_a16_y16 few = EffectColoursLoad(rd8(scratch_m), x);
        return left(few.a, few.y, false, v);
    }

    switch (order) {
    case 0xB0: {
        u8 mode = rd8(boss_flags);
        if ((mode & 0x80) && x >= FIRST_ENEMY) {
            wr8(palette_cycle_flags + x, order);
            wr8(palette_cycle_last + x, order);
            u8 set = rd8(scratch_m);
            wr8(palette_cycle_first + x, set);
            wr8(palette_cycle_now + x, set);
            return left(W(HI(a), set), y, true, (mode & 0x40) != 0);
        }
        wr8(palette_cycle_flags + x, 0);
        struct r_a16_y16_c_v whole = ObjectShowColourSet(x);
        return left(whole.a, whole.y, whole.c, whole.v);
    }
    case 0xB2:
    case 0xB3: {
        wr8(part_cycle_flags + x, 0);
        struct r_a16_y16 few = EffectColoursLoad(rd8(scratch_m), x);
        return left(few.a, few.y, true, v);
    }
    case 0xB4: {
        u8 mode = rd8(boss_flags);
        v = (mode & 0x40) != 0;
        if ((mode & 0x80) && x >= FIRST_ENEMY) {
            wr8(palette_cycle_first + x, rd8(scratch_m));
            wr8(palette_cycle_flags + x, order);
            return left(a, y, true, v);
        }
        u8 sets = rd8(scratch_m);
        struct r_a16_c cycle = start_cycle(palette_cycle_flags + x, sets, sets & 0x0F);
        return left(W(HI(a), cycle.a), y, cycle.c, v);
    }
    case 0xB5:
        wr8(flicker_step, rd8(scratch_m));
        wr8(ground_cosines + 88, rd8(screen_brightness));
        set8(screen_effects, FLICKER);
        return left(W(HI(a), FLICKER), y, false, v);
    case 0xB6:
    case 0xB7: {
        wr8(fade_goal, order == 0xB6 ? 0x00 : 0x0F);
        u8 number = rd8(scratch_m);
        wr8(fade_count, number);
        wr8(fade_pace, number);
        set8(screen_effects, COLOURS_READY);
        return left(W(HI(a), COLOURS_READY), y, true, v);
    }
    case 0xB9: {
        u8 pace = rd8(scratch_m);
        wr8(object_colour_pace + x, (u8)(pace << 4));
        return left(W(HI(a), pace << 4), y, (pace & 0x10) != 0, v);
    }
    case 0xBA: {
        u8 sets = rd8(scratch_m);
        struct r_a16_c cycle = start_cycle(part_cycle_flags + x, sets, (u8)((sets & 0x0F) - 1));
        return left(W(HI(a), cycle.a), y, cycle.c, v);
    }
    case 0xBC: {
        u8 shaking = rd8(scratch_m);
        wr8(screen_shake, shaking);
        return left(W(HI(a), shaking), y, true, v);
    }
    case 0xB8:
    case 0xBB:
    case 0xBD:
    case 0xBE:
    case 0xBF:
        return left(a, y, true, v);
    default: {
        u8 set = rd8(scratch_m);
        wr8(object_colours + x, set);
        wr8(part_cycle_flags + x, 0);
        struct r_a16_y16 few = EffectColoursLoad(set, x);
        return left(few.a, few.y, order >= 0xB0, v);
    }
    }
}

/*
 * @routine C1:D8F3 ObjectRestoreColours
 * WHAT IT DOES: Puts back all 15 colours of an object as they were loaded and stops their movement.
 * HOW: The plain colours are kept at $DF00 at the same offset, $0F8 of the record, as those shown.
 * WAITS: no.
 * Entry: x the record. Exit: a the last colour, y the offset past it.
 */
struct r_a16_y16 ObjectRestoreColours(u16 x)
{
    wr16(scratch_k, 15);
    wr16(palette_cycle_flags + x, 0);
    u16 place = rd16(object_colours_at + x);
    u16 colour;
    do {
        colour = rd16(sprite_palettes_plain + place);
        wr16(sprite_palettes + place, colour);
        place = (u16)(place + 2);
    } while (dec16(scratch_k) != 0);
    return (struct r_a16_y16){ colour, place };
}

/*
 * @routine C1:D90D ObjectShowColourSet
 * WHAT IT DOES: Gives an object all 15 colours of another set.
 * HOW: The sets have 30 bytes each from C8:1000 on. The plain colours kept at $DF00 stay as they are.
 * WAITS: no.
 * Entry: x the record, $0C the number of the set. Exit: a the last colour, y the offset past it, c and v
 * clear, as no set's address runs over.
 */
struct r_a16_y16_c_v ObjectShowColourSet(u16 x)
{
    wr8(WRMPYA, rd8(scratch_m));
    wr8(WRMPYB, 30);
    wr8(scratch_k, 15);
    wr8(scratch_k + 1, 0);
    u16 place = rd16(object_colours_at + x);
    wr8(scratch_p, 0xC8);
    wr16(scratch_n, (u16)(0x1000 + rd16(RDMPYL)));
    u16 colour;
    do {
        colour = rd16(rd24(scratch_n));
        wr16(sprite_palettes + place, colour);
        inc16(scratch_n);
        inc16(scratch_n);
        place = (u16)(place + 2);
    } while (dec16(scratch_k) != 0);
    return (struct r_a16_y16_c_v){ colour, place, false, false };
}
