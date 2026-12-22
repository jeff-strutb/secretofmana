/* Animation: the next frame of an object, its tiles, its pieces and its hit boxes. */
#include "som.h"

enum {
    HERO_2 = 0x200, HERO_3 = 0x400, FIRST_ENEMY = 0x600,
    FLIP_X = 0x40, FLIP_Y = 0x80
};

/* A bit pushed in at the top of a byte in memory. */
static void push_bit(u32 place, u8 set)
{
    u8 bits = rd8(place) >> 1;
    wr8(place, set ? bits | 0x80 : bits);
}

static u8 negated(u8 v)
{
    return (u8)-v;
}

/* A signed digit, 4 bits. */
static u8 widen_digit(u8 digit)
{
    return digit >= 8 ? digit | 0xF0 : digit;
}

/* A piece is 16 dots wide: turned over, its near edge is where the far one was. */
static u8 turned(u8 v)
{
    return (u8)~(v + 0x0F);
}

static u8 halved(u8 v)
{
    return (u8)(v >> 1 | (v & 0x80));
}

/* A list of tiles to be sent to video memory: `tile`, and as many more as $02
   says, `step` further each time. */
static void list_tiles(u16 *to, u16 *left, u16 tile, u16 step)
{
    for (;;) {
        wr16(scratch_a + *to, tile);
        *to += 2;
        if (--*left == 0) {
            return;
        }
        if (dec16(scratch_c) & 0x8000) {
            return;
        }
        tile += step;
    }
}

/* On to the next 16 by 16 tile: two further, and past every second row. Hands
   back the carry of the sum. */
static bool next_tile(u8 *tile)
{
    bool carry = false;
    *tile = add8(*tile, 2, &carry);
    if (*tile & 0x10) {
        *tile = add8(*tile, 0x10, &carry);
        if (carry) {
            inc8(scratch_n);
        }
    }
    wr8(scratch_m, *tile);
    return carry;
}

/* How a box reading ended: the last byte's place, that byte as it was stored,
   and the flags. */
struct box_end { u16 at; u8 last; bool c; bool v; };

/* The y of a box: less the object's two heights, $80 when that is out of range. */
static u8 box_height(u8 v, u16 who, bool *over)
{
    bool carry = true;
    v = sub8(v, rd8(scratch_d), &carry);
    u8 lift = rd8(object_lift + who);
    u8 r = sub8(v, lift, &carry);
    *over = ((v ^ lift) & (v ^ r) & 0x80) != 0;
    return *over ? 0x80 : r;
}

/* A hit box from the frame's data: with bit 4 of $04 set y, x and a byte with
   both sizes, else one byte with x and y in units of 4 and the sizes. */
static struct box_end read_box(u16 at, u16 who, u32 across, u32 down, u32 width, u32 height)
{
    struct box_end end;

    if (rd8(scratch_e) & 0x10) {
        u8 v = rd8(rd24(work_a) + at++);
        if (rd8(scratch_c) & FLIP_Y) {
            v = negated(v);
        }
        wr8(down, box_height(v, who, &end.v));
        v = rd8(rd24(work_a) + at++);
        end.v = (rd8(scratch_c) & FLIP_X) != 0;
        if (end.v) {
            v = negated(v);
        }
        wr8(across, v);
    } else {
        u8 both = rd8(rd24(work_a) + at++);
        u8 v = (u8)(widen_digit(both & 0x0F) << 2);
        if (rd8(scratch_c) & FLIP_X) {
            v = negated(v);
        }
        wr8(across, v);
        v = (u8)(widen_digit(both >> 4) << 2);
        if (rd8(scratch_c) & FLIP_Y) {
            v = negated(v);
        }
        wr8(down, box_height(v, who, &end.v));
    }
    u8 sizes = rd8(rd24(work_a) + at);
    wr8(width, (u8)((sizes & 0x0F) << 2));
    end.last = sizes >> 2 & 0x3C;
    wr8(height, end.last);
    end.c = (sizes & 2) != 0;
    end.at = at;
    return end;
}

/*
 * @routine C0:EB02 ObjectMakeFrameFar
 * WHAT IT DOES: Door for another bank to the making of a body frame.
 * HOW: A near call and a far return.
 * WAITS: no.
 * Entry: a the frame's address, its bank in $12, the record's offset in $14.
 * Exit: nothing.
 */
void ObjectMakeFrameFar(u16 a)
{
    (void)ObjectMakeBodyFrame(a);
}

/*
 * @routine C0:F1AE ObjectMakeHeldSecondThird
 * WHAT IT DOES: Makes the held picture of the second and third hero.
 * HOW: Two calls with work RAM as the data bank.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void ObjectMakeHeldSecondThird(void)
{
    struct r_a16_x8_y8 done = ObjectMakeHeldFrame(0, HERO_2, 0);
    (void)ObjectMakeHeldFrame(done.a, HERO_3, done.y);
}

/*
 * @routine C0:F1C7 ObjectMakeHeldFirst
 * WHAT IT DOES: Makes the held picture of the first hero.
 * HOW: One call.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void ObjectMakeHeldFirst(void)
{
    (void)ObjectMakeHeldFrame(0, 0, 0);
}

/* Nothing to make: the wish for it is taken back. */
static struct r_a16_x8_y8 no_held(u8 high, u16 x, u8 y)
{
    wr8(object_new_frame + x, 0);
    return (struct r_a16_x8_y8){ W(high, 0), LO(x), y };
}

/* A held picture's tile by its number; $7F is the empty one. */
static u16 held_tile(u8 number)
{
    if (number == 0x7F) {
        return 0xCB00;
    }
    return (u16)(number * 32 + rd16(scratch_k));
}

/* One coordinate of a held piece. */
static u8 held_place(u8 v, u32 shift, u8 flip)
{
    if (!(rd8(scratch_f) & 0x40)) {
        v = halved(v);
    }
    v += rd8(shift);
    if (rd8(scratch_c) & flip) {
        v = turned(v);
    }
    return v;
}

/*
 * @routine C0:F1CF ObjectMakeHeldFrame
 * WHAT IT DOES: Makes the frame of an object's second picture, what it holds
 * or what goes with a special state: the tiles to send, the pieces and a box.
 * HOW: Nothing is done unless the frame of the body is new ($0C) and the object
 * is one that holds something. The data lie in bank D4, or for the special
 * states of $60 in D3 or D0. First a byte: the number of pieces, 1 to 10 (0 no
 * picture, more none at all), bit 4 the long form of the box, bit 5 full
 * instead of halved coordinates, bit 6 a box. Then tile numbers, single ones or
 * runs of one tile again and again or of tiles in a row, until each piece has
 * its four. Then two bytes a piece, the top bit of each a mirror flag, shifted
 * by the two digits of $25 and turned with the object. State $E0 goes on in a
 * routine of its own, state $C0 with bit 7 of $05 in another. Last the box, not
 * in a special state; without one its sizes are 0.
 * WAITS: no.
 * Entry: x the record's offset; a (high byte) and y only handed on. Exit: a
 * (its high byte is wanted), x and y as the last step leaves them.
 */
struct r_a16_x8_y8 ObjectMakeHeldFrame(u16 a, u16 x, u8 y)
{
    enum { ORDINARY = 0xD4, DIFFERENT = 0xD0, MOST_PIECES = 10 };
    u8 high = HI(a);
    bool special = false;

    wr16(object_now, x);
    if (rd8(object_set_animation + x) == 0) {
        u8 state = rd8(object_effect + x);
        if (state == 0) {
            if (!(rd8(actor_condition_now + 1 + x) & 0xC5) && !(rd8(map_has_fights) & 0x80)) {
                return no_held(high, x, y);
            }
        } else {
            if (!(rd8(map_has_fights) & 0x80) && x >= FIRST_ENEMY) {
                return no_held(high, x, y);
            }
            if (state != 0x20) {
                struct r_a16_x16_y8 went = EffectScriptStep(W(high, state), x, y);
                high = HI(went.a);
                x = went.x;
                y = went.y;
                wr8(work_c, ORDINARY);
                state = rd8(object_effect + x) & 0xE0;
                if (state & 0x80) {
                    dec8(work_c);
                    if (state < 0xC0) {
                        wr8(work_c, DIFFERENT);
                    }
                }
                special = true;
            }
        }
    }
    if (rd8(object_new_frame + x) == 0) {
        return no_held(high, x, y);
    }
    if (!special) {
        wr8(work_c, ORDINARY);
    }

    wr8(object_new_frame + x, 0);
    u16 frame = rd16(object_held_list + x);
    frame += rd16(object_frame_offset + x);
    wr16(work_a, frame);
    wr16(work_a, rd16(rd24(work_a)));
    u16 tiles = (u16)((x << 3) + 0x2000);
    wr16(scratch_k, tiles);
    high = HI(tiles);
    u16 to = rd16(object_held_tiles + x);
    wr8(scratch_b, 0);
    u8 form = rd8(rd24(work_a));
    if (inc8(work_a) == 0) {
        inc8(work_b);
    }
    wr8(object_held_form + x, form);
    wr8(scratch_e, form);
    wr8(scratch_f, (u8)(form << 2));
    u8 count = rd8(scratch_e) & 0x0F;
    wr8(object_held_pieces + x, count);

    if (count > MOST_PIECES) {
        wr8(object_held_pieces + x, 0);
        return (struct r_a16_x8_y8){ W(high, 0), LO(x), LO(to) };
    }
    if (count == 0) {
        wr8(scratch_d, rd8(object_height + x) & 0x7F);
        wr8(scratch_c, rd8(object_flags + x) & (FLIP_X | FLIP_Y));
    } else {
        wr8(scratch_a, (u8)(count << 2));
        u16 left = rd16(scratch_a);
        while (left != 0) {
            u16 code = rd16(rd24(work_a));
            inc16(work_a);
            if (!(code & 0x80)) {
                wr16(scratch_a + to, held_tile(LO(code)));
                to += 2;
                left--;
                continue;
            }
            inc16(work_a);
            wr16(scratch_c, code & 0x3F);
            u8 number = HI(code) & 0x7F;
            if (code & 0x40) {
                list_tiles(&to, &left, (u16)(number * 32 + rd16(scratch_k)), 0x20);
            } else {
                list_tiles(&to, &left, held_tile(number), 0);
            }
        }

        x = rd16(object_now);
        u16 pieces = rd16(object_held_pieces + x) & 0x0F;
        wr16(scratch_g, pieces);
        wr16(scratch_c, rd16(object_flags + x) & (FLIP_X | FLIP_Y));
        wr16(scratch_m, rd16(object_held_tile + x));
        u8 look = rd8(object_body_list_made + 3 + x) & 0x30;
        look |= rd8(scratch_n);
        wr8(scratch_n, look);
        wr8(scratch_d, rd8(object_height + x) & 0x7F);
        u8 shift = rd8(object_held_shift + x);
        wr8(scratch_k, widen_digit(shift & 0x0F));
        wr8(scratch_k + 1, widen_digit(shift >> 4));

        u8 state = rd8(object_effect + x);
        if (state != 0) {
            set8(scratch_n, 0x30);
            if (state == 0xE0) {
                u16 part = x >> 1;
                if (rd8(shot_kind + x) == 4) {
                    part |= rd16(object_free_speed_x + x);
                }
                return MagicShotPieces(part, pieces);
            }
            if (state == 0xC0 && (rd8(scratch_f) & 0x80) && rd8(shot_kind + x) == 5) {
                return ObjectHeldChainStart(x);
            }
        }

        do {
            u16 place = rd16(rd24(work_a));
            inc16(work_a);
            inc16(work_a);
            push_bit(scratch_b, HI(place) & 0x80);
            push_bit(scratch_b, LO(place) & 0x80);
            u8 down = held_place((u8)(LO(place) << 1), scratch_k + 1, FLIP_Y);
            u8 across = held_place((u8)(HI(place) << 1), scratch_k, FLIP_X);
            wr16(object_held_list_made + x, W(down, across));
            high = down;
            u8 bits = rd8(scratch_b);
            bits ^= rd8(scratch_c);
            bits &= FLIP_X | FLIP_Y;
            bits |= rd8(scratch_n);
            wr8(object_held_list_made + 3 + x, bits);
            u8 tile = rd8(scratch_m);
            wr8(object_held_list_made + 2 + x, tile);
            (void)next_tile(&tile);
            x += 4;
        } while (--pieces != 0);
        to = 0;
    }

    x = rd16(object_now);
    y = LO(to);
    u8 state = rd8(object_effect + x);
    if (state == 0 && (rd8(scratch_e) & 0x40)) {
        struct box_end end = read_box(0, x, object_held_box + x, object_held_box + 1 + x, object_weapon_size + x, object_weapon_size + 1 + x);
        return (struct r_a16_x8_y8){ W(high, end.last), LO(x), LO(end.at) };
    }
    if (state == 0xC0) {
        wr8(object_held_motion + x, 0);
        if (rd8(scratch_f) & 0x80) {
            struct r_a16_x16_y8 went = ObjectHeldStart(W(high, state), y);
            high = HI(went.a);
            x = went.x;
            y = went.y;
        }
    }
    wr8(object_weapon_size + x, 0);
    wr8(object_weapon_size + 1 + x, 0);
    return (struct r_a16_x8_y8){ W(high, 0), LO(x), y };
}

/*
 * @routine C0:F4AB ObjectAnimateParty
 * WHAT IT DOES: Animates the bodies of the three heroes, then what the first
 * one holds.
 * HOW: Four calls with work RAM as the data bank; the other two heroes' turn
 * for what they hold comes in another frame.
 * WAITS: no.
 * Entry: y is only handed on. Exit: nothing.
 */
void ObjectAnimateParty(u16 y)
{
    walk_test_place = 0x025B;
    struct r_a16_x8_y16 done = ObjectAnimate(0, 0, y);
    done = ObjectAnimate(done.a, HERO_2, done.y);
    (void)ObjectAnimate(done.a, HERO_3, done.y);
    ObjectMakeHeldFirst();
}

/* The body's next frame, for a caller that wants x as a byte. */
static struct r_a16_x8_y16 animate(u16 x, u16 y, bool v)
{
    struct r_a16_x16_y16_c_v done = ObjectAnimateBody(x, y, v);
    return (struct r_a16_x8_y16){ done.a, LO(done.x), done.y };
}

/*
 * @routine C0:F4CB ObjectAnimate
 * WHAT IT DOES: Gives one object its turn to move and act, then animates it.
 * HOW: Bit 6 of $F1 stops all objects. An unused record above the heroes may be
 * filled with a new object instead. A counter at $43 of the record leads to the
 * same routine first, and the turn ends if the counter has changed by it. The
 * counter at $41 makes the animation start anew in each frame while it runs.
 * After the object's own actions, one that is not busy, stunned or in a special
 * state may also choose a new action.
 * WAITS: no.
 * Entry: x the record's offset; a (high byte) and y only handed on. Exit: a, x
 * and y as the last step leaves them.
 */
struct r_a16_x8_y16 ObjectAnimate(u16 a, u16 x, u16 y)
{
    u8 high = HI(a);
    bool v = false;

    wr16(object_now, x);
    if (rd8(hold_marks) & 0x40) {
        return (struct r_a16_x8_y16){ a, LO(x), y };
    }
    u8 state = rd8(object_state + x);
    if (state == 0) {
        if (x < FIRST_ENEMY) {
            return (struct r_a16_x8_y16){ W(high, 0), LO(x), y };
        }
        struct r_a16_x8_y16_v filled = ObjectPlacesLookAhead(W(high, 0), x, y, v);
        return (struct r_a16_x8_y16){ filled.a, filled.x, filled.y };
    }
    if (!(state & 0x80)) {
        u8 count = rd8(object_asleep + x);
        if (count != 0 && !(count & 0x80)) {
            struct r_a16_x8_y16_v went = ObjectPlacesLookAhead(W(high, count), x, y, v);
            high = HI(went.a);
            y = went.y;
            v = went.v;
            if (count != rd8(object_asleep + x)) {
                return (struct r_a16_x8_y16){ W(high, count), LO(x), y };
            }
        }
    }

    u8 low = rd8(object_forced_time + x);
    if (low != 0) {
        wr8(object_forced_time + x, (u8)(low - 1));
        low = 0xFF;
        wr8(object_animated + x, low);
    }
    struct r_a16_x16_y16_v acted = ObjectTurnRules(W(high, low), x, y, v);
    x = acted.x;
    y = acted.y;
    v = acted.v;
    u8 special = rd8(object_effect + x);
    if (special & 0x80) {
        return (struct r_a16_x8_y16){ W(HI(acted.a), special), LO(x), y };
    }
    u8 busy = rd8(object_player + x);
    busy |= rd8(object_deed + x);
    busy |= rd8(object_effect + x);
    if (busy != 0) {
        return animate(x, y, v);
    }
    busy = rd8(object_stun + x);
    busy |= rd8(object_order_done + x);
    busy |= rd8(object_walk_length + x);
    if (busy != 0) {
        return animate(x, y, v);
    }
    struct r_x16_y16_v chosen = ObjectChooseDeed(x, y, v);
    return animate(chosen.x, chosen.y, chosen.v);
}

/*
 * @routine C0:F52D ObjectAnimateBody
 * WHAT IT DOES: Takes an object's animation one frame further, or starts the
 * one it has been given.
 * HOW: Facing and animation ($10, $11) are compared with those of the last time
 * ($30). New ones are looked up in bank D1: 6 directions of 2 bytes for each
 * animation, in the object's list at $75, or at $65 for an action ($1C) whose
 * number has no bit 7. Otherwise the frame stays until the counter at $12 has
 * run out. Bytes with bit 7 in the animation are commands, carried out by
 * another routine, which may end this one too. A frame is two bytes: flags with
 * the time (4 to 7: no time, but a shadow size), turned over for an object that
 * faces the other way, and the frame's number; $40 of the record takes that
 * number's place while $41 counts. Two tables give the pieces of the frame and
 * how they are turned, and for the second to sixth record the shift of what is
 * held.
 * WAITS: no.
 * Entry: x the record's offset, y and v only handed on. Exit: as the making of
 * the frame leaves them, or the command that ended this routine; without a new
 * frame a holds the time left and the animation in its high byte.
 */
struct r_a16_x16_y16_c_v ObjectAnimateBody(u16 x, u16 y, bool v)
{
    enum { SCRIPTS = 0xD1, OTHER_WAY = 0x20 };

    wr16(scratch_c, SCRIPTS);
    u16 wanted = rd16(object_facing + x);
    bool same = wanted == rd16(object_animated + x);
    wr16(object_animated + x, wanted);

    u16 at;
    if (same) {
        u8 time = rd8(object_frame_time + x);
        if (time != 0) {
            time--;
            wr8(object_frame_time + x, time);
            return (struct r_a16_x16_y16_c_v){ W(HI(wanted), time), x, y, true, v };
        }
        at = rd16(object_script_next + x);
        wr16(scratch_a, at);
    } else {
        wr8(object_steps_away + x, 0);
        wr8(object_pace + x, 0);
        wr8(object_strike_marks + x, 0);
        wr8(scratch_d, LO(wanted) & 0x0F);
        wr8(scratch_e, 0);
        u8 number = HI(wanted);
        u32 list = object_animation_list;
        if (rd8(object_deed + x) != 0) {
            wr8(object_slant + x, 0);
            if (!(number & 0x80)) {
                list = object_action_list;
            }
            number &= 0x7F;
        }
        wr16(scratch_a, number);
        u16 entry = (u16)(number * 3 + rd16(scratch_d));
        entry = (u16)(entry << 1);
        u16 base = rd16(list + x);
        u16 sum = (u16)(entry + base);
        v = (~(entry ^ base) & (entry ^ sum) & 0x8000) != 0;
        wr16(scratch_a, sum);
        at = rd16(rd24(scratch_a));
        wr16(object_script_start + x, at);
        wr16(scratch_a, at);
    }

    u8 high = HI(at);
    for (;;) {
        u8 command = rd8(rd24(scratch_a));
        if (!(command & 0x80)) {
            break;
        }
        struct r_a16_x16_y16_c_v_drop done = ObjectScriptCommand(W(high, command), x, y, v);
        if (done.drop) {
            return (struct r_a16_x16_y16_c_v){ done.a, done.x, done.y, done.c, done.v };
        }
        high = HI(done.a);
        x = done.x;
        y = done.y;
        v = done.v;
        if (!done.c) {
            break;
        }
    }

    wr16(object_script_next + x, (u16)(rd16(scratch_a) + 2));
    inc8(object_new_frame + x);
    u8 facing = rd8(object_facing + x);
    u16 step = rd16(rd24(scratch_a));
    u8 flags = LO(step);
    if (facing & 0x80) {
        flags ^= OTHER_WAY;
    }
    wr8(object_flags + x, (u8)(flags << 1));
    u8 time = flags & 7;
    if (time >= 4) {
        wr8(object_shadow_size + x, time & 3);
        time = 0;
    }
    wr8(object_frame_time + x, time);

    wr8(scratch_f, SCRIPTS);
    u16 frame = HI(step);
    if (rd8(object_forced_time + x) != 0) {
        frame = rd8(object_forced_frame + x);
    }
    wr16(object_frame_offset + x, (u16)(frame * 2));
    wr16(scratch_a, (u16)(frame * 2 + rd16(object_frame_list + x)));
    wr16(scratch_d, (u16)(frame + rd16(object_shift_list + x)));
    u16 picture = rd16(rd24(scratch_a));
    wr16(scratch_a, (u16)(HI(picture) * 2));
    u8 flips = LO(picture) & (FLIP_X | FLIP_Y);
    if (rd8(object_forced_time + x) == 0) {
        flips ^= rd8(object_flags + x);
    }
    wr8(object_flips + x, flips);
    u8 shift = 0;
    if (x != 0 && x < FIRST_ENEMY) {
        shift = rd8(rd24(scratch_d));
    }
    wr8(object_held_shift + x, shift);

    u8 bank = rd8(object_body_bank + x);
    wr8(scratch_c, bank);
    wr8(work_c, bank);
    u16 entry = rd16(object_body_list + x);
    entry += rd16(scratch_a);
    wr16(scratch_a, entry);
    return ObjectMakeBodyFrame(rd16(rd24(scratch_a)));
}

/*
 * @routine C0:F645 ObjectMakeBodyFrame
 * WHAT IT DOES: Makes one frame of the current object's body: the tiles to
 * send, the pieces, and the boxes where it can be hit and where it hits.
 * HOW: The data are as for what is held, with other codes: first the number of
 * pieces (0 counts as 1), bit 4 the long form of the boxes, bits 5 and 6 a box
 * each. Tiles are words: a single one, or with bit 15 a run of up to 16, of the
 * same tile or with bit 14 of tiles in a row. Coordinates are always halved.
 * $8E of the record changes the priority bits, and with 1 to 3 pieces marked in
 * the data go 16 up in the attribute byte. The boxes are only read when bit 7
 * of $ED is set; a missing one has its sizes cleared.
 * WAITS: no.
 * Entry: a the frame's address, its bank in $12, the record's offset in $14.
 * Exit: what the last step leaves in the registers.
 */
struct r_a16_x16_y16_c_v ObjectMakeBodyFrame(u16 a)
{
    u16 who = rd16(object_now);

    wr16(work_a, a);
    wr16(scratch_k, rd16(object_body_source + who));
    u16 to = rd16(object_body_tiles + who);
    wr8(scratch_b, 0);
    u8 form = rd8(rd24(work_a));
    wr8(scratch_e, form);
    u8 count = form & 0x0F;
    if (count == 0) {
        count = 1;
    }
    wr8(object_body_pieces + who, count);
    wr8(scratch_a, (u8)(count << 2));
    inc16(work_a);
    u16 left = rd16(scratch_a);
    while (left != 0) {
        u16 code = rd16(rd24(work_a));
        inc16(work_a);
        inc16(work_a);
        if (!(code & 0x8000)) {
            wr16(scratch_a + to, (u16)(((code & 0x3FF0) << 1) + rd16(scratch_k)));
            to += 2;
            left--;
            continue;
        }
        wr16(scratch_c, code & 0x0F);
        u16 tile = (u16)((code << 1 & 0x7FE0) + rd16(scratch_k));
        list_tiles(&to, &left, tile, code & 0x4000 ? 0x20 : 0);
    }

    who = rd16(object_now);
    u16 pieces = rd16(object_body_pieces + who) & 0x0F;
    wr16(scratch_g, pieces);
    wr16(scratch_m, rd16(object_body_tile + who));
    wr8(scratch_b, 0);
    u8 change = rd8(object_priority + who);
    if (change >= 4) {
        change = (u8)((change & 3) << 4 ^ 0x20);
        wr8(scratch_n, change ^ rd8(scratch_n));
    } else if (change != 0) {
        push_bit(scratch_b, 0x80);
        if (change != 2) {
            wr8(scratch_n, 0x30 ^ rd8(scratch_n));
        }
    }
    wr8(scratch_c, rd8(object_flips + who) & (FLIP_X | FLIP_Y));
    wr8(scratch_d, rd8(object_height + who) & 0x7F);

    u16 piece = who;
    u8 high, tile;
    bool c;
    do {
        u16 place = rd16(rd24(work_a));
        inc16(work_a);
        inc16(work_a);
        push_bit(scratch_a, HI(place) & 0x80);
        push_bit(scratch_a, LO(place) & 0x80);
        u8 down = halved((u8)(LO(place) << 1));
        if (rd8(scratch_c) & FLIP_Y) {
            down = turned(down);
        }
        u8 across = halved((u8)(HI(place) << 1));
        if (rd8(scratch_c) & FLIP_X) {
            across = turned(across);
        }
        wr16(object_body_list_made + piece, W(down, across));
        high = down;

        u8 marks = rd8(scratch_a);
        bool raised = (marks & 0x80) && (rd8(scratch_b) & 0x80);
        u8 bits = marks & FLIP_X;
        bits ^= rd8(scratch_c);
        bits |= rd8(scratch_n);
        if (raised) {
            bits += 0x10;
        }
        wr8(object_body_list_made + 3 + piece, bits);
        tile = rd8(scratch_m);
        wr8(object_body_list_made + 2 + piece, tile);
        c = next_tile(&tile);
        piece += 4;
    } while (--pieces != 0);

    u8 mode = rd8(map_has_fights);
    if (!(mode & 0x80)) {
        return (struct r_a16_x16_y16_c_v){ W(high, tile), piece, 0, c, (mode & 0x40) != 0 };
    }
    who = rd16(object_now);
    if (!(rd8(scratch_e) & 0x60)) {
        wr16(object_box_1 + 2 + who, 0);
        wr16(object_box_2 + 2 + who, 0);
        return (struct r_a16_x16_y16_c_v){ 0, who, 0, c, false };
    }

    u16 at = 0;
    bool first = (rd8(scratch_e) & 0x40) != 0;
    if (first) {
        struct box_end end = read_box(at, who, object_box_1 + who, object_box_1 + 1 + who,
                                      (object_box_1 + 2) + who, object_box_1 + 3 + who);
        at = (u16)(end.at + 1);
        c = end.c;
    } else {
        wr8(object_box_1 + 2 + who, 0);
        wr8(object_box_1 + 3 + who, 0);
    }
    if (!(rd8(scratch_e) & 0x20)) {
        wr8(object_box_2 + 2 + who, 0);
        wr8(object_box_2 + 3 + who, 0);
        return (struct r_a16_x16_y16_c_v){ W(high, 0), who, at, c, first };
    }
    struct box_end end = read_box(at, who, object_box_2 + who, object_box_2 + 1 + who,
                                  (object_box_2 + 2) + who, object_box_2 + 3 + who);
    return (struct r_a16_x16_y16_c_v){ W(high, end.last), who, end.at, end.c, end.v };
}
