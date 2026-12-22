/* What a press of A does for the heroes the players lead: starting to run. */
#include "som.h"

enum { BUTTON_A = 0x80 };
enum { RUNS = 0x01 };                       /* in $E063 */
enum { RUN_SPEED = 3, BACKWARD = 0x80 };    /* a speed: bit 7 for up or left */

/* One player: his new presses and what he holds go to $00 to $02 and come back from there. */
static void one_player(u32 character, u32 held, u32 pressed)
{
    u8 bits = rd8(character);
    if (bits == 0 || bits & 0x80) {
        return;
    }
    wr16(scratch_b, rd16(held));
    wr8(scratch_a, rd8(pressed));
    PlayerRunOne(W(bits & 6, 0));
    wr8(pressed, rd8(scratch_a));
    wr16(held, rd16(scratch_b));
}

/*
 * @routine C2:B665 PlayerRunAll
 * WHAT IT DOES: Looks for each of the three players whether his hero is to run.
 * HOW: A player whose byte is 0 or has bit 7 set is passed over. The bit of his character, 1, 2 or 4,
 * gives the hero's record.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void PlayerRunAll(void)
{
    one_player(player_hero_bits, pads_held, pads_pressed);
    one_player(player_hero_bits + 1, pads_held + 2, pads_pressed + 1);
    one_player(player_hero_bits + 2, pads_held + 4, pads_pressed + 2);
}

/*
 * @routine C2:B6CD PlayerRunOne
 * WHAT IT DOES: Lets a hero run if A was pressed, and takes away the buttons it cannot obey now.
 * HOW: A hero under one of the ailments $C160 of $E190 or under an effect keeps only the presses X and
 * Select, and nothing held. One that recharges, acts or is stunned stops running and loses A. Otherwise a
 * press of A is used up: a hero that has a speed keeps its directions and goes at 3 dots a frame, one that
 * stands runs the way it faces.
 * WAITS: no.
 * Entry: the hero's record; the new presses in $00, what is held in $01 and $02. Exit: the same places.
 */
void PlayerRunOne(u16 who)
{
    enum { X_AND_SELECT = 0x42 };

    if (rd16(actor_condition_now + who) & 0xC160 || rd8(object_effect + who) != 0) {
        clear8(scratch_a, (u8)~X_AND_SELECT);
        wr8(scratch_b, 0);
        wr8(scratch_c, 0);
        return;
    }
    u8 busy = rd8(object_recharge + who);
    busy |= rd8(object_deed + who);
    busy |= rd8(object_stun + who);
    if (busy != 0) {
        wr8(hero_run_and_figure + who, rd8(hero_run_and_figure + who) & 0xF0);
        clear8(scratch_a, BUTTON_A);
        clear8(scratch_b, BUTTON_A);
        return;
    }
    u8 pressed = rd8(scratch_a);
    wr8(scratch_a, (u8)(pressed & ~BUTTON_A));
    if (!(pressed & BUTTON_A)) {
        return;
    }
    u8 waits = rd8(hero_charge_step + who);
    waits |= rd8(hero_charge_level + who);
    if (waits != 0) {
        return;
    }

    set8(hero_run_and_figure + who, RUNS);
    wr8(object_animation + who, 2);
    u8 across = rd8(object_speed_x + who);
    if (across != 0) {
        wr8(object_speed_x + who, (across & BACKWARD) | RUN_SPEED);
    }
    u8 down = rd8(object_speed_y + who);
    if (down != 0) {
        down = (down & BACKWARD) | RUN_SPEED;
        wr8(object_speed_y + who, down);
    }
    if ((down | rd8(object_speed_x + who)) != 0) {
        return;
    }
    switch (rd8(object_facing + who)) {
    case 0:     /* up */
        down = BACKWARD | RUN_SPEED;
        break;
    case 1:     /* down */
        down = RUN_SPEED;
        break;
    case 2:
        across = RUN_SPEED;
        break;
    default:
        across = BACKWARD | RUN_SPEED;
        break;
    }
    wr8(object_speed_x + who, across);
    wr8(object_speed_y + who, down);
}
