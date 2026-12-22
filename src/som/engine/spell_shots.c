/* The shots of a spell between caster and target.
 *
 * Up to three share the caster's record, at $E110, $E120 and $E130: 0 kind (0
 * none), 2 heading, 3 speed, 4 frames to wait, 5 top speed, 6 the target's
 * record, 8 and $0A place from the caster, $0C and $0D parts of a dot left over
 * across and down. */
#include "som.h"

enum { SHOT = 0x10, SHOTS_END = 0x30, KIND_TRAIL = 4 };

/* Where an object's feet are lifted to on the screen: its line less its two
   heights. The carry is the one of the subtraction. */
static u16 line_of(u16 who, bool *carry)
{
    u16 height = rd16(object_height + who) & 0x7F;
    height = (u16)(height + rd16(object_lift + who));
    *carry = true;
    return sub16(rd16(object_screen_y + who), height, carry);
}

/* A distance to go, at most 30 dots either way. */
static u16 at_most_30(u16 distance)
{
    if (distance & 0x8000) {
        return distance >= 0xFFE2 ? distance : 0xFFE2;
    }
    return distance < 30 ? distance : 30;
}

/* The size of a distance; one that is negative comes out one less. */
static u16 size_of(u16 distance)
{
    return distance & 0x8000 ? distance ^ 0xFFFF : distance;
}

/*
 * @routine C1:894D MagicTrailAim
 * WHAT IT DOES: The script of a trailing spell starts over: one more point is set, and two follow.
 * HOW: $E124 counts the frames of the script; at 2 and at 0 MagicTrailTurn sets a point too.
 * WAITS: no.
 * Entry: the caster's record. Exit: as MagicTrailPoint.
 */
struct r_a16_y8 MagicTrailAim(u16 who)
{
    wr8(second_shot_wait + who, 5);
    return MagicTrailPoint(who);
}

/*
 * @routine C1:8952 MagicTrailPoint
 * WHAT IT DOES: Sets the next of the three points of a trailing spell, nearer to its target, and lets the
 * spell land once a point is there.
 * HOW: The points are used in turn, $E11E ($00, $10, $20) says which is next. It is the point before it
 * plus the way to the target, at most 30 dots each way. The carry of the caster's own line goes into the
 * sum of the point's line, which so is a dot too low as a rule. When less than 8 dots are left each way,
 * or the target is out of play, the spell lands. The second target follows, then the third; without
 * another the shots are over. A target that throws the spell back is replaced by the one it is thrown at
 * and there are no others after it.
 * WAITS: no.
 * Entry: the caster's record. Exit: junk in a and the low byte of the last target's record or of what the
 * landing left in y.
 */
struct r_a16_y8 MagicTrailPoint(u16 who)
{
    enum { NEAR = 8, NO_MORE = 0x8000 };
    u8 next = rd8(object_free_pause + who);
    bool carry;

    wr8(scratch_o, next);
    u8 before = (u8)(next - SHOT);
    if (before & 0x80) {
        before = SHOTS_END - SHOT;
    }
    wr8(scratch_m, before);
    wr8(scratch_n, 0);
    wr8(scratch_p, 0);

    u16 from = who | rd16(scratch_m);
    u16 across = rd16(object_free_x + from);
    wr16(scratch_e, (u16)(across + rd16(object_screen_x + who)));
    u16 down = line_of(who, &carry);
    wr16(scratch_g, add16(down, rd16(object_free_y + from), &carry));

    u16 target = rd16(object_chain_shown + who);
    down = line_of(target, &carry);
    wr16(scratch_g, (u16)(down - rd16(scratch_g)));
    across = rd16(object_screen_x + target);
    wr16(scratch_e, (u16)(across - rd16(scratch_e)));

    u16 to = who | rd16(scratch_o);
    u16 way = at_most_30(rd16(scratch_e));
    wr16(object_free_x + to, (u16)(way + rd16(object_free_x + from)));
    way = at_most_30(rd16(scratch_g));
    wr16(object_free_y + to, (u16)(way + rd16(object_free_y + from)));
    next = (u8)(rd8(object_free_pause + who) + SHOT);
    if (next >= SHOTS_END) {
        next = 0;
    }
    wr8(object_free_pause + who, next);

    u16 left = size_of(rd16(scratch_e));
    if (left < NEAR) {
        left = size_of(rd16(scratch_g));
    }
    if (left >= NEAR) {
        target = rd16(object_chain_shown + who);
        left = W(HI(left), rd8(object_state + target));
        if (LO(left) != 0 && !(left & 0x80)) {
            struct r_a16_y8 goes_on = { left, (u8)target };
            return goes_on;
        }
    }

    struct r_a16_y16_c_v landed = MagicSpellLand(left, who, rd16(object_chain_shown + who));
    struct r_a16_y8 end = { landed.a, (u8)landed.y };
    wr16(object_now, who);
    if (landed.c) {
        wr16(object_chain_shown + who, landed.a);
        wr8(second_shot_target + 1 + who, HI(NO_MORE));
        wr8(third_shot_target + 1 + who, HI(NO_MORE));
        end.a = W(HI(landed.a), HI(NO_MORE));
        return end;
    }
    end.a = rd16(second_shot_target + who);
    if (end.a & 0x8000) {
        wr16(shot_kind + who, 0);
        wr16(second_shot_kind + who, 0);
        wr16(third_shot_kind + who, 0);
        return end;
    }
    wr16(object_chain_shown + who, end.a);
    wr16(second_shot_target + who, rd16(third_shot_target + who));
    end.a = NO_MORE;
    wr16(third_shot_target + who, end.a);
    return end;
}

/*
 * @routine C1:8A61 MagicTrailPrepare
 * WHAT IT DOES: Prepares a spell that comes at its target as a trail of three points.
 * HOW: A second or third target that is the same as the first is dropped; the word that is cleared is
 * the shot's kind and power, which are set again at once, so in truth nothing is dropped. The angles
 * start at 0, 8 and 16 with 4 as the step, the points one behind the other, 12 and 30 dots before the
 * caster. Sixteen words of the tile list at $C060, from half the record's offset on, become empty tiles.
 * WAITS: no.
 * Entry: the caster's record. Exit: junk in a, the carry set.
 */
struct r_a16_c MagicTrailPrepare(u16 who)
{
    enum { FIRST_GAP = 12, SECOND_GAP = 18, EMPTY_TILES = 0xCB00 };

    u8 page = rd8(third_shot_target + 1 + who);
    if (page == rd8(object_chain_left + who)) {
        wr8(third_shot_kind + who, 0);
    }
    page = rd8(second_shot_target + 1 + who);
    if (page == rd8(object_chain_left + who)) {
        wr8(second_shot_kind + who, 0);
    }
    u16 kind = rd16(shot_kind + who);
    wr16(second_shot_kind + who, kind);
    wr16(third_shot_kind + who, kind);
    wr16(object_part_cycle_kept + who, 0);
    wr16(object_free_pause + who, 0);
    wr16(third_shot_sprites + who, 0);
    wr16(second_shot_sprites + who, 0x0008);
    wr16(object_free_speed_x + who, 0x0010);
    wr16(shot_heading + who, 0);
    wr16(second_shot_heading + who, 0x0404);
    wr16(third_shot_heading + who, 0x0404);
    wr16(second_shot_wait + who, 0);
    u16 across = rd16(object_free_x + who);
    wr16(second_shot_x + who, across);
    wr16(third_shot_x + who, across);
    u16 down = rd16(second_shot_y + who);
    wr16(object_free_y + who, down);

    u16 list = who >> 1;
    wr16(scratch_a, 16);
    do {
        wr16(object_shot_lists + list, EMPTY_TILES);
        list += 2;
    } while (dec16(scratch_a) != 0);

    u8 facing = rd8(object_facing + who);
    bool backwards = facing == 0 || (facing & 0x80);
    bool upright = facing == 0 || facing == 1;
    u16 place = rd16((upright ? object_free_y : object_free_x) + who);
    place = (u16)(backwards ? place - FIRST_GAP : place + FIRST_GAP);
    wr16((upright ? second_shot_y : second_shot_x) + who, place);
    place = (u16)(backwards ? place - SECOND_GAP : place + SECOND_GAP);
    wr16((upright ? third_shot_y : third_shot_x) + who, place);

    struct r_a16_c end = { place, true };
    return end;
}

/*
 * @routine C1:8B26 MagicTrailTurn
 * WHAT IT DOES: One frame of a trailing spell: its three points turn on, and a new one is set twice in a
 * script.
 * HOW: Each has an angle of 64 steps at $0C of its part, turned by a step that is handed from place
 * to place, $E113, $E122, $E123, $E132, $E133, so that all do the same one after the other. Nothing happens
 * while the first step is 0. $E124 counts down; at 2 and at 0 MagicTrailPoint is called.
 * WAITS: no.
 * Entry: the caster's record, y. Exit: junk in a, y as it is left.
 */
struct r_a16_y8 MagicTrailTurn(u16 who, u8 y)
{
    struct r_a16_y8 end = { 0, y };
    u16 step = rd16(shot_speed + who) & 0x7F;

    if (step == 0) {
        return end;
    }
    wr16(object_free_speed_x + who, (u16)(step + rd16(object_free_speed_x + who)) & 0x3F);
    u16 angle = rd16(second_shot_sprites + who);
    wr16(second_shot_sprites + who, (u16)(angle + rd16(second_shot_speed + who)) & 0x3F);
    angle = rd16(third_shot_sprites + who);
    wr16(third_shot_sprites + who, (u16)(angle + rd16(third_shot_speed + who)) & 0x3F);
    wr8(third_shot_speed + who, rd8(third_shot_heading + who));
    wr8(third_shot_heading + who, rd8(second_shot_speed + who));
    wr8(second_shot_speed + who, rd8(second_shot_heading + who));
    wr8(second_shot_heading + who, rd8(shot_speed + who));

    u8 left = rd8(second_shot_wait + who);
    if (left == 0) {
        return end;
    }
    left--;
    wr8(second_shot_wait + who, left);
    end.a = left;
    if (left == 0 || left == 2) {
        return MagicTrailPoint(who);
    }
    return end;
}

/*
 * @routine C1:8DC5 MagicShotsFly
 * WHAT IT DOES: One frame of the flight of a spell's three shots.
 * HOW: MagicShotFly for each. A trail (kind 4) is moved with its script instead.
 * WAITS: no.
 * Entry: the caster's record, y. Exit: y as it is left.
 */
u16 MagicShotsFly(u16 who, u16 y)
{
    if (rd8(shot_kind + who) == KIND_TRAIL) {
        return y;
    }
    (void)MagicShotFly(who, 0);
    (void)MagicShotFly(who, SHOT);
    return MagicShotFly(who, 2 * SHOT);
}

/*
 * @routine C1:8DDE MagicShotFly
 * WHAT IT DOES: One frame of the flight of one shot.
 * HOW: It waits for its time, then gains 2 in speed each frame up to its top speed. If its target is out
 * of play it is gone. MagicShotSteer gets heading, speed and place in $02 to $06 and hands the
 * movement back there. When the target is reached the spell lands and the shot is gone, or it flies on to
 * the one the spell is thrown at.
 * WAITS: no.
 * Entry: the caster's record, the shot's offset in it. Exit: the shot's place, the two together.
 */
u16 MagicShotFly(u16 who, u16 which)
{
    wr16(scratch_a, which);
    u16 shot = who | rd16(scratch_a);

    if (rd8(shot_kind + shot) == 0) {
        return shot;
    }
    u8 wait = rd8(object_held_motion + shot);
    if (wait != 0) {
        wr8(object_held_motion + shot, (u8)(wait - 1));
        return shot;
    }
    u8 speed = rd8(shot_speed + shot);
    if (speed < rd8(object_chain_next + shot)) {
        wr8(shot_speed + shot, (u8)(speed + 2));
    }
    u16 target = W(rd8(object_chain_left + shot), 0);
    u8 state = rd8(object_state + target);
    if (state == 0 || (state & 0x80)) {
        wr8(shot_kind + shot, 0);
        return shot;
    }

    bool carry;
    wr16(scratch_c, rd16(shot_heading + shot));
    wr16(scratch_m, rd16(object_free_speed_x + shot) & 0x0F0F);
    u16 across = rd16(object_free_x + shot);
    wr16(scratch_e, (u16)(across + rd16(object_screen_x + who)));
    u16 down = line_of(who, &carry);
    wr16(scratch_g, (u16)(down + rd16(object_free_y + shot)));
    if (MagicShotSteer(rd16(object_chain_shown + shot))) {
        wr16(shot_heading + shot, rd16(scratch_c));
        wr16(object_free_speed_x + shot, rd16(scratch_m));
        across = rd16(scratch_e);
        wr16(object_free_x + shot, (u16)(across + rd16(object_free_x + shot)));
        down = rd16(scratch_g);
        wr16(object_free_y + shot, (u16)(down + rd16(object_free_y + shot)));
        return shot;
    }

    target = rd16(object_chain_shown + shot);
    struct r_a16_y16_c_v landed = MagicSpellLand(target, who, target);
    if (landed.c) {
        wr16(object_chain_shown + shot, landed.a);
    } else {
        wr8(shot_kind + shot, 0);
    }
    return shot;
}

static u16 negated(u16 v)
{
    return (u16)-v;
}

/* Speed, already in the multiplier, times a sine, in eighths of a dot with
   what was left over at `rest`; hands back the whole dots. */
static u16 dots_along(u8 sine, bool across, u32 rest)
{
    wr8(WRMPYB, sine);
    u8 heading = rd8(scratch_c);
    bool back = ((across ? heading ^ heading << 1 : heading) & 0x80) != 0;
    u8 way = rd8(RDMPYH);
    way = (u8)(way + rd8(rest));
    wr8(rest, way);
    u16 dots = way >> 3;
    return back ? negated(dots) : dots;
}

/*
 * @routine C1:8E93 MagicShotSteer
 * WHAT IT DOES: Turns a shot towards its target and works out how far it goes in this frame.
 * HOW: The distances across and down are brought to the first eighth of the circle; $00 keeps the
 * quarter and $01 in bit 7 that the two were exchanged. Sixteen times the shorter one by the longer one
 * is the place in the table of angles at $C1:9006. Below speed $20 a shot flies straight on. It takes the
 * target's heading when it is at most 4 steps of 256 off to one side or 5 to the other, else turns by 3
 * to 7 steps, more the nearer the target is. Speed times cosine and sine give the way in eighths of a
 * dot; what is over is kept in $0C and $0D. Only the low byte of the longer distance is looked at: at
 * 256 to 279 dots a shot counts as there, too.
 * WAITS: no.
 * Entry: the target's record; heading at $02, speed at $03, place at $04 and $06, rests at $0C and $0D.
 * Exit: false when both distances are under 24; else true with the heading at $02, the way at $04 and $06.
 */
bool MagicShotSteer(u16 target)
{
    enum { REACHED = 24, STEERS_FROM = 0x20, CLOSE = 5, EXCHANGED = 0x8000 };
    bool carry;
    u16 down = line_of(target, &carry);
    down = (u16)(down - rd16(scratch_g));
    wr16(scratch_i, down);
    u16 across = rd16(object_screen_x + target);
    across = (u16)(across - rd16(scratch_e));
    wr16(scratch_k, across);

    u16 quarter = 0;
    bool swap = false;
    if (across & 0x8000) {
        across = negated(across);
        wr16(scratch_k, across);
        quarter = 0x40;
        swap = true;
        if (down & 0x8000) {
            down = negated(down);
            wr16(scratch_i, down);
            quarter = 0x80;
            swap = false;
        }
    } else if (down & 0x8000) {
        down = negated(down);
        wr16(scratch_i, down);
        quarter = 0xC0;
        swap = true;
    }
    if (swap) {
        u16 kept = across;
        across = down;
        down = kept;
        wr16(scratch_k, across);
        wr16(scratch_i, down);
    }
    wr16(scratch_a, quarter);
    if (down >= across) {
        u16 kept = down;
        down = across;
        across = kept;
        wr16(scratch_i, down);
        wr16(scratch_k, across);
        set16(scratch_a, EXCHANGED);
    }

    wr16(WRDIVL, (u16)(down << 4));
    u8 distance = rd8(scratch_k);
    if (distance < REACHED) {
        return false;
    }
    wr8(WRDIVB, distance);
    u8 turn = (u8)~distance >> 5;
    if (turn < 3) {
        turn = 3;
    }
    wr8(scratch_k, turn);
    u8 slope = rd8(RDDIVL);
    if (slope > 16) {
        slope = 16;
    }

    if (rd8(scratch_d) >= STEERS_FROM) {
        u8 aim = rd8(slope_angles + slope);
        if (rd8(scratch_b) & 0x80) {
            aim ^= 0x3F;
        }
        aim |= rd8(scratch_a);
        u8 off = (u8)(aim - rd8(scratch_c));
        if (off != 0) {
            if ((off & 0x80) && off < 0x100 - CLOSE) {
                off = (u8)-rd8(scratch_k);
            } else if (!(off & 0x80) && off >= CLOSE) {
                off = rd8(scratch_k);
            }
            wr8(scratch_c, (u8)(off + rd8(scratch_c)));
        }
    }

    wr8(WRMPYA, rd8(scratch_d));
    u16 sine_at = (u16)((rd16(scratch_c) & 0x3F) << 3);
    u16 cosine_at = (u16)(0x200 - sine_at);
    if (rd8(scratch_c) & 0x40) {
        u16 kept = sine_at;
        sine_at = cosine_at;
        cosine_at = kept;
    }
    wr16(scratch_k, rd16(quarter_sine + sine_at) >> 1);
    u16 cosine = rd16(quarter_sine + cosine_at) >> 1;
    wr16(scratch_e, dots_along((u8)cosine, true, scratch_m));
    wr16(scratch_g, dots_along(rd8(scratch_k), false, scratch_n));
    return true;
}
