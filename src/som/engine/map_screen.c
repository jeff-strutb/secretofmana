/* Entering a map: how its layers are laid over each other, and the way back out of a dungeon. */
#include "som.h"

/*
 * @routine C2:AA5C MapScreenSetUpFar
 * WHAT IT DOES: Sets the screen up for a map, for callers in another bank.
 * HOW: A call and a far return.
 * WAITS: no.
 * Entry: the number of the setting in $30. Exit: nothing.
 */
void MapScreenSetUpFar(void)
{
    MapScreenSetUp();
}

/*
 * @routine C2:AA60 MapScreenSetUp
 * WHAT IT DOES: Sets which layers a map shows, which are mixed, and the colour behind them.
 * HOW: Nine bytes for each setting: the mosaic, the main screen, the sub screen, how
 * colours are added, three bytes kept in $24 to $26, and the first colour of the
 * palette. Windows are switched off, the banks the channels read their values from are
 * cleared, and sprites get their size and place.
 * WAITS: no.
 * Entry: the number of the setting in the low six bits of $30. Exit: nothing.
 */
void MapScreenSetUp(void)
{
    enum { MIX_SUB_SCREEN = 0x02, SPRITE_SETUP = 0x60 | 0x60 >> 5 };
    static const u32 channel_banks[] = { DAS0H, DAS1H, DAS2H, DAS3H, DAS4H, DAS5H, DAS6H, DAS7H };

    u16 setting = rd16(flight_sine) & 0x3F;
    wr16(scratch_a, setting);
    u16 entry = (u16)((setting << 3) + rd16(scratch_a));
    wr16(map_mosaic, rd16(map_screen_settings + entry));
    wr16(map_sub_screens, rd16(map_screen_settings + 2 + entry));
    wr16(map_pieces_end, rd16(map_screen_settings + 4 + entry));
    wr16(map_pieces_end + 1, rd16(map_screen_settings + 5 + entry));
    u16 backdrop = rd16(map_screen_settings + 7 + entry);
    wr16(map_back_colour, backdrop);
    wr16(screen_palettes, backdrop);
    wr16(map_colours, backdrop);
    wr16(line_effect_channels, 0);
    wr16(map_rows_wanted, 0);
    for (int channel = 0; channel < 8; channel++) {
        wr16(channel_banks[channel], 0);
    }

    wr8(MOSAIC, rd8(map_mosaic));
    wr8(W12SEL, 0);
    wr8(W34SEL, 0);
    wr8(WOBJSEL, 0);
    wr8(WBGLOG, 0);
    wr8(WOBJLOG, 0);
    wr8(TM, rd8(map_main_screens));
    wr8(TS, rd8(map_sub_screens));
    wr8(TMW, 0);
    wr8(TSW, 0);
    wr8(CGWSEL, MIX_SUB_SCREEN);
    wr8(CGADSUB, rd8(map_colour_sums));
    wr8(COLDATA, 0);
    wr8(WH0, 0);
    wr8(WH2, 0);
    wr8(WH1, 0xFF);
    wr8(WH3, 0xFF);
    wr8(map_sprite_setup, SPRITE_SETUP);
    wr8(OBSEL, SPRITE_SETUP);
}

/*
 * @routine C2:AB03 MapNoteWayBack
 * WHAT IT DOES: Takes the byte that says what kind of place a map is, and on entering a
 * dungeon notes the door, so that one can come back to it.
 * HOW: The low five bits are how the layers move and go to $80. The byte is kept with the
 * one of the map before. If bit 5 is set in only one of them: going in, the door just
 * used is noted; coming out, 0. Nothing is kept while $E8 is $83.
 * WAITS: no.
 * Entry: the byte. Exit: nothing.
 */
void MapNoteWayBack(u8 a)
{
    enum { LAYER_MOVEMENT = 0x1F, INSIDE_NOW = 0x2000, INSIDE_BEFORE = 0x0020 };

    wr8(layer_movement, a & LAYER_MOVEMENT);
    if (rd8(map_arrival_kind) == 0x83) {
        return;
    }
    u16 places = W(a, rd8(place_now));
    wr16(place_before, places);
    places &= INSIDE_NOW | INSIDE_BEFORE;
    if (places == INSIDE_NOW) {
        wr16(door_kept, rd16(door_number));
    } else if (places == INSIDE_BEFORE) {
        wr16(door_kept, 0);
    }
}
