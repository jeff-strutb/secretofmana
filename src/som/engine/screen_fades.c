/* The screen's fades, mosaic and flashes, and the scrolling to the led hero. */
#include "som.h"

/* Bits of $E2: what is under way. */
enum {
    FADE = 0x01,
    MOSAIC_RUNS = 0x02,
    FLASH = 0x04,
    SCROLL_TO_HERO = 0x08,
    COLOUR_ENDS = 0x10
};

/*
 * @routine C0:8B09 ScreenFadeOutFast
 * WHAT IT DOES: Begins to fade the screen out quickly.
 * HOW: The goal is 0; the first step comes after one frame, then one every two.
 * WAITS: no.
 * Entry: nothing. Exit: y the numbers for the pace, $0201.
 */
u16 ScreenFadeOutFast(void)
{
    enum { PACE = 0x0201 };

    wr8(fade_goal, 0);
    ScreenFadeStart(PACE);
    return PACE;
}

/*
 * @routine C0:8B16 ScreenFadeOut
 * WHAT IT DOES: Begins to fade the screen out.
 * HOW: The goal is 0, with one step every four frames.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void ScreenFadeOut(void)
{
    wr8(fade_goal, 0);
    ScreenFadeStart(0x0401);
}

/*
 * @routine C0:8B23 ScreenFadeIn
 * WHAT IT DOES: Begins to fade the screen in from the brightness it has.
 * HOW: The goal is 15, with one step every four frames. Nothing is known to call it.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void ScreenFadeIn(void)
{
    wr8(fade_goal, 0x0F);
    ScreenFadeStart(0x0401);
}

/*
 * @routine C0:8B30 ScreenFadeFromTo
 * WHAT IT DOES: Begins a fade between two given brightnesses.
 * HOW: Notes both at $E6 and $E7 and goes on to the pace.
 * WAITS: no.
 * Entry: x the brightness now in the low byte and the goal in the high one; y the frames until
 * the first step in the low byte and between steps in the high one. Exit: nothing.
 */
void ScreenFadeFromTo(u16 x, u16 y)
{
    wr16(screen_brightness, x);
    ScreenFadeStart(y);
}

/*
 * @routine C0:8B36 ScreenFadeStart
 * WHAT IT DOES: Sets the pace of a fade and lets it begin.
 * HOW: The count goes to $E4, the pace to $E5, and bit 0 of $E2 is set.
 * WAITS: no.
 * Entry: y the frames until the first step in the low byte and between steps in
 * the high one. Exit: nothing.
 */
void ScreenFadeStart(u16 y)
{
    wr16(fade_count, y);
    set8(screen_effects, FADE);
}

/*
 * @routine C0:8B3D ScreenMosaicStart
 * WHAT IT DOES: Lets the picture dissolve into blocks, or come together out of them.
 * HOW: The count at $1057 starts at 0 for the one and at $80 for the other. Nothing
 * is known to call it.
 * WAITS: no.
 * Entry: c set for dissolving, clear for coming together. Exit: nothing.
 */
void ScreenMosaicStart(bool c)
{
    wr8(flicker_step, c ? 0x00 : 0x80);
    set8(screen_effects, MOSAIC_RUNS);
}

/*
 * @routine C0:8B4C ScreenFlashStart
 * WHAT IT DOES: Lets the screen flash white for 64 frames.
 * HOW: The count is at $1057, which the mosaic uses too; the brightness is
 * kept at $1058. Nothing is known to call it.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void ScreenFlashStart(void)
{
    wr8(flicker_step, 0x40);
    wr8(ground_cosines + 88, rd8(screen_brightness));
    set8(screen_effects, FLASH);
}

/* One frame of a fade: a step of the brightness when the count runs out. */
static void fade_step(void)
{
    if (dec8(fade_count) != 0) {
        return;
    }
    wr8(fade_count, rd8(fade_pace));
    u8 brightness = rd8(screen_brightness);
    if (brightness & 0x80) {
        brightness = 0;
    }
    u8 goal = rd8(fade_goal);
    if (brightness > goal) {
        brightness--;
    } else if (brightness < goal) {
        brightness++;
    }
    wr8(screen_brightness, brightness);
    if (brightness != rd8(fade_goal)) {
        return;
    }
    if (brightness == 0) {
        wr8(screen_brightness, 0x8F);
    }
    clear8(screen_effects, FADE);
}

/* One frame of the mosaic. True when it has ended, which leaves out this frame's flash. */
static bool mosaic_step(void)
{
    u8 count = rd8(flicker_step);
    u8 next = (u8)(count + 2);
    if (count >= 0xFE) {
        wr8(MOSAIC, rd8(map_mosaic));
        clear8(screen_effects, MOSAIC_RUNS);
        return true;
    }
    if (count < 0x80 && next >= 0x80) {
        clear8(screen_effects, MOSAIC_RUNS);
        return true;
    }
    wr8(flicker_step, next);
    if (next & 0x80) {
        next ^= 0xFF;
    }
    wr8(MOSAIC, ((next << 1) & 0xF0) | 0x07);
    return false;
}

/* One frame of the flash. True when the screen is white in this frame. */
static bool flash_step(void)
{
    bool over = false;
    if (rd8(flicker_step) != 0 && dec8(flicker_step) == 0) {
        clear8(screen_effects, FLASH);
        over = true;
    }
    if (over || !(rd8(frame_counter) & 1)) {
        wr8(CGWSEL, 0x02);
        wr8(CGADSUB, rd8(map_colour_sums));
        wr8(COLDATA, 0xE0);
        return false;
    }
    wr8(CGWSEL, 0);
    wr8(CGADSUB, 0x0F);
    wr8(COLDATA, 0xFF);
    return true;
}

/* The middle of the screen, where the led hero shall stand. */
enum {
    MIDDLE_FIRST = 0x7F,
    MIDDLE_END = 0x82
};

static bool in_the_middle(u8 place)
{
    return place >= MIDDLE_FIRST && place < MIDDLE_END;
}

/* Two dots towards the middle: 2, or $82 for the other way. */
static u8 step_to_middle(u8 place)
{
    return place < MIDDLE_FIRST ? 0x82 : 0x02;
}

/* One frame of the scrolling to the led hero. */
static u16 scroll_step(u16 a)
{
    u16 hero = rd16(led_hero);
    u8 across = rd8(object_screen_x + hero);
    wr8(scroll_step_x, 0);
    u8 down;
    if (in_the_middle(across)) {
        wr8(scroll_step_y, 0);
        down = rd8(object_screen_y + hero);
        if (in_the_middle(down)) {
            clear8(screen_effects, SCROLL_TO_HERO);
            return a;
        }
    } else {
        wr8(scroll_step_x, step_to_middle(across));
        down = rd8(object_screen_y + hero);
        wr8(scroll_step_y, 0);
    }
    if (!in_the_middle(down)) {
        wr8(scroll_step_y, step_to_middle(down));
    }
    return MapScrollFirstLeadsDoor(a);
}

/*
 * @routine C0:8B5E ScreenEffectsStep
 * WHAT IT DOES: One frame of whatever the screen is doing: fading, dissolving, flashing,
 * scrolling to the led hero, or letting a colour over the picture end.
 * HOW: Bits 0 to 4 of $E2 say what is under way. A fade moves the brightness at $E6
 * towards $E7 and ends with the screen switched off if that is 0. The flash is
 * white in every other frame; in the frames between, nothing after it is
 * done. The scrolling goes on by two dots a frame each way until the hero is
 * within $7F to $81 both across and down. The colour ends when the count at $105A,
 * which falls every fourth frame, is at 0. The mosaic and the flash share one count.
 * WAITS: no.
 * Entry: a whose high byte only goes to the scrolling. Exit: a as the scrolling
 * leaves it, else as it was.
 */
u16 ScreenEffectsStep(u16 a)
{
    if (rd8(screen_effects) == 0) {
        return a;
    }
    if (rd8(screen_effects) & FADE) {
        fade_step();
    }
    bool mosaic_over = false;
    if (rd8(screen_effects) & MOSAIC_RUNS) {
        mosaic_over = mosaic_step();
    }
    if (!mosaic_over && (rd8(screen_effects) & FLASH) && !flash_step()) {
        return a;
    }
    if (rd8(screen_effects) & SCROLL_TO_HERO) {
        return scroll_step(a);
    }
    if ((rd8(screen_effects) & COLOUR_ENDS) && !(rd8(frame_counter) & 3) && dec8(colour_end_count) == 0) {
        clear8(screen_effects, COLOUR_ENDS);
        wr8(TS, rd8(map_sub_screens));
        wr8(CGADSUB, rd8(map_colour_sums));
        wr8(COLDATA, 0xE0);
    }
    return a;
}
