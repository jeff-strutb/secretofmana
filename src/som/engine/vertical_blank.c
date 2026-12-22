/* The interrupts on a map: what is sent to the screen in each vertical blank. */
#include "som.h"

/* $EC: what the main loop wants of the interrupt, which clears it at its end. */
enum { FRAME_READY = 0x01, SEND_COLOURS = 0x04, SEND_SPRITES = 0x08 };
/* $1D04: what the text wants. */
enum { TEXT_TILES = 0x04, TEXT_WINDOW = 0x20 };
enum { CHANNEL_7 = 0x80, LINE_CHANNELS = 0x03, WORDS_TO_VRAM = 0x1801 };

/*
 * @routine C0:C0A8 ScreenVerticalBlank
 * WHAT IT DOES: The interrupt of the vertical blank on a map: brings the screen up
 * to date.
 * HOW: Switches the screen and the line effects off. The colours are sent when a
 * frame is ready, when they are asked for, or always while a text window shades
 * the lines; $2A chooses the second set of colours at $BE00. When the shading has
 * just ended, the first seven colours are put back. Then come the sprites, and
 * for a finished frame the map's edges, what C0C238 sends, the objects' tiles and
 * the scrolling. At the end $EC is cleared, which lets the main loop go on.
 * Nothing calls it: the jump at $0100 leads here.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void ScreenVerticalBlank(void)
{
    enum { DARK = 0x8F, MODE_BIT = 0x04, COLOURS_TO_CGRAM = 0x2200, BYTES_TO_OAM = 0x0400 };

    (void)rd8(RDNMI);
    wr8(INIDISP, DARK);
    wr8(HDMAEN, 0);
    u8 mode = rd8(map_screen_mode);
    if (mode & MODE_BIT) {
        wr8(BGMODE, mode);
        wr8(TM, rd8(map_main_screens));
    }

    bool colours = rd8(text_status) & TEXT_WINDOW;
    if (!colours) {
        u8 door = rd8(door_number);
        door |= rd8(door_number + 1);
        if (door != 0) {
            u8 channels = rd8(line_effect_channels);
            wr8(line_effect_channels, (u8)(channels & ~LINE_CHANNELS));
            if (channels & LINE_CHANNELS) {
                ScreenRestoreTextColours();
                colours = true;
            }
        }
    }
    if (!colours) {
        colours = rd8(blank_wanted) & (FRAME_READY | SEND_COLOURS);
    }
    if (colours) {
        wr8(CGADD, 0);
        u16 from = PTR(screen_palettes);
        if (rd8(colour_shift_mode) != 0) {
            from = 0xBE00;
        }
        wr16(A1T7L, from);
        wr16(DMAP7, COLOURS_TO_CGRAM);
        wr8(A1B7, 0x7E);
        wr16(DAS7L, 0x0200);
        wr8(MDMAEN, CHANNEL_7);
    }

    if (rd8(blank_wanted) & (FRAME_READY | SEND_SPRITES)) {
        wr16(OAMADDL, 0);
        wr16(A1T7L, PTR(sprite_table));
        wr16(DMAP7, BYTES_TO_OAM);
        wr8(A1B7, 0);
        wr16(DAS7L, 0x0220);
        wr8(MDMAEN, CHANNEL_7);
    }

    if (rd8(blank_wanted) & FRAME_READY) {
        inc16(frame_counter);
        MapSendEdges();
        ScreenSendMapParts();
        ScreenSendObjectTiles();
        ScreenSetScroll();
    }
    ScreenServeText();
    wr8(HDMAEN, rd8(line_effect_channels));
    wr8(INIDISP, rd8(screen_brightness));
    clear8(blank_wanted, 0xFF);
}

/* A scroll register is written twice, low byte first. */
static void set_scroll(u32 place, u8 low, u32 high_at)
{
    wr8(place, low);
    wr8(place, rd8(high_at));
}

/*
 * @routine C0:C170 ScreenSetScroll
 * WHAT IT DOES: Sets the scrolling of the three layers.
 * HOW: The shaking in $5E (across) and $5F (down) turns bit 1 of the first layer's
 * scroll round by its own bit 1; a second layer that scrolls is shaken by bit 2.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void ScreenSetScroll(void)
{
    u8 low = rd8(flight_slowness_or_shake_x) & 2;
    low ^= rd8(layer_1_shown_x);
    set_scroll(BG1HOFS, low, layer_1_shown_x + 1);
    low = rd8(flight_facing_or_shake_y) & 2;
    low ^= rd8(layer_1_shown_y);
    set_scroll(BG1VOFS, low, layer_1_shown_y + 1);

    if (rd8(layer_2_scrolls) == 0) {
        set_scroll(BG2HOFS, rd8(layer_2_shown_x), layer_2_shown_x + 1);
        low = rd8(layer_2_shown_y);
    } else {
        low = (rd8(flight_slowness_or_shake_x) & 4) >> 1;
        low ^= rd8(layer_2_shown_x);
        set_scroll(BG2HOFS, low, layer_2_shown_x + 1);
        low = (rd8(flight_facing_or_shake_y) & 4) >> 1;
        low ^= rd8(layer_2_shown_y);
    }
    wr8(BG2VOFS, low);
    wr8(BG2VOFS, 0);

    set_scroll(BG3HOFS, rd8(text_or_ground_scroll_x), text_or_ground_scroll_x + 1);
    wr8(BG3VOFS, rd8(text_or_ground_scroll_y));
    wr8(BG3VOFS, 0);
}

/*
 * @routine C0:C1CF ScreenLineInterrupt
 * WHAT IT DOES: The interrupt at a line of the picture: from there on the status
 * line's layer is shown with the sprites, whatever the map uses above.
 * HOW: Mode 1 with the third layer in front, and only that layer and the sprites
 * switched on. Nothing calls it: the jump at $0104 leads here.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void ScreenLineInterrupt(void)
{
    (void)rd8(TIMEUP);
    wr8(BGMODE, 0x09);
    wr8(TM, 0x14);
}

/*
 * @routine C0:C1E7 ScreenServeText
 * WHAT IT DOES: Sends new tiles of a text and starts the shading of its window.
 * HOW: The shading is two line effect channels: the first writes the number of a
 * colour from the table at $05DB, the second the colour itself through the table
 * at $05D0 and pointers into bank 7E. They are set up once, while they are not
 * among the channels in $2C, and only when $010E is not 0.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void ScreenServeText(void)
{
    enum { COLOUR_TABLE = 0x05D0, NUMBER_TABLE = 0x05DB, NUMBER_TO_CGADD = 0x2100, PAIR_TO_CGDATA = 0x2242 };

    if (rd8(text_status) & TEXT_TILES) {
        TextDoorScreenUpdate();
    }
    if (!(rd8(text_status) & TEXT_WINDOW)) {
        return;
    }
    if (rd8(line_effect_channels) & LINE_CHANNELS) {
        return;
    }
    if (rd16(door_number) == 0) {
        return;
    }
    wr16(A1T1L, COLOUR_TABLE);
    wr16(A1T0L, NUMBER_TABLE);
    wr16(A2A0L, NUMBER_TABLE);
    wr16(DMAP1, PAIR_TO_CGDATA);
    wr16(DMAP0, NUMBER_TO_CGADD);
    wr8(A1B0, 0);
    wr8(A1B1, 0);
    wr8(DASB1, 0x7E);
    set8(line_effect_channels, LINE_CHANNELS);
}

/* The status line of one hero: where it stands, then its seven tiles in the order
   they are sent. The gauge is made behind the hit points but stands before them. */
enum { STATUS_TILES = 7 };
static const u32 status_tiles[3][1 + STATUS_TILES] = {
    { status_line_place, recharge_tiles + 6, recharge_tiles + 7, recharge_tiles, recharge_tiles + 1, recharge_tiles + 2, recharge_tiles + 3, (recharge_tiles + 4) },
    { recharge_tiles + 21, recharge_tiles + 22, recharge_tiles + 23, recharge_tiles + 16, recharge_tiles + 17, recharge_tiles + 18, recharge_tiles + 19, (recharge_tiles + 20) },
    { recharge_tiles + 37, recharge_tiles + 38, recharge_tiles + 39, recharge_tiles + 32, recharge_tiles + 33, recharge_tiles + 34, recharge_tiles + 35, (recharge_tiles + 36) }
};

static void send_status_line(const u32 *tiles)
{
    enum { STATUS_PAGE = 0x5B };

    u8 place = rd8(tiles[0]);
    if (place == 0) {
        return;
    }
    wr16(VMADDL, W(STATUS_PAGE, place));
    for (int i = 1; i <= STATUS_TILES; i++) {
        wr8(VMDATAL, rd8(tiles[i]));
    }
}

/* A column of the logo, 12 tiles down, on the third layer. */
static void send_logo_column(void)
{
    wr8(VMAIN, 0x81);
    wr16(DMAP7, WORDS_TO_VRAM);
    wr8(A1B7, 0x7F);
    wr16(A1T7L, 0xFF00);
    wr16(VMADDL, rd16(row_from_or_logo_column_to));
    wr8(DAS7L, 24);
    wr8(MDMAEN, CHANNEL_7);
}

/* The next frame of the animated tiles that lie in the ROM: four tiles of bank DC. */
static void send_animated_tiles(void)
{
    u8 wanted = rd8(map_pictures_state_or_scale);
    if (!(wanted & 0x80)) {
        return;
    }
    wr8(map_pictures_state_or_scale, wanted & 0x7F);
    wr8(VMAIN, 0x80);
    u16 from = rd16(picture_part_from);
    if (from == 0) {
        return;
    }
    wr16(A1T7L, from);
    wr8(A1B7, 0xDC);
    wr16(VMADDL, rd16(picture_part_to_or_heading));
    wr16(DAS7L, 0x0080);
    wr16(DMAP7, WORDS_TO_VRAM);
    wr8(MDMAEN, CHANNEL_7);
}

/* One word of a row of a moving tile. */
static void send_row_word(u32 target_at, u32 word_at)
{
    wr16(VMADDL, rd16(target_at));
    wr16(VMDATAL, rd16(word_at));
}

/* What has changed of one moving tile, by its kind: two or four words, or a frame. */
static void send_moving_tile(u8 record)
{
    enum { TILE = 0x20, TWO_TILES = 0x40 };

    u8 kind = rd8(moving_tile_kind + record);
    switch (kind) {
    case 2:
    case 3:
        send_row_word(moving_row_target_1 + record, moving_row_word_1 + record);
        send_row_word(moving_row_target_2 + record, moving_row_word_2 + record);
        break;
    case 0x0A:
    case 0x0B:
    case 0x0D:
        send_row_word(moving_row_target_1 + record, moving_row_word_1 + record);
        send_row_word(moving_row_target_2 + record, moving_row_word_2 + record);
        send_row_word(moving_row_target_3 + record, moving_row_word_3 + record);
        send_row_word(moving_row_target_4 + record, moving_row_word_4 + record);
        break;
    case 0:
    case 1:
    case 6:
    case 7:
        wr16(VMADDL, rd16(moving_tile_target + record));
        wr16(A1T7L, rd16(moving_tile_source + record));
        wr16(DAS7L, TILE);
        wr8(MDMAEN, CHANNEL_7);
        break;
    default:
        wr16(A1T7L, rd16(moving_tile_source + record));
        wr16(VMADDL, rd16(moving_tile_target + record));
        wr16(DAS7L, TWO_TILES);
        wr8(MDMAEN, CHANNEL_7);
        break;
    }
}

/*
 * @routine C0:C238 ScreenSendMapParts
 * WHAT IT DOES: Sends the small things that change on a map: the heroes' status
 * lines, a column of the logo, and the animated and moving tiles.
 * HOW: Each status line is seven bytes from its place in $0A55 and its like, not
 * shown when that is 0. The logo's column goes while $52 is not 0. Bit 7 of $90 and
 * of $9A say that tiles are ready. $9A keeps the number of moving tiles, whose
 * records of 16 bytes are at $7F:8200 and $7F:8300; were the number 0 with bit 7
 * set, the count would run through 256.
 * WAITS: no; to be called in the vertical blank.
 * Entry: nothing. Exit: nothing.
 */
void ScreenSendMapParts(void)
{
    enum { MOVING_TILES = 0x0F, RECORD_BYTES = 0x10 };

    wr8(VMAIN, 0);
    for (int hero = 0; hero < 3; hero++) {
        send_status_line(status_tiles[hero]);
    }
    if (rd8(logo_stage) != 0) {
        send_logo_column();
    }
    send_animated_tiles();

    u8 left = rd8(moving_tiles);
    if (!(left & 0x80)) {
        return;
    }
    left &= MOVING_TILES;
    wr8(moving_tiles, left);
    wr8(DMAP7, 0x01);
    wr8(BBAD7, 0x18);
    wr8(A1B7, 0x7F);
    wr8(VMAIN, 0x80);
    u8 record = 0;
    do {
        if (rd8(moving_tile_send + record) != 0) {
            send_moving_tile(record);
        }
        record = (u8)(record + RECORD_BYTES);
        left--;
    } while (left != 0);
}

/*
 * @routine C0:C42C ScreenRestoreTextColours
 * WHAT IT DOES: Puts back the first seven colours after a text window has shaded
 * them.
 * HOW: Colours 1 to 7 from the kept set at $DE00 to the shown one at $0600.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void ScreenRestoreTextColours(void)
{
    for (u32 i = 0; i < 14; i += 2) {
        wr16(screen_palettes + 2 + i, rd16(map_colours + 2 + i));
    }
}
