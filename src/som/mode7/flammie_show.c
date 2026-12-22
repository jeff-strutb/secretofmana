/* The show in which Flammie comes down from the sky: from the first black screen to the last fade. */
#include "som.h"

enum {
    SKY_STEP = 0x10,        /* lines the sky moves down in a frame at first */
    SCREEN_LINES = 0xE0,
    FRAMES_A_SPEED = 3,     /* frames before the climb gets slower by a line */
    TURN_STEPS = 0x48       /* a whole turn, five degrees each */
};

/* The registers of the Mode 7 layer take the low byte, then the high one. */
static void write_twice(u32 reg, u16 value)
{
    wr8(reg, LO(value));
    wr8(reg, HI(value));
}

static void set_up_screen(void)
{
    wr8(INIDISP, 0x8F);
    wr8(NMITIMEN, 0x01);
    wr8(HDMAEN, 0);
    wr8(OBSEL, 0x02);
    wr8(BGMODE, 7);
    wr8(MOSAIC, 0);
    write_twice(BG1HOFS, 0);
    write_twice(BG1VOFS, 0xFEFF);
    wr8(M7SEL, 0x80);
    write_twice(M7A, 0x0100);
    write_twice(M7B, 0);
    write_twice(M7C, 0);
    write_twice(M7D, 0x0100);
    write_twice(M7X, 0);
    write_twice(M7Y, 0);
    wr8(TM, 0x11);
    wr8(TS, 0);
    wr8(TMW, 0);
    wr8(TSW, 0);
    wr8(CGWSEL, 0);
    wr8(CGADSUB, 0);
    wr8(COLDATA, 0xE0);
}

/* Two line tables change color 0 on the way down the screen: one gives its number, one its value. */
static void set_up_line_tables(void)
{
    wr8(DMAP6, 0);
    wr8(BBAD6, LO(CGADD));
    wr16(A1T6L, PTR(flammie_sky_color_number_lines));
    wr8(A1B6, 0);
    wr8(DMAP7, 2);
    wr8(BBAD7, LO(CGDATA));
    wr16(A1T7L, PTR(flammie_sky_color_lines));
    wr8(A1B7, 0);
}

/* The black goes out at the bottom while the sky comes in from above. */
static void climb_into_sky(void)
{
    u8 climbed;

    do {
        FlightFlammieDrawSky();
        FlightFlammieWaitFrame();
        FlightFlammieSkyLines();
        FlightFlammieSendSprites();
        climbed = (u8)(rd8(flammie_sky_climbed) + SKY_STEP);
        wr8(flammie_sky_climbed, climbed);
    } while (climbed != SCREEN_LINES);

    FlightFlammieDrawSky();
    FlightFlammieWaitFrame();
    wr8(HDMAEN, 0);
    wr8(CGADD, 0);
    wr8(CGDATA, rd8(flammie_sky_color));
    wr8(CGDATA, rd8(flammie_sky_color + 1));
}

/* The climb goes on past the clouds, slower by a line every three frames. */
static void slow_down(void)
{
    wr8(flammie_climb_frames, FRAMES_A_SPEED);
    wr16(flammie_climb_speed, SKY_STEP);
    for (;;) {
        FlightFlammieSendSprites();
        u16 climbed = rd16(flammie_sky_climbed);
        wr16(flammie_sky_climbed, (u16)(climbed + rd16(flammie_climb_speed)));
        if (dec8(flammie_climb_frames) == 0) {
            wr8(flammie_climb_frames, FRAMES_A_SPEED);
            dec8(flammie_climb_speed);
            if (rd8(flammie_climb_speed) == 1) {
                break;
            }
        }
        FlightFlammieDrawSky();
        FlightFlammieWaitFrame();
    }
    FlightFlammieDrawSky();
    FlightFlammieWaitFrame();
    FlightFlammieSendSprites();
}

/* The size of this frame lies between one doubling and the next: size + size * step / 4. */
static void find_size(void)
{
    wr16(flammie_scratch_number, rd16(flammie_size_doubled));
    wr8(flammie_scratch_factor + 1, rd8(flammie_size_step));
    FlightFlammieMultiply();

    u16 quarter = rd16(flammie_scratch_number);
    for (int i = 0; i < 2; i++) {
        u16 upper = rd16(flammie_scratch_factor);
        wr16(flammie_scratch_factor, upper >> 1);
        quarter = (u16)(quarter >> 1 | (upper & 1) << 15);
    }
    u16 size = (u16)(quarter + rd16(flammie_size_doubled));
    wr16(flammie_size_across, size);
    wr16(flammie_size_down, size);
}

/* Flammie spins out of the sun, twice as large every four frames, until the size leaves its 16 bits. */
static void come_closer(void)
{
    write_twice(BG1HOFS, 0xFF4C);
    wr8(flammie_scroll_down, 0xD9);
    write_twice(BG1VOFS, 0xFFD9);
    write_twice(M7X, 0x00FF);
    write_twice(M7Y, 0x00FF);
    wr8(flammie_angle, 0x30);
    wr16(flammie_size_across, 1);
    wr16(flammie_size_down, 1);
    wr16(flammie_size_doubled, 1);
    FlightFlammieSetMatrix();
    inc16(flammie_sky_climbed);
    wr8(flammie_size_step, 0);

    do {
        FlightFlammieDrawSky();
        FlightFlammieWaitFrame();
        FlightFlammieSendSprites();
        write_twice(BG1VOFS, W(0xFF, rd8(flammie_scroll_down)));
        dec8(flammie_scroll_down);
        write_twice(M7X, 0x0010);
        write_twice(M7Y, 0x0010);
        FlightFlammieSetMatrix();
        if (dec8(flammie_angle) & 0x80) {
            wr8(flammie_angle, TURN_STEPS - 1);
        }
        find_size();
        inc16(flammie_sky_climbed);
        inc8(flammie_size_step);
        if (rd8(flammie_size_step) >= 4) {
            wr16(flammie_size_doubled, (u16)(rd16(flammie_size_doubled) << 1));
            wr8(flammie_size_step, 0);
        }
    } while (rd16(flammie_size_doubled) != 0);
}

/*
 * @routine C6:4000 FlightFlammieArrives
 * WHAT IT DOES: Plays the show in which Flammie comes spinning out of the sun, and keeps the map's variables.
 * HOW: Copies the $30 bytes from $20 on to $1040, plays the show, and copies them back.
 * WAITS: for the vertical blank, many times, in the show.
 * Entry: nothing. Exit: nothing.
 */
void FlightFlammieArrives(void)
{
    enum { KEPT_BYTES = 0x30 };

    move_up(flammie_kept_page, flammie_sprite_column, KEPT_BYTES);
    FlightFlammieShow();
    move_up(flammie_sprite_column, flammie_kept_page, KEPT_BYTES);
}

/*
 * @routine C6:4028 FlightFlammieShow
 * WHAT IT DOES: The show itself: the view climbs from a black screen into the sky, past clouds, up to the
 * sun; there Flammie appears as a dot and comes closer, spinning, until the picture fades to black.
 * HOW: Sets Mode 7 with the picture out of sight below, the pictures and colors, and two line tables for
 * color 0.
 * $4A counts the lines climbed: 16 a frame up to 224, then slower, a line less every three frames,
 * down to 2, at last 1 a frame. Flammie's size at $46 doubles every four frames with three steps
 * between; when it leaves its 16 bits the show is over. The picture turns by 5 degrees a frame about
 * its middle ($10, $10), and moves down with the sun. $48 has the color of the sky.
 * WAITS: for the vertical blank in every frame.
 * Entry: nothing. Exit: nothing.
 */
void FlightFlammieShow(void)
{
    set_up_screen();
    FlightFlammieLoadPictures();
    set_up_line_tables();
    wr8(flammie_sky_climbed, 0);
    wr8(flammie_sky_climbed + 1, 0);
    FlightFlammieSkyLines();
    wr16(sound_order, 0x2801);
    wr16(sound_order + 2, 0xFF0E);
    SoundOrderDoor();
    FlightFlammieWaitFrame();
    wr8(HDMAEN, 0xC0);
    wr8(INIDISP, 0x0F);

    climb_into_sky();
    slow_down();
    come_closer();
    FlightFlammieFadeOut();
}

/*
 * @routine C6:45BA FlightFlammieFadeOut
 * WHAT IT DOES: Fades the screen to black.
 * HOW: After two frames more, takes the brightness down from 15 to 0, one step a frame.
 * WAITS: for the vertical blank, 17 times.
 * Entry: nothing. Exit: nothing.
 */
void FlightFlammieFadeOut(void)
{
    FlightFlammieWaitFrame();
    FlightFlammieWaitFrame();
    wr8(INIDISP, 0x0F);
    for (int brightness = 0x0E; brightness >= 0; brightness--) {
        FlightFlammieWaitFrame();
        wr8(INIDISP, (u8)brightness);
    }
}
