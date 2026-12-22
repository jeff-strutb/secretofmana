/* Walking: the heroes' steps, the ground under them, and the edges that hold the party together. */
#include "som.h"

enum {
    RECORD = 0x200, HEROES_END = 0x600,
    /* the middle of the screen, outside which the picture has to scroll */
    LEFT_EDGE = 0x38, RIGHT_EDGE = 0xC8, TOP_EDGE = 0x48, BOTTOM_EDGE = 0xB0
};

/* A step is kept as a size in seven bits and a sign in bit 7. */
static u16 step_distance(u8 step)
{
    u16 size = step & 0x7F;
    return step & 0x80 ? (u16)-size : size;
}

/* A place after a step, on a map that joins up with itself. */
static u16 place_after(u32 place, u16 by, bool back, u32 map_size)
{
    u16 at = (u16)(rd16(place) + by);

    if (back) {
        if (at & 0x8000) {
            at += rd16(map_size);
        }
    } else if (at >= rd16(map_size)) {
        at -= rd16(map_size);
    }
    return at;
}

/* How far a place on the map is from the edge of the picture. */
static u16 place_on_screen(u16 at, u32 camera, u32 map_size)
{
    u16 edge = rd16(camera);
    u16 seen = (u16)(at - edge);

    if (at < edge) {
        seen += rd16(map_size);
    }
    return seen;
}

/* Whether a step leads out of the middle of the screen, on the side it goes to. */
static bool leaves_middle(u16 at, u8 step, u32 camera, u32 map_size, u16 low, u16 high)
{
    u16 seen = place_on_screen(at, camera, map_size);
    return step & 0x80 ? seen < low : seen >= high;
}

/*
 * @routine C0:D5C0 ObjectWalkParty
 * WHAT IT DOES: Moves the three heroes and then the other objects by their
 * speeds.
 * HOW: Left out while bit 6 of $F1 is set. The three records of 512 bytes from
 * $E000 on are the heroes.
 * WAITS: no.
 * Entry: a is not used. Exit: nothing.
 */
void ObjectWalkParty(u8 a)
{
    (void)a;
    if (rd8(hold_marks) & 0x40) {
        return;
    }
    ObjectMeetAll();
    u8 last = 0;
    for (u16 who = 0; who < HEROES_END; who += RECORD) {
        last = ObjectWalkHero(who);
    }
    ObjectWalkOthers(last);
}

/*
 * @routine C0:D5ED ObjectWalkHero
 * WHAT IT DOES: Moves one hero by his speed.
 * HOW: Nothing for a hero who is hidden, absent or has bit 7 in his state. With
 * a pace at $36 he moves only when the count at $37 runs out. The speed upward
 * at $08 changes his height unless bit 7 of $60 is set. Speeds, place, plane and
 * the camera of the layer he walks on are then laid out from $12 to $1F for the
 * routines that try the step.
 * WAITS: no.
 * Entry: x the record's offset. Exit: a the last byte worked on.
 */
u8 ObjectWalkHero(u16 x)
{
    wr16(work_a, x);
    u8 hidden = rd8(object_hidden + x);
    if (hidden != 0 && !(hidden & 0x80)) {
        return hidden;
    }
    u8 state = rd8(object_state + x);
    if (state == 0 || (state & 0x80)) {
        return state;
    }
    u8 pace = rd8(object_pace + x);
    if (pace != 0) {
        if (!(dec8(object_pace_count + x) & 0x80)) {
            return pace;
        }
        wr8(object_pace_count + x, pace);
    }
    if (!(rd8(object_effect + x) & 0x80)) {
        u8 rise = rd8(object_rise + x);
        if (rise != 0) {
            ObjectRise(rise, x, (rise & 0x80) != 0);
        }
    }

    wr8(work_o, rd8(object_speed_x + x));
    wr8(work_p, rd8(object_speed_y + x));
    wr16(work_g, rd16(map_scroll_x));
    wr16(work_i, rd16(map_scroll_y));
    wr8(work_k, 0x0C);
    u8 plane = rd8(object_plane + x);
    wr8(work_l, plane);
    if (plane & 0x80) {
        wr16(work_g, rd16(map_second_scroll_x));
        wr16(work_i, rd16(map_second_scroll_y));
    }
    wr16(work_c, rd16(object_x + x));
    wr16(object_now, rd16(object_y + x));
    ObjectWalkOnGround();

    u8 steps = rd8(work_p);
    steps |= rd8(work_o);
    if (steps == 0) {
        return 0;
    }
    return ObjectWalkHeroStep();
}

/*
 * @routine C0:D65D ObjectWalkHeroStep
 * WHAT IT DOES: Tries a hero's step and carries it out, or counts how often a
 * follower was held up.
 * HOW: The step is first cut where it would take the party apart, then tried
 * against the map. When it works out, a hero led by a player notes the number of
 * a new tile, and bit 4 of the tile's second byte asks for what the tile does
 * ($80 at $4A of the record); that is left out while $FF or $D0 is set or he is
 * out of play. The tile's low three bits there give his priority in the
 * picture. Then the place changes and the picture scrolls. When the step fails,
 * a hero led by nobody and not stunned gets one more on the count at $2D.
 * WAITS: no.
 * Entry: the step laid out from $10 to $1F. Exit: a the last byte worked on.
 */
u8 ObjectWalkHeroStep(void)
{
    (void)ObjectWalkKeepTogether(false);
    bool blocked = ObjectWalkTryGround();
    u16 who = rd16(work_a);

    if (blocked) {
        u8 busy = rd8(object_player + who);
        busy |= rd8(object_stun + who);
        if (busy == 0) {
            busy = (u8)(rd8(object_blocked + who) + 1);
            wr8(object_blocked + who, busy);
        }
        return busy;
    }

    u8 event = rd8(leave_state);
    event |= rd8(event_state);
    if (event == 0 && rd8(object_player + who) != 0 && !(rd8(object_look_flags + who) & 0x80)) {
        u8 tile = rd8(scratch_g);
        if (tile != rd8(object_tile + who)) {
            wr8(object_tile_new + who, tile);
            wr8(object_tile + who, tile);
        }
        if (rd8(scratch_b) & 0x10) {
            wr16(led_hero, who);
            wr8(object_tile_calls + who, 0x80);
        }
    }
    wr8(object_blocked + who, 0);
    if (!(rd8(scratch_a) & 0x04)) {
        u8 priority = rd8(scratch_b) & 0x07;
        if (priority != 0) {
            wr8(object_priority + who, priority);
        }
    }
    ObjectWalkTakeStep(who);
    return MapScrollAfterHero();
}

/* Asks for both of the other heroes whether the step would push them off the
   screen. The carry goes in and out as the original's does. */
static bool try_other_heroes(bool (*pushed)(u16 x, bool c))
{
    u16 first = 0, second = 2 * RECORD;
    bool carry = true;
    u8 own = rd8(work_b);

    if (own == 0) {
        first = RECORD;
    } else {
        carry = own >= 2;
        if (own != 2) {
            second = RECORD;
        }
    }
    carry = pushed(first, carry);
    return pushed(second, carry);
}

/*
 * @routine C0:D6C8 ObjectWalkKeepTogether
 * WHAT IT DOES: Takes back the part of a hero's step that would scroll another
 * hero off the screen.
 * HOW: Across and down apart. Only a step that leaves the middle of the screen
 * scrolls it; a hero whom no player leads may not take it at all, one who is led
 * may when both others stay in sight. Nothing is done while $FF is set.
 * WAITS: no.
 * Entry: the step laid out from $10 to $1F; c is handed back where nothing
 * changes it. Exit: $1E and $1F, 0 where the step is taken back; carry set after
 * a refused step of a follower, or as the last hero asked for left it, which is
 * set when he would have gone out on the right or below.
 */
bool ObjectWalkKeepTogether(bool c)
{
    if (rd8(leave_state) != 0) {
        return c;
    }
    if (rd8(work_o) != 0) {
        c = ObjectWalkWouldScrollAcross();
        if (c) {
            u16 who = rd16(work_a);
            if (rd8(object_player + who) == 0) {
                wr8(work_o, 0);
            } else {
                c = try_other_heroes(ObjectWalkHoldAcross);
            }
        }
    }
    if (rd8(work_p) == 0) {
        return c;
    }
    if (!ObjectWalkWouldScrollDown()) {
        return false;
    }
    u16 who = rd16(work_a);
    if (rd8(object_player + who) == 0) {
        wr8(work_p, 0);
        return true;
    }
    return try_other_heroes(ObjectWalkHoldDown);
}

/* Whether a hero walks through everything: by flag 1, in some modes, or while
   an event has the party. */
static bool walks_freely(void)
{
    if (rd8(event_flags + 1) & 1) {
        return true;
    }
    if ((rd8(leave_state) & 0x20) && rd8(map_walk_way) < 5) {
        return true;
    }
    u8 modes = rd8(hold_marks);
    modes |= rd8(party_gathering);
    if (modes & 0x80) {
        return true;
    }
    if (rd8(event_state) == 0) {
        return false;
    }
    u8 looks = rd8(object_look_flags);
    looks |= rd8(girl_look_flags);
    looks |= rd8(sprite_child_look_flags);
    return (looks & 0x80) != 0;
}

/* A step along a wall was turned aside; for a hero the part that was not there
   before must not take the party apart either. True when it would. */
static bool aside_goes_too_far(void)
{
    if (rd8(work_b) >= HI(HEROES_END)) {
        return false;
    }
    if (rd8(work_m) != 0) {
        if (rd8(work_o) == 0) {
            return false;
        }
        wr8(work_m, rd8(work_p));
        wr8(work_p, 0);
        if (ObjectWalkKeepTogether(false)) {
            return true;
        }
        wr8(work_p, rd8(work_m));
    } else if (rd8(work_n) != 0) {
        if (rd8(work_p) == 0) {
            return false;
        }
        wr8(work_n, rd8(work_o));
        wr8(work_o, 0);
        if (ObjectWalkKeepTogether(false)) {
            return true;
        }
        wr8(work_o, rd8(work_n));
    }
    return false;
}

/*
 * @routine C0:D74F ObjectWalkTryGround
 * WHAT IT DOES: Tries an object's step against the map and reads the tile it
 * comes to stand on.
 * HOW: Bit 7 of the object's plane at $1B chooses the layer: its map at $7F0000
 * or $7F4000 with 128 tiles a row, its tiles' properties at $7FB800 or $7FBC00,
 * four bytes each. The routine that tests the walls may turn the step aside and
 * says so in $1C and $1D. The tile's low three bits, when below 3, become the
 * object's level; 3 and more only clear bit 3. A tile with bit 3 leads from one
 * plane to the other: on entering it the plane changes and bit 3 is set, so that
 * it changes only once.
 * WAITS: no.
 * Entry: the step laid out from $10 to $1F. Exit: carry set when the way is
 * blocked; else the map offset in $08, the tile in $06, its four bytes in $00,
 * $01, $04 and $05, and the plane in $1B.
 */
bool ObjectWalkTryGround(void)
{
    wr8(scratch_p, 0x7F);
    wr8(scratch_m, 0x7F);
    if (rd8(work_l) & 0x80) {
        wr16(scratch_k, 0x4000);
        wr16(scratch_n, 0xBC00);
    } else {
        wr16(scratch_k, 0x0000);
        wr16(scratch_n, 0xB800);
    }
    wr16(work_m, 0);

    if (rd8(work_b) >= HI(HEROES_END) || !walks_freely()) {
        if (ObjectCheckStep()) {
            return true;
        }
        if (aside_goes_too_far()) {
            wr16(work_o, 0);
            return true;
        }
    }

    u8 step = rd8(work_o);
    u16 column = place_after(work_c, step_distance(step), (step & 0x80) != 0, map_wrap_width);
    wr16(scratch_i, column >> 4);
    step = rd8(work_p);
    u16 row = place_after(object_now, step_distance(step), (step & 0x80) != 0, map_wrap_height);
    u16 place = (u16)((row & 0x0FF0) << 3) | rd16(scratch_i);
    wr16(scratch_i, place);

    u16 tile = LO(rd16(rd24(scratch_k) + place));
    wr16(scratch_g, tile);
    u16 entry = tile << 2;
    wr16(scratch_a, rd16(rd24(scratch_n) + entry));
    wr16(scratch_e, rd16(rd24(scratch_n) + entry + 2));

    if (rd8(scratch_a) & 0x08) {
        if (!(rd8(work_l) & 0x08)) {
            wr8(work_l, (rd8(work_l) ^ 0x88) & 0xF8);
        }
        return false;
    }
    u8 level = rd8(scratch_a) & 0x07;
    if (level >= 3) {
        wr8(work_l, rd8(work_l) & 0xF7);
    } else {
        wr8(scratch_a, level);
        u8 plane = rd8(work_l) & 0xF0;
        wr8(work_l, plane | rd8(scratch_a));
    }
    return false;
}

/*
 * @routine C0:D890 ObjectWalkTakeStep
 * WHAT IT DOES: Carries out a step: the object's place, plane and tile change,
 * and for a hero it is worked out how far the picture has to scroll.
 * HOW: On a tile between two planes a follower takes the plane of the hero whose
 * record $BA names. The tile's last two bytes are noted at $48 and $49 when the
 * first of them is new. The step goes into $84 and $86 as the scrolling, which is
 * cleared again unless the hero is outside the middle of the screen on the side
 * he goes to. For an object that is no hero $84 is always cleared and $86 is
 * left as it is.
 * WAITS: no.
 * Entry: x the record's offset, the step and tile as the routine before left
 * them. Exit: nothing.
 */
void ObjectWalkTakeStep(u16 x)
{
    if (x < HEROES_END && (rd8(work_l) & 0x08) && rd8(object_player + x) == 0) {
        u16 leader = rd16(leader_record);
        wr8(work_l, (u8)(rd8(work_l) << 1));
        u8 led_plane = rd8(object_plane + leader) & 0x80;
        wr8(work_l, rd8(work_l) >> 1 | led_plane);
    }
    wr8(object_plane + x, rd8(work_l));
    u8 mark = rd8(scratch_e);
    if (mark != rd8(object_ground_seen + x)) {
        wr8(object_ground_seen + x, mark);
        wr8(object_ground + x, mark);
        wr8(object_ground + 1 + x, rd8(scratch_f));
    }

    u8 step = rd8(work_o);
    wr8(scroll_step_x, step);
    if (step != 0) {
        u16 at = place_after(object_x + x, step_distance(step), (step & 0x80) != 0, map_wrap_width);
        wr16(object_x + x, at);
        if (x >= HEROES_END || !leaves_middle(at, step, work_g, map_wrap_width, LEFT_EDGE, RIGHT_EDGE)) {
            wr8(scroll_step_x, 0);
        }
    }

    step = rd8(work_p);
    wr8(scroll_step_y, step);
    if (step != 0) {
        u16 at = place_after(object_y + x, step_distance(step), (step & 0x80) != 0, map_wrap_height);
        wr16(object_y + x, at);
        if (x < HEROES_END && !leaves_middle(at, step, work_i, map_wrap_height, TOP_EDGE, BOTTOM_EDGE)) {
            wr8(scroll_step_y, 0);
        }
    }
}

/* Whether the step at `step_at` would scroll the picture. Leaves its signed
   distance in $00, turned round when it would. */
static bool step_would_scroll(u32 step_at, u32 place, u32 camera, u32 map_size, u16 low, u16 high)
{
    u8 step = rd8(step_at);
    u16 by = step_distance(step);

    wr16(scratch_a, by);
    u16 at = place_after(place, by, (step & 0x80) != 0, map_size);
    if (!leaves_middle(at, step, camera, map_size, low, high)) {
        return false;
    }
    wr16(scratch_a, (u16)-rd16(scratch_a));
    return true;
}

/* Clears the step at `step_at` when the scrolling in $00 would bring this hero
   outside the middle. */
static bool hero_pushed_off(u16 x, bool c, u32 step_at, u32 place, u32 camera, u32 map_size,
                            u16 low, u16 high)
{
    u8 state = rd8(object_state + x);
    if (state == 0 || (state & 0x80)) {
        return c;
    }
    u16 by = rd16(scratch_a);
    u16 at = place_after(place + x, by, (by & 0x8000) != 0, map_size);
    u16 seen = place_on_screen(at, camera, map_size);
    if (seen < low || seen >= high) {
        wr8(step_at, 0);
    }
    return seen >= high;
}

/*
 * @routine C0:D962 ObjectWalkWouldScrollAcross
 * WHAT IT DOES: Tells whether a hero's step to the side would scroll the
 * picture.
 * HOW: It does when the step ends less than 56 dots from the left edge, going
 * left, or 200 and more, going right.
 * WAITS: no.
 * Entry: the step laid out from $10 to $1F. Exit: carry set if it would, and
 * then the way everything else moves on the screen in $00.
 */
bool ObjectWalkWouldScrollAcross(void)
{
    return step_would_scroll(work_o, work_c, work_g, map_wrap_width, LEFT_EDGE, RIGHT_EDGE);
}

/*
 * @routine C0:D9AE ObjectWalkHoldAcross
 * WHAT IT DOES: Takes back a step to the side when it would push this other hero
 * to the edge of the screen.
 * HOW: Adds the scrolling in $00 to his place and looks whether he is still
 * between 56 and 199 dots from the left. A hero who is absent has no say.
 * WAITS: no.
 * Entry: x the other hero's record, c handed back for an absent one. Exit: $1E
 * cleared if he is in the way; carry set only if he is at the right edge.
 */
bool ObjectWalkHoldAcross(u16 x, bool c)
{
    return hero_pushed_off(x, c, work_o, object_x, work_g, map_wrap_width, LEFT_EDGE, RIGHT_EDGE);
}

/*
 * @routine C0:D9E8 ObjectWalkWouldScrollDown
 * WHAT IT DOES: Tells whether a hero's step up or down would scroll the picture.
 * HOW: It does when the step ends less than 72 dots from the top, going up, or
 * 176 and more, going down.
 * WAITS: no.
 * Entry: the step laid out from $10 to $1F. Exit: carry set if it would, and
 * then the way everything else moves on the screen in $00.
 */
bool ObjectWalkWouldScrollDown(void)
{
    return step_would_scroll(work_p, object_now, work_i, map_wrap_height, TOP_EDGE, BOTTOM_EDGE);
}

/*
 * @routine C0:DA34 ObjectWalkHoldDown
 * WHAT IT DOES: Takes back a step up or down when it would push this other hero
 * to the edge of the screen.
 * HOW: As for a step to the side, with 72 and 175 dots from the top.
 * WAITS: no.
 * Entry: x the other hero's record, c handed back for an absent one. Exit: $1F
 * cleared if he is in the way; carry set only if he is at the lower edge.
 */
bool ObjectWalkHoldDown(u16 x, bool c)
{
    return hero_pushed_off(x, c, work_p, object_y, work_i, map_wrap_height, TOP_EDGE, BOTTOM_EDGE);
}
