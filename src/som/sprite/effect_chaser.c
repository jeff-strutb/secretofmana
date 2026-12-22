/* Spell effects: the three balls with a tail that hunt their target, effect number 0, spell $0C.
 *
 * The record of one chaser, $240 bytes:
 *     +0 ten pieces of 8 bytes: +0 the sprite, +2 line, +4 place across, +6 its size, 0 to 2,
 *        +7 which place of the trail it is at; $80 and more: it waits
 *     +$50 the trail: the last 120 places, line and place across
 *     +$230 the target's line   +$232 its place across
 *     +$234 the chaser's line, a fraction and a word   +$237 its place across, the same
 *     +$23A heading, 256 to the full turn   +$23B where in the trail it is
 *     +$23C what is left of a swing, with its sign   +$23D count of six for the pauses
 *     +$23E how far off the target was along the heading
 */
#include "som.h"

enum { TARGET_SIZE = 8, CHASER_STEP = 0x2BED, CHASER_END = 0x2BF2 };
enum { PICTURES_STEP = 0x3711, PICTURES_END = 0x345A };
enum { PIECES = 10, PIECE_SIZE = 8, CHASER_SIZE = 0x0240, TARGET_PLACE = 0x0230 };
enum { TRAIL = 0x50, TRAIL_PLACES = 0x78, WAITING = 0x80 };

/* The part's record and its two routines, in the effect's record. */
static void enter(u32 part, u32 step, u32 end, u16 chaser)
{
    wr16(part, chaser);
    wr16(step, CHASER_STEP);
    wr16(end, CHASER_END);
}

/* A chaser for a place in the effect's record that no target has.
   The original gives the place it starts from where the pictures' record is wanted. */
static u16 make_extra(u16 effect, u32 target, u8 turned)
{
    u8 line = rd8(actor_x + effect);
    u8 across = rd8(actor_y + effect);
    u8 who = rd8(target);
    u8 heading = (u8)(rd8(effect_heading + effect) + turned);
    u16 place = W(line, across);

    return EffectChaserMake(W(who, heading), place, place);
}

/* Adds a signed way with 256 for 1 to a 24-bit place. */
static void go(u32 place, u32 place_top, u16 way)
{
    bool carry = false;
    u8 sign = (way & 0x8000) != 0 ? 0xFF : 0;
    u16 sum = add16(way, rd16(place), &carry);
    u8 top;

    wr16(place, sum);
    top = add8(sign, rd8(place_top), &carry);
    wr8(place_top, top);
}

static u16 size_of(u16 amount)
{
    return (amount & 0x8000) != 0 ? (u16)-amount : amount;
}

struct shares {
    u16 sine, cosine;
};

/* Half the way from one place to another, times the sine and the cosine of the heading. Only
   the way's low byte counts. */
static struct shares share_way(u16 chaser, u32 to, u32 from)
{
    struct shares found;
    struct r_a16_x16 product;
    u16 way = rd16(to);
    u16 angle_and_way;
    bool back;

    way = (u16)(way - rd16(from));
    back = (way & 0x8000) != 0;
    way = size_of(way);
    angle_and_way = W(LO(way) >> 1, rd8(chaser_heading + chaser));
    product = EffectDoorSine(angle_and_way, chaser);
    found.sine = back ? (u16)-product.a : product.a;
    found.cosine = EffectDoorCosine(angle_and_way, product.x);
    if (back) {
        found.cosine = (u16)-found.cosine;
    }
    return found;
}

/*
 * @routine D3:ED5F EffectChaserMake
 * WHAT IT DOES: Makes the record of one chaser.
 * HOW: Takes $240 bytes filled with $F0, so that the trail lies off the screen, and writes the
 * start as the first place of the trail and as where the chaser is, the target's place and the
 * ten pieces. Sizes and waits of the pieces come from two tables, read from the last entry to
 * the first: the three pieces of the head do not wait, the seven of the tail follow 4 to 21
 * frames behind.
 * WAITS: no.
 * Entry: the heading in A's low byte and the target's number in the high one; the place to
 * start from, its line in the high byte; the record of the pictures, whose palette the sprites
 * get. Exit: the chaser's record.
 */
u16 EffectChaserMake(u16 heading_and_target, u16 start, u16 pictures)
{
    enum { FILL = 0xF0, LAYER = 3, OFF_LINE = 0xF0 };
    u8 palette = (rd8(effect_colours_place + pictures) >> 4) & 0x07;
    u16 chaser = EffectDoorMemoryTake(FILL, CHASER_SIZE);
    u16 piece, sprite, given;

    wr8(chaser_heading + chaser, LO(heading_and_target));
    wr8(chaser_trail_number + chaser, 0);
    wr8(chaser_swing_left + chaser, 0);
    wr8(chaser_across_fraction + chaser, 0);
    wr8(chaser_line_fraction + chaser, 0);
    wr16(lights_target_across + chaser, LO(start));
    wr16(chaser_across + chaser, LO(start));
    wr16(lights_target_line + chaser, HI(start));
    wr16(chaser_line + chaser, HI(start));
    given = EffectDoorActorPlace(HI(heading_and_target), (u16)(chaser + TARGET_PLACE)).x;

    piece = chaser;
    for (u16 left = PIECES; left != 0; left--) {
        u16 row = (u16)(left - 1);

        sprite = EffectDoorSpriteTake(LAYER, given);
        wr8(record_head + 1 + sprite, palette);
        wr8(record_head + 2 + sprite, OFF_LINE);
        wr16(record_head + piece, sprite);
        wr8(record_head + 6 + piece, rd8(chaser_piece_sizes + row));
        wr8(record_head + 7 + piece, rd8(chaser_piece_waits + row));
        piece = (u16)(piece + PIECE_SIZE);
        given = row;
    }
    return chaser;
}

/*
 * @routine D3:EE14 EffectChaserCloseFar
 * WHAT IT DOES: Far door to the end of a chaser.
 * HOW: A call and a far return.
 * WAITS: no.
 * Entry: the chaser's record. Exit: nothing.
 */
void EffectChaserCloseFar(u16 chaser)
{
    EffectChaserClose(chaser);
}

/*
 * @routine D3:EE18 EffectChaserClose
 * WHAT IT DOES: Gives back the sprites and the memory of a chaser.
 * HOW: The ten sprites, then the record.
 * WAITS: no.
 * Entry: the chaser's record. Exit: nothing.
 */
void EffectChaserClose(u16 chaser)
{
    u16 piece = chaser;

    for (u16 left = PIECES; left != 0; left--) {
        EffectDoorSpriteGive(rd16(record_head + piece));
        piece = (u16)(piece + PIECE_SIZE);
    }
    EffectDoorMemoryGive(chaser);
}

/*
 * @routine D3:EE5C EffectChaserOpenFar
 * WHAT IT DOES: Far door to the start of the chasers.
 * HOW: A call and a far return.
 * WAITS: as the start does.
 * Entry: the effect's record. Exit: nothing.
 */
void EffectChaserOpenFar(u16 effect)
{
    EffectChaserOpen(effect);
}

/*
 * @routine D3:EE60 EffectChaserOpen
 * WHAT IT DOES: Starts the chasers: loads their pictures and sends one to every target, and at
 * least three in all.
 * HOW: They start in front of the caster, a quarter turn apart, the first a quarter turn back
 * from the way he looks. With fewer than three targets the second and the third place of the
 * effect's record get chasers of their own, with the target number that stands there: 0. The
 * first three get counts of 2, 3 and 6, so that they do not pause together. The effect lasts
 * $F0 frames. Original bug: the extra chasers are made with the starting place where the
 * record of the pictures belongs, so their palette comes from a wrong address. With 0 targets
 * the loop would run 256 times.
 * WAITS: until the pictures are loaded, over some vertical blanks.
 * Entry: the effect's record. Exit: nothing.
 */
void EffectChaserOpen(u16 effect)
{
    enum { PICTURES = 0xF8A3, EFFECT_FRAMES = 0xF0, QUARTER = 0x40 };
    u16 pictures = EffectDoorPicturesOpen(PICTURES, effect);
    u8 turned = (u8)-QUARTER;
    u16 target = effect;
    u16 chaser;
    u8 targets;

    inc16(effect_colours_wait + pictures);
    wr16(effect_pictures + effect, pictures);
    wr16(effect_frames_most + effect, EFFECT_FRAMES);
    wr16(effect_pictures_step + effect, PICTURES_STEP);
    wr16(effect_pictures_end + effect, PICTURES_END);
    targets = rd8(effect_target_count + effect);
    do {
        u8 who = rd8(record_head + target);
        u8 heading = (u8)(rd8(effect_heading + effect) + turned);
        u8 line = rd8(actor_x + effect);
        u8 across = rd8(actor_y + effect);

        chaser = EffectChaserMake(W(who, heading), W(line, across), pictures);
        enter(record_head + 2 + target, record_head + 4 + target, record_head + 6 + target, chaser);
        target = (u16)(target + TARGET_SIZE);
        turned = (u8)(turned + QUARTER);
        targets--;
    } while (targets != 0);

    chaser = rd16(record_head + 2 + effect);
    wr8(chaser_pause_count + chaser, 2);

    chaser = rd16(record_head + 10 + effect);
    if (chaser == 0) {
        chaser = make_extra(effect, record_head + 8 + effect, 0);
        enter(record_head + 10 + effect, record_head + 12 + effect, record_head + 14 + effect, chaser);
    }
    wr8(chaser_pause_count + chaser, 3);

    chaser = rd16(effect_colours_wait + effect);
    if (chaser == 0) {
        chaser = make_extra(effect, actor_facing + effect, QUARTER);
        enter(effect_colours_wait + effect, effect_colours_pause + effect, effect_colours_set + effect, chaser);
    }
    wr8(chaser_pause_count + chaser, 6);
}

/*
 * @routine D3:EF74 EffectChaserDrawPiece
 * WHAT IT DOES: Draws one piece of a chaser.
 * HOW: The table at DC:F859 has three sizes, two bytes each, for each of the eight directions,
 * and then for the tail.
 * WAITS: no.
 * Entry: the direction, 0 to 7, or 8 for the tail, in A's low byte; the piece, with its size
 * and place. Exit: nothing.
 */
void EffectChaserDrawPiece(u16 direction, u16 piece)
{
    enum { TABLES = 0xF800, CHASER_SHAPES = 0xF859, SIZES = 3 };
    u8 row = LO((LO(direction) * SIZES + rd8(record_head + 6 + piece)) * 2);
    u16 line = rd16(record_head + 2 + piece);
    u16 across = rd16(record_head + 4 + piece);

    (void)EffectDoorPieceDraw((u16)(row + CHASER_SHAPES - TABLES), piece, across, line);
}

/*
 * @routine D3:EFAE EffectChaserTrailPlace
 * WHAT IT DOES: Tells where a place of a chaser's trail is kept.
 * HOW: Four bytes a place, from +$50 of the record.
 * WAITS: no.
 * Entry: the number of the place, the chaser's record. Exit: the address of the place.
 */
u16 EffectChaserTrailPlace(u8 number, u16 chaser)
{
    return (u16)(number * 4 + chaser + TRAIL);
}

/*
 * @routine D3:EFC4 EffectChaserMove
 * WHAT IT DOES: Moves a chaser along its heading and draws it with its tail.
 * HOW: Adds speed times cosine and sine of the heading to the place, writes the place into the
 * trail, a ring of 120, and lets every piece follow the trail: a piece shows the place of the
 * trail it is at and goes on by one. A piece that waits counts up to 0 first. The first seven
 * pieces are the tail; the last three are the head and turn with the heading.
 * WAITS: no.
 * Entry: the speed in dots in A's low byte, the chaser's record. Exit: nothing.
 */
void EffectChaserMove(u16 speed, u16 chaser)
{
    enum { HALF_A_DIRECTION = 0x10, TAIL_SHAPE = 8, HEAD_PIECES = 3 };
    u16 angle_and_speed = W(LO(speed), rd8(chaser_heading + chaser));
    struct r_a16_x16 sine = EffectDoorSine(angle_and_speed, chaser);
    u16 cosine = EffectDoorCosine(angle_and_speed, sine.x);
    u16 piece, place, part;
    u8 direction, number;

    go(chaser_across_fraction + chaser, chaser_across + 1 + chaser, cosine);
    go(chaser_line_fraction + chaser, chaser_line + 1 + chaser, sine.a);
    direction = (u8)(rd8(chaser_heading + chaser) + HALF_A_DIRECTION) >> 5;

    number = (u8)(rd8(chaser_trail_number + chaser) + 1);
    if (number >= TRAIL_PLACES) {
        number = 0;
    }
    wr8(chaser_trail_number + chaser, number);
    place = EffectChaserTrailPlace(number, chaser);
    part = rd16(chaser_across + chaser);
    wr16(record_head + 2 + place, part);
    part = rd16(chaser_line + chaser);
    wr16(record_head + place, part);

    piece = chaser;
    for (u16 left = PIECES; left != 0; left--) {
        number = LO(rd16(record_head + 7 + piece));
        if ((number & WAITING) == 0) {
            place = EffectChaserTrailPlace(number, chaser);
            part = rd16(record_head + 2 + place);
            wr16(record_head + 4 + piece, part);
            part = rd16(record_head + place);
            wr16(record_head + 2 + piece, part);
            EffectChaserDrawPiece(left > HEAD_PIECES ? TAIL_SHAPE : direction, piece);
        }
        number = (u8)(rd8(record_head + 7 + piece) + 1);
        if (number >= TRAIL_PLACES && (number & WAITING) == 0) {
            number = 0;
        }
        wr8(record_head + 7 + piece, number);
        piece = (u16)(piece + PIECE_SIZE);
    }
}

/*
 * @routine D3:F0B1 EffectChaserLook
 * WHAT IT DOES: Makes the chaser's sound and tells where the target is as seen from it: how far
 * along its heading and how far to the side.
 * HOW: Turns the way from the chaser to the target back by the heading, with sines and
 * cosines. The way is halved and only its low byte used, so a way of 256 dots or more counts
 * as short. The sound, number $52, is heard from where the chaser is.
 * WAITS: as the sound program's call does.
 * Entry: the chaser's record. Exit: 128 times the way along the heading, and to its side.
 */
struct r_x16_y16 EffectChaserLook(u16 chaser)
{
    enum { SOUND_CHASER = 0x52 };
    struct shares down, across;

    EffectDoorSound(W(rd8(chaser_across + chaser), SOUND_CHASER));
    down = share_way(chaser, chaser_target_line + chaser, chaser_line + chaser);
    across = share_way(chaser, chaser_target_across + chaser, chaser_across + chaser);
    return (struct r_x16_y16){ (u16)(across.cosine + down.sine), (u16)(down.cosine - across.sine) };
}

/*
 * @routine D3:F159 EffectChaserStepFar
 * WHAT IT DOES: Far door to the step of a chaser.
 * HOW: A call and a far return.
 * WAITS: as the step does.
 * Entry: the chaser's record. Exit: as the step's.
 */
u16 EffectChaserStepFar(u16 chaser)
{
    return EffectChaserStep(chaser);
}

/*
 * @routine D3:F15D EffectChaserStep
 * WHAT IT DOES: Steers a chaser and moves it on by a frame.
 * HOW: In two of every six calls it stands still. Else the heading turns by 8, toward the side
 * the target is on. If the target lies nearly along the heading, ahead or behind, the chaser
 * swings to the other side instead, by $20 in four calls, in which it does not look for the
 * target. Speed is 5 dots while the target comes nearer along the heading, else 2. Original
 * bug: in a call that only goes on with a swing, the distance is a variable that was never set,
 * so the speed, and what is kept to compare the next time, come from whatever lay in the stack
 * there, which can be an earlier call's distance; the C takes 0.
 * WAITS: as the sound program's call does.
 * Entry: the chaser's record. Exit: always $FF in the low byte: the effect's own time ends it.
 * The high byte is a piece of the stack pointer in the original, 0 here.
 */
u16 EffectChaserStep(u16 chaser)
{
    enum { MORE = 0xFF, PAUSE_ROUND = 6, PAUSE_AT = 2 };
    enum { TURN = 8, SWING = 0x20, NEARLY_ALONG = 0x20, FAST = 5, SLOW = 2 };
    struct r_x16_y16 target;
    u16 distance = 0;
    u16 speed = FAST;
    u8 count = dec8(chaser_pause_count + chaser);
    u8 swing, turn = 0;
    bool minus;

    if (count == 0) {
        wr8(chaser_pause_count + chaser, PAUSE_ROUND);
        return MORE;
    }
    if (count == PAUSE_AT) {
        return MORE;
    }
    swing = rd8(chaser_swing_left + chaser);
    if (swing == 0) {
        target = EffectChaserLook(chaser);
        distance = size_of(target.x);
        minus = (target.y & 0x8000) != 0;
        wr16(WRDIVL, size_of(target.y));
        wr8(WRDIVB, HI(distance));
        if (rd16(RDDIVL) < NEARLY_ALONG) {
            swing = minus ? SWING : (u8)-SWING;
            wr8(chaser_swing_left + chaser, swing);
        } else {
            turn = minus ? (u8)-TURN : TURN;
        }
    }
    if (swing != 0) {
        turn = (swing & 0x80) != 0 ? (u8)-TURN : TURN;
        wr8(chaser_swing_left + chaser, (u8)(swing - turn));
    }
    wr8(chaser_heading + chaser, (u8)(turn + rd8(chaser_heading + chaser)));
    if (distance >= rd16(chaser_target_distance + chaser)) {
        speed = SLOW;
    }
    wr16(chaser_target_distance + chaser, distance);
    EffectChaserMove(speed, chaser);
    return MORE;
}
