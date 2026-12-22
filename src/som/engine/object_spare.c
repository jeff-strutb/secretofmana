/* Records of objects: clearing one, finding a spare one and copying one. */
#include "som.h"

/*
 * @routine C2:A2E8 ObjectClearRecord
 * WHAT IT DOES: Clears what an object's record holds of movement, counts and marks.
 * HOW: Goes through a list of words of the record; the last store sets $E030, the
 * animation now running, to $FF, so that the next one counts as new.
 * WAITS: no.
 * Entry: the object's record. Exit: nothing.
 */
void ObjectClearRecord(u16 x)
{
    static const u32 cleared[] = {
        object_speed_x, object_rise, object_stun, object_facing, object_frame_time, object_unread_word, object_script_next, object_script_start, hero_charge_step,
        object_deed, hero_unread_number, object_screen_x, object_screen_y, object_player, object_detour_and_hits, object_animated, object_pace, object_unread_byte,
        object_forced_frame, object_event_waits, object_place_flags, object_lift + 1, object_ground, object_tile_calls, object_tile, object_near_marks, object_gaps_first,
        object_sides_first, object_gaps_second + 1, object_gaps_third, object_sides_third, object_effect, object_body_pieces, palette_cycle_flags, part_cycle_flags, object_spell_waits
    };
    for (unsigned i = 0; i < sizeof cleared / sizeof cleared[0]; i++) {
        wr16(cleared[i] + x, 0);
    }
    wr16(object_animated + x, 0x00FF);
}

/*
 * @routine C2:A360 ObjectFindSpare
 * WHAT IT DOES: Looks for a record another object can be put in.
 * HOW: Only while bit 7 of $ED is set. Goes through the three records after the heroes,
 * from the last. One is spare if it is not in use, or if its object, not the asking one,
 * is more than 32 dots outside the screen.
 * WAITS: no.
 * Entry: a value nobody uses, the asking object's record, a value to hand on. Exit: the
 * spare record, with true; or false. The third value is bit 6 of $ED before the first
 * record is passed over, false after it.
 */
struct r_y16_c_v ObjectFindSpare(u8 a, u16 x, u16 y)
{
    enum { FIRST = 0x600, LAST = 0xA00, RECORD_SIZE = 0x200 };
    (void)a;
    u8 mode = rd8(map_has_fights);
    bool v = mode & 0x40;
    if (!(mode & 0x80)) {
        return (struct r_y16_c_v){ y, false, v };
    }
    for (y = LAST; y >= FIRST; y = (u16)(y - RECORD_SIZE)) {
        if (rd8(object_state + y) == 0) {
            return (struct r_y16_c_v){ y, true, v };
        }
        wr16(scratch_a, x);
        if (y != rd16(scratch_a)) {
            u16 across = rd16(object_screen_x + y);
            if (across >= 0x120 && across < 0xFFE0) {
                return (struct r_y16_c_v){ y, true, v };
            }
            u16 down = rd16(object_screen_y + y);
            if (down >= 0x100 && down < 0xFFE0) {
                return (struct r_y16_c_v){ y, true, v };
            }
        }
        v = false;
    }
    return (struct r_y16_c_v){ y, false, v };
}

/*
 * @routine C2:A39F ObjectCopyRecord
 * WHAT IT DOES: Makes a second object like the first.
 * HOW: Copies the record of 512 bytes except the places its pictures are sent to ($6C to
 * $6F) and its tile words ($86 to $8B). Of the last byte left out the high half is
 * copied, which is priority and flips. Then the copy's counts and colour movements are
 * put to rest.
 * WAITS: no.
 * Entry: the object's record, the record of the copy. Exit: the record of the copy.
 */
u16 ObjectCopyRecord(u16 x, u16 y)
{
    enum { PART_1 = 0x000, PART_1_SIZE = 0x6C, PART_2 = 0x070, PART_2_SIZE = 0x16,
           PART_3 = 0x08C, PART_3_SIZE = 0x174 };
    u16 from = x | 0xE000;
    u16 to = y | 0xE000;

    move_up(AT(0x7E, to + PART_1), AT(0x7E, from + PART_1), PART_1_SIZE);
    move_up(AT(0x7E, to + PART_2), AT(0x7E, from + PART_2), PART_2_SIZE);
    move_up(AT(0x7E, to + PART_3), AT(0x7E, from + PART_3), PART_3_SIZE);

    wr8(scratch_a, rd8(object_body_tile + 1 + x) & 0xF0);
    u8 look = rd8(object_body_tile + 1 + y) & 0x0F;
    look |= rd8(scratch_a);
    wr8(object_body_tile + 1 + y, look);
    wr8(object_animated + y, 0xFF);
    wr8(part_cycle_flags + y, 0);
    wr8(palette_cycle_flags + y, 0);
    wr8(object_body_pieces + y, 0);
    wr8(object_held_pieces + y, 0);
    wr8(object_deed + y, 0);
    wr8(object_stun + y, 0);
    wr8(object_order_done + y, 0);
    wr8(object_walk_length + y, 0);
    return y;
}
