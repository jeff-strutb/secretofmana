/* The screen made ready for a menu, and the map's screen put back after one. */
#include "som.h"

/*
 * @routine C1:F3EA ScreenAfterRing
 * WHAT IT DOES: Puts the sprites and their colours back in order after a ring menu that an event opened.
 * HOW: Empties the sprite table, then gives the sprite palettes back.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void ScreenAfterRing(void)
{
    (void)SpriteTableClearFar();
    ScreenSpriteColoursBack();
}

/*
 * @routine C1:F3F3 ScreenBeforeRing
 * WHAT IT DOES: Makes the screen ready for a ring menu that an event opens.
 * HOW: The objects are drawn once more with the first 64 sprites left free, then the sprite palettes are
 * kept and the ones the menu needs are cleared of sprites.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void ScreenBeforeRing(void)
{
    ObjectDrawForMenuFar();
    ScreenKeepColours();
}

/*
 * @routine C1:FF3A ScreenAfterMenu
 * WHAT IT DOES: Brings the map's picture back after a menu that had the whole screen, and fades it in.
 * HOW: Interrupts and screen go off while the registers and the pictures are loaded. $1F is kept over
 * that. The fade goes from 0 to 15, one step a frame.
 * WAITS: as the loading does.
 * Entry: nothing. Exit: nothing.
 */
void ScreenAfterMenu(void)
{
    enum { SCREEN_OFF = 0x8F, FROM_0_TO_15 = 0x0F00, EACH_FRAME = 0x0101, FADE = 0x01, INTERRUPTS = 0xB1 };

    wr8(NMITIMEN, 0);
    wr8(INIDISP, SCREEN_OFF);
    u8 kept = rd8(work_p);
    ScreenRestoreMap();
    wr16(screen_brightness, FROM_0_TO_15);
    wr16(fade_count, EACH_FRAME);
    set8(screen_effects, FADE);
    wr8(NMITIMEN, INTERRUPTS);
    wr8(work_p, kept);
}

/*
 * @routine C1:FF6B ScreenRestoreMap
 * WHAT IT DOES: Sets every screen register for the map again and loads its tiles, colours and status line.
 * HOW: Windows and line effects are switched off; mosaic, layers, colour sums and sprite sizes come from
 * their copies in work RAM. The line interrupt is asked for at dot 184 of line 196. The logo's state at
 * $E8 is cleared, so the third layer is the status line. With a boss in play bank C2 loads its
 * pictures too. Last the back colour is taken from its copy at $27.
 * WAITS: as the loading of a boss does.
 * Entry: the copies of the registers. Exit: nothing.
 */
void ScreenRestoreMap(void)
{
    enum { DOT = 184, LINE = 196, SUM_WITH_SUB_SCREEN = 2, BOSS = 0x80 };

    wr8(HDMAEN, 0);
    wr8(line_effect_channels, 0);
    wr8(MOSAIC, rd8(map_mosaic));
    wr8(W34SEL, 0);
    wr8(WOBJSEL, 0);
    wr8(WBGLOG, 0);
    wr8(WOBJLOG, 0);
    wr8(TM, rd8(map_main_screens));
    wr8(TS, rd8(map_sub_screens));
    wr8(TMW, 0);
    wr8(TSW, 0);
    wr8(CGWSEL, SUM_WITH_SUB_SCREEN);
    wr8(CGADSUB, rd8(map_colour_sums));
    wr8(COLDATA, 0);
    wr8(WH0, 0);
    wr8(WH2, 0);
    wr8(WH1, 0xFF);
    wr8(WH3, 0xFF);
    wr8(OBSEL, rd8(map_sprite_setup));
    clear8(flight_kind, 0x0F);

    wr8(BG1HOFS, rd8(layer_1_shown_x));
    wr8(BG1HOFS, 0);
    wr8(BG1VOFS, rd8(layer_1_shown_y));
    wr8(BG1VOFS, 0);
    wr8(HTIMEL, DOT);
    wr8(HTIMEH, 0);
    wr8(VTIMEL, LINE);
    wr8(VTIMEH, 0);
    wr8(map_arrival_kind, 0);

    MapSetScreenMode();
    MapLoadPictures();
    MapPictureDrawFar();
    (void)ScreenHealthRebuildFar();
    if (rd8(boss_flags) & BOSS) {
        ActorDoorBigReload();
    }
    u16 back_colour = rd16(map_back_colour);
    wr16(screen_palettes, back_colour);
    wr16(map_colours, back_colour);
}
