/* What a change of an actor's condition does to its picture, to what it is doing and to the player who leads it. */
#include "som.h"

enum { RECORD = 0x200, HEROES_END = 0x600 };

/* A result whose low byte was loaded last and whose high byte is older. */
static struct r_a16_x16_y16_v result(u16 a, u8 low, u16 x, u16 y, bool v)
{
    return (struct r_a16_x16_y16_v){ W(HI(a), low), x, y, v };
}

/* Players are numbered from 1 in the records; the place in player tables, 2 at most. */
static u8 player_place(u8 player)
{
    u8 place = (u8)(player - 1);
    return place < 3 ? place : 2;
}

/* A dead actor: it lies still, a player who led it leaves, and with the last hero the game is lost. */
static struct r_a16_x16_y16_v has_died(u16 a, u16 who, u16 y)
{
    enum { GONE = 0x80, EVENT_ALL_DEAD = 0x7FF };
    struct r_a16_y16_v still = ObjectClearAction(a, who, y);
    bool v = still.v;

    a = still.a;
    y = still.y;
    if (who < HEROES_END) {
        a = PartyClearCharge(a, who);
    }

    u8 low = rd8(actor_condition_now + 1 + who);
    if (low & GONE) {
        wr8(object_walking + who, 0);
        if (who >= HEROES_END) {
            return result(a, low, who, y, v);
        }
        u8 player = rd8(object_player + who);
        if (player == 0) {
            player = rd8(object_player_waits + who);
        }
        if (player != 0) {
            wr8(object_player + who, 0);
            wr8(object_player_waits + who, 0);
            u8 place = player_place(player);
            wr8(DP(player_hero_bits, place), 0);
            struct r_a16_y8_v left = PartyJoinOrLeaveFar(W(HI(a), place), place, LO(y), v);
            a = left.a;
            y = left.y;
            v = left.v;
        }
    }

    for (u16 hero = 0; hero < HEROES_END; hero += RECORD) {
        u8 state = rd8(object_state + hero);
        if (state != 0 && !(state & 0x80)) {
            low = rd8(actor_condition_now + 1 + hero);
            if (!(low & GONE)) {
                return result(a, low, who, y, v);
            }
        }
    }
    wr16(led_hero, 0);
    struct r_a16_y16_v event = EventStartFar(EVENT_ALL_DEAD, y, v);
    return (struct r_a16_x16_y16_v){ event.a, who, event.y, event.v };
}

/*
 * @routine C1:939C ObjectConditionChanged
 * WHAT IT DOES: Shows what the fighting rules have changed about an actor: its shape, its colours, its ailments.
 * HOW: Bit 0 of the changes: the actor has become another kind; its script starts again, the icons of the party are
 * sent anew for a hero, then colours, values and shape are loaded. Bit 2: its look alone is loaded, with the
 * colours of its kind. Bit 1: its ailments have changed, and Y has them. With bit 15 it is dead: it is brought to
 * rest, a player who led it is taken out (his place in $D9 is cleared), and when no hero is in play and alive
 * the led hero is forgotten and event $7FF starts. Bit 13 loads its colours again. While a hero has one of the
 * ailments $4160 nobody leads him: his player's number waits in $E08C and his script starts again. When he has
 * none left the number goes back to $E02C, if nobody else has him and the player still plays; then $D9 gets his bit.
 * The ailments of the record count for that, not those in Y.
 * WAITS: with bit 0 for a hero, until the vertical blank interrupt has cleared bit 1 of $EC.
 * Entry: a the changes, its high byte passed along; x the actor's record; y ailments; the overflow flag. Exit: x the
 * record; a, y and the flag as the last step leaves them.
 */
struct r_a16_x16_y16_v ObjectConditionChanged(u16 changes, u16 who, u16 ailments, bool v)
{
    enum { NEW_KIND = 1, NEW_AILMENTS = 2, NEW_LOOK = 4 };
    /* in the high and the low byte of the ailments */
    enum { DEAD = 0x80, OTHER_COLOURS = 0x20, HELPLESS_HIGH = 0x41, HELPLESS_LOW = 0x60 };
    u16 a = changes;
    u8 low = LO(changes);
    u16 y = ailments;

    if (low & NEW_KIND) {
        struct r_a16_y16_v still = ObjectClearAction(a, who, y);
        y = ActorDoorScriptStart(W(HI(still.a), rd8(object_body_kind + who)), who).y;
        if (who < HEROES_END) {
            ScreenIconsRefreshFar();
        }
        (void)ObjectLoadColours(who, still.v);
        ObjectCopyKindValues(who);
        struct r_a16_x16_v shape = ObjectSetShapeFar(who);
        a = W(HI(shape.a), low);
        who = shape.x;
        v = shape.v;
    }
    if (low & NEW_LOOK) {
        wr8(object_colours + who, 0);
        (void)ObjectClearAction(a, who, y);
        struct r_a16_y16_c_v look = ObjectLoadLookFar(who);
        a = W(HI(look.a), low);
        v = look.v;
    }
    y = ailments;
    if (!(low & NEW_AILMENTS)) {
        return (struct r_a16_x16_y16_v){ a, who, y, v };
    }

    a = W(LO(ailments), HI(ailments));
    if (HI(ailments) & DEAD) {
        return has_died(a, who, y);
    }
    if (HI(ailments) & OTHER_COLOURS) {
        v = ObjectLoadColours(who, v);
    }
    if (!(HI(ailments) & HELPLESS_HIGH)) {
        a = ailments;
        if (!(LO(ailments) & HELPLESS_LOW)) {
            return (struct r_a16_x16_y16_v){ a, who, y, v };
        }
    }
    if (who >= HEROES_END) {
        return (struct r_a16_x16_y16_v){ a, who, y, v };
    }

    bool helpless = (rd8(actor_condition_now + 1 + who) & HELPLESS_HIGH) != 0;
    if (!helpless) {
        helpless = (rd8(actor_condition_now + who) & HELPLESS_LOW) != 0;
    }
    if (helpless) {
        u8 waiting = rd8(object_player_waits + who);
        if (waiting != 0) {
            return result(a, waiting, who, y, v);
        }
        u8 player = rd8(object_player + who);
        if (player == 0) {
            return result(a, 0, who, y, v);
        }
        wr8(object_player_waits + who, player);
        wr8(object_player + who, 0);
        wr8(object_order_done + who, 0);
        wr8(object_walk_length + who, 0);
        wr8(object_speed_x + who, 0);
        wr8(object_speed_y + who, 0);
        struct r_a16_y16 script = ActorDoorScriptStart(W(HI(a), rd8(object_body_kind + who)), who);
        return (struct r_a16_x16_y16_v){ script.a, who, script.y, v };
    }

    u8 waiting = rd8(object_player_waits + who);
    if (waiting == 0) {
        return result(a, 0, who, y, v);
    }
    wr8(object_player_waits + who, 0);
    wr8(scratch_a, waiting);
    u8 player = rd8(object_player + who);
    if (player != 0) {
        return result(a, player, who, y, v);
    }
    u8 place = player_place(rd8(scratch_a));
    if (rd8(player_hero_bits + place) == 0) {
        return (struct r_a16_x16_y16_v){ 0, who, place, v };
    }
    wr8(object_player + who, rd8(scratch_a));
    wr8(object_slant + who, 0);
    u8 hero_bit = HI(who);              /* 0, 2 or 4 for the three heroes */
    if (hero_bit == 0) {
        hero_bit = 1;
    }
    wr8(player_hero_bits + place, hero_bit);
    return (struct r_a16_x16_y16_v){ hero_bit, who, place, v };
}

/*
 * @routine C1:94EA ObjectClearAction
 * WHAT IT DOES: Breaks off everything an actor does: movement, animation, blow, spell and the script's order.
 * HOW: ObjectBringToRest first, then the fields of the animation, the held picture, the effect, the walk ordered
 * and the time until it can act again are cleared.
 * WAITS: no.
 * Entry: a and y, passed along; x the actor's record. Exit: a the effect it was under in the low byte, y and the
 * overflow flag as ObjectBringToRest leaves them.
 */
struct r_a16_y16_v ObjectClearAction(u16 a, u16 who, u16 y)
{
    struct r_a16_y16_v rest = ObjectBringToRest(a, who, y);
    u8 effect = rd8(object_effect + who);

    wr8(object_deed + who, 0);
    wr8(object_animation + who, 0);
    wr8(object_held_pieces + who, 0);
    wr8(object_effect + who, 0);
    wr8(object_missiles_fly + who, 0);
    wr8(object_order_done + who, 0);
    wr8(object_walk_length + who, 0);
    wr8(object_stun + who, 0);
    return (struct r_a16_y16_v){ W(HI(rest.a), effect), rest.y, rest.v };
}
