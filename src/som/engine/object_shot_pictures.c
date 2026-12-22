/* The pictures of the three shots a spell sends out, made from one held picture. */
#include "som.h"

enum { FLIP_X = 0x40, FLIP_Y = 0x80 };

/* A bit pushed in at the top of a byte in memory. */
static void push_bit(u32 place, u8 set)
{
    u8 bits = rd8(place) >> 1;
    wr8(place, set ? bits | 0x80 : bits);
}

/* One coordinate of a piece: halved unless bit 6 of $05 is set, shifted, and turned
   with the object. A piece is 16 dots wide, so its near edge is where the far one was. */
static u8 piece_place(u8 v, u32 shift, u8 flip)
{
    if (!(rd8(scratch_f) & 0x40)) {
        v = (u8)(v >> 1 | (v & 0x80));
    }
    v = (u8)(v + rd8(shift));
    if (rd8(scratch_c) & flip) {
        v = (u8)~(v + 0x0F);
    }
    return v;
}

/* Puts a shot's kept list of tiles behind the ones that are there; its length is noted
   at `size`, its place at `place`. Hands back the end of the list. */
static u16 add_kept_tiles(u32 size, u32 place, u16 to)
{
    wr16(scratch_a, rd16(size) & 0x7F);
    u16 kept = (u16)(rd16(place) << 1);
    kept |= rd16(scratch_c);
    do {
        wr16(scratch_a + to, rd16(object_shot_lists + kept));
        to = (u16)(to + 2);
        kept = (u16)(kept + 2);
    } while (dec16(scratch_a) != 0);
    return to;
}

/* Gives a shot's pieces the tiles that follow the one in $04, two on each time and past
   every second row. Hands back the last piece's tile word; `piece` ends behind it. */
static u16 number_tiles(u32 size, u32 place, u16 *piece)
{
    u16 word;

    wr16(scratch_a, (rd16(size) & 0x7F) >> 2);
    u16 at = rd16(place);
    at |= rd16(scratch_c);
    do {
        u16 tile = (u16)(rd16(scratch_e) + 2);
        if (tile & 0x10) {
            tile = (u16)(tile + 0x10);
        }
        wr16(scratch_e, tile);
        word = rd16(held_glide_sums + at) & 0xFE00;
        word |= rd16(scratch_e);
        wr16(held_glide_sums + at, word);
        at = (u16)(at + 4);
    } while (dec16(scratch_a) != 0);
    *piece = at;
    return word;
}

/*
 * @routine C0:F9F1 MagicShotPieces
 * WHAT IT DOES: Makes the pieces of a held picture for a spell's shots, and for shots
 * with sprites of their own puts the three pictures together.
 * HOW: A piece is two bytes, down and across, the top bit of each a mirror flag; it is
 * shifted, turned with the object and written as a finished sprite at $C000. Tiles go two
 * on for each piece and past every second row. Then the kind of shot at $E110 counts:
 * 1 and from 5 on that is all, 0, 2 and 3 get their turned pictures in another routine.
 * For kind 4 only one shot's pieces are made at a time: its list of tiles is kept at
 * $C060, by its place $E11C times two, the kept lists of the other two are put behind the
 * new one so that all are sent, $E084 counts the pieces of all three, and the tiles in
 * the other two's sprites are numbered on from the last one of the new picture.
 * WAITS: no.
 * Entry: x half the record's offset, for kind 4 with the shot's place in it, y the number
 * of pieces; the record in $14, the data at the pointer $10, flips in $02, flags in $05,
 * the shift in $0A and $0B, tile and attributes in $0C and $0D. Exit: a (its high byte is
 * wanted), x and y as the last step leaves them.
 */
struct r_a16_x8_y8 MagicShotPieces(u16 piece, u16 count)
{
    enum { SEVERAL_SPRITES = 4, WHOLE_PICTURE = 1 };
    u8 down;

    do {
        u16 place = rd16(rd24(work_a));
        inc16(work_a);
        inc16(work_a);
        push_bit(scratch_b, HI(place) & 0x80);
        push_bit(scratch_b, LO(place) & 0x80);
        down = piece_place((u8)(LO(place) << 1), scratch_k + 1, FLIP_Y);
        u8 across = piece_place((u8)(HI(place) << 1), scratch_k, FLIP_X);
        wr16(object_held_sprites + piece, W(down, across));

        u8 bits = rd8(scratch_b);
        bits ^= rd8(scratch_c);
        bits &= FLIP_X | FLIP_Y;
        bits |= rd8(scratch_n);
        wr8(object_held_sprites + 3 + piece, bits);
        u8 tile = rd8(scratch_m);
        wr8(held_glide_sums + piece, tile);
        tile = (u8)(tile + 2);
        if (tile & 0x10) {
            tile = (u8)(tile + 0x10);
            if (tile < 0x10) {
                inc8(scratch_n);
            }
        }
        wr8(scratch_m, tile);
        piece = (u16)(piece + 4);
        count--;
    } while (count != 0);

    u16 who = rd16(object_now);
    u8 kind = rd8(shot_kind + who);
    if (kind != SEVERAL_SPRITES) {
        struct r_a16_x8 end = { W(down, kind), LO(who) };
        if (kind < SEVERAL_SPRITES && kind != WHOLE_PICTURE) {
            end = MagicShotTurnPictures(who);
        }
        return (struct r_a16_x8_y8){ end.a, end.x, 0 };
    }

    u8 size = (u8)(rd8(object_held_pieces + who) << 2);
    wr8(shot_speed + who, size);
    wr16(scratch_a, size & 0x7F);
    wr16(scratch_c, who >> 1);
    u16 list = rd16(object_held_tiles + who);
    u16 kept = (u16)(rd16(object_free_speed_x + who) << 1);
    kept |= rd16(scratch_c);
    do {
        wr16(object_shot_lists + kept, rd16(scratch_a + list));
        kept = (u16)(kept + 2);
        list = (u16)(list + 2);
    } while (dec16(scratch_a) != 0);
    list = add_kept_tiles(second_shot_speed + who, second_shot_sprites + who, list);
    (void)add_kept_tiles(third_shot_speed + who, third_shot_sprites + who, list);

    bool carry = false;
    u8 all = rd8(shot_speed + who);
    all = add8(all, rd8(second_shot_speed + who), &carry);
    all = add8(all, rd8(third_shot_speed + who), &carry);
    wr8(object_held_pieces + who, all >> 2);

    u16 last = (u16)((rd16(shot_speed + who) & 0x7F) - 2);
    last = (u16)(last + rd16(object_free_speed_x + who));
    last |= rd16(scratch_c);
    wr16(scratch_e, rd16(object_held_sprites + last) & 0x1FF);
    (void)number_tiles(second_shot_speed + who, second_shot_sprites + who, &last);
    u16 word = number_tiles(third_shot_speed + who, third_shot_sprites + who, &last);
    return (struct r_a16_x8_y8){ word, LO(who), LO(last) };
}
