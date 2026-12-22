/* Held pictures made of a chain of pieces, which come out one a frame and are drawn in again. */
#include "som.h"

/*
 * The places of all the pieces wait at $C000 plus half the record's offset, four bytes
 * each: across, down, tile, attributes. At most ten of them are shown, in the record at
 * $E0D0. The record keeps
 *   $E115  how far in the waiting pieces the chain has come, in bytes
 *   $E116  how many are shown
 *   $E117  how many are still to come
 *   $E126  which of the ten shown is replaced next
 * and $E114 is $40 while this goes on.
 */
enum { SHOWN_AT_MOST = 10, PIECE_SIZE = 4, FLIPS = 0xC0 };

/* One byte of a place: from the left or the top of what holds the picture, turned round
   with the whole picture if bits of $02 say so. Without bit 6 of $05 it is in half dots. */
static u8 place_of(u8 coded, u32 origin, u8 flip)
{
    u8 dots = (u8)(coded << 1);
    if (!(rd8(scratch_f) & 0x40)) {
        dots = (dots & 0x80) | dots >> 1;
    }
    dots = (u8)(dots + rd8(origin));
    if (rd8(scratch_c) & flip) {
        dots = (u8)~(dots + 0x0F);
    }
    return dots;
}

/* The top bit of a place is the piece's own flip; two of them gather in $01. */
static void keep_flip(u8 coded)
{
    u8 flips = rd8(scratch_b);
    wr8(scratch_b, (coded & 0x80) | flips >> 1);
}

/* A place on the other side of what holds the picture, 112 dots away at most. */
static void turn_place(u32 place)
{
    enum { FARTHEST = 0x70 };
    u8 at = rd8(place);
    if (!(at & 0x80) && at > FARTHEST) {
        at = FARTHEST;
    }
    wr8(place, (u8)~(at + 0x0F));
}

/*
 * @routine C2:AB54 ObjectHeldDoubleTurned
 * WHAT IT DOES: Makes a list of the held pieces twice, first turned over both ways, then as
 * they are.
 * HOW: Copies the pieces two times to $C000 on. In the first copy each place, 112 dots at
 * most, is turned to the other side and the flips of the tile are changed.
 * WAITS: no.
 * Entry: the object's record, the address of its pieces; their number in $02. Exit: twice
 * the number in $02; the address of the list and its low byte.
 */
struct r_a8_x16 ObjectHeldDoubleTurned(u16 x, u16 y)
{
    u16 list = x >> 1;
    u16 piece = ObjectHeldCopyPieces(list, y);
    (void)ObjectHeldCopyPieces(piece, y);

    piece = list;
    u8 left = rd8(scratch_c);
    wr8(scratch_c, (u8)(rd8(scratch_c) << 1));
    do {
        turn_place(object_held_sprites + piece);
        turn_place(object_held_sprites + 1 + piece);
        wr8(object_held_sprites + 3 + piece, rd8(object_held_sprites + 3 + piece) ^ FLIPS);
        piece = (u16)(piece + PIECE_SIZE);
    } while (--left != 0);

    list |= 0xC000;
    return (struct r_a8_x16){ LO(list), list };
}

/*
 * @routine C2:ABA9 ObjectHeldCopyPieces
 * WHAT IT DOES: Copies pieces of a picture to the list at $C000.
 * HOW: Four bytes for each.
 * WAITS: no.
 * Entry: the place in the list, the address of the pieces; their number in $02, not 0.
 * Exit: the place after them.
 */
u16 ObjectHeldCopyPieces(u16 x, u16 y)
{
    u16 left = rd16(scratch_c) & 0xFF;
    do {
        wr16(object_held_sprites + x, rd16(scratch_a + y));
        wr16(held_glide_sums + x, rd16(scratch_c + y));
        x = (u16)(x + PIECE_SIZE);
        y = (u16)(y + PIECE_SIZE);
        left--;
    } while (left != 0);
    return x;
}

/*
 * @routine C2:ABCA ObjectHeldChainStart
 * WHAT IT DOES: Reads the places of a whole chain of pieces and shows the first.
 * HOW: The picture begins with the number of pieces, then two bytes for each, down and
 * across. Each gets its flips and a tile; ten tiles, two wide and two high, follow each
 * other, and the eleventh piece has the first tile again. Every other row of tiles is left
 * out, as it holds the lower halves.
 * WAITS: no.
 * Entry: the object's record, also in $14; the picture in $10, flips in $02, $01 empty,
 * bit 6 of $05 for places in single dots, where it is held in $0A and $0B, tile and
 * attributes in $0C and $0D. Exit: as the first step of the chain leaves it.
 */
struct r_a16_x8_y8 ObjectHeldChainStart(u16 x)
{
    enum { TILES = 10, PIECES = 0x3F, NEXT_ROW = 0x10, TILES_LENGTH = 0x24, CHAIN_RUNS = 0x40 };

    wr8(scratch_e, TILES);
    u16 left = rd16(rd24(work_a));
    inc16(work_a);
    left &= PIECES;
    wr16(object_held_motion + x, left);
    u16 to = x >> 1;
    u8 high;
    do {
        u16 coded = rd16(rd24(work_a));
        inc16(work_a);
        inc16(work_a);
        keep_flip(HI(coded));
        keep_flip(LO(coded));
        u8 down = place_of(LO(coded), scratch_k + 1, 0x80);
        u8 across = place_of(HI(coded), scratch_k, 0x40);
        wr16(object_held_sprites + to, W(down, across));
        high = down;

        u8 look = rd8(scratch_b);
        look = (look ^ rd8(scratch_c)) & FLIPS;
        look |= rd8(scratch_n);
        wr8(object_held_sprites + 3 + to, look);
        u8 tile = rd8(scratch_m);
        wr8(held_glide_sums + to, tile);
        tile = (u8)(tile + 2);
        if (tile & NEXT_ROW) {
            tile = (u8)(tile + 0x10);
            if (tile < 0x10) {
                inc8(scratch_n);
            }
        }
        wr8(scratch_m, tile);
        if (dec8(scratch_e) == 0) {
            wr8(scratch_e, TILES);
            bool carry = true;
            u16 first = sub16(rd16(scratch_m), TILES_LENGTH, &carry);
            if (first & NEXT_ROW) {
                first = sub16(first, 0x10, &carry);
            }
            wr16(scratch_m, first);
            high = HI(first);
        }
        to = (u16)(to + PIECE_SIZE);
        left--;
    } while (left != 0);

    u16 object = rd16(object_now);
    wr8(object_weapon_size + object, 0);
    wr8(object_weapon_size + 1 + object, 0);
    wr8(object_chain_left + object, rd8(object_held_motion + object));
    wr8(object_chain_next + object, 0);
    wr8(object_chain_shown + object, 0);
    wr8(second_shot_target + object, 0);
    wr8(object_held_motion + object, CHAIN_RUNS);
    struct r_a16_y16 step = ObjectHeldChainStep(W(high, CHAIN_RUNS), object, left);
    return (struct r_a16_x8_y8){ step.a, (u8)object, (u8)step.y };
}

/*
 * @routine C2:ACA8 ObjectHeldChainStepFar
 * WHAT IT DOES: Moves a chain of pieces on by a frame, for callers in another bank.
 * HOW: A call and a far return.
 * WAITS: no.
 * Entry: the object's record, a value to hand on. Exit: as ObjectHeldChainStep.
 */
u16 ObjectHeldChainStepFar(u16 x, u16 y)
{
    return ObjectHeldChainStep(0, x, y).y;
}

/*
 * @routine C2:ACAC ObjectHeldChainStep
 * WHAT IT DOES: Lets one more piece of the chain come out, or draws it in by one.
 * HOW: While pieces are to come, the next one replaces the oldest of the ten shown. After
 * that one is shown less each frame: the last ones that came out are written anew, from
 * the first place on. At none the movement and the picture are over.
 * WAITS: no.
 * Entry: a value whose high byte is handed on, the object's record, a value to hand on.
 * Exit: a value whose high byte counts; the place in the waiting pieces, or the value.
 */
struct r_a16_y16 ObjectHeldChainStep(u16 a, u16 x, u16 y)
{
    if (rd8(object_chain_left + x) != 0) {
        wr16(scratch_a, x >> 1);
        u16 from = rd16(object_chain_next + x) & 0xFF;
        from |= rd16(scratch_a);
        wr16(scratch_a, x);
        u16 to = (u16)(((rd16(second_shot_target + x) & 0xFF) << 2) + PTR(object_held_list_made - object_state));
        to |= rd16(scratch_a);
        wr16(object_state + to, rd16(object_held_sprites + from));
        u16 look = rd16(held_glide_sums + from);
        wr16(object_x + to, look);

        wr8(object_chain_next + x, (u8)(rd8(object_chain_next + x) + PIECE_SIZE));
        u8 slot = (u8)(rd8(second_shot_target + x) + 1);
        if (slot >= SHOWN_AT_MOST) {
            slot = 0;
        }
        wr8(second_shot_target + x, slot);
        u8 shown = (u8)(rd8(object_chain_shown + x) + 1);
        if (shown > SHOWN_AT_MOST) {
            shown = SHOWN_AT_MOST;
        }
        wr8(object_chain_shown + x, shown);
        dec8(object_chain_left + x);
        return (struct r_a16_y16){ W(HI(look), shown), from };
    }

    u8 shown = (u8)(rd8(object_chain_shown + x) - 1);
    wr8(object_chain_shown + x, shown);
    if (shown == 0) {
        wr8(object_held_motion + x, 0);
        wr8(object_held_pieces + x, 0);
        return (struct r_a16_y16){ W(HI(a), 0), y };
    }

    wr16(scratch_a, x);
    wr8(scratch_a, (u8)(shown << 2));
    u8 last = rd8(object_chain_next + x);
    wr8(scratch_a, (u8)(last - rd8(scratch_a)));
    wr8(scratch_b, rd8(scratch_b) >> 1);
    u16 from = rd16(scratch_a);
    u16 to = x;
    for (; shown != 0; shown--) {
        wr16(object_held_list_made + to, rd16(object_held_sprites + from));
        wr16(object_held_list_made + 2 + to, rd16(held_glide_sums + from));
        to = (u16)(to + PIECE_SIZE);
        from = (u16)(from + PIECE_SIZE);
    }
    return (struct r_a16_y16){ 0, from };
}
