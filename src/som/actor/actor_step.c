/* What every actor of bank C2 does each frame: its movement, its height, and the small actors' turn. */
#include "som.h"

/*
 * @routine C2:11F4 ActorStep
 * WHAT IT DOES: Moves an actor for one frame, unless something holds it still.
 * HOW: An actor with bit 0 of its flags rises and falls first. Then its movement routine is run through the
 * address in its record. That is left out while bit 0 of $CFFF is set, while the text wants the window's map
 * sent, while the byte at $60 of the record is $C0, and when the address is 0.
 * WAITS: no.
 * Entry: self, the actor's record. Exit: nothing.
 */
void ActorStep(u16 self)
{
    u16 routine;

    if (rd16(actor_flags + self) & 0x0001) {
        ActorFall(self);
    }
    if (rd16(actors_halted) & 0x0001) {
        return;
    }
    if (rd16(text_status) & 0x0040) {
        return;
    }
    if ((rd16(actor_effect + self) & 0x00FF) == 0x00C0) {
        return;
    }
    routine = rd16(actor_move_routine + self);
    if (routine == 0) {
        return;
    }
    wr16(actor_script, routine);
    ActorMovementJump(rd16(actor_script), self);
}

/*
 * @routine C2:1226 ActorFall
 * WHAT IT DOES: Moves an actor up or down through the air and lets gravity work on its speed.
 * HOW: Height and speed are 32 bits, the upper half whole dots. Below the ground both become 0. The pull is
 * added to the speed afterwards, also on the ground.
 * WAITS: no.
 * Entry: self, the actor's record. Exit: nothing.
 */
void ActorFall(u16 self)
{
    bool carry = false;
    u16 value;

    value = rd16(actor_rise_part + self);
    value = add16(value, rd16(actor_altitude_part + self), &carry);
    wr16(actor_altitude_part + self, value);
    value = rd16(actor_rise + self);
    value = add16(value, rd16(actor_altitude + self), &carry);
    wr16(actor_altitude + self, value);
    if (value & 0x8000) {
        wr16(actor_altitude_part + self, 0);
        wr16(actor_altitude + self, 0);
        wr16(actor_rise_part + self, 0);
        wr16(actor_rise + self, 0);
    }
    carry = false;
    value = rd16(actor_rise_part + self);
    wr16(actor_rise_part + self, add16(value, rd16(leap_pull_part), &carry));
    value = rd16(actor_rise + self);
    wr16(actor_rise + self, add16(value, rd16(leap_pull), &carry));
}

/*
 * @routine C2:133F ActorStepBetween
 * WHAT IT DOES: Moves and draws those of the nine actors that are in use, each every second time, so that
 * they flicker instead of taking sprites from the others.
 * HOW: The word at $8C of a record is 0 for an actor this routine leaves alone; its bit 1 is turned over at
 * each call and the actor is handled when it comes out set. While bit 6 of $ED is set all are handled and
 * nothing is turned over. The number of the next free sprite is taken from the sprite table's offset and put
 * back after.
 * WAITS: no.
 * Entry: nothing. Exit: 9, the count of actors.
 */
u8 ActorStepBetween(void)
{
    enum { FIRST_RECORD = 0xE600, ACTORS = 9 };

    wr16(actor_next_sprite, rd16(actor_step_flags) >> 2);
    wr16(unread_sprite_high_place, rd16(actor_hit_by));
    wr16(unread_sprite_constant, 0x0080);
    for (u16 number = 0; number != ACTORS; number++) {
        u16 self = (u16)(FIRST_RECORD + (number << 9));

        wr16(actor_now, self);
        if (rd16(actor_every_other_frame + self) == 0) {
            continue;
        }
        if (!(rd16(map_has_fights) & 0x0040)) {
            u16 turn = rd16(actor_every_other_frame + self) ^ 0x0002;

            wr16(actor_every_other_frame + self, turn);
            if (!(turn & 0x0002)) {
                continue;
            }
        }
        ActorStep(self);
        ActorShow();
    }
    wr16(actor_step_flags, (u16)(rd16(actor_next_sprite) << 2));
    wr16(unread_actors_drawn_mark, 1);
    return ACTORS;
}
