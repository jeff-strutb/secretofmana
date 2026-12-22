/* The two heroes that are not led: walking after the leader, and gathering on him. */
#include "som.h"

enum { HERO_1 = 0, HERO_2 = 0x200, HERO_3 = 0x400 };

/* The high byte of the return addresses into the gathering routine, which the
   routines that can end it pull with two PLAs. */
enum { GATHER_PAGE = 0xF0 };

/* Gives one follower his step for this frame. Says whether he was free to take
   one; `last` is the last byte worked on. */
static bool follow(u16 *hero, u8 *last)
{
    u16 who = *hero;
    u8 forced = rd8(hold_marks);
    forced &= rd8(party_gathering);
    if (!(forced & 0x80)) {
        u8 busy = rd8(object_player + who);
        busy |= rd8(object_deed + who);
        busy |= rd8(object_effect + who);
        busy |= rd8(object_walking + who);
        *last = busy;
        if (busy != 0) {
            return false;
        }
    }
    *last = rd8(object_state + who);
    if (*last == 0 || (*last & 0x80)) {
        return false;
    }
    *last = rd8(object_stun + who);
    if (*last != 0) {
        return false;
    }

    wr16(scratch_m, rd16(object_x + who));
    wr16(scratch_o, rd16(object_y + who));
    ObjectSpeedToLeader();
    u16 speeds = rd16(scratch_g);
    if (speeds == 0) {
        wr16(object_speed_x + who, 0);
        wr8(object_blocked + who, 0);
        *last = 0;
    } else if (rd8(object_blocked + who) >= 6) {
        wr8(object_blocked + who, 0);
        struct r_a8_y16 round = ObjectFindDetour(who);
        *last = round.a;
        *hero = round.y;
    } else {
        speeds = rd16(scratch_g);
        wr16(object_speed_x + who, speeds);
        *last = LO(speeds);
    }
    return true;
}

/*
 * @routine C0:EE8C ObjectFollowLeader
 * WHAT IT DOES: Makes the heroes that nobody leads walk after the one ahead.
 * HOW: The leader is the hero of $D5 while the party gathers, else the first
 * player's, else the second's, else the third's ($D9 to $DB, a bit for each
 * hero); with none, or with $F1 set, nobody follows. The leader's place and
 * speeds go to $1C and $16. A follower keeps 64 half dots off on each axis, but
 * comes closer on the one the leader does not walk along, and stands on him
 * while gathering or if bit 3 of the leader's $0B is set; the second follower
 * keeps twice the distance. Blocked six times ($2D), a follower gets a way
 * round looked for. One who is led, busy, in a special state, down or stunned
 * is passed over.
 * WAITS: no.
 * Entry: y is only handed back. Exit: a the last byte worked on, y the last
 * hero's record.
 */
struct r_a8_y16 ObjectFollowLeader(u16 y)
{
    u16 leader, first, second;
    u8 led;

    if (rd8(party_gathering) != 0) {
        led = rd8(led_hero + 1) & 7;
        led = led == 0 ? 1 : led == 2 ? 2 : 4;
    } else {
        led = rd8(hold_marks);
        if (led != 0) {
            return (struct r_a8_y16){ led, y };
        }
        led = rd8(player_hero_bits) & 0x0F;
        if (led == 0) {
            led = rd8(player_hero_bits + 1) & 0x0F;
        }
        if (led == 0) {
            led = rd8(player_hero_bits + 2) & 0x0F;
        }
        if (led == 0) {
            return (struct r_a8_y16){ 0, y };
        }
    }
    if (led & 1) {
        leader = HERO_1;
        second = HERO_2;
        first = HERO_3;
    } else if (led & 2) {
        leader = HERO_2;
        second = HERO_3;
        first = HERO_1;
    } else {
        leader = HERO_3;
        second = HERO_2;
        first = HERO_1;
    }
    wr16(object_now, second);
    wr16(leader_record, leader);
    wr16(work_c, leader);
    wr16(work_m, rd16(object_x + leader));
    wr16(work_o, rd16(object_y + leader));
    wr16(work_g, rd16(object_speed_x + leader) & 0x7F7F);

    if (rd16(party_gathering) != 0 || (rd16(object_plane + leader) & 8)) {
        wr16(work_i, 0);
        wr16(work_k, 0);
    } else {
        wr16(work_i, 0x40);
        wr16(work_k, 0x40);
        u16 speeds = rd16(work_g);
        if (speeds != 0) {
            if ((speeds & 0x007F) == 0) {
                wr16(work_i, 0);
            } else if ((speeds & 0x7F00) == 0) {
                wr16(work_k, 0);
            }
        }
    }

    u8 last = 0;
    if (follow(&first, &last)) {
        if (rd16(work_i) != 0) {
            wr16(work_i, 0x80);
        }
        if (rd16(work_k) != 0) {
            wr16(work_k, 0x80);
        }
    }
    second = rd16(object_now);
    (void)follow(&second, &last);
    return (struct r_a8_y16){ last, second };
}

/* A follower has to be there, unless a player leads him and $F1 has no bit 7. */
static bool must_come(u32 led)
{
    if (rd8(hold_marks) & 0x80) {
        return true;
    }
    return rd8(led) == 0;
}

/*
 * @routine C0:F025 ObjectGatherParty
 * WHAT IT DOES: Sees whether the two followers have come to the leader's spot,
 * and if so ends the gathering and makes all three alike.
 * HOW: Two of six small routines compare the places. One that finds a hero
 * still away drops its return address, so that this routine ends there. Then
 * $4E is cleared and all three take the leader's facing, level and colour bits;
 * unless $FF is set all three stand still.
 * WAITS: no.
 * Entry: the leader's number times two in $D5, his record in $D4. Exit: nothing.
 */
void ObjectGatherParty(void)
{
    wr8(object_walking, 0);
    wr8(girl_walking, 0);
    wr8(sprite_child_walking, 0);

    u8 leader = rd8(led_hero + 1);
    if (leader == 0) {
        if (must_come(girl_player) && ObjectGatherFirstWaitsSecond().drop) {
            return;
        }
        if (must_come(sprite_child_player) && ObjectGatherFirstWaitsThird()) {
            return;
        }
    } else if (leader == 2) {
        if (must_come(object_player) && ObjectGatherSecondWaitsFirst().drop) {
            return;
        }
        if (must_come(sprite_child_player) && ObjectGatherSecondWaitsThird()) {
            return;
        }
    } else {
        if (must_come(object_player) && ObjectGatherThirdWaitsFirst().drop) {
            return;
        }
        if (must_come(girl_player) && ObjectGatherThirdWaitsSecond()) {
            return;
        }
    }
    wr8(party_gathering, 0);

    u16 who = rd16(led_hero);
    u8 same = rd8(object_facing + who);
    wr8(object_facing, same);
    wr8(girl_facing, same);
    wr8(sprite_child_facing, same);
    same = rd8(object_plane + who);
    wr8(object_plane, same);
    wr8(girl_plane, same);
    wr8(sprite_child_plane, same);
    same = rd8(object_priority + who);
    wr8(object_priority, same);
    wr8(girl_priority, same);
    wr8(sprite_child_priority, same);
    if (rd8(leave_state) == 0) {
        wr16(sprite_child_speed_x, 0);
        wr16(girl_speed_x, 0);
        wr16(object_speed_x, 0);
    }
}

/* Whether two places differ (drop), and the last byte of the first one that was
   looked at. Only the low bytes are compared, as the game does. */
static struct r_a8_drop compare(u32 x_a, u32 x_b, u32 y_a, u32 y_b)
{
    u8 a = rd8(x_a);
    u8 b = rd8(x_b);
    if (a != b) {
        return (struct r_a8_drop){ a, true };
    }
    a = rd8(y_a);
    b = rd8(y_b);
    return (struct r_a8_drop){ a, a != b };
}

static bool here(u8 state)
{
    return state != 0 && !(state & 0x80);
}

/*
 * @routine C0:F0BE ObjectGatherSecondWaitsFirst
 * WHAT IT DOES: Ends its caller if the first hero is in play and not yet on the
 * second one's spot.
 * HOW: Goes on into the compare of the two, which drops the return address when
 * they are apart.
 * WAITS: no.
 * Entry: nothing. Exit: a the last byte worked on; drop when they are apart.
 */
struct r_a8_drop ObjectGatherSecondWaitsFirst(void)
{
    u8 state = rd8(object_state);
    if (!here(state)) {
        return (struct r_a8_drop){ state, false };
    }
    return ObjectCompareFirstSecond();
}

/*
 * @routine C0:F0C6 ObjectGatherFirstWaitsSecond
 * WHAT IT DOES: Ends its caller if the second hero is in play and not yet on
 * the first one's spot.
 * HOW: Runs on into the compare of the two, which drops the return address when
 * they are apart.
 * WAITS: no.
 * Entry: nothing. Exit: a the last byte worked on; drop when they are apart.
 */
struct r_a8_drop ObjectGatherFirstWaitsSecond(void)
{
    u8 state = rd8(girl_state);
    if (!here(state)) {
        ObjectCompareFirstSecondEnd();
        return (struct r_a8_drop){ state, false };
    }
    return ObjectCompareFirstSecond();
}

/*
 * @routine C0:F0CD ObjectCompareFirstSecond
 * WHAT IT DOES: Compares the places of the first and second hero.
 * HOW: Only the low bytes. When they differ it pulls the two bytes of the
 * return address, so that the routine which asked ends.
 * WAITS: no.
 * Entry: nothing. Exit: drop if the places differ; a then the high byte of the
 * address that was pulled, else the low byte of the first hero's y.
 */
struct r_a8_drop ObjectCompareFirstSecond(void)
{
    struct r_a8_drop met = compare(object_x, girl_x, object_y, girl_y);
    ObjectCompareFirstSecondEnd();
    if (met.drop) {
        met.a = GATHER_PAGE;
    }
    return met;
}

/*
 * @routine C0:F0DF ObjectCompareFirstSecondEnd
 * WHAT IT DOES: Nothing: the way out shared by the routines before it.
 * HOW: Returns.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void ObjectCompareFirstSecondEnd(void)
{
}

/*
 * @routine C0:F0E0 ObjectGatherThirdWaitsFirst
 * WHAT IT DOES: Ends its caller if the first hero is in play and not yet on the
 * third one's spot.
 * HOW: Goes on into the compare of the two, which drops the return address when
 * they are apart.
 * WAITS: no.
 * Entry: nothing. Exit: a the last byte worked on; drop when they are apart.
 */
struct r_a8_drop ObjectGatherThirdWaitsFirst(void)
{
    u8 state = rd8(object_state);
    if (!here(state)) {
        return (struct r_a8_drop){ state, false };
    }
    return ObjectCompareFirstThird();
}

/*
 * @routine C0:F0E8 ObjectGatherFirstWaitsThird
 * WHAT IT DOES: Ends its caller if the third hero is in play and not yet on the
 * first one's spot.
 * HOW: Runs on into the compare of the two, which drops the return address when
 * they are apart.
 * WAITS: no.
 * Entry: nothing. Exit: true (drop) when they are apart.
 */
bool ObjectGatherFirstWaitsThird(void)
{
    if (!here(rd8(sprite_child_state))) {
        ObjectCompareFirstThirdEnd();
        return false;
    }
    return ObjectCompareFirstThird().drop;
}

/*
 * @routine C0:F0EF ObjectCompareFirstThird
 * WHAT IT DOES: Compares the places of the first and third hero.
 * HOW: Only the low bytes. When they differ it pulls the two bytes of the
 * return address, so that the routine which asked ends.
 * WAITS: no.
 * Entry: nothing. Exit: drop if the places differ; a then the high byte of the
 * address that was pulled, else the low byte of the first hero's y.
 */
struct r_a8_drop ObjectCompareFirstThird(void)
{
    struct r_a8_drop met = compare(object_x, sprite_child_x, object_y, sprite_child_y);
    ObjectCompareFirstThirdEnd();
    if (met.drop) {
        met.a = GATHER_PAGE;
    }
    return met;
}

/*
 * @routine C0:F101 ObjectCompareFirstThirdEnd
 * WHAT IT DOES: Nothing: the way out shared by the routines before it.
 * HOW: Returns.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void ObjectCompareFirstThirdEnd(void)
{
}

/*
 * @routine C0:F102 ObjectGatherThirdWaitsSecond
 * WHAT IT DOES: Ends its caller if the second hero is in play and not yet on
 * the third one's spot.
 * HOW: Goes on into the compare of the two, which drops the return address when
 * they are apart.
 * WAITS: no.
 * Entry: nothing. Exit: true (drop) when they are apart.
 */
bool ObjectGatherThirdWaitsSecond(void)
{
    if (!here(rd8(girl_state))) {
        return false;
    }
    return ObjectCompareSecondThird();
}

/*
 * @routine C0:F10A ObjectGatherSecondWaitsThird
 * WHAT IT DOES: Ends its caller if the third hero is in play and not yet on the
 * second one's spot.
 * HOW: Runs on into the compare of the two, which drops the return address when
 * they are apart.
 * WAITS: no.
 * Entry: nothing. Exit: true (drop) when they are apart.
 */
bool ObjectGatherSecondWaitsThird(void)
{
    if (!here(rd8(sprite_child_state))) {
        ObjectCompareSecondThirdEnd();
        return false;
    }
    return ObjectCompareSecondThird();
}

/*
 * @routine C0:F111 ObjectCompareSecondThird
 * WHAT IT DOES: Compares the places of the second and third hero.
 * HOW: Only the low bytes. When they differ it pulls the return address, so
 * that the routine which asked ends.
 * WAITS: no.
 * Entry: nothing. Exit: true (drop) when they are apart.
 */
bool ObjectCompareSecondThird(void)
{
    bool apart = compare(girl_x, sprite_child_x, girl_y, sprite_child_y).drop;
    ObjectCompareSecondThirdEnd();
    return apart;
}

/*
 * @routine C0:F123 ObjectCompareSecondThirdEnd
 * WHAT IT DOES: Nothing: the way out shared by the routines before it.
 * HOW: Returns.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void ObjectCompareSecondThirdEnd(void)
{
}

/* The speed along one axis towards `to`, on a map that may join up with itself:
   more than half its size away, the other way round is shorter. Distances are
   in half dots once doubled. */
static void speed_towards(u32 to, u32 from, u32 size, u32 keep_off, u32 leader_speed, u32 speed)
{
    enum { AWAY = 0x80, WALK = 3 };
    u8 way = 0;

    u16 far = rd16(to);
    far -= rd16(from);
    if (far & 0x8000) {
        way = AWAY;
        far = (u16)-far;
    }
    far = (u16)(far << 1);
    if (far >= rd16(size)) {
        wr16(scratch_a, far);
        way ^= AWAY;
        far = (u16)(rd16(size) << 1);
        far -= rd16(scratch_a);
    }
    far -= rd16(keep_off);
    if (far == 0 || (far & 0x8000)) {
        return;
    }
    far >>= 1;
    u8 pace = LO(far);
    if (far >= 4) {
        pace = rd8(leader_speed);
        if (pace < WALK) {
            pace = WALK;
        }
    }
    wr8(speed, pace | way);
}

/*
 * @routine C0:F124 ObjectSpeedToLeader
 * WHAT IT DOES: Works out the speeds that take a follower to his leader.
 * HOW: For x and then y: the distance, the shorter way round on a map that
 * joins up with itself ($C0 wide, $C2 high), less the room to be kept. Nothing
 * left means speed 0; up to 3 dots are walked in one step; else the leader's
 * own speed is taken, at least 3. Bit 7 is the direction, left or up.
 * WAITS: no.
 * Entry: the leader's place in $1C and $1E, the follower's in $0C and $0E, the
 * room in $18 and $1A, the leader's speeds in $16 and $17. Exit: the speeds in
 * $06 and $07.
 */
void ObjectSpeedToLeader(void)
{
    wr16(scratch_g, 0);
    speed_towards(work_m, scratch_m, map_wrap_width, work_i, work_g, scratch_g);
    speed_towards(work_o, scratch_o, map_wrap_height, work_k, work_h, scratch_h);
}
