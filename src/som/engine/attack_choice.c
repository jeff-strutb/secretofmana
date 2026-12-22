/* Whom an actor attacks, and with which of its attacks. */
#include "som.h"

enum { RECORD = 0x200, FIRST_ENEMY = 0x600 };

/*
 * @routine C1:E40E ObjectChooseAttack
 * WHAT IT DOES: Chooses the animation with which an actor attacks his target.
 * HOW: The target and a class of distance, 0 to 3, come from the search. They make a row number: 144 for
 * each class, plus 16 for each step of the charge, plus 4 to 12 for certain ailments of a target that is
 * in play, plus bit 1 of the target's $1B1, plus the lowest bit of the frame counter, which is the
 * chance in it. The row gives a column out of a table, and the column the animation out of 40 for a
 * hero's shape or 32 for an enemy's kind (the upper 16 of the 32 rows on with bit 7 of $1E4).
 * WAITS: no.
 * Entry: x the actor's record; c the target is known already. Exit: a the animation, x and y the
 * actor's record, v clear. $05E of the record has the target.
 */
struct r_a8_x16_y16_v ObjectChooseAttack(u16 x, bool c)
{
    struct r_a8_y16 target = ObjectChooseTarget(x, c);
    wr8(WRMPYA, target.a);
    wr8(WRMPYB, 144);
    wr8(scratch_a, (u8)(rd8(actor_charge + x) << 4));
    wr8(scratch_b, 0);

    u8 state = rd8(object_state + target.y);
    if (state != 0 && !(state & 0x80)) {
        u8 ailments = rd8(actor_condition_now + target.y);
        u8 group = ailments & 0x01 ? 1 : ailments & 0x02 ? 2 : ailments & 0x10 ? 3 : 0;
        if (group != 0) {
            set8(scratch_a, (u8)(group << 2));
        }
        set8(scratch_a, rd8(actor_shields + target.y) & 2);
    }
    set8(scratch_a, rd8(frame_counter) & 1);
    wr16(object_target + x, target.y);

    u16 row = rd16(RDMPYL);
    row = (u16)(row + rd16(scratch_a));
    u8 animation;
    if (x < FIRST_ENEMY) {
        wr8(WRMPYA, rd8(object_shape + x));
        wr8(WRMPYB, 40);
        u16 column = rd8(hero_attack_columns + row);
        column = (u16)(column + rd16(RDMPYL));
        animation = rd8(hero_attacks + column);
    } else {
        wr8(WRMPYA, rd8(object_body_kind + x));
        wr8(WRMPYB, 32);
        bool second_half = (rd8(actor_weapon_in_hand + 1 + x) & 0x80) != 0;
        u16 column = rd8(enemy_attack_columns + row);
        if (second_half) {
            column = (u16)(column + 16);
        }
        column = (u16)(column + rd16(RDMPYL));
        animation = rd8(enemy_attacks + column);
    }
    return (struct r_a8_x16_y16_v){ animation, x, x, false };
}

/* The larger of the two distances kept side by side, across and down. */
static u8 farther(u32 distances)
{
    u8 across = rd8(distances);
    if (across >= rd8(distances + 1)) {
        return across;
    }
    return rd8(distances + 1);
}

/* An actor is there and in play. */
static bool in_play(u32 record)
{
    u8 state = rd8(record);
    return state != 0 && !(state & 0x80);
}

/* The nearest of three actors with records one after another, and a distance.
   The second and the third do not count while bit 7 of $5C is set. */
static struct r_a8_y16 nearest(u16 first, u32 distance_1, u32 distance_2, u32 distance_3)
{
    wr8(scratch_a, 0xFD);
    if (in_play(object_state + first)) {
        wr8(scratch_a, farther(distance_1));
    }
    wr8(scratch_b, 0xFE);
    if (!(rd8(boss_flags) & 0x80) && in_play(girl_state + first)) {
        wr8(scratch_b, farther(distance_2));
    }
    wr8(scratch_c, 0xFF);
    if (!(rd8(boss_flags) & 0x80) && in_play(sprite_child_state + first)) {
        wr8(scratch_c, farther(distance_3));
    }

    u8 distance = rd8(scratch_a);
    if (distance < rd8(scratch_b)) {
        if (distance < rd8(scratch_c)) {
            return (struct r_a8_y16){ distance, first };
        }
    } else {
        distance = rd8(scratch_b);
        if (distance < rd8(scratch_c)) {
            return (struct r_a8_y16){ distance, (u16)(first + RECORD) };
        }
    }
    /* the third is nearest, but the distance is that of the one before */
    return (struct r_a8_y16){ distance, (u16)(first + 2 * RECORD) };
}

/*
 * @routine C1:E4CC ObjectChooseTarget
 * WHAT IT DOES: Finds the actor to attack, and how far off he is in four classes.
 * HOW: With c set the target is the actor whose number is in $1AC of the record. The distances between a
 * hero and an enemy are kept in the enemy's record, a pair for each hero from $50. With c clear the
 * nearest of the three on the other side is taken. Two faults of the original: when the third is
 * nearest, the distance handed back is that of the one he was compared with last; and an enemy reads the
 * distances to the second and third hero one and two records after his own.
 * WAITS: no.
 * Entry: x the actor's record, c the target is known. Exit: a the distance in sixteens, at most 3; y the
 * target's record.
 */
struct r_a8_y16 ObjectChooseTarget(u16 x, bool c)
{
    struct r_a8_y16 target;
    if (c) {
        target.y = (u16)((rd8(object_target_number + x) & 0x0F) * RECORD);
        u16 hero = x < FIRST_ENEMY ? x : target.y;
        u16 enemy = x < FIRST_ENEMY ? target.y : x;
        u16 distances = rd16((hero == 0 ? object_gaps_first : hero == RECORD ? object_gaps_second : object_gaps_third) + enemy);
        wr8(scratch_a, LO(distances));
        target.a = HI(distances) >= rd8(scratch_a) ? HI(distances) : LO(distances);
    } else if (x < FIRST_ENEMY) {
        u16 pair = x == 0 ? 0x50 : x == RECORD ? 0x53 : 0x56;
        target = nearest(FIRST_ENEMY, first_enemy_state + pair, object_count_or_ground + pair, third_enemy_state + pair);
    } else {
        target = nearest(0, object_gaps_first + x, girl_gaps_second + x, sprite_child_gaps_third + x);
    }
    target.a >>= 4;
    if (target.a >= 4) {
        target.a = 3;
    }
    return target;
}
