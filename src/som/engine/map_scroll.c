/* Scrolling the two layers of a map: after the heroes, and by themselves. */
#include "som.h"

/* A byte put into the low half of the accumulator, whose high half goes on. */
static u16 with_low(u16 whole, u8 low)
{
    return W(HI(whole), low);
}

/*
 * @routine C0:DA6E MapScrollAfterHero
 * WHAT IT DOES: Scrolls the map after a hero's step.
 * HOW: Nothing while $FF is set or while the map's size in $010E and $010F is 0.
 * The layer the hero walks on, by bit 7 of his plane, follows him exactly; the
 * other follows it in its own way.
 * WAITS: no.
 * Entry: the scrolling in $84 and $86, the plane in $1B. Exit: a the last byte
 * worked on.
 */
u8 MapScrollAfterHero(void)
{
    u8 held = rd8(leave_state);
    if (held != 0) {
        return held;
    }
    u8 any = rd8(door_number);
    any |= rd8(door_number + 1);
    if (any == 0) {
        return 0;
    }
    u8 plane = rd8(work_l);
    if (plane & 0x80) {
        return MapScrollSecondLeads();
    }
    return LO(MapScrollFirstLeads(plane));
}

/*
 * @routine C0:DA81 MapScrollFirstLeads
 * WHAT IT DOES: Scrolls the first layer by $84 and $86 and lets the second
 * follow.
 * HOW: The second layer's steps are made from the first's by its two records at
 * $0AA0 and $0AB0; they replace $84 and $86.
 * WAITS: no.
 * Entry: the steps in $84 and $86; only the high byte of a is handed on. Exit: a
 * as the last thing done leaves it.
 */
u16 MapScrollFirstLeads(u16 a)
{
    u16 last = with_low(a, rd8(scroll_step_x));
    if (LO(last) != 0) {
        last = MapScrollFirstAcross();
    }
    last = with_low(last, rd8(scroll_step_y));
    if (LO(last) != 0) {
        last = MapScrollFirstDown();
    }

    last = with_low(last, rd8(scroll_step_x));
    if (LO(last) != 0) {
        struct r_a8_c step = MapScrollFollowStep(LO(last), 0x20);
        last = with_low(last, step.a);
        if (!step.c) {
            wr8(scroll_step_x, step.a);
            last = MapScrollSecondAcross(last);
        }
    }
    last = with_low(last, rd8(scroll_step_y));
    if (LO(last) != 0) {
        struct r_a8_c step = MapScrollFollowStep(LO(last), 0x30);
        last = with_low(last, step.a);
        if (!step.c) {
            wr8(scroll_step_y, step.a);
            last = MapScrollSecondDown(last);
        }
    }
    return last;
}

/*
 * @routine C0:DAB6 MapScrollSecondLeads
 * WHAT IT DOES: Scrolls the second layer by $84 and $86 and lets the first
 * follow.
 * HOW: As the other way round, with the records at $0A80 and $0A90.
 * WAITS: no.
 * Entry: the steps in $84 and $86. Exit: a the last byte worked on.
 */
u8 MapScrollSecondLeads(void)
{
    u8 step = rd8(scroll_step_x);
    if (step != 0) {
        (void)MapScrollSecondAcross(step);
    }
    step = rd8(scroll_step_y);
    if (step != 0) {
        (void)MapScrollSecondDown(step);
    }

    step = rd8(scroll_step_x);
    if (step != 0) {
        struct r_a8_c other = MapScrollFollowStep(step, 0x00);
        if (!other.c) {
            wr8(scroll_step_x, other.a);
            (void)MapScrollFirstAcross();
        }
    }
    step = rd8(scroll_step_y);
    if (step != 0) {
        struct r_a8_c other = MapScrollFollowStep(step, 0x10);
        step = other.a;
        if (!other.c) {
            wr8(scroll_step_y, step);
            step = LO(MapScrollFirstDown());
        }
    }
    return step;
}

/*
 * @routine C0:DAEB MapScrollFollowStep
 * WHAT IT DOES: Makes the step of the layer that follows from that of the layer
 * that leads.
 * HOW: The first byte of the record says how: 0 not at all, 1 at half the speed,
 * 2 at the same, anything else at twice the speed. At half speed a step of 1
 * gives 1 and 0 by turns, by a count in the record's second byte.
 * WAITS: no.
 * Entry: a the step, bit 7 its sign; x the record's offset from $0A80. Exit: a
 * the new step, carry set when the layer stays (a is then 0).
 */
struct r_a8_c MapScrollFollowStep(u8 a, u8 x)
{
    enum { STAYS = 0, HALF = 1, SAME = 2 };

    wr8(scratch_a, a);
    u8 way = rd8(layer_follow_way + x);
    if (way == STAYS) {
        return (struct r_a8_c){ 0, true };
    }
    u8 step = rd8(scratch_a);
    if (way == SAME) {
        return (struct r_a8_c){ step, false };
    }
    u8 size;
    if (way == HALF) {
        size = (step & 0x7F) >> 1;
        if (size == 0) {
            inc8(layer_follow_count + x);
            size = rd8(layer_follow_count + x) & 1;
        }
    } else {
        size = (u8)(step << 2) >> 1;
    }
    u8 sign = rd8(scratch_a) & 0x80;
    wr8(scratch_a, (u8)(rd8(scratch_a) << 1));
    return (struct r_a8_c){ size | sign, false };
}

/*
 * @routine C0:DB1E MapScrollByItself
 * WHAT IT DOES: Moves the layers that move by themselves: water, clouds and the
 * like.
 * HOW: Four records of 16 bytes at $0A80: first layer across and down, second
 * layer across and down. The third byte says how: 0 not at all, 2 steadily,
 * anything else swaying.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MapScrollByItself(void)
{
    for (u8 record = 0; record < 0x40; record += 0x10) {
        u8 way = rd8(layer_own_motion + record);
        if (way == 0) {
            continue;
        }
        if (way == 2) {
            MapScrollSteady(record);
        } else {
            MapScrollSway(record);
        }
    }
}

/*
 * @routine C0:DB48 MapScrollSway
 * WHAT IT DOES: Moves a layer to and fro.
 * HOW: The angle at $0A of the record grows by the word at $0E, 1024 to the full
 * turn. The sine comes from a quarter wave of 256 words, gone through backwards
 * in every second quarter, and is multiplied by the width at $0C with the
 * screen's own multiplier. The product's low byte adds up at $06 and carries
 * into the step, its middle byte, of which no more than 8 is used. Bit 9 of the
 * angle is the direction. Original slip: at the very top of the wave the
 * backward index 256 comes out as 0, so that one frame has no swing.
 * WAITS: no.
 * Entry: x the record's offset from $0A80. Exit: nothing.
 */
void MapScrollSway(u8 x)
{
    enum { MOST = 8 };

    u16 angle = rd16(layer_wave_speed + x);
    angle = (u16)(angle + rd16(layer_wave_place + x)) & 0x03FF;
    wr16(layer_wave_place + x, angle);
    wr16(scratch_a, angle);

    u8 index = LO(angle);
    u8 quarter = rd8(scratch_b);
    wr8(scratch_b, quarter >> 1);
    if (quarter & 1) {
        index = (u8)-index;
    }
    u16 sine = rd16(quarter_sine + 2u * index);
    wr8(M7A, LO(sine));
    wr8(M7A, HI(sine));
    wr8(M7B, rd8(layer_wave_size + x));

    bool carry = false;
    u8 part = rd8(MPYL);
    wr8(layer_drift_speed + x, add8(part, rd8(layer_drift_speed + x), &carry));
    u8 step = rd8(MPYM);
    (void)rd8(MPYH);
    step += carry;
    if (step == 0) {
        return;
    }
    if (step > MOST) {
        step = MOST;
    }
    u8 half = rd8(scratch_b);
    wr8(scratch_b, half >> 1);
    if (half & 1) {
        step |= 0x80;
    }
    MapScrollStep(step, x);
}

/*
 * @routine C0:DB9E MapScrollSteady
 * WHAT IT DOES: Moves a layer on at an even speed.
 * HOW: The speed at $06 of the record has 8 bits after the point, added up at
 * $04. Bit 7 at $05 is the direction.
 * WAITS: no.
 * Entry: x the record's offset from $0A80. Exit: nothing.
 */
void MapScrollSteady(u8 x)
{
    u16 sum = rd8(layer_drift_part + x);
    sum += rd16(layer_drift_speed + x);
    wr8(layer_drift_part + x, LO(sum));
    u8 step = HI(sum);
    if (rd8(layer_drift_back + x) & 0x80) {
        step |= 0x80;
    }
    MapScrollStep(step, x);
}

/*
 * @routine C0:DBBA MapScrollStep
 * WHAT IT DOES: Scrolls the layer and direction a record stands for by one step.
 * HOW: Puts the step at $84 (across) or $86 (down) and calls one of four.
 * WAITS: no.
 * Entry: a the step, bit 7 its sign; x the record's offset from $0A80. Exit:
 * nothing.
 */
void MapScrollStep(u8 a, u8 x)
{
    switch (x) {
    case 0x00:
        wr8(scroll_step_x, a);
        (void)MapScrollFirstAcross();
        break;
    case 0x10:
        wr8(scroll_step_y, a);
        (void)MapScrollFirstDown();
        break;
    case 0x20:
        wr8(scroll_step_x, a);
        (void)MapScrollSecondAcross(a);
        break;
    default:
        wr8(scroll_step_y, a);
        (void)MapScrollSecondDown(a);
        break;
    }
}

/* Moves a layer's place on the map, which joins up with itself after `size`
   dots, and its place in the 512 dots of the screen's tile map. */
static u16 scroll_layer(u32 step_at, u8 back_mask, u32 place, u32 size, u32 shown)
{
    u8 step = rd8(step_at);

    if (!(step & 0x80)) {
        u16 by = step & 0x0F;
        u16 at = (u16)(by + rd16(place));
        if (at >= rd16(size)) {
            at -= rd16(size);
        }
        wr16(place, at);
        u16 in_map = (u16)(by + rd16(shown)) & 0x01FF;
        wr16(shown, in_map);
        return in_map;
    }
    wr16(scratch_a, step & back_mask);
    u16 in_map = rd16(shown);
    in_map = (u16)(in_map - rd16(scratch_a)) & 0x01FF;
    wr16(shown, in_map);
    u16 at = rd16(place);
    u16 by = rd16(scratch_a);
    bool before_start = at < by;
    at -= by;
    if (before_start) {
        at += rd16(size);
    }
    wr16(place, at);
    return at;
}

/*
 * @routine C0:DBDA MapScrollFirstAcross
 * WHAT IT DOES: Scrolls the first layer to the side.
 * HOW: To the right by the low four bits of the step, to the left by seven: the
 * other three routines use four bits both ways. The place wraps at the map's
 * width, the place in the tile map at 512.
 * WAITS: no.
 * Entry: the step in $84, bit 7 to the left. Exit: a the word stored last.
 */
u16 MapScrollFirstAcross(void)
{
    return scroll_layer(scroll_step_x, 0x7F, map_scroll_x, map_wrap_width, layer_1_shown_x);
}

/*
 * @routine C0:DC18 MapScrollFirstDown
 * WHAT IT DOES: Scrolls the first layer up or down.
 * HOW: By the low four bits of the step.
 * WAITS: no.
 * Entry: the step in $86, bit 7 upwards. Exit: a the word stored last.
 */
u16 MapScrollFirstDown(void)
{
    return scroll_layer(scroll_step_y, 0x0F, map_scroll_y, map_wrap_height, layer_1_shown_y);
}

/*
 * @routine C0:DC56 MapScrollSecondAcross
 * WHAT IT DOES: Scrolls the second layer to the side.
 * HOW: Only when $B9 says there is one. By the low four bits of the step.
 * WAITS: no.
 * Entry: the step in $84, bit 7 to the left; only the high byte of a is handed
 * back. Exit: a the word stored last.
 */
u16 MapScrollSecondAcross(u16 a)
{
    if (rd8(layer_2_scrolls) == 0) {
        return with_low(a, 0);
    }
    return scroll_layer(scroll_step_x, 0x0F, map_second_scroll_x, map_second_wrap_width, layer_2_shown_x);
}

/*
 * @routine C0:DC99 MapScrollSecondDown
 * WHAT IT DOES: Scrolls the second layer up or down.
 * HOW: Only when $B9 says there is one. By the low four bits of the step.
 * WAITS: no.
 * Entry: the step in $86, bit 7 upwards; only the high byte of a is handed back.
 * Exit: a the word stored last.
 */
u16 MapScrollSecondDown(u16 a)
{
    if (rd8(layer_2_scrolls) == 0) {
        return with_low(a, 0);
    }
    return scroll_layer(scroll_step_y, 0x0F, map_second_scroll_y, second_wrap_or_hover_drift, layer_2_shown_y);
}
