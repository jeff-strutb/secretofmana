/* An effect that begins on an actor: what the actor was at is put aside. */
#include "som.h"

/*
 * @routine C2:B49C EffectBeginOnTarget
 * WHAT IT DOES: Begins the effect of a thing that was used on an actor.
 * HOW: The thing's row in the table at $D0:4157 gives the colours, the list of pictures and the script. The
 * actor's act, colour cycles, target and speeds are kept in $E122 to $E135, from where they come back
 * when the effect is over; then they are cleared, and the picture starts where the actor stands. 1 in $E118
 * tells the end that this was a thing and no spell.
 * WAITS: no.
 * Entry: 16 times the number of the thing, the actor's record. Exit: nothing.
 */
void EffectBeginOnTarget(u16 thing, u16 who)
{
    enum { ON_TARGET = 0xC0, HELD_BY_EFFECT = 0x40 };

    wr8(object_effect_colours + who, rd8(item_effect_colours + thing));
    wr8(object_effect + who, ON_TARGET);
    wr8(second_shot_x + who, rd8(object_deed + who));
    wr8(second_shot_x + 1 + who, rd8(object_steps_away + who));
    wr8(object_deed + who, HELD_BY_EFFECT);
    wr8(object_held_motion + who, 0);
    wr8(object_steps_away + who, 0);
    wr8(object_frame_time + who, 0);
    wr8(object_new_frame + who, 0);
    wr8(object_held_shift + who, 0);
    wr8(object_held_pieces + who, 0);

    wr16(object_part_cycle_kept + who, rd16(part_cycle_flags + who));
    wr16(second_shot_wait + who, rd16(part_cycle_last + who));
    wr16(second_shot_y + who, rd16(object_target + who));
    wr16(third_shot_wait + who, rd16(object_speed_x + who));
    wr16(second_shot_heading + who, rd16(object_rise + who));
    wr16(object_effect_script + who, rd16(item_effect_script + thing));
    wr16(object_held_list + who, rd16(item_effect_frames + thing));
    wr16(part_cycle_flags + who, 0);
    wr16(object_speed_x + who, 0);
    wr16(object_rise + who, 0);
    wr16(object_free_y + who, 0);
    wr16(object_free_speed_x + who, 0);
    wr16(object_free_pause + who, 0);
    wr16(object_free_x + who, 1);
}
