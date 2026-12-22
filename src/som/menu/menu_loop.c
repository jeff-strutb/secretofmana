/* The menus that take the whole screen: the loop they all run in. */
#include "som.h"

enum {
    MENU_LEAVE = 0x01, MENU_SEND_TILES = 0x02, MENU_SEND_COLOUR = 0x04, MENU_CLOSING = 0x80,
    BLANK = 0x80
};

/*
 * @routine C0:1D97 MenuRun
 * WHAT IT DOES: Runs a menu that takes the whole screen, from the picture it replaces to
 * the end: shops, names, saving and the like.
 * HOW: The door the caller chose gives the first screen. Each screen is set up by a
 * routine of its own, then shown; each frame its changes go to the video RAM,
 * and each fourth frame the pad is read. A screen leaves with the number of the
 * next one, or $FF for the end. Then the caller's interrupt vector and what
 * else was changed are put back. Behind a flag nothing sets, a call into data
 * at $C7D000 is left out here.
 * WAITS: for the end of the vertical blank and the start of the next, each frame.
 * Entry: A the door, X kept for the screens at menu_member. Exit: nothing.
 */
void MenuRun(u8 a, u16 x)
{
    enum { FRAMES_A_READING = 4, SCREEN_NONE = 0xFF, SCREEN_SILENT_1 = 0x0A, SCREEN_SILENT_2 = 0x03 };

    wr8(menu_character_kept, rd8(menu_character));
    MenuFadeOut();
    MenuFindMember();
    (void)TextResetSteps();
#if JP
    MenuStart(a);
#else
    MenuStartFor(a);
#endif
    u8 screen = rd8(menu_first_screens + a);
    u16 y = x;

    for (;;) {
        wr8(menu_screen, screen);
        wr16(menu_member, y);
        MenuFadeOut();
        clear8(menu_state, 0x10);
        MenuBeginScreen();
        y = MenuOpenScreenTable((u8)(screen << 1));
        wr8(NMITIMEN, 0x81);
        y = MenuFadeIn(y);
        do {
            while (rd8(HVBJOY) & BLANK) { }
            while (!(rd8(HVBJOY) & BLANK)) { }
            y = MenuSendChanges(y);
            y = MenuIdleCount(y);
            y = MenuCursorBlink(y);
            u8 frame = (u8)(rd8(menu_pad_wait) + 1);
            wr8(menu_pad_wait, frame);
            if (frame == FRAMES_A_READING) {
                wr8(menu_pad_wait, 0);
                y = MenuReadPads((u8)y);
                y = MenuButtons(y);
            }
        } while (!(rd8(menu_flags) & MENU_LEAVE));
        screen = rd8(menu_next_screen);
        if (screen == SCREEN_NONE) {
            break;
        }
        wr8(menu_screen, screen);
    }

    MenuFadeOut();
    u8 last = rd8(menu_screen);
    if (last != SCREEN_SILENT_1 && last != SCREEN_SILENT_2) {
        (void)MenuSound(1);
    }
    set8(menu_flags, MENU_CLOSING);
    MenuClearBuffers();
    MenuSendTileMap();
    clear8(menu_flags, MENU_CLOSING);
    wr8(NMITIMEN, 0x01);
    wr16(vertical_blank_jump + 2, rd16(nmi_jump_kept + 2));
    wr16(vertical_blank_jump, rd16(nmi_jump_kept));
    wr8(text_mode, 1);
    wr8(window_kind, 0);
    wr8(text_status, 0);
    wr8(text_state, 0);
    wr8(menu_character, rd8(menu_character_kept));
    (void)rd8(leftover_call_flag);
}

/*
 * @routine C0:1E94 MenuSendChanges
 * WHAT IT DOES: Sends what a menu changed to the video RAM.
 * HOW: With the request for tiles set, those of the screen, for screen 5 in its own way;
 * with that for the colour, the map and the one colour that blinks, number 30.
 * WAITS: no.
 * Entry: Y is handed on. Exit: Y.
 */
u16 MenuSendChanges(u16 y)
{
    enum { SCREEN_OWN_WAY = 5, BLINKING_COLOUR = 30 };

    if (rd8(menu_flags) & MENU_SEND_TILES) {
        if (rd8(menu_screen) == SCREEN_OWN_WAY) {
            MenuSendGaugeTiles();
            y = MenuSendEditedRows();
        } else {
            MenuSendTileMap();
        }
    }
    if (rd8(menu_flags) & MENU_SEND_COLOUR) {
        MenuSendSprites();
        wr8(CGADD, BLINKING_COLOUR);
        wr8(CGDATA, rd8(menu_blink_colour));
        wr8(CGDATA, rd8(menu_blink_colour + 1));
    }
    clear8(menu_flags, MENU_SEND_TILES | MENU_SEND_COLOUR);
    return y;
}
