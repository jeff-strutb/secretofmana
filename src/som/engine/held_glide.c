/* What a hero holds, moved smoothly: its pieces glide from one picture to the next. */
#include "som.h"

/*
 * The pieces of a held picture stand in the object's record at $E0D0, four bytes each:
 * across, down, tile, attributes. For the glide a place at $C000 plus half the record's
 * offset holds, four bytes a piece:
 *   $C000 $C001  whole dots a frame, across and down
 *   $C002 $C003  the parts of a dot gathered so far
 *   $C030 $C031  how far it is in all; only the sign counts
 *   $C032 $C033  what is gathered each frame
 *   $C060        the number of pieces
 *   $C061        the number of frames, which is also how many parts make a dot
 *
 * While pictures are read, $01 collects the pieces' own flips, $02 has the flips of the
 * whole picture (bit 7 down, bit 6 across), and bit 6 of $05 says that places are given
 * in single dots, not in halves of them.
 */
enum { FLIP_DOWN = 0x80, FLIP_ACROSS = 0x40, SINGLE_DOTS = 0x40, PIECES = 0x0F };

/* A piece's place, across and down. */
struct place { u8 across, down; };

/* The byte of a place has the piece's flip at the top; it goes into $01. */
static void keep_flip(u8 coded)
{
    u8 flips = rd8(scratch_b);
    wr8(scratch_b, (coded & 0x80) | flips >> 1);
}

/* The place in the rest of the byte, turned round with the whole picture. */
static u8 place_of(u8 coded, u8 flip)
{
    u8 dots = (u8)(coded << 1);
    if (!(rd8(scratch_f) & SINGLE_DOTS)) {
        dots = (dots & 0x80) | dots >> 1;
    }
    if (rd8(scratch_c) & flip) {
        dots = (u8)~(dots + 0x0F);      /* a piece is 16 dots wide */
    }
    return dots;
}

/* Reads the place of the next piece of a picture. */
static struct place next_place(void)
{
    struct place at;
    u16 coded = rd16(rd24(work_a));
    inc16(work_a);
    inc16(work_a);
    keep_flip(HI(coded));
    keep_flip(LO(coded));
    at.down = place_of(LO(coded), FLIP_DOWN);
    at.across = place_of(HI(coded), FLIP_ACROSS);
    return at;
}

/* The whole dots of both directions are added before the parts. */
static void glide_piece(u16 x, u16 y)
{
    u8 step = rd8(object_held_sprites + y);
    wr8(object_held_list_made + x, (u8)(step + rd8(object_held_list_made + x)));
    step = rd8(object_held_sprites + 1 + y);
    wr8(object_held_list_made + 1 + x, (u8)(step + rd8(object_held_list_made + 1 + x)));
}

/* Gathers the parts of a dot in one direction. */
static void glide_parts(u32 place, u32 parts, u32 way, u32 each_frame)
{
    u8 sum = rd8(parts);
    sum = (u8)(sum + rd8(each_frame));
    if (sum >= rd8(scratch_i + 1)) {
        wr8(parts, (u8)(sum - rd8(scratch_i + 1)));
        if (rd8(way) & 0x80) {
            dec8(place);
        } else {
            inc8(place);
        }
    } else {
        wr8(parts, sum);
    }
}

/*
 * @routine C2:A407 ObjectHeldGlideStep
 * WHAT IT DOES: Moves each piece of the held picture one frame on towards its next place.
 * HOW: Adds the whole dots, then gathers the parts of a dot in a sum; when the sum
 * reaches the number of frames, that is taken off and the piece moves one dot more.
 * WAITS: no.
 * Entry: the object's record. Exit: half its offset, plus 4 for each piece.
 */
u16 ObjectHeldGlideStep(u16 x)
{
    u16 y = x >> 1;
    wr16(scratch_i, rd16(object_shot_lists + y));
    if (rd8(scratch_i) == 0) {
        return y;
    }
    do {
        glide_piece(x, y);
        glide_parts(object_held_list_made + x, held_glide_sums + y, held_glide_ways + y, held_glide_parts + y);
        glide_parts(object_held_list_made + 1 + x, object_held_sprites + 3 + y, object_held_sprites + 49 + y, object_held_sprites + 51 + y);
        x = (u16)(x + 4);
        y = (u16)(y + 4);
    } while (dec8(scratch_i) != 0);
    return y;
}

/*
 * @routine C2:A480 ObjectHeldStart
 * WHAT IT DOES: Begins the movement of a held picture to the next step of its animation.
 * HOW: Where $E110 of the record is below 5 a glide is worked out. Else the picture is a
 * chain of pieces: it begins to draw itself in, from four pieces less than it has.
 * WAITS: no.
 * Entry: a value whose high byte is handed on, another to hand on; the object's record in
 * $14. Exit: a value whose high byte counts, the record, the other value.
 */
struct r_a16_x16_y8 ObjectHeldStart(u16 a, u8 y)
{
    enum { GLIDING_KINDS = 5, CHAIN_RUNS = 0x40 };
    u16 object = rd16(object_now);
    if (rd8(shot_kind + object) < GLIDING_KINDS) {
        struct r_a16_y8 done = ObjectHeldPlanGlide(object, y);
        return (struct r_a16_x16_y8){ done.a, rd16(object_now), done.y };
    }
    wr8(object_frame_time + object, 0);
    wr8(object_held_motion + object, CHAIN_RUNS);
    u8 pieces = (u8)(rd8(object_held_pieces + object) - 4);
    if (pieces & 0x80) {
        pieces = 0;
    }
    wr8(object_chain_shown + object, pieces);
    return (struct r_a16_x16_y8){ W(HI(a), pieces), object, y };
}

/* Steps over the list of a picture's tiles, four to a piece. An entry with bit 7 has a
   second byte and stands for several tiles in a row. */
static void skip_tiles(u16 tiles)
{
    while (tiles != 0) {
        u16 entry = rd16(rd24(work_a));
        inc16(work_a);
        if (!(entry & 0x80)) {
            tiles = (u16)(tiles - 1);
            continue;
        }
        inc16(work_a);
        u16 run = (u16)((entry & 0x3F) + 1);
        tiles = run >= tiles ? 0 : (u16)(tiles - run);
    }
}

/*
 * @routine C2:A4A5 ObjectHeldPlanGlide
 * WHAT IT DOES: Looks up where the pieces of a held picture stand in the next step of the
 * animation, and plans how they glide there.
 * HOW: Reads the script in bank $D1 past its orders to the next step, finds the picture
 * for it and steps over its tiles to the places. These first go to $C000 on; then each
 * way is divided by the frames of the step, five for each and five more. If the picture
 * now held has more pieces than the next, the next one's places are matched to the last
 * of them, and the first ones are given the place they have. An original bug: the ways
 * are still worked out for the first pieces, as many as the smaller number, so the last
 * ones keep places where ways should be. And with no piece held the loop runs 256 times.
 * At the end of the script it ends at once, through the routine that looks at the order.
 * WAITS: no.
 * Entry: the object's record, a value to hand on. Exit: a value whose high byte counts,
 * and one that nobody needs.
 */
struct r_a16_y8 ObjectHeldPlanGlide(u16 x, u8 y)
{
    enum { SCRIPT_BANK = 0xD1, GLIDE_RUNS = 0x80, LEFT_AT_END = 0xB9 };

    wr16(scratch_c, SCRIPT_BANK);
    wr16(scratch_a, rd16(object_effect_script + x));
    u8 order = rd8(rd24(scratch_a));
    while (order & 0x80) {
        struct r_y8_drop passed = ObjectHeldScriptSkip(order, y);
        y = passed.y;
        if (passed.drop) {
            /* y has the low byte of the return address that was taken off */
            return (struct r_a16_y8){ W(HI(rd16(scratch_a)), order), LEFT_AT_END };
        }
        order = rd8(rd24(scratch_a));
    }

    /* The step: flips and frame in its first byte, the held picture in its second. */
    u16 step = rd16(rd24(scratch_a));
    wr8(scratch_i, (u8)(step << 1));
    wr16(work_a, (u16)((HI(step) << 1) + rd16(object_held_list + x)));
    u16 picture = rd16(rd24(work_a));
    wr16(work_a, picture);
    wr8(scratch_b, 0);
    u8 form = rd8(rd24(work_a));
    wr8(scratch_e, form);
    wr8(scratch_f, (u8)(form << 2));
    u8 count = rd8(scratch_e) & PIECES;
    wr8(scratch_k, count);
    if (count == 0) {
        return (struct r_a16_y8){ W(HI(picture), 0), y };
    }
    inc16(work_a);
    skip_tiles((u16)(count * 4));

    /* The places of the next picture. */
    u16 object = rd16(object_now);
    u8 held = (u8)(rd16(object_held_pieces + object) & PIECES);
    u16 pieces = rd16(scratch_k) & PIECES;
    wr16(scratch_g, pieces);
    wr16(scratch_c, rd16(scratch_i) & (FLIP_DOWN | FLIP_ACROSS));
    u16 to = object >> 1;
    if (held > rd8(scratch_k)) {
        to = (u16)(to + (held - rd8(scratch_k)) * 4);
    }
    for (; pieces != 0; pieces--) {
        struct place at = next_place();
        wr16(object_held_sprites + to, W(at.down, at.across));
        to = (u16)(to + 4);
    }

    object = rd16(object_now);
    to = object >> 1;
    held = rd8(object_held_pieces + object) & PIECES;
    if (held < rd8(scratch_k)) {
        wr8(scratch_k, held);
    }
    wr8(object_shot_lists + to, held);

    /* The frames: the carry of the shift goes into the sum, but the numbers are small. */
    u8 time = rd8(object_frame_time + object);
    wr8(scratch_a, time);
    bool carry = time & 0x40;
    u8 frames = add8((u8)(time << 2), rd8(scratch_a), &carry);
    frames = add8(frames, 5, &carry);
    wr8(scratch_i, frames);
    wr8(held_glide_frames + to, frames);
    wr8(object_held_motion + object, GLIDE_RUNS);

    /* Pieces the next picture does not have stay where they are. */
    held = rd8(object_shot_lists + to);
    if (held > rd8(scratch_k)) {
        wr8(scratch_a, (u8)(held - rd8(scratch_k)));
        u16 from = object;
        u16 stay = to;
        do {
            wr8(object_held_sprites + stay, rd8(object_held_list_made + from));
            wr8(object_held_sprites + 1 + stay, rd8(object_held_list_made + 1 + from));
            from = (u16)(from + 4);
            stay = (u16)(stay + 4);
        } while (dec8(scratch_a) != 0);
    }

    /* From places to ways. */
    u16 way;
    do {
        wr16(scratch_a, rd16(object_held_list_made + object));
        u16 whole = ObjectHeldDivideWay(rd16(object_held_sprites + to));
        wr16(object_held_sprites + to, whole);
        u16 parts = rd16(scratch_c);
        wr16(held_glide_sums + to, parts);
        wr16(held_glide_parts + to, parts);
        way = rd16(scratch_a);
        wr16(held_glide_ways + to, way);
        to = (u16)(to + 4);
        object = (u16)(object + 4);
    } while (dec8(scratch_k) != 0);
    return (struct r_a16_y8){ way, (u8)to };
}

/* A number without its sign. */
static u8 size_of(u8 number)
{
    return number & 0x80 ? (u8)-number : number;
}

static void start_division(u8 number)
{
    wr8(WRDIVL, number);
    wr8(WRDIVH, 0);
    wr8(WRDIVB, rd8(scratch_i));
}

/*
 * @routine C2:A631 ObjectHeldDivideWay
 * WHAT IT DOES: Divides the way of one piece, across and down, by the frames of the glide.
 * HOW: The dividing unit does both, the second while the first result gets its sign.
 * WAITS: no; the instructions between are long enough for the dividing unit.
 * Entry: where the piece goes, down in the high byte; where it is in $00 and $01, the
 * frames in $08. Exit: whole dots a frame with their signs; the ways in $00 and $01, what
 * is left over in $02 and $03.
 */
u16 ObjectHeldDivideWay(u16 a)
{
    u8 across = (u8)(LO(a) - rd8(scratch_a));
    wr8(scratch_a, across);
    start_division(size_of(across));
    u8 down = (u8)(HI(a) - rd8(scratch_b));
    wr8(scratch_b, down);
    wr8(scratch_e, rd8(RDDIVL));
    wr8(scratch_c, rd8(RDMPYL));

    start_division(size_of(down));
    u8 dots_across = rd8(scratch_e);
    if (rd8(scratch_a) & 0x80) {
        dots_across = (u8)-dots_across;
    }
    wr8(scratch_d, rd8(RDMPYL));
    u8 dots_down = rd8(RDDIVL);
    if (rd8(scratch_b) & 0x80) {
        dots_down = (u8)-dots_down;
    }
    return W(dots_down, dots_across);
}

/*
 * @routine C2:A699 ObjectHeldScriptEnd
 * WHAT IT DOES: Ends the planning of a glide where the script ends.
 * HOW: The original takes its caller's return address off the stack, so that the planning
 * itself returns; the address is left over as a value.
 * WAITS: no.
 * Entry: the address taken off. Exit: its low byte.
 */
u8 ObjectHeldScriptEnd(u16 s1)
{
    return (u8)s1;
}

/*
 * @routine C2:A69C ObjectHeldScriptSkip
 * WHAT IT DOES: Steps over an order in the script of an animation.
 * HOW: The number of the order tells its length: 1 byte below $B0, 2 below $F0, 3 below
 * $F8, else 4. $FF is the end: then the caller has to return at once.
 * WAITS: no.
 * Entry: the order, a value to hand on; the place in the script in $00. Exit: the value, or
 * at the end what the stack held; true at the end.
 */
struct r_y8_drop ObjectHeldScriptSkip(u8 a, u8 y)
{
    enum { SCRIPT_END = 0xFF, CALLED_FROM = 0xA4B9 };
    u16 length;

    if (a == SCRIPT_END) {
        return (struct r_y8_drop){ ObjectHeldScriptEnd(CALLED_FROM), true };
    }
    if (a < 0xB0) {
        length = 1;
    } else if (a < 0xF0) {
        length = 2;
    } else if (a < 0xF8) {
        length = 3;
    } else {
        length = 4;
    }
    wr16(scratch_a, (u16)(length + rd16(scratch_a)));
    return (struct r_y8_drop){ y, false };
}
