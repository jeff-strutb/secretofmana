/* The pictures of a spell's shots: which sprites a shot shows, the copies turned over for the eight ways it can
 * fly, the sparks while power gathers, and the movement of a spell that has landed.
 *
 * Three shots share a record, at $E110, $E120 and $E130: 0 kind, 2 heading, 3 speed, 4 frames to wait, 8 and $0A
 * place from the object. The finished sprites of an object (x, y, tile and attributes, four bytes each) lie at
 * $C000 plus half its record's offset. */
#include "som.h"

enum { SHOT = 0x10, SHOTS_END = 0x30, KIND_FLYING = 3, KIND_SHOW = 4, SPRITE = 4 };

/* The two heights of an object over the ground. */
static u16 height_of(u16 who)
{
    u16 height = rd16(object_height + who) & 0x7F;
    return (u16)(height + rd16(object_lift + who));
}

/*
 * @routine C1:9017 MagicGatherSpot
 * WHAT IT DOES: While all three shots of a spell are still to leave, sets out the sparks in front of the caster.
 * HOW: Only when the three kinds put together are 3. The three sprites at $60 of the caster's list get the place
 * of the spare one at $6C, and the origin in $04 and $06 becomes the point 24 dots from the caster the way he
 * faces, less his height. MagicGatherSpark then moves the sprite of each shot that has started slowly and counts
 * it in $02.
 * WAITS: no.
 * Entry: the caster's record in $14. Exit: carry set if there are sparks to draw; x their list, a and $02 how many.
 * Without them x is the record and a the kinds.
 */
struct r_a8_x16_c MagicGatherSpot(void)
{
    enum { UP = 0, DOWN = 1, TURNED_OVER = 0x80, REACH = 24, SPARKS = 0x60 };
    u16 who = rd16(object_now);
    u8 kinds = rd8(shot_kind + who);
    kinds |= rd8(second_shot_kind + who);
    kinds |= rd8(third_shot_kind + who);
    if (kinds != KIND_FLYING) {
        return (struct r_a8_x16_c){ kinds, who, false };
    }

    u16 list = who >> 1;
    u16 place = rd16(gather_spark_place + list);
    wr16(object_shot_lists + list, place);
    wr16(object_shot_lists + 4 + list, place);
    wr16(object_shot_lists + 8 + list, place);

    u16 across = 0;
    u16 down = 0;
    u8 facing = rd8(object_facing + who);
    if (facing == UP) {
        down = (u16)-REACH;
    } else if (facing & TURNED_OVER) {
        across = (u16)-REACH;
    } else if (facing == DOWN) {
        down = REACH;
    } else {
        across = REACH;
    }
    wr16(scratch_e, (u16)(across + rd16(object_screen_x + who)));
    wr16(scratch_g, down);
    u16 height = height_of(who);
    down = (u16)(rd16(scratch_g) - height);
    wr16(scratch_g, (u16)(down + rd16(object_screen_y + who)));

    wr16(scratch_c, 0);
    u16 sprite = rd16(object_now) >> 1 | SPARKS;
    for (u16 shot = 0; shot < SHOTS_END; shot += SHOT) {
        sprite = MagicGatherSpark(sprite, rd16(object_now) | shot);
    }

    list = rd16(object_now) >> 1 | PTR(object_shot_lists);
    u16 sparks = rd16(scratch_c);
    return (struct r_a8_x16_c){ LO(sparks), list, sparks != 0 };
}

/*
 * @routine C1:90B7 MagicGatherSpark
 * WHAT IT DOES: Puts one spark into the list if its shot is on its way and still slow.
 * HOW: The first shot's spark is moved 8 dots up, the second's 8 right and 5 down, the third's 8 left and 8 down;
 * the low byte of the shot's offset tells which it is. A shot that waits, is of another kind or has a speed of
 * $50 or more shows none.
 * WAITS: no.
 * Entry: x the sprite's offset from $C000, y the shot's offset from the first record. Exit: x behind the sprite if
 * it was used; $02 has gone up by one then.
 */
u16 MagicGatherSpark(u16 sprite, u16 shot)
{
    enum { FAST = 0x50 };

    if (rd8(object_held_motion + shot) != 0) {
        return sprite;
    }
    if (rd8(shot_kind + shot) != KIND_FLYING) {
        return sprite;
    }
    if (rd8(shot_speed + shot) >= FAST) {
        return sprite;
    }

    u8 which = LO(shot);
    if (which == 0) {
        wr8(object_held_sprites + 1 + sprite, (u8)(rd8(object_held_sprites + 1 + sprite) - 8));
    } else if (which == SHOT) {
        wr8(object_held_sprites + sprite, (u8)(rd8(object_held_sprites + sprite) + 8));
        wr8(object_held_sprites + 1 + sprite, (u8)(rd8(object_held_sprites + 1 + sprite) + 5));
    } else {
        wr8(object_held_sprites + sprite, (u8)(rd8(object_held_sprites + sprite) - 8));
        wr8(object_held_sprites + 1 + sprite, (u8)(rd8(object_held_sprites + 1 + sprite) + 8));
    }
    inc8(scratch_c);
    return (u16)(sprite + SPRITE);
}

/*
 * @routine C1:9106 MagicShotSprites
 * WHAT IT DOES: Finds the sprites that show one shot of a spell, and the point they are drawn from.
 * HOW: Kind 0, and kinds 1 to 3 while the shot waits, show nothing. The origin is the shot's own place seen from
 * the object, less the object's height; the carry of the first sum goes into the second. Kind 1 shows the
 * object's whole held picture, 2 and 3 three sprites for the heading, 4 the sprites the show has reached: their
 * offset is at $0C of the shot and their number, times four, at 3. Others show nothing.
 * WAITS: no.
 * Entry: x whatever is to come back when there is nothing, y the shot's offset from the first record; the object's
 * record in $14. Exit: carry set if there is something to draw, x its list, $02 how many sprites.
 */
struct r_x16_c MagicShotSprites(u16 list, u16 shot)
{
    enum { KIND_WHOLE = 1, HEADED_SPRITES = 3 };
    u8 kind = rd8(shot_kind + shot);

    if (kind == 0) {
        return (struct r_x16_c){ list, false };
    }
    if (kind < KIND_SHOW && rd8(object_held_motion + shot) != 0) {
        return (struct r_x16_c){ list, false };
    }

    u16 who = rd16(object_now);
    wr16(scratch_c, rd16(object_held_pieces + who) & 0x0F);
    u16 across = rd16(object_free_x + shot);
    wr16(scratch_e, (u16)(across + rd16(object_screen_x + who)));
    u16 height = height_of(who);
    bool carry = true;
    u16 down = sub16(rd16(object_free_y + shot), height, &carry);
    wr16(scratch_g, add16(down, rd16(object_screen_y + who), &carry));

    list = rd16(object_now) >> 1 | PTR(object_held_sprites);
    kind = rd8(shot_kind + shot);
    if (kind == KIND_WHOLE) {
        return (struct r_x16_c){ list, rd8(scratch_c) != 0 };
    }
    if (kind < KIND_SHOW) {
        wr8(scratch_c, HEADED_SPRITES);
        list = MagicShotHeading(rd8(shot_heading + shot), list);
        return (struct r_x16_c){ list, true };
    }
    if (kind != KIND_SHOW) {
        return (struct r_x16_c){ list, false };
    }
    list = rd16(object_now) >> 1;
    list |= rd16(object_free_speed_x + shot);
    list |= PTR(object_held_sprites);
    u8 sprites = rd8(shot_speed + shot) >> 2;
    wr8(scratch_c, sprites);
    return (struct r_x16_c){ list, sprites != 0 };
}

/*
 * @routine C1:918A MagicShotHeading
 * WHAT IT DOES: Picks the three sprites that show a shot flying in a direction.
 * HOW: The heading, 256 steps a circle, is rounded to one of eight ways. Each has three sprites in the list, as
 * MagicShotTurnPictures laid them out; the way around $C0 is the first of them and needs no offset, so $00 is
 * not written for it.
 * WAITS: no.
 * Entry: a the heading, x the object's list. Exit: x the three sprites; $00 their offset in the list.
 */
u16 MagicShotHeading(u8 heading, u16 list)
{
    enum { WAY_AS_DRAWN = 6 };
    static const u8 pictures[8] = { 0x18, 0x48, 0x24, 0x54, 0x3C, 0x30, 0x00, 0x0C };
    u8 way = (u8)(heading + 0x10) >> 5;

    if (way == WAY_AS_DRAWN) {
        return list;
    }
    wr16(scratch_a, pictures[way]);
    return list | rd16(scratch_a);
}

/* Moves a place by a speed: dots in the low seven bits, bit 7 backwards. */
static void move_by(u8 speed, u32 place)
{
    if (speed == 0) {
        return;
    }
    u16 dots = speed & 0x7F;
    if (speed & 0x80) {
        dots = (u16)-dots;
    }
    wr16(place, (u16)(dots + rd16(place)));
}

/*
 * @routine C1:91E1 MagicLandedMove
 * WHAT IT DOES: One frame of the picture of a spell that has landed: it moves, and what is special to it goes on.
 * HOW: $E11C and $E11D are speeds across and down for the place at $E118 and $E11A, bit 7 the other way. With a
 * pause in $E11E it moves only when the count in $E11F has run below 0. Bit 7 of $E114 has the sprites move one
 * by one in C2:A407. Bit 6 is a trail in C2:ACA8 for a show of kind 5; for others $E116 counts the frames.
 * WAITS: no.
 * Entry: x the object's record, y. Exit: y, or what the routines in bank C2 leave there.
 */
u16 MagicLandedMove(u16 who, u16 y)
{
    enum { SINGLY = 0x80, TRAIL = 0x40, KIND_TRAILING = 5 };
    bool moves = true;
    u8 pause = rd8(object_free_pause + who);

    if (pause != 0) {
        moves = (dec8(object_free_pause_left + who) & 0x80) != 0;
        if (moves) {
            wr8(object_free_pause_left + who, pause);
        }
    }
    if (moves) {
        move_by(rd8(object_free_speed_x + who), object_free_x + who);
        move_by(rd8(object_free_speed_y + who), object_free_y + who);
    }

    u8 ways = rd8(object_held_motion + who);
    if (ways & SINGLY) {
        return ObjectHeldGlideStep(who);
    }
    if (ways & TRAIL) {
        if (rd8(shot_kind + who) == KIND_TRAILING) {
            return ObjectHeldChainStepFar(who, y);
        }
        inc8(object_chain_shown + who);
    }
    return y;
}

/* The place of a sprite of 16 dots (x in the low byte, y in the high one) mirrored at the middle line, and at the
   middle column. The other half stays as it is. */
static u16 upside_down(u16 place)
{
    return (u16)(place + 0x0F00) ^ 0xFF00;
}

static u16 left_to_right(u16 place)
{
    return W(HI(place), (u8)(LO(place) + 0x0F) ^ 0xFF);
}

/*
 * @routine C1:924C MagicShotTurnPictures
 * WHAT IT DOES: Makes the pictures of a shot for all eight ways it can fly from the three that are drawn.
 * HOW: The list begins with three pictures of three sprites: straight up, at a slant, and level. Behind them come
 * straight ones upside down ($24), the slanted turned left to right ($30), the level turned left to right ($3C),
 * the slanted upside down ($48) and the slanted turned both ways ($54). A place is turned by adding 15 and
 * inverting, the tile word by its two top bits. The tenth sprite, which is overwritten, is first kept for the
 * sparks: its tile at $62, $66 and $6A, its place at $6C.
 * WAITS: no.
 * Entry: x the object's record. Exit: a the last tile word, x the low byte of half the record's offset.
 */
struct r_a16_x8 MagicShotTurnPictures(u16 who)
{
    enum { PICTURE = 3 * SPRITE, TURN_X = 0x4000, TURN_Y = 0x8000 };
    u16 list = who >> 1;
    u16 tile = rd16(object_held_sprites + 38 + list);

    wr16(object_shot_lists + 2 + list, tile);
    wr16(object_shot_lists + 6 + list, tile);
    wr16(object_shot_lists + 10 + list, tile);
    wr16(gather_spark_place + list, rd16(object_held_sprites + 36 + list));

    for (u16 s = list; s < list + PICTURE; s += SPRITE) {
        wr16(object_held_sprites + 36 + s, upside_down(rd16(object_held_sprites + s)));
        wr16(object_held_sprites + 38 + s, rd16(held_glide_sums + s) ^ TURN_Y);
    }
    for (u16 s = list; s < list + PICTURE; s += SPRITE) {
        u16 place = rd16(object_held_sprites + 12 + s);
        wr16(object_held_sprites + 72 + s, upside_down(place));
        place = left_to_right(place);
        wr16(held_glide_ways + s, place);
        wr16(object_held_sprites + 84 + s, upside_down(place));
        tile = rd16(object_held_sprites + 14 + s);
        wr16(held_glide_parts + s, tile ^ TURN_X);
        wr16(object_held_sprites + 74 + s, tile ^ TURN_Y);
        wr16(object_held_sprites + 86 + s, tile ^ (TURN_X | TURN_Y));
    }
    for (u16 s = list; s < list + PICTURE; s += SPRITE) {
        wr16(object_held_sprites + 60 + s, left_to_right(rd16(object_held_sprites + 24 + s)));
        tile = rd16(object_held_sprites + 26 + s) ^ TURN_X;
        wr16(object_held_sprites + 62 + s, tile);
    }
    return (struct r_a16_x8){ tile, LO(list) };
}
