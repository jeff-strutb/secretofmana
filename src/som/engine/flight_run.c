/* The flight over the world: its start, its loop, and what each frame does besides steering. */
#include "som.h"

/* Bits of $F2: how the ground is seen, and the fade between the two views. */
enum {
    VIEW_DARKENS = 0x01,
    VIEW_BRIGHTENS = 0x02,
    VIEW_FADES = VIEW_DARKENS | VIEW_BRIGHTENS,
    VIEW_FROM_ABOVE = 0x80
};

/* New presses at $CC. */
enum {
    PRESS_START = 0x01,
    PRESS_SELECT = 0x02,
    PRESS_R = 0x10,
    PRESS_L = 0x20
};

/* Clears bits of a place and tells whether any of them was set. */
static bool take_bits(u32 at, u8 bits)
{
    u8 value = rd8(at);
    wr8(at, (u8)(value & ~bits));
    return (value & bits) != 0;
}

/*
 * @routine C0:8038 FlightStartFromMap
 * WHAT IT DOES: Takes off from a map: begins the flight over the world.
 * HOW: Moves the place in the world kept at $128 and $12A to somewhere near the
 * heroes, by a number that changes each time, and starts the flight.
 * WAITS: as the flight does.
 * Entry: c a carry that is added to that number. Exit: does not return.
 */
void FlightStartFromMap(bool c)
{
    FlightHoverPlace(c);
    FlightRun();
}

/*
 * @routine C0:803C FlightRun
 * WHAT IT DOES: The flight's main loop: sets everything up, then one pass a frame until a
 * landing goes elsewhere.
 * HOW: The stack starts afresh. After two whole frames the vertical blank, the
 * line interrupt and the pads are switched on. A pass does the fades, steers,
 * lays out the ground, draws the flyer and the other sprites and reads the
 * pads. Then $81 at $EC tells the vertical blank that a frame is ready.
 * WAITS: for two vertical blanks at the start, then in each pass until the
 * vertical blank has shown the frame (bit 0 of $EC).
 * Entry: nothing. Exit: does not return.
 */
void FlightRun(void)
{
    stack_switch(0x01FF);
    ScreenSwitchOff();
    u16 kept = FlightSetUp();
    wr8(BGMODE, 7);
    for (int frames = 2; frames != 0; frames--) {
        while (!(rd8(RDNMI) & 0x80)) {
        }
        while (rd8(RDNMI) & 0x80) {
        }
    }
    wr8(NMITIMEN, 0xB1);
    for (;;) {
        kept = ScreenEffectsStep(kept);
        FlightSteer(kept);
        FlightMapFetch();
        FlightMakeGround();
        FlightShadowDraw();
        FlightDrawFlyer();
        FlightCompassDraw();
        FlightReadPads();
        FlightFadeView();
        kept = FlightEachFrame();
        wr8(blank_wanted, 0x81);
        while (rd8(blank_wanted) & 1) {
        }
    }
}

/*
 * @routine C0:8093 FlightEachFrame
 * WHAT IT DOES: Goes on with the moving pictures of the ground, with the spin of a landing
 * or a take-off, and starts a sound that belongs to the flight.
 * HOW: The next $80 bytes of the four moving pictures are chosen for the vertical
 * blank ($A2 from, $A4 to), and in two of the flight's shows also $40 bytes of the
 * ground that comes out of the mist ($92, $94). At $FE bit 7 is a landing and
 * bit 6 the way back up, with a count of 64 frames below them; the view turns by
 * 16 a frame, one way or the other. A landing that is over enters the map; the
 * way up ends with a press of L made up, which asks for the other view. With bit
 * 6 of $E3 sound $16 starts in the first frame of every 512.
 * WAITS: no.
 * Entry: nothing. Exit: a the last word worked with, of which only the high byte
 * goes on into the next pass.
 */
u16 FlightEachFrame(void)
{
    enum { DOWN = 0x80, UP = 0x40, COUNT = 0x3F, TURN = 16 };

    u16 word = (u16)(rd16(film_from_or_corner_x) + 0x80) | 0xF000;
    wr16(film_from_or_corner_x, word);
    word = (u16)((word & 0x3FF) + 0x2C00);
    wr16(second_row_or_film_to, word);
    if (rd8(flight_kind) & 6) {
        word = ((u16)(rd16(picture_part_from) + 0x40) & 0x3FF) | 0xEC00;
        wr16(picture_part_from, word);
        word = (u16)((word & 0x3FF) + 0x2800);
        wr16(flight_mist_to, word);
    }

    u8 spin = rd8(flight_spin);
    if (spin & DOWN) {
        word = (u16)(rd16(flight_heading) + TURN) & 0x3FF;
        wr16(flight_heading, word);
        spin = (u8)(rd8(flight_spin) + 1);
        wr8(flight_spin, spin);
        if ((spin & COUNT) == 0) {
            wr8(flight_spin, 0);
            wr8(flight_window_state, 0);
            wr8(flight_height, 0x44);
            wr8(screen_effects, 0);
            FlightEnterMap();
        }
        return word;
    }
    if (spin & UP) {
        word = (u16)(rd16(flight_heading) - TURN) & 0x3FF;
        wr16(flight_heading, word);
        spin = (u8)(rd8(flight_spin) - 1);
        wr8(flight_spin, spin);
        if ((spin & COUNT) == 0) {
            wr8(flight_spin, 0);
            set8(pads_pressed, PRESS_L);
            word = (u16)(rd16(flight_heading) - TURN) & 0x3FF;
            wr16(flight_heading, word);
        }
        return word;
    }

    if ((rd8(flight_kind) & 0x40) && !(rd8(frame_counter + 1) & 1) && rd8(frame_counter) == 0) {
        wr8(sound_order + 1, 0x16);
        wr8(sound_order, 2);
        wr8(sound_order + 2, 0);
        wr8(sound_order + 3, rd8(frame_counter + 1));
        SoundOrderDoor();
    }
    return word;
}

/*
 * @routine C0:8272 FlightFadeView
 * WHAT IT DOES: Fades between the slanted view of the ground and the one from above, and
 * keeps a line effect's list in step with the height.
 * HOW: The brightness is at $51. It falls by 2 a frame; below 0 the view is
 * exchanged, the brightening begins and the flyer's parts are put to
 * their places at once. It rises by 1 a frame, and at 16 the fade is over
 * and the mosaic is switched off. Without a fade the height at $F8 gives a
 * number of lines in the list at $0F00: an eighth of what it lacks to $E0,
 * half as much again, plus 8.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FlightFadeView(void)
{
    u8 fade = rd8(flight_view) & VIEW_FADES;
    if (fade == 0) {
        u8 lines = (u8)((u8)(rd8(flight_height) + 0x1F) ^ 0xFF) >> 3;
        wr8(scratch_a, lines);
        wr8(enemy_tiles_6_or_haze_head + 4, (u8)((lines >> 1) + rd8(scratch_a) + 8));
        return;
    }
    u8 brightness = rd8(strike_bit_or_brightness);
    if (fade & VIEW_DARKENS) {
        if (brightness >= 2) {
            wr8(strike_bit_or_brightness, (u8)(brightness - 2));
            return;
        }
        u8 view = rd8(flight_view) ^ (VIEW_FROM_ABOVE | VIEW_FADES);
        wr8(flight_view, view);
        if (view & rd8(hero_change_turn) & 0x80) {
            clear8(hero_change_turn, 0x80);
        }
        FlightPlaceParts();
        return;
    }
    brightness++;
    if (brightness < 16) {
        wr8(strike_bit_or_brightness, brightness);
        return;
    }
    wr8(flight_view, rd8(flight_view) ^ VIEW_BRIGHTENS);
    wr8(MOSAIC, 0);
}

/*
 * @routine C0:82C4 FlightSetUp
 * WHAT IT DOES: Puts everything in order for a flight: the direct page, the screen
 * registers, the ground, the creature, the pictures, the music and the fade in.
 * HOW: Clears $02 to $CF, so that $D0 and up carry over what the map and the
 * flight share, and sets the start of each part. The line interrupt is asked for at
 * line $60, dot $84.
 * WAITS: no, except for what the sound program does.
 * Entry: nothing. Exit: a as setting up the creature left it; only its high byte
 * is kept.
 */
u16 FlightSetUp(void)
{
    FlightCompassLoad();
    for (u8 at = 0xCE; at != 0; at -= 2) {
        wr16(DP(scratch_a, at), 0);
    }
    wr16(map_wrap_height, 0x2000);
    wr8(BG12NBA, 0x44);
    wr8(BG1SC, 0x51);
    wr8(BG2SC, 0x59);
    wr16(boss_flags, 0x8024);
    wr8(flight_slowness_or_shake_x, 0xFF);
    set16(frame_counter + 1, 1);
    wr16(second_row_or_film_to, 0x2C00);
    wr16(film_from_or_corner_x, 0xF000);
    wr16(picture_part_from, 0xEC00);
    wr16(flight_mist_to, 0x2800);
    wr8(HTIMEL, 0x84);
    wr8(HTIMEH, 0);
    wr8(VTIMEL, 0x60);
    wr8(VTIMEH, 0);
    FlightBeginShow();
    FlightPlaceHorizon();
    FlightSetUpGround();
    FlightHazeSetUp();
    FlightLoadPictures();
    FlightMapFillPicture();
    u16 kept = FlightCreatureSetUp();
    FlightSetInterrupts();
    FlightShadowSetUp();
    ScreenFadeFromTo(0x0F00, 0x0401);
    FlightMusicStart();
    return kept;
}

/*
 * @routine C0:8350 FlightSetInterrupts
 * WHAT IT DOES: Makes the flight's own routines the ones for the vertical blank and for
 * the line interrupt.
 * HOW: Copies two far jumps of 4 bytes to $0100 and $0104, where the processor's
 * vectors lead.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FlightSetInterrupts(void)
{
    for (int i = 7; i >= 0; i--) {
        wr8(vertical_blank_jump + (u32)i, rd8(flight_interrupt_jumps + (u32)i));
    }
}

/*
 * @routine C0:8366 FlightSetUpGround
 * WHAT IT DOES: Sets up the ground's scrolling, the mixing of colours for the haze, and the
 * tables that change registers from line to line.
 * HOW: Notes which column ($70) and row ($72) of the map are in the middle. The
 * first entries of the matrix tables get a scale of 0, or $7F00 for the ones
 * at $1000 and $1400.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FlightSetUpGround(void)
{
    wr16(flight_tile_x, rd16(world_x) & 0xFFF8);
    wr16(flight_tile_y, rd16(world_y) & 0xFFF8);
    FlightScrollGround();
    wr8(CGWSEL, 0x02);
    wr8(CGADSUB, 0x21);
    wr8(colour_shift_mode, 0x21);
    wr8(COLDATA, 0xE0);
    wr8(TS, 0x02);
    FlightLineTablesSetUp();
    wr16(ground_sines, 0);
    wr16(ground_sines_negated, 0);
    wr16(ground_cosines, 0x7F00);
    wr16(ground_cosines_second, 0x7F00);
}

/*
 * @routine C0:83A8 FlightSteer
 * WHAT IT DOES: Moves the flight on by one frame, by the pad or by a show that plays.
 * HOW: With $8C set a show has the view. Otherwise, unless a landing or a way up
 * is under way or $BF forbids it, the height, the heading and the place change
 * by the pad and the buttons with a special meaning are looked at.
 * WAITS: no, except where a show ends or the map of the world is opened.
 * Entry: a whose high byte only is handed on. Exit: nothing.
 */
void FlightSteer(u16 a)
{
    if (rd8(second_x_tile_or_flight_show) != 0) {
        FlightShowStep();
        FlightScrollGround();
        return;
    }
    u8 spin = rd8(flight_spin) & 0xC0;
    if ((spin | rd8(arrival_plane_or_entering)) != 0) {
        return;
    }
    FlightClimbOrSink(a);
    FlightTurnByPad();
    FlightMove();
    FlightTakePresses();
    FlightScrollGround();
}

/*
 * @routine C0:8779 FlightTakePresses
 * WHAT IT DOES: Does what L, R and Start ask for in flight.
 * HOW: L or R ask for the other view, unless bit 7 of $BE forbids it. Select is
 * only forgotten. Start opens the map of the world; after it the flight starts
 * from its beginning.
 * WAITS: as the map of the world does.
 * Entry: nothing. Exit: nothing.
 */
void FlightTakePresses(void)
{
    if (take_bits(pads_pressed, PRESS_L | PRESS_R) && !(rd8(hero_change_turn) & 0x80)) {
        FlightAskOtherView(PRESS_L | PRESS_R);
    }
    (void)take_bits(pads_pressed, PRESS_SELECT);
    if (take_bits(pads_pressed, PRESS_START)) {
        MapGlobeShow();
        FlightHoverPushAway();
        FlightRun();
    }
}

/*
 * @routine C0:87A2 FlightAskOtherView
 * WHAT IT DOES: Changes between the slanted view and the one from above, if that can be done
 * now.
 * HOW: From above and below height $20 it is refused. While a fade still runs
 * the press is put back, to be looked at again in the next frame.
 * WAITS: no.
 * Entry: a not used. Exit: nothing.
 */
void FlightAskOtherView(u8 a)
{
    (void)a;
    if ((rd8(flight_view) & VIEW_FROM_ABOVE) && rd8(flight_height) < 0x20) {
        return;
    }
    if (rd8(flight_view) & VIEW_FADES) {
        set8(pads_pressed, PRESS_R);
    } else {
        FlightDarkenView();
    }
}

/*
 * @routine C0:87B7 FlightDarkenView
 * WHAT IT DOES: Begins the fade to the other view of the ground.
 * HOW: Sets the bit for darkening and a brightness of 14.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FlightDarkenView(void)
{
    set8(flight_view, VIEW_DARKENS);
    wr8(strike_bit_or_brightness, 14);
}
