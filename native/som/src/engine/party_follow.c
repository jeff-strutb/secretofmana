/* party_follow.c: the two heroes that are not led: walking after the leader, and gathering on him. */
#include "engine/party_walk.h"

#include "engine/objects.h"
#include "plus/plus.h"

enum { HELD_BY_EVENT = 0x80 };          /* g.hold_marks and g.party_gathering */

/* The leader as his followers see him. */
typedef struct Leader {
    const Actor *a;
    int across, down;                   /* how fast he goes */
    int keep_across, keep_down;         /* how far off a follower stays, in half dots */
} Leader;

/* The speed along one axis that takes a follower from `from` to `to`. On a map that joins up with itself more than half its size is
   shorter the other way round. */
static s8 speed_towards(int to, int from, int map_size, int keep_off, int leader_speed)
{
    enum { LAST_DOTS = 4, WALK = 3 };
    bool back = to < from;
    int far = (back ? from - to : to - from) * 2;       /* half dots */

    if (far >= map_size) {
        back = !back;
        far = map_size * 2 - far;
    }
    far -= keep_off;
    if (far <= 0) {
        return 0;
    }
    int pace = far / 2;
    if (pace >= LAST_DOTS) {
        pace = leader_speed < WALK ? WALK : leader_speed;
    }
    return (s8)(back ? -pace : pace);
}

/*
 * @routine C0:F124 ObjectSpeedToLeader
 * WHAT IT DOES: Works out the speeds that take a follower to his leader.
 * HOW: Nothing left but the room to be kept means standing still; up to 3 dots are walked in one step; else the leader's own speed is
 * taken, at least 3.
 */
static void ObjectSpeedToLeader(const Actor *follower, const Leader *leader, s8 *across, s8 *down)
{
    *across = speed_towards(leader->a->x, follower->x, g.map_wrap_width, leader->keep_across, leader->across);
    *down = speed_towards(leader->a->y, follower->y, g.map_wrap_height, leader->keep_down, leader->down);
}

/* One who stands behind the left or upper edge of the map, at its far end as he sees it, comes back over the edge: from there he would
   take the wrong way round to the leader. */
static void come_over_edge(Actor *a)
{
    if (a->screen_x < 0 && a->x > g.map_wrap_width / 2 && g.led_hero->x < g.map_wrap_width / 2)
        a->x = 0;
    if (a->screen_y < 0 && a->y > g.map_wrap_height / 2 && g.led_hero->y < g.map_wrap_height / 2)
        a->y = 0;
}

/* Gives one follower his step for this frame. False: he is led, busy, in a special state, down or stunned. */
static bool follow(Actor *a, const Leader *leader)
{
    enum { TIMES_BLOCKED = 6 };
    s8 across, down;

    if (!(g.hold_marks & g.party_gathering & HELD_BY_EVENT)
        && (a->player != 0 || a->deed != DEED_NONE || a->effect != EFFECT_NONE || a->walking)) {
        return false;
    }
    if (!actor_in_play(a) || a->stun != 0) {
        return false;
    }

    if (g.hold_marks & g.party_gathering & HELD_BY_EVENT)
        come_over_edge(a);
    ObjectSpeedToLeader(a, leader, &across, &down);
    if (across == 0 && down == 0) {
        a->speed_x = 0;
        a->speed_y = 0;
        a->blocked = 0;
    } else if (a->blocked >= TIMES_BLOCKED) {
        a->blocked = 0;
        ObjectFindDetour(a);
    } else {
        a->speed_x = across;
        a->speed_y = down;
    }
    return true;
}

/* The bit of the hero the others follow: the first player's, else the second's, else the third's. 0: nobody. */
static u8 first_players_hero(void)
{
    for (int player = 0; player < 3; player++) {
        u8 bits = g.player_hero_bits[player] & 0x0F;

        if (bits != 0) {
            return bits;
        }
    }
    return 0;
}

static int size_of(s8 speed)
{
    return speed < 0 ? -speed : speed;
}

/*
 * @routine C0:EE8C ObjectFollowLeader
 * WHAT IT DOES: Makes the heroes that nobody leads walk after the one ahead.
 * HOW: A follower keeps 32 dots off on each axis, but comes closer on the one the leader does not walk along, and stands on him while
 * the party gathers or if he crosses from one plane to the other; the second follower keeps twice the distance if the first one could
 * follow. Blocked six times, a follower gets a way round looked for.
 */
void ObjectFollowLeader(void)
{
    const int room = plus(PLUS_PERSONAL_SPACE) ? 0x30 : 0x40;           /* half dots */
    static const struct Order { u8 leader, first, second; }
        orders[HEROES] = { { 0, 2, 1 }, { 1, 0, 2 }, { 2, 0, 1 } }, behind_boy = { 0, 1, 2 };
    int led;

    if (g.party_gathering != 0) {
        led = actor_number(g.led_hero);
    } else {
        u8 bits = g.hold_marks != 0 ? 0 : first_players_hero();

        if (bits == 0) {
            return;
        }
        led = bits & 1 ? 0 : bits & 2 ? 1 : 2;
    }

    const struct Order order = led == 0 && plus(PLUS_REARGUARD_SPRITE) ? behind_boy : orders[led];
    Actor *a = &g.actors[order.leader];
    Leader leader = { .a = a, .across = size_of(a->speed_x), .down = size_of(a->speed_y) };

    g.leader_record = a;
    if (g.party_gathering == 0 && !(a->plane & PLANE_CROSSING)) {
        leader.keep_across = room;
        leader.keep_down = room;
        if (leader.across == 0 && leader.down != 0) {
            leader.keep_across = 0;
        } else if (leader.down == 0 && leader.across != 0) {
            leader.keep_down = 0;
        }
    }

    if (follow(&g.actors[order.first], &leader)) {
        if (leader.keep_across != 0) {
            leader.keep_across = room * 2;
        }
        if (leader.keep_down != 0) {
            leader.keep_down = room * 2;
        }
    }
    follow(&g.actors[order.second], &leader);
}

/*
 * @routine C0:F0BE ObjectGatherSecondWaitsFirst
 * @routine C0:F0C6 ObjectGatherFirstWaitsSecond
 * @routine C0:F0CD ObjectCompareFirstSecond
 * @routine C0:F0DF ObjectCompareFirstSecondEnd
 * @routine C0:F0E0 ObjectGatherThirdWaitsFirst
 * @routine C0:F0E8 ObjectGatherFirstWaitsThird
 * @routine C0:F0EF ObjectCompareFirstThird
 * @routine C0:F101 ObjectCompareFirstThirdEnd
 * @routine C0:F102 ObjectGatherThirdWaitsSecond
 * @routine C0:F10A ObjectGatherSecondWaitsThird
 * @routine C0:F111 ObjectCompareSecondThird
 * @routine C0:F123 ObjectCompareSecondThirdEnd
 * WHAT IT DOES: Tells whether the led hero still has to wait for another one, who is in play and not yet on his spot.
 * HOW: One whom a player leads need not come, unless an event holds the party.
 */
static bool ObjectGatherWaits(const Actor *leader, const Actor *hero)
{
    if (hero->player != 0 && !(g.hold_marks & HELD_BY_EVENT)) {
        return false;
    }
    return actor_in_play(hero) && (hero->x != leader->x || hero->y != leader->y);
}

/*
 * @routine C0:F025 ObjectGatherParty
 * WHAT IT DOES: Sees whether the two followers have come to the leader's spot, and if so ends the gathering and makes all three alike:
 * they take his facing, plane and priority, and stand still unless the map is being left.
 */
void ObjectGatherParty(void)
{
    const Actor *leader = g.led_hero;

    for (int i = 0; i < HEROES; i++) {
        g.actors[i].walking = false;
    }
    for (int i = 0; i < HEROES; i++) {
        if (&g.actors[i] != leader && ObjectGatherWaits(leader, &g.actors[i])) {
            return;
        }
    }
    g.party_gathering = 0;

    for (int i = 0; i < HEROES; i++) {
        Actor *hero = &g.actors[i];

        hero->facing = leader->facing;
        hero->plane = leader->plane;
        hero->priority = leader->priority;
        if (g.leave_state == 0) {
            hero->speed_x = 0;
            hero->speed_y = 0;
        }
    }
}
