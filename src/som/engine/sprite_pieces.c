/* Putting an object's pieces, and its shadow, into the sprite table. */
#include "som.h"

enum {
    SPRITES_END = 0x200,        /* bytes of the sprite table, 4 a sprite */
    FIRST_ENEMY = 0x600,        /* records below this one are the three heroes */
    BODY_PIECES = 0xE090,       /* where a record keeps the pieces of its body */
    HELD_PIECES = 0xE0D0        /* and those of what it holds */
};

/* A place on one axis is worth drawing from 16 dots before the edge to the far edge. */
static bool on_screen(u16 at, u16 size)
{
    return at < size || at >= 0xFFF0;
}

static u16 widen(u8 v)
{
    return (u16)(v & 0x80 ? 0xFF00 | v : v);
}

/* The current sprite's ninth x bit, in the table after the 128 sprites. */
static void ninth_bit_set(void)
{
    u8 byte = rd8(sprite_high_byte);
    u8 bits = rd8(sprite_high_table + byte);
    bits ^= rd8(sprite_high_bit);
    wr8(sprite_high_table + byte, bits);
}

/* On to the next sprite's bit, two further, or the first one of the next byte. */
static u8 ninth_bit_next(void)
{
    u8 bit = rd8(sprite_high_bit);
    if (bit & 0x40) {
        inc8(sprite_high_byte);
        bit = 1;
    } else {
        bit = (u8)(bit << 2);
    }
    wr8(sprite_high_bit, bit);
    return bit;
}

/* The origin of an object's pieces: its place on the screen, y less its height
   over the ground. The carry of the sums goes on into the last one. */
static void origin_from(u16 who, u16 raise, bool carry)
{
    wr16(scratch_e, rd16(object_screen_x + who));
    u16 up = (u16)((rd16(object_height + who) & 0x7F) + raise);
    up = add16(up, rd16(object_lift + who), &carry);
    wr16(scratch_g, add16((u16)~up, rd16(object_screen_y + who), &carry));
}

/*
 * @routine C0:E5CE SpritePutObjectBody
 * WHAT IT DOES: Puts the body of the current object into the sprite table.
 * HOW: An object with bit 6 of its look flags set is left out in every other
 * frame, so that it flickers. The number of pieces comes from the record, whose
 * pieces lie at its offset $90. The rest is done by the routine that follows.
 * WAITS: no.
 * Entry: the record's offset in $14. Exit: nothing.
 */
void SpritePutObjectBody(void)
{
    u16 who = rd16(object_now);

    if ((rd8(object_look_flags + who) & 0x40) && (rd8(frame_counter) & 1)) {
        return;
    }
    u16 count = rd16(object_body_pieces + who) & 0x0F;
    wr16(scratch_c, count);
    if (count == 0) {
        return;
    }
    SpritePutPiecesAtObject((u16)(rd16(object_now) | BODY_PIECES));
}

/*
 * @routine C0:E5F5 SpritePutPiecesAtObject
 * WHAT IT DOES: Puts a list of pieces into the sprite table at the place where
 * the current object stands, shaking them if it is being shaken.
 * HOW: The y is that of the ground less the two heights. The shake counter at
 * $0D of the record goes down by 16 and stops at 0; its bit 0 then moves the
 * picture 2 dots sideways and its bit 1 moves it 2 dots up or down, every
 * other frame.
 * WAITS: no.
 * Entry: y the address of the pieces in bank 7E, their number in $02, the
 * record's offset in $14. Exit: nothing.
 */
void SpritePutPiecesAtObject(u16 y)
{
    u16 who = rd16(object_now);

    wr16(scratch_e, rd16(object_screen_x + who));
    u16 up = rd16(object_height + who) & 0x7F;
    up += rd16(object_lift + who);
    wr16(scratch_g, (u16)(rd16(object_screen_y + who) - up));

    u8 shake = rd8(object_shake + who);
    if (shake != 0) {
        wr8(object_shake + who, (u8)(shake - 0x10));
        if (shake < 0x10) {
            wr8(object_shake + who, 0);
        } else {
            shake -= 0x10;
            if (shake & 1) {
                u8 off = (u8)((rd8(frame_counter) & 1) << 1);
                wr8(scratch_e, off ^ rd8(scratch_e));
            }
            if (shake & 2) {
                u8 off = (u8)((rd8(frame_counter) & 1) << 1);
                wr8(scratch_g, off ^ rd8(scratch_g));
            }
        }
    }
    (void)SpritePutPieces(0, y);
}

/*
 * @routine C0:E640 SpritePutPieces
 * WHAT IT DOES: Puts pieces of a picture into the sprite table, those that can
 * be seen.
 * HOW: A piece is 4 bytes: x and y from the origin, signed, then tile and
 * attributes. Off the screen by more than 16 dots it is passed over; its y may
 * already have been written, but the sprite is not used up. The ninth bit of x
 * is turned over in the table at $0A00. Stops when 128 sprites are in use.
 * WAITS: no.
 * Entry: x the address of the pieces in bank 7E, their number in $02 (counted
 * down), the origin in $04 and $06; a is only handed back. Exit: a the last
 * byte worked on, x the piece it stopped at.
 */
struct r_a8_x16 SpritePutPieces(u8 a, u16 x)
{
    u8 last = a;

    for (;;) {
        u16 slot = rd16(sprite_next);
        if (slot >= SPRITES_END) {
            break;
        }
        u16 down = widen(rd8(scratch_b + x));
        down += rd16(scratch_g);
        last = LO(down);
        if (on_screen(down, 0xE0)) {
            wr8(sprite_table + 1 + slot, LO(down));
            u16 across = widen(rd8(scratch_a + x));
            across += rd16(scratch_e);
            last = LO(across);
            if (on_screen(across, 0x100)) {
                wr8(sprite_table + slot, LO(across));
                if (HI(across) != 0) {
                    ninth_bit_set();
                }
                wr16(sprite_table + 2 + slot, rd16(scratch_c + x));
                wr16(sprite_next, (u16)(slot + 4));
                last = ninth_bit_next();
            }
        }
        if (dec8(scratch_c) == 0) {
            break;
        }
        x += 4;
    }
    return (struct r_a8_x16){ last, x };
}

/*
 * @routine C0:E6CF SpritePutHeldFlipped
 * WHAT IT DOES: Puts the second picture of an object in a special state into
 * the sprite table, then the object itself.
 * HOW: State 5 draws the pieces at $D0 of the record 96 dots above the object.
 * Any other state draws at most 5 pieces, the last ones of the list, after
 * turning a copy of them over in both directions; with bits 4 and 5 of the
 * record's $28 set it stands at another object, the one named at $10C. The
 * sums for the height of the origin take whatever carry is left over, so the
 * picture stands one dot higher than elsewhere, and two at another object.
 * WAITS: no.
 * Entry: a the state, x the record's offset. Exit: nothing.
 */
void SpritePutHeldFlipped(u8 a, u16 x)
{
    enum { MOST = 5 };

    if (a == 5) {
        u16 who = rd16(object_now);
        wr8(scratch_c, rd8(object_chain_shown + who) & 0x0F);
        origin_from(who, 0x60, false);
        u16 list = (u16)(rd16(object_now) | HELD_PIECES);
        struct r_a8_x16 put = SpritePutPieces(LO(list), list);
        SpritePutBodyUnlessDone(put.a);
        return;
    }

    u8 count = rd8(object_chain_shown + x) & 0x0F;
    u16 first = 0xD0;
    if (count > MOST) {
        wr8(scratch_c, MOST);
        first += (u16)((count - MOST) * 4);
    } else {
        wr8(scratch_c, count);
    }
    u16 list = (u16)(first | rd16(object_now) | 0xE000);
    u16 at = x;
    bool other = (rd16(object_flags + x) & 0x30) == 0x30;
    if (other) {
        at = rd16(object_spell_caster + x);
    }
    origin_from(at, 0, other);
    struct r_a8_x16 turned = ObjectHeldDoubleTurned(rd16(object_now), list);
    struct r_a8_x16 put = SpritePutPieces(turned.a, turned.x);
    SpritePutBodyUnlessDone(put.a);
}

/*
 * @routine C0:E760 SpritePutShadow
 * WHAT IT DOES: Puts the shadow of an object into the sprite table.
 * HOW: Only for an object with bit 7 of its height byte set, bit 7 of its look
 * flags clear and nothing at $0F. Two bits of $CF01 leave out shadows: bit 2
 * that of the led hero, bit 1 alone those of all heroes. The palette or
 * priority bits come from $8E of the record, or $8B if that is 0. Four sizes:
 * one sprite, two halves mirrored (two widths), or a middle and two ends.
 * WAITS: no.
 * Entry: x the record's offset. Exit: a the last byte worked on.
 */
u8 SpritePutShadow(u16 x)
{
    enum { MIRRORED = 0x4000 };

    wr16(scratch_e, 0xFFF8);
    u8 hidden = rd8(object_hidden + x);
    if (hidden != 0) {
        return hidden;
    }
    u8 without = rd8(event_flags + 1);
    if (without & 4) {
        if (x == rd16(led_hero)) {
            return without;
        }
    } else if ((without & 2) && x < FIRST_ENEMY) {
        return without;
    }
    u8 look = rd8(object_look_flags + x);
    if (look & 0x80) {
        return look;
    }
    u8 height = rd8(object_height + x);
    if (!(height & 0x80)) {
        return height;
    }

    wr8(scratch_o, 0);
    u8 bits = rd8(object_priority + x);
    if (bits != 0) {
        bits = (u8)(bits << 4);
    } else {
        bits = rd8(object_body_tile + 1 + x);
    }
    wr8(scratch_p, bits & 0x30);

    switch (rd8(object_shadow_size + x) & 3) {
    case 0:
        return SpritePutOneAtObject(0x0200, x, (u16)-8);
    case 1:
        (void)SpritePutOneAtObject(0x0202, x, (u16)-16);
        return SpritePutOneAtObject(MIRRORED | 0x0202, x, 0);
    case 2:
        (void)SpritePutOneAtObject(0x0204, x, (u16)-16);
        return SpritePutOneAtObject(MIRRORED | 0x0204, x, 0);
    default:
        (void)SpritePutOneAtObject(0x0206, x, (u16)-24);
        (void)SpritePutOneAtObject(0x0208, x, (u16)-8);
        return SpritePutOneAtObject(MIRRORED | 0x0206, x, 8);
    }
}

/*
 * @routine C0:E807 SpritePutOneAtObject
 * WHAT IT DOES: Puts one sprite into the table at an object's place on the ground.
 * HOW: A place left of or above the screen is tried again on the other side of
 * a map that joins up with itself, by adding the map's width or height. The
 * limit on the left is 32 dots, on top 16.
 * WAITS: no.
 * Entry: a tile and attributes, x the record's offset, y how far right of the
 * object; how far down in $04, more tile bits in $98 and $0E. Exit: a the last
 * byte worked on.
 */
u8 SpritePutOneAtObject(u16 a, u16 x, u16 y)
{
    u16 tile = a | rd16(object_tiles_flip);
    wr16(scratch_c, y);
    tile |= rd16(scratch_o);
    wr16(scratch_a, tile);

    u16 down = rd16(scratch_e);
    down += rd16(object_screen_y + x);
    if (!on_screen(down, 0xE0)) {
        if (!(down & 0x8000)) {
            return LO(down);
        }
        down += rd16(map_wrap_height);
        if (down >= 0xE0) {
            return LO(down);
        }
    }
    wr8(scratch_i, LO(down));

    u16 across = rd16(scratch_c);
    across += rd16(object_screen_x + x);
    if (!(across & 0x8000)) {
        if (across >= 0x100) {
            return LO(across);
        }
    } else if (across < 0xFFE0) {
        across += rd16(map_wrap_width);
        if (across >= 0x100) {
            return LO(across);
        }
    }

    u16 slot = rd16(sprite_next);
    if (slot >= SPRITES_END) {
        return LO(across);
    }
    wr8(sprite_table + slot, LO(across));
    wr8(sprite_table + 1 + slot, rd8(scratch_i));
    if (HI(across) != 0) {
        ninth_bit_set();
    }
    wr16(sprite_table + 2 + slot, rd16(scratch_a));
    wr16(sprite_next, (u16)(slot + 4));
    return ninth_bit_next();
}

/*
 * @routine C0:E88A SpritePutHeldParts
 * WHAT IT DOES: Puts up to four separate pictures that belong to the current
 * object into the sprite table, then the object itself.
 * HOW: Three parts have their own records 16 bytes apart; a routine for each
 * says whether it is to be drawn and where its pieces lie. A fourth picture is
 * asked for after them.
 * WAITS: no.
 * Entry: x the record's offset, also in $14. Exit: nothing.
 */
void SpritePutHeldParts(u16 x)
{
    for (u16 part = 0; part < 0x30; part += 0x10) {
        struct r_x16_c ready = MagicShotSprites(x, (u16)(part | rd16(object_now)));
        x = ready.x;
        if (ready.c) {
            x = SpritePutPieces(0, x).x;
        }
    }
    struct r_a8_x16_c fourth = MagicGatherSpot();
    u8 last = fourth.a;
    if (fourth.c) {
        last = SpritePutPieces(fourth.a, fourth.x).a;
    }
    SpritePutBodyUnlessDone(last);
}

/*
 * @routine C0:E8C6 SpritePutBodyUnlessDone
 * WHAT IT DOES: Goes on to the body of the current object, but not for a
 * record above the heroes when bit 7 of $5C is set.
 * HOW: Such records are drawn by other code then.
 * WAITS: no.
 * Entry: the record's offset in $14; a is not used. Exit: nothing.
 */
void SpritePutBodyUnlessDone(u8 a)
{
    (void)a;
    if (rd16(object_now) >= FIRST_ENEMY && (rd8(boss_flags) & 0x80)) {
        return;
    }
    SpritePutObjectBody();
}
