/* What stands in an actor's way: the walls of the map and the three characters. */
#include "som.h"

enum {
    HERO_RECORDS = 0xE000,
    HEROES = 3,
    SOLID = 0x0010,             /* in an actor's look: characters and it are in each other's way */
    TOO_HIGH = 0x0040,          /* from this height on it passes over them */
    SIDE_RIGHT = 1,
    SIDE_BELOW = 2,
    SIDE_LEFT = 4,
    SIDE_ABOVE = 8
};

/* The record of a character: the two bytes of the number change places, and that is doubled. */
static u16 hero_record(u16 number)
{
    return (u16)((W(LO(number), HI(number)) << 1) + HERO_RECORDS);
}

/* Reads the half width and half height for a size number. */
static void body_half_sizes(u16 size, u32 width_to, u32 height_to)
{
    u16 at = (u16)(size * 2);

    wr16(width_to, rd16(actor_half_sizes + at) & 0x00FF);
    wr16(height_to, rd16(actor_half_sizes + 1 + at) & 0x00FF);
}

/* Puts the actor's middle where the comparison wants it. */
static void place_actor_body(u16 self)
{
    u16 down;

    wr16(multiply_a, rd16(actor_map_x + self));
    down = rd16(actor_map_y + self);
    wr16(multiply_b, (u16)(down + rd16(actor_feet + self)));
}

/* The same for a character. */
static void place_hero_body(u16 hero)
{
    wr16(product_low, rd16(hero_x + hero));
    wr16(remainder, rd16(hero_y + hero));
}

/* The size of a character's body, by which way he is turned. */
static void size_hero_body(u16 hero)
{
    body_half_sizes((u16)((rd16(actor_picture_shift + 1 + hero) & 0x0003) + 1), product_word_1, remainder_high);
}

/* Difference of two places as a 16-bit number, its top bit the sign. */
static u16 difference(u32 a, u32 b)
{
    u16 first = rd16(a);

    return (u16)(first - rd16(b));
}

/* Whether two middles are no further apart than the two half sizes together. */
static bool near_enough(u32 a, u32 b, u32 half_a, u32 half_b)
{
    u16 apart = difference(a, b);
    u16 reach;

    if (apart & 0x8000) {
        apart = (u16)-apart;
    }
    wr16(guard_half_width, apart);
    reach = rd16(half_a);
    reach = (u16)(reach + rd16(half_b));
    return reach >= rd16(guard_half_width);
}

/* Whether the actor and the character whose bodies have been put down overlap. */
static bool bodies_overlap(void)
{
    return near_enough(multiply_a, product_low, multiply_a_high, product_word_1)
        && near_enough(multiply_b, remainder, multiply_b_high, remainder_high);
}

/*
 * @routine C2:125B ActorStopHeroes
 * WHAT IT DOES: Tells each of the three characters whether he is walking into this actor.
 * HOW: Only for an actor that is solid, less than 64 dots high in the air and with a body size other than 0.
 * Its middle and half sizes are put down once and compared with each character.
 * WAITS: no.
 * Entry: self, the actor's record. Exit: nothing.
 */
void ActorStopHeroes(u16 self)
{
    u16 size;

    if (!(rd16(actor_look + self) & SOLID)) {
        return;
    }
    if (rd16(actor_altitude + self) >= TOO_HIGH) {
        return;
    }
    place_actor_body(self);
    size = rd16(actor_body_size + self);
    if (size == 0) {
        return;
    }
    body_half_sizes(size, multiply_a_high, multiply_b_high);
    for (u16 number = 0; number != HEROES; number++) {
        ActorStopHero(number);
    }
}

/*
 * @routine C2:12A2 ActorStopHero
 * WHAT IT DOES: Tells one character whether he is walking into the actor put down before.
 * HOW: Leaves a character alone who is not in play. Puts his place, his speeds and the half sizes of his body
 * down and compares them.
 * WAITS: no.
 * Entry: number, 0 to 2; the actor's middle in multiply_a and multiply_b, its half sizes in multiply_a_high and
 * multiply_b_high.
 * Exit: nothing.
 */
void ActorStopHero(u16 number)
{
    u16 hero = hero_record(number);

    wr16(actor_scratch_1, hero);
    if (rd16(actor_in_use + hero) != 1) {
        return;
    }
    place_hero_body(hero);
    wr16(product_word_2, rd16(hero_speed_x + hero));
    size_hero_body(hero);
    ActorBarHero();
}

/*
 * @routine C2:12E2 ActorBarHero
 * WHAT IT DOES: If a character's body overlaps the actor's, notes which of his two speeds lead further in.
 * HOW: A speed counts when its sign agrees with that of the way from the character to the actor. The speeds
 * are bytes that lie in the high half of the words read at (product_word_1 + 1) and product_word_2. Bit 0 is across and bit 1
 * down; they are added to the character's byte at $29, also when both are 0.
 * WAITS: no.
 * Entry: the middles, half sizes and speeds put down before; actor_scratch_1 the character's record. Exit: nothing.
 */
void ActorBarHero(void)
{
    u16 hero;
    u8 barred;

    wr16(body_half_width, 0);
    if (bodies_overlap()) {
        u16 way = difference(multiply_a, product_low);

        if (!((way ^ rd16(product_word_1 + 1)) & 0x8000)) {
            set16(body_half_width, 0x0001);
        }
        way = difference(multiply_b, remainder);
        if (!((way ^ rd16(product_word_2)) & 0x8000)) {
            set16(body_half_width, 0x0002);
        }
    }
    hero = rd16(actor_scratch_1);
    barred = rd8(body_half_width);
    wr8(actor_x_part + hero, barred | rd8(actor_x_part + hero));
}

/* Tries to move the actor `step` along one axis, and takes the step back if it is barred there too. */
static u16 try_step(u16 self, u32 place, u16 step)
{
    struct r_x16_c barred;
    u16 now;

    wr16(place + self, (u16)(rd16(place + self) + step));
    barred = ActorTouchesWall(self);
    if (!barred.c) {
        barred = ActorTouchesHero(barred.x);
        if (!barred.c) {
            return barred.x;
        }
    }
    now = rd16(place + barred.x);
    wr16(place + barred.x, (u16)(now - step));
    return barred.x;
}

/*
 * @routine C2:152B ActorSlideDown
 * WHAT IT DOES: Lets an actor that is barred across slip two dots along what bars it, down or up.
 * HOW: Up if it was last barred from below, else down. If that is barred too, it stays.
 * WAITS: no.
 * Entry: self, the actor's record. Exit: the actor's record.
 */
u16 ActorSlideDown(u16 self)
{
    if (rd16(actor_barred_side + self) & SIDE_BELOW) {
        return try_step(self, actor_map_y, (u16)-2);
    }
    return try_step(self, actor_map_y, 2);
}

/*
 * @routine C2:1571 ActorSlideAcross
 * WHAT IT DOES: Lets an actor that is barred up or down slip two dots along what bars it, right or left.
 * HOW: Left if it was last barred on the right, else right. If that is barred too, it stays.
 * WAITS: no.
 * Entry: self, the actor's record. Exit: the actor's record.
 */
u16 ActorSlideAcross(u16 self)
{
    if (rd16(actor_barred_side + self) & SIDE_RIGHT) {
        return try_step(self, actor_map_x, (u16)-2);
    }
    return try_step(self, actor_map_x, 2);
}

/* Moves both map pointers on by one map layer. */
static void next_map_layer(void)
{
    wr16(actor_source, (u16)(0x4000 + rd16(actor_source)));
    wr16(actor_target, (u16)(0x0400 + rd16(actor_target)));
}

/*
 * @routine C2:15B7 ActorTouchesWall
 * WHAT IT DOES: Tells whether an actor would stand outside the map or in a wall, and which side is barred.
 * HOW: Outside the map's width and height is barred at once. The map's squares lie at 7F:0000 and what they
 * are made of at 7F:B800; the second layer, $4000 and $0400 on, is taken for actors with bit 1 of their look
 * and when the top bit of the word at $E00B is set, so with both the pointers go two layers on. The square
 * under the middle is noted in the record. An actor with bit 10 of its look is then tried on its right, left,
 * lower and upper edge, the half sizes from a table; the first edge in a wall ends the search.
 * WAITS: no.
 * Entry: self, the actor's record. Exit: its record, and whether it is barred.
 */
struct r_x16_c ActorTouchesWall(u16 self)
{
    struct r_x16_c barred;
    u16 across, down, size;

    wr16(actor_now_look, rd16(actor_look + self));
    across = rd16(actor_map_x + self);
    if (across >= rd16(actor_strike_box)) {
        return (struct r_x16_c){ self, true };
    }
    wr16(wall_middle_x, across);
    down = rd16(actor_map_y + self);
    down = (u16)(down + rd16(actor_feet + self));
    if (down >= rd16(actor_strike_box + 2)) {
        return (struct r_x16_c){ self, true };
    }
    wr16(wall_middle_y, down);
    size = (u16)(rd16(actor_body_size + self) * 2);
    wr16(wall_half_width, rd16(wall_half_sizes + size) & 0x00FF);
    wr16(wall_half_height, rd16(wall_half_sizes + 1 + size) & 0x00FF);
    wr16(actor_source + 1, 0x7F00);
    wr16(actor_target + 1, 0x7F00);
    wr16(actor_source, 0x0000);
    wr16(actor_target, 0xB800);
    if (rd16(actor_now_look) & 0x0002) {
        next_map_layer();
    }
    if (rd16(object_plane) & 0x8000) {
        next_map_layer();
    }
    self = rd16(actor_now);
    ActorNoteSquare(self);
    if (!(rd16(actor_now_look) & 0x0400)) {
        return (struct r_x16_c){ rd16(actor_now), false };
    }
    wr16(picture_scratch_5, SIDE_RIGHT);
    across = rd16(wall_middle_x);
    wr16(picture_scratch_3, (u16)(across + rd16(wall_half_width)));
    wr16(picture_scratch_4, rd16(wall_middle_y));
    barred = ActorTryWall(self);
    if (!barred.c) {
        wr16(picture_scratch_5, SIDE_LEFT);
        wr16(picture_scratch_3, difference(wall_middle_x, wall_half_width));
        barred = ActorTryWall(barred.x);
    }
    if (!barred.c) {
        wr16(picture_scratch_5, SIDE_BELOW);
        wr16(picture_scratch_3, rd16(wall_middle_x));
        down = rd16(wall_middle_y);
        wr16(picture_scratch_4, (u16)(down + rd16(wall_half_height)));
        barred = ActorTryWall(barred.x);
    }
    if (!barred.c) {
        wr16(picture_scratch_5, SIDE_ABOVE);
        wr16(picture_scratch_4, difference(wall_middle_y, wall_half_height));
        barred = ActorTryWall(barred.x);
    }
    return (struct r_x16_c){ rd16(actor_now), barred.c };
}

/*
 * Finds the map square at a place given in dots: 16 dots a square, 128 squares a row. Hands back where the
 * four bytes that describe the square start.
 */
static u16 square_at(u32 across, u32 down)
{
    u16 at;

    wr16(multiply_a, rd16(down) >> 4);
    wr16(multiply_b, 0x0080);
    ActorMultiplyBytes();
    at = rd16(across) >> 4;
    at = (u16)(at + rd16(product_low));
    return (u16)((rd16(rd24(actor_source) + at) & 0x00FF) << 2);
}

/*
 * @routine C2:1683 ActorNoteSquare
 * WHAT IT DOES: Notes in an actor's record what the map square under its middle is: the two low bits.
 * HOW: Looks the square up by its place and takes the bits from its first byte.
 * WAITS: no.
 * Entry: self, the actor's record; the middle in wall_middle_x and wall_middle_y, the map pointers in actor_source and
 * actor_target. Exit: nothing.
 */
void ActorNoteSquare(u16 self)
{
    u16 square = square_at(wall_middle_x, wall_middle_y);

    wr8(actor_plane + self, (u8)(rd16(rd24(actor_target) + square) & 0x0003));
}

/*
 * @routine C2:16B6 ActorTryWall
 * WHAT IT DOES: Tells whether one edge of an actor lies in a wall, and notes the side if so.
 * HOW: The two low bits of the square's first byte and of the actor's own square together must not make 3: a
 * square of the other level is a wall, as is one with both bits. A high digit of 1 in its third byte is one
 * too.
 * WAITS: no.
 * Entry: self, the actor's record; the edge in picture_scratch_3 and picture_scratch_4, its side's bit in picture_scratch_5. Exit: the
 * record, and whether there is a wall.
 */
struct r_x16_c ActorTryWall(u16 self)
{
    u16 square = square_at(picture_scratch_3, picture_scratch_4);
    u16 level = rd16(rd24(actor_target) + square);
    u16 touched;

    level |= rd16(actor_plane + self);
    if ((level & 0x0003) != 0x0003) {
        square += 2;
        if ((rd16(rd24(actor_target) + square) & 0x00F0) != 0x0010) {
            return (struct r_x16_c){ self, false };
        }
    }
    touched = rd16(picture_scratch_5);
    touched |= rd16(actor_touches + self);
    wr16(actor_touches + self, touched);
    ActorNoteBarredSide(touched);
    return (struct r_x16_c){ rd16(actor_now), true };
}

/*
 * @routine C2:1706 ActorNoteBarredSide
 * WHAT IT DOES: Notes the side on which an actor was last barred.
 * HOW: A table's mask for the side takes bits out of the byte at $4E of the record, then the side's bit is
 * added. The index into the table is 16 bits wide and its high byte is whatever the caller had there: the
 * record's byte at $5C, which nothing here sets.
 * WAITS: no.
 * Entry: junk, whose high byte goes into the index; picture_scratch_5 the side's bit. Exit: nothing.
 */
void ActorNoteBarredSide(u16 junk)
{
    u16 side = W(HI(junk), rd8(picture_scratch_5) >> 1);
    u8 keep = rd8(barred_side_keep + side);
    u16 self = rd16(actor_now);
    u16 bit;

    keep &= rd8(actor_barred_side + self);
    wr8(actor_barred_side + self, keep);
    bit = rd16(picture_scratch_5);
    wr16(actor_barred_side + self, bit | rd16(actor_barred_side + self));
}

/*
 * @routine C2:1723 ActorTouchesHero
 * WHAT IT DOES: Tells whether an actor would stand in one of the three characters.
 * HOW: Only for an actor that is solid and less than 64 dots high in the air. Characters not in play and
 * those with the top bit of their condition set are passed over. The first one met ends the search.
 * WAITS: no.
 * Entry: self, the actor's record. Exit: its record, and whether a character is there.
 */
struct r_x16_c ActorTouchesHero(u16 self)
{
    if (!(rd16(actor_look + self) & SOLID)) {
        return (struct r_x16_c){ self, false };
    }
    if (rd16(actor_altitude + self) >= TOO_HIGH) {
        return (struct r_x16_c){ self, false };
    }
    place_actor_body(self);
    body_half_sizes(rd16(actor_body_size + self), multiply_a_high, multiply_b_high);
    for (u16 number = 0; number != HEROES; number++) {
        u16 hero = hero_record(number);
        struct r_x16_c met;

        if (rd16(actor_in_use + hero) != 1) {
            continue;
        }
        if (rd16(actor_conditions + hero) & 0x8000) {
            continue;
        }
        place_hero_body(hero);
        size_hero_body(hero);
        met = ActorMeetsHero(hero, number);
        if (met.c) {
            return met;
        }
    }
    return (struct r_x16_c){ rd16(actor_now), false };
}

/*
 * @routine C2:17A9 ActorMeetsHero
 * WHAT IT DOES: Tells whether the two bodies put down before overlap, and notes the character's number in the
 * actor's record if so.
 * HOW: The distance of the middles against the half sizes together, across and then down. The number, times
 * 16, is added to the bits at $5B of the record.
 * WAITS: no.
 * Entry: junk, handed back when they do not meet; number, the character's. Exit: the actor's record if they
 * meet, else what came in; and whether they do.
 */
struct r_x16_c ActorMeetsHero(u16 junk, u16 number)
{
    u16 self, bits;

    if (!bodies_overlap()) {
        return (struct r_x16_c){ junk, false };
    }
    self = rd16(actor_now);
    bits = (u16)(number << 4);
    wr16(actor_touches + self, bits | rd16(actor_touches + self));
    return (struct r_x16_c){ self, true };
}
