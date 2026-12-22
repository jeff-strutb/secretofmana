/* What runs in every frame for the objects other than the heroes: counters, moving colours, going away. */
#include "som.h"

enum { FIRST_ENEMY = 0x600, RECORD = 0x200 };

/*
 * @routine C0:FB8F ObjectUpdateOthers
 * WHAT IT DOES: Runs the counters of all objects but the heroes.
 * HOW: From the last record down to the first behind the heroes: three of them on a map
 * with fights, nine on any other.
 * WAITS: no.
 * Entry: a is not used, y only handed on. Exit: a (its high byte is wanted) the offset below
 * the last record looked at, y as the last call leaves it.
 */
struct r_a16_y16 ObjectUpdateOthers(u8 a, u16 y)
{
    enum { LAST_ENEMY = 0x0A00, LAST_OBJECT = 0x1600 };
    u16 who = rd8(map_has_fights) & 0x80 ? LAST_ENEMY : LAST_OBJECT;

    (void)a;
    do {
        y = ObjectUpdateOther(who, y);
        who = (u16)(who - RECORD);
    } while (who >= FIRST_ENEMY);
    ObjectUpdateOtherNothing();
    return (struct r_a16_y16){ who, y };
}

/*
 * @routine C0:FBAF ObjectUpdateOtherNothing
 * WHAT IT DOES: Nothing: the way out shared by the two routines around it.
 * HOW: Returns.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void ObjectUpdateOtherNothing(void)
{
}

/*
 * @routine C0:FBB0 ObjectUpdateOther
 * WHAT IT DOES: Runs the counters of one object: its shots, the recharging, the moving
 * colours, the effect it is under, the stun and the pause after an order.
 * HOW: Nothing for a record that is not in use or has bit 7 in its state. The first four
 * only on a map with fights, and of these the first three not beside a boss. An object
 * under an effect has the rest left out. The rest stands still while bit 6 of $F1 is set
 * or a boss is there: the look whether the object is off the screen, then the stun; when
 * it ends the object is brought to rest. Without a stun the counter at $62 runs down
 * unless bit 7 of $64 is set.
 * WAITS: no.
 * Entry: x the record's offset, y only handed on. Exit: y as the calls leave it.
 */
u16 ObjectUpdateOther(u16 who, u16 y)
{
    u8 state = rd8(object_state + who);
    if ((state & 0x80) || state == 0) {
        ObjectUpdateOtherNothing();
        return y;
    }

    if (rd8(map_has_fights) & 0x80) {
        if (!(rd8(boss_flags) & 0x80)) {
            if (rd8(object_missiles_fly + who) != 0) {
                struct r_x16_y16 moved = WeaponMissilesStep(who);
                who = moved.x;
                y = moved.y;
            }
            u8 recharge = rd8(object_recharge + who);
            if (recharge != 0) {
                wr8(object_recharge + who, (u8)(recharge - 1));
            }
            u8 cycle = rd8(palette_cycle_flags + who);
            if (cycle & 0x80) {
                y = EffectCyclePalette(cycle, who, y);
            }
        }
        u8 part = rd8(part_cycle_flags + who);
        if (part & 0x80) {
            y = EffectCyclePart(part, who, y);
        }
        if (rd8(object_effect + who) != 0) {
            return ObjectEffectMove(who, y);
        }
    }

    if ((rd8(hold_marks) & 0x40) || (rd8(boss_flags) & 0x80)) {
        return y;
    }
    ObjectLeaveScreen(who);
    u8 stun = rd8(object_stun + who);
    if (stun != 0) {
        stun--;
        wr8(object_stun + who, stun);
        if (stun == 0) {
            wr8(object_animation + who, 0);
            wr8(object_event_waits + who, 0);
            wr8(object_speed_x + who, 0);
            wr8(object_speed_y + who, 0);
            wr8(object_rise + who, 0);
            wr8(object_order_done + who, 0);
            wr8(object_walk_length + who, 0);
        }
        return y;
    }
    if (!(rd8(object_order_done + who) & 0x80)) {
        u8 length = rd8(object_walk_length + who);
        if (length != 0) {
            wr8(object_walk_length + who, (u8)(length - 1));
        }
    }
    return y;
}

/*
 * @routine C0:FC2E ObjectLeaveScreen
 * WHAT IT DOES: Puts an object to sleep that is far off the screen, or takes it away.
 * HOW: Only where the map has more objects than records: 4 or more on a map with fights,
 * 10 or more on others. Not for one with bit 6 of $44, not while an event runs, not for
 * the one at $3A. Far off is 64 dots beyond the left or upper edge, or from 320 across and
 * 288 down. Such an object gets 1 in $43, so that its record may be filled with another; one
 * with $32 set goes away for good.
 * WAITS: no.
 * Entry: x the record's offset. Exit: nothing.
 */
void ObjectLeaveScreen(u16 who)
{
    enum { ENEMY_RECORDS = 3, OTHER_RECORDS = 9 };
    enum { RIGHT_END = 0x140, LOWER_END = 0x120, BEFORE_EDGE = 0xFFC0 };

    if ((rd8(object_place_flags + who) & 0x40) || rd8(event_state) != 0 || who == rd16(event_object)) {
        return;
    }
    u8 places = rd8(place_count);
    if (places <= (rd8(map_has_fights) & 0x80 ? ENEMY_RECORDS : OTHER_RECORDS)) {
        return;
    }

    wr8(object_asleep + who, 0);
    u16 across = rd16(object_screen_x + who);
    if (across < RIGHT_END || across >= BEFORE_EDGE) {
        u16 down = rd16(object_screen_y + who);
        if (down < LOWER_END || down >= BEFORE_EDGE) {
            return;
        }
    }
    if (rd8(object_leaves_for_good + who) != 0) {
        wr8(object_state + who, 0);
        wr8(object_leaves_for_good + who, 0);
    } else {
        wr8(object_asleep + who, 1);
    }
}
