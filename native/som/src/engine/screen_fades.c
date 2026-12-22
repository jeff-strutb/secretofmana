/* The screen's fades and flicker, the scrolling to the led hero, and the end of a colour over the picture. */
#include "engine/screen_fades.h"

#include "engine/map_scroll.h"
#include "system/state.h"
#include "video/video.h"
#include "video/view.h"

/*
 * @routine C0:8B36 ScreenFadeStart
 * WHAT IT DOES: Sets the pace of a fade and lets it begin.
 */
static void fade_to(int goal, int first, int pace)
{
    g.fade_goal = (u8)goal;
    g.fade_count = (u8)first;
    g.fade_pace = (u8)pace;
    g.screen_effects |= SCREEN_FADES;
}

/*
 * @routine C0:8B09 ScreenFadeOutFast
 */
void ScreenFadeOutFast(void) { fade_to(0, 1, 2); }

/*
 * @routine C0:8B16 ScreenFadeOut
 */
void ScreenFadeOut(void) { fade_to(0, 1, 4); }

/*
 * @routine C0:8B30 ScreenFadeFromTo
 */
void ScreenFadeFromTo(int from, int to, int first, int pace)
{
    g.screen_brightness = (u8)from;
    fade_to(to, first, pace);
}

/* One frame of a fade: a step of the brightness when the count runs out. */
static void fade_step(void)
{
    g.fade_count--;             /* a count of 0 goes round and takes 256 frames */
    if (g.fade_count != 0)
        return;
    g.fade_count = g.fade_pace;
    if (g.screen_brightness > g.fade_goal)
        g.screen_brightness--;
    else if (g.screen_brightness < g.fade_goal)
        g.screen_brightness++;
    if (g.screen_brightness == g.fade_goal)
        g.screen_effects &= (u8)~SCREEN_FADES;
}

/* One frame of the flicker: whether the screen is white in it. */
static bool flicker_step(void)
{
    enum { WHITE = 0x7FFF };
    bool over = false;

    if (g.flicker_step != 0) {
        g.flicker_step--;
        if (g.flicker_step == 0) {
            g.screen_effects &= (u8)~SCREEN_FLICKERS;
            over = true;
        }
    }
    picture.clip = NOWHERE;
    picture.prevent = NOWHERE;
    if (over || !(g.frame_counter & 1)) {
        picture.add_sub_screen = true;
        video_sums(g.map_colour_sums);
        picture.fixed_colour = 0;
        return false;
    }
    picture.add_sub_screen = false;
    video_sums(SHOW_1 | SHOW_2 | SHOW_3 | SHOW_4);
    picture.fixed_colour = WHITE;
    return true;
}

/* The middle of the screen, where the led hero shall stand: how far to scroll towards it from a place on the screen. */
static s16 step_to_middle(u8 place)
{
    enum { MIDDLE_FIRST = 0x7F, MIDDLE_END = 0x82, STEP = 2 };

    if (place < MIDDLE_FIRST)
        return -STEP;
    return place < MIDDLE_END ? 0 : STEP;
}

/* One frame of the scrolling to the led hero; it is over in the first frame that finds him in the middle. */
static void scroll_step(void)
{
    g.scroll_step_x = step_to_middle(view_side_of(g.led_hero->screen_x));
    g.scroll_step_y = step_to_middle((u8)g.led_hero->screen_y);
    if (g.scroll_step_x == 0 && g.scroll_step_y == 0) {
        g.screen_effects &= (u8)~SCREEN_TO_HERO;
        return;
    }
    MapScrollFirstLeads();
}

/*
 * @routine C0:8B5E ScreenEffectsStep
 * WHAT IT DOES: One frame of whatever the screen is doing: fading, flickering, scrolling to the led hero, or letting a colour
 * over the picture end.
 * HOW: In the frames between the white ones nothing after the flicker is done, and none after the scrolling.
 */
void ScreenEffectsStep(void)
{
    enum { EVERY_FOURTH = 3 };

    if (g.screen_effects & SCREEN_FADES)
        fade_step();
    if ((g.screen_effects & SCREEN_FLICKERS) && !flicker_step())
        return;
    if (g.screen_effects & SCREEN_TO_HERO) {
        scroll_step();
        return;
    }
    if (!(g.screen_effects & SCREEN_TINT_ENDS) || (g.frame_counter & EVERY_FOURTH) != 0)
        return;
    g.colour_end_count--;       /* a count of 0 goes round here too */
    if (g.colour_end_count != 0)
        return;
    g.screen_effects &= (u8)~SCREEN_TINT_ENDS;
    picture.sub = g.map_sub_screens;
    video_sums(g.map_colour_sums);
    picture.fixed_colour = 0;
}
