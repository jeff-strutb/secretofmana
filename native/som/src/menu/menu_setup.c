/* menu_setup.c: opening the big menus, fading between their screens, the drifting background, the sounds. */
#include "menu/menu_setup.h"

#include <string.h>

#include "audio/sound.h"
#include "data/data.h"
#include "menu/menu_screens.h"
#include "menu/menu_text.h"
#include "menu/menu_transfer.h"
#include "menu/text.h"
#include "system/state.h"
#include "video/video.h"

static KEEP u8 drift_frames;            /* counts frames; the background moves in every fourth */
static KEEP u8 drift_dots;              /* how far it has moved */
static KEEP u16 idle_frames;            /* frames without a button on the game select screen */

/*
 * @routine C0:1F88 MenuFinishOpen
 * @routine C0:2AC7 MenuFinishOpenFar
 * WHAT IT DOES: Marks a screen as set up and starts its counters over.
 */
void MenuFinishOpen(void)
{
    drift_frames = 0;
    g.menu_pad_wait = 0;
}

/*
 * @routine C0:20A7 MenuInterrupt
 * WHAT IT DOES: Lets the menu's background drift, every fourth frame by one dot down and one across.
 */
void MenuBackgroundDrift(void)
{
    drift_frames++;
    if (drift_frames % 4 != 0)
        return;
    drift_dots++;
    picture.scroll[0].x = drift_dots;
    picture.scroll[0].y = drift_dots;
}

/*
 * @routine C0:2781 MenuClearBuffers
 * WHAT IT DOES: Empties the menu's list of sprites and its tile map.
 */
void MenuClearBuffers(void)
{
    memset(g.menu_sprites, 0, sizeof g.menu_sprites);
    memset(g.menu_tilemap, 0, sizeof g.menu_tilemap);
}

/*
 * @routine C0:27E0 MenuSetVideo
 * WHAT IT DOES: Sets the picture up for the menu: the background, the windows before it and the sprites, no colour sums.
 */
static void MenuSetVideo(void)
{
    video_screen(SCREEN_MENU);
    picture.scroll[1].x = 0;
    picture.scroll[1].y = -1;
    picture.mosaic = 1;
    picture.mosaic_layers = 0;
    picture.clip = NOWHERE;
    picture.prevent = EVERYWHERE;
    picture.add_sub_screen = false;
    picture.main = SHOW_1 | SHOW_2 | SHOW_SPRITES;
    picture.sub = 0;
}

static void clear_flags(void)
{
    g.menu_leave = false;
    g.menu_map_changed = false;
    g.menu_sprites_changed = false;
    g.menu_keep_inside = false;
    g.menu_letter_grid = false;
    g.menu_next_is_choice = false;
    g.menu_grid_lit = false;
}

/*
 * @routine C0:281F MenuStart
 * @routine C0:281E MenuStartFor
 * WHAT IT DOES: Everything the menu needs once: cleared variables, the picture, the background, the windows' frame, the
 * colours. The picture is dark meanwhile.
 */
void MenuStart(int opened_for)
{
    drift_dots = 0;
    idle_frames = 0;
    g.menu_idled_out = false;
    clear_flags();
    g.menu_choice = 0;
    g.magic_skill_cursor = 0;
    TextEnterMenu();
    g.text_mode = TEXT_IN_MENU;
    g.text_status = (TextStatus){ 0 };
    g.menu_dark = true;
    picture.dark = true;
    MenuSetVideo();
    MenuSendBackground();
    TextLoadFrameTiles();
    MenuSendCursorTiles();
    MenuSendColors(opened_for);
}

/*
 * @routine C0:28A6 MenuBeginScreen
 * WHAT IT DOES: Gets ready for the next menu screen: a dark picture, no choices yet, no screen to follow.
 */
void MenuBeginScreen(void)
{
    picture.dark = true;
    clear_flags();
    g.menu_choice_count = 0;
    g.menu_next_screen = MENU_SCREEN_NONE;
}

/*
 * @routine C0:28D9 MenuIdleCount
 * WHAT IT DOES: Leaves the game select screen when nobody has touched the first pad for 1,800 frames.
 */
void MenuIdleCount(void)
{
    enum { FRAMES_MOST = 1800 };

    if (g.menu_screen != MENU_SCREEN_GAME_SELECT)
        return;
    if (g.menu_pads_held_before[0] != 0) {
        idle_frames = 0;
        return;
    }
    idle_frames++;
    if (idle_frames == FRAMES_MOST) {
        g.menu_leave = true;
        g.menu_idled_out = true;
    }
}

/*
 * @routine C0:2910 MenuFadeOut
 * WHAT IT DOES: Fades the picture to black, unless it is dark already.
 * HOW: Brightness 15 down to 1 by twos, a step a frame, then 0 in the frame of the last step.
 */
Progress MenuFadeOut(void)
{
    enum { BEGIN, DARKER };
    static KEEP Step step;
    static KEEP u8 brightness;

    if (step_at(&step) == BEGIN) {
        if (g.menu_dark)
            return DONE;
        brightness = 15;
        step_to(&step, DARKER);
        return WAITING;
    }
    if (brightness == 1) {
        picture.brightness = 0;
        return step_end(&step);
    }
    picture.brightness = brightness;
    brightness -= 2;
    return WAITING;
}

/*
 * @routine C0:2930 MenuFadeIn
 * WHAT IT DOES: Fades a new screen in, with a sound on every screen but the first.
 * HOW: Brightness 0 to 14 by twos, a step a frame, then 15.
 */
Progress MenuFadeIn(void)
{
    enum { BEGIN, BRIGHTER };
    static KEEP Step step;
    static KEEP u8 brightness;

    if (step_at(&step) == BEGIN) {
        if (g.menu_screen != MENU_SCREEN_GAME_SELECT)
            MenuSound(0);
        brightness = 0;
        step_to(&step, BRIGHTER);
        return WAITING;
    }
    picture.dark = false;
    if (brightness > 14) {
        picture.brightness = 15;
        return step_end(&step);
    }
    picture.brightness = brightness;
    brightness += 2;
    return WAITING;
}

/*
 * @routine C0:2955 MenuFindMember
 * WHAT IT DOES: Finds the player who leads the character the menu is opened for; the first stands in when nobody does.
 */
void MenuFindMember(void)
{
    u8 bit = (u8)(1 << g.menu_character);

    g.menu_player = 0;
    for (int player = 0; player < COUNT(g.player_hero_bits); player++) {
        if ((g.player_hero_bits[player] & 0x7F) == bit) {
            g.menu_player = (u8)player;
            return;
        }
    }
}

/*
 * @routine C0:29D2 MenuSound
 * @routine C0:2B02 MenuSoundFar
 * WHAT IT DOES: Plays one of the menu's nine sounds.
 */
void MenuSound(int number)
{
    const u8 *order = &data.menu_sound_orders[number * 4];

    sound_send(order[0], order[1], order[2], order[3]);
}
