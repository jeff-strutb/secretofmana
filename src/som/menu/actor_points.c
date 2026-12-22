/* Damage and healing: what a turn does to an actor's hit points and magic points. */
#include "som.h"

enum {
    MOST_HIT = 999,             /* hit points given or taken at a time */
    MOST_MAGIC = 99,
    SHOW_DAMAGE = 0xD0,         /* how the number is shown, $E175 */
    SHOW_HEALING = 0xD8,
    SHOW_MAGIC_LOST = 0xE0,
    SHOW_MAGIC_GIVEN = 0xE8,
    WALL = 0x1000,              /* in the word at $E1B0 */
    SOUND_WALL = 0x2F,
    SOUND_START = 0x02,
    SOUND_LOUD = 0x0F
};

/* A word that is waiting to be worked in, held down to the most there may be. */
static void hold_down16(u32 place, u16 most)
{
    if (rd16(place) > most) {
        wr16(place, most);
    }
}

static void hold_down8(u32 place, u8 most)
{
    if (rd8(place) > most) {
        wr8(place, most);
    }
}

/* What is left after taking away, not below 0. */
static u16 take16(u32 from, u32 amount)
{
    u16 had = rd16(from);
    u16 less = rd16(amount);

    return had >= less ? (u16)(had - less) : 0;
}

/* Healing of hit points, up to the most the actor can have. */
static u16 give_hit_points(u16 who)
{
    u16 points, a;

    hold_down16(actor_healing + who, MOST_HIT);
    points = rd16(actor_healing + who);
    points = (u16)(points + rd16(object_hit_points + who));
    if (points >= rd16(object_hit_points_most + who)) {
        points = rd16(object_hit_points_most + who);
    }
    wr16(object_hit_points + who, points);
    wr16(actor_number + who, rd16(actor_healing + who));
    wr16(actor_healing + who, 0);
    a = StatusActHealed(who);
    wr8(actor_show_number + who, SHOW_HEALING);
    return W(HI(a), SHOW_HEALING);
}

/* Damage to an actor behind a wall: the wall takes it. */
static u16 wear_wall(u16 who)
{
    u8 sound = rd8(actor_blow_sound + who);
    u16 left;

    wr8(actor_blow_sound + who, SOUND_WALL);
    StatusSoundOfBlow(who);
    wr8(actor_blow_sound + who, sound);
    left = take16(actor_wall_points + who, actor_damage + who);
    wr16(actor_wall_points + who, left);
    if (left == 0) {
        left = rd16(actor_magic + who) & (u16)~WALL;
        wr16(actor_magic + who, left);
    }
    wr16(actor_damage + who, 0);
    return left;
}

/* Healing of magic points, up to the most the actor can have. */
static u16 give_magic_points(u16 who)
{
    u16 sum, a;
    u8 points;

    hold_down8(actor_magic_gain + who, MOST_MAGIC);
    sum = rd8(actor_magic_gain + who);
    sum = (u16)(sum + rd8(object_magic_points + who));
    points = sum > 0xFF ? MOST_MAGIC : (u8)sum;
    if (points >= rd8(object_magic_points_most + who)) {
        points = rd8(object_magic_points_most + who);
    }
    wr8(object_magic_points + who, points);
    wr8(actor_number + who, rd8(actor_magic_gain + who));
    wr8(actor_number + 1 + who, 0);
    wr8(actor_magic_gain + who, 0);
    a = StatusActHealed(who);
    wr8(actor_show_number + who, SHOW_MAGIC_GIVEN);
    return W(HI(a), SHOW_MAGIC_GIVEN);
}

/* Loss of magic points. */
static u16 take_magic_points(u16 who)
{
    u16 a;
    u8 had, less;

    hold_down8(actor_magic_loss + who, MOST_MAGIC);
    less = rd8(actor_magic_loss + who);
    wr8(rules_scratch, less);
    had = rd8(object_magic_points + who);
    wr8(object_magic_points + who, had >= less ? (u8)(had - less) : 0);
    less = rd8(actor_magic_loss + who);
    wr8(blow_strength, less);
    wr8(blow_strength + 1, 0);
    wr8(actor_number + who, less);
    wr8(actor_number + 1 + who, 0);
    wr8(actor_magic_loss + who, 0);
    a = StatusActMagicLost(who);
    wr8(actor_show_number + who, SHOW_MAGIC_LOST);
    return W(HI(a), SHOW_MAGIC_LOST);
}

/*
 * @routine C0:4004 StatusPointsSettle
 * WHAT IT DOES: Works in what has been done to an actor's points since the last turn.
 * HOW: Nothing happens while an act or a number is still waiting, in a special state or for the dead. Else
 * the first of these that is there, one a turn: healing of hit points ($E1F3), damage ($E1F1), magic
 * points given ($E1F6), magic points lost ($E1F5). At most 999 or 99 at a time. The amount is kept as the
 * number to show, and the act that goes with it is chosen. Damage behind a wall wears the wall down and
 * is not shown, but only if the attacker is an actor. An enemy or a character whose hit points reach 0
 * goes to StatusActorDies.
 * WAITS: as the sound code does.
 * Entry: A's high byte, handed through, the actor record's offset, Y, handed through. Exit: A, of which
 * only the high byte counts, X, the offset, and Y.
 */
struct r_a16_x16_y16 StatusPointsSettle(u16 a, u16 who, u16 y)
{
    u16 points;

    if (!(rd8(actor_act + who) & 0x80) || rd8(actor_show_number + who) != 0 || (rd8(object_effect + who) & 0xE0)
        || (rd8(actor_condition_now + 1 + who) & 0x80)) {
        return (struct r_a16_x16_y16){ a, who, y };
    }
    if (rd16(actor_healing + who) != 0) {
        a = give_hit_points(who);
        return (struct r_a16_x16_y16){ a, who, y };
    }
    if (rd16(actor_damage + who) != 0) {
        hold_down16(actor_damage + who, MOST_HIT);
        if ((rd16(actor_magic + who) & WALL) && !(rd8(actor_attacker + who) & 0x80)) {
            a = wear_wall(who);
            return (struct r_a16_x16_y16){ a, who, y };
        }
        StatusSoundOfBlow(who);
        points = take16(object_hit_points + who, actor_damage + who);
        wr16(object_hit_points + who, points);
        if (points == 0) {
            struct r_x16_y16 dead = StatusActorDies(who);

            who = dead.x;
            y = dead.y;
        }
        points = rd16(actor_damage + who);
        wr16(actor_number + who, points);
        wr16(blow_strength, points);
        wr16(actor_damage + who, 0);
        a = StatusActStruck(who);
        wr8(actor_show_number + who, SHOW_DAMAGE);
        return (struct r_a16_x16_y16){ W(HI(a), SHOW_DAMAGE), who, y };
    }
    if (rd8(actor_magic_gain + who) != 0) {
        a = give_magic_points(who);
    } else if (rd8(actor_magic_loss + who) != 0) {
        a = take_magic_points(who);
    } else {
        a = 0;
    }
    return (struct r_a16_x16_y16){ a, who, y };
}

/*
 * @routine C0:4157 StatusSoundOfBlow
 * WHAT IT DOES: Plays the sound of the blow an actor has been dealt, from the side where it stands.
 * HOW: The sound's number is in $E1AF; the side is the high half of the byte at $E020, 1 if that is 0.
 * WAITS: as the sound code does.
 * Entry: the actor record's offset. Exit: nothing.
 */
void StatusSoundOfBlow(u16 who)
{
    u8 side;

    wr8(sound_order, SOUND_START);
    wr8(sound_request_number, rd8(actor_blow_sound + who));
    wr8(sound_request_loudness, SOUND_LOUD);
    side = rd8(object_screen_x + who) & 0xF0;
    if (side == 0) {
        side = 1;
    }
    wr8(sound_request_side, side);
    SoundOrderDoor();
}
