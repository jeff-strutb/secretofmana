/* The show in which Flammie comes down from the sky: from the first black screen to the last fade. */
#include "mode7/flammie.h"

#include "audio/orders.h"
#include "mode7/flammie_parts.h"
#include "system/frame.h"
#include "video/video.h"

enum {
    SKY_STEP = 16,              /* lines the sky moves down in a frame at first */
    FRAMES_A_SPEED = 3,         /* frames before the climb gets slower by a line */
    SIZE_STEPS = 4,             /* frames in which Flammie becomes twice as large */
    TURN_STEPS = 72             /* a whole turn, five degrees each */
};

static KEEP struct {
    u16 sky;                    /* its colour */
    int climbed;                /* lines */
    int speed, frames;          /* lines a frame, and the frames left before it falls */
    int angle;
    u16 size;                   /* 1 for a dot */
    u16 doubled;                /* the size at the last doubling */
    int size_step;              /* frames since then */
    s16 scroll_down;
    int fade;                   /* frames of the fade */
} show;

static void set_middle(s16 place)
{
    picture.ground.centre_x = place;
    picture.ground.centre_y = place;
}

/* The turned layer with nothing round it, its picture out of sight below. */
static void set_up_screen(void)
{
    video_screen(SCREEN_GLOBE);
    video_plain();
    video_sums(0);
    video_line_colours_clear();
    picture.dark = true;
    picture.add_sub_screen = false;
    picture.direct_colours = false;
    picture.mosaic = 1;
    picture.mosaic_layers = 0;
    picture.fixed_colour = 0;
    picture.main = SHOW_1;                  /* the sprites are still those of the map */
    picture.sub = 0;
    picture.window_main = 0;
    picture.window_sub = 0;
    picture.ground.outside = 1;
    picture.ground.flip_x = false;
    picture.ground.flip_y = false;
    picture.ground.a = 0x100;
    picture.ground.b = 0;
    picture.ground.c = 0;
    picture.ground.d = 0x100;
    picture.ground.x = 0;
    picture.ground.y = -257;
    set_middle(0);
}

/* The black goes out at the bottom while the sky comes in from above. */
static void climb_into_sky(void)
{
    FlightFlammieSkyLines(show.climbed, show.sky);
    FlightFlammieSendSprites();
    picture.main = SHOW_1 | SHOW_SPRITES;
    show.climbed += SKY_STEP;
    FlightFlammieDrawSky(show.climbed);
}

/* The climb goes on past the clouds, slower by a line every three frames. True when it goes by a line a frame. */
static bool slow_down(void)
{
    FlightFlammieSendSprites();
    show.climbed += show.speed;
    if (--show.frames == 0) {
        show.frames = FRAMES_A_SPEED;
        show.speed--;
    }
    FlightFlammieDrawSky(show.climbed);
    return show.speed == 1;
}

/* Flammie is a dot in the sun. */
static void appear(void)
{
    FlightFlammieSendSprites();
    picture.ground.x = -180;
    show.scroll_down = -39;
    picture.ground.y = show.scroll_down;
    set_middle(0xFF);
    show.angle = 48;
    show.size = 1;
    show.doubled = 1;
    show.size_step = 0;
    FlightFlammieSetMatrix(show.angle, show.size);
    show.climbed++;
    FlightFlammieDrawSky(show.climbed);
}

/* Flammie spins out of the sun, twice as large every four frames. True when the size has left its 16 bits. */
static bool come_closer(void)
{
    FlightFlammieSendSprites();
    picture.ground.y = show.scroll_down--;
    set_middle(0x10);
    FlightFlammieSetMatrix(show.angle, show.size);
    show.angle = show.angle > 0 ? show.angle - 1 : TURN_STEPS - 1;

    /* the size of the next frame lies between one doubling and the next */
    show.size = (u16)(show.doubled + show.doubled * show.size_step / SIZE_STEPS);
    show.climbed++;
    if (++show.size_step == SIZE_STEPS) {
        show.doubled = (u16)(show.doubled << 1);
        show.size_step = 0;
    }
    FlightFlammieDrawSky(show.climbed);
    return show.doubled == 0;
}

/*
 * @routine C6:45BA FlightFlammieFadeOut
 * WHAT IT DOES: Fades the screen to black: two frames more, then a step a frame. True with the last one.
 */
static bool fade_out(void)
{
    enum { FULL = 15, FRAMES = 17 };

    show.fade++;
    int brightness = FRAMES - show.fade;
    picture.brightness = (u8)(brightness < FULL ? brightness : FULL);
    return show.fade == FRAMES;
}

/*
 * @routine C6:4000 FlightFlammieArrives
 * @routine C6:4028 FlightFlammieShow
 * @routine C6:459C FlightFlammieWaitFrame
 * @routine C6:45A9 FlightFlammieWaitColors
 * WHAT IT DOES: The show in which Flammie comes spinning out of the sun: the view climbs from a black screen into the sky,
 * past clouds, up to the sun; there Flammie appears as a dot and comes closer, until the picture fades to black.
 * HOW: 16 lines a frame up to 224, then slower, a line less every three frames, down to 2, at last 1 a frame. The sprites
 * drawn in one frame are seen in the next.
 */
Progress FlightFlammieArrives(void)
{
    enum { BEGIN, LOADED, LIGHTS, CLIMBS, IN_SKY, SLOWS, APPEARS, COMES_CLOSER, FADES };
    enum { SONG = 0x28, ECHO = 14, FULL_VOLUME = 15 };
    static KEEP Step step;
    static KEEP FrameEnd end_before;

    switch (step_at(&step)) {
    case BEGIN:
        end_before = frame_end_set(FRAME_END_NONE);
        set_up_screen();
        show.sky = FlightFlammieLoadPictures();
        step_to(&step, LOADED);
        break;
    case LOADED:
        show.climbed = 0;
        FlightFlammieSkyLines(show.climbed, show.sky);
        SoundPlaySong(SONG, 0, ECHO, FULL_VOLUME, FULL_VOLUME);
        step_to(&step, LIGHTS);
        break;
    case LIGHTS:
        picture.dark = false;
        picture.brightness = 15;
        FlightFlammieDrawSky(show.climbed);
        step_to(&step, CLIMBS);
        break;
    case CLIMBS:
        climb_into_sky();
        if (show.climbed == LINES)
            step_to(&step, IN_SKY);
        break;
    case IN_SKY:
        video_line_colours_clear();
        show.speed = SKY_STEP;
        show.frames = FRAMES_A_SPEED;
        step_to(&step, SLOWS);
        /* fallthrough */
    case SLOWS:
        if (slow_down())
            step_to(&step, APPEARS);
        break;
    case APPEARS:
        appear();
        step_to(&step, COMES_CLOSER);
        break;
    case COMES_CLOSER:
        if (come_closer()) {
            show.fade = 0;
            step_to(&step, FADES);
        }
        break;
    case FADES:
        if (fade_out()) {
            picture.ground.outside = 0;         /* no other screen sets it */
            frame_end_set(end_before);
            return step_end(&step);
        }
        break;
    }
    return WAITING;
}
