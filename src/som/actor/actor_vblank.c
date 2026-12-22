/* What the actors of this bank send to the screen in the vertical blank. */
#include "som.h"

enum {
    CHANNEL_6 = 0x40,
    CHANNEL_7 = 0x80,
    TO_VRAM_LOW = 0x18,         /* the port for the low bytes, or for words */
    TO_VRAM_HIGH = 0x19,
    PICTURE_BANK = 0x7F,
    ROWS = 16
};

/* Sends $800 bytes from bank 7F to video memory over channel 7. */
static void send_block(u8 mode, u8 port, u16 from, u16 to)
{
    wr8(DMAP7, mode);
    wr8(BBAD7, port);
    wr8(A1B7, PICTURE_BANK);
    wr16(DAS7L, 0x0800);
    wr16(A1T7L, from);
    wr16(VMADDL, to);
    wr8(MDMAEN, CHANNEL_7);
}

/*
 * @routine C2:0266 ActorBlankTransfers
 * WHAT IT DOES: Sends the actors' new pictures and the map of a big enemy's layer to video memory.
 * HOW: First $02CA picture pieces of 2 by 2 tiles from the list at $0E7D (source, then target): the upper 64
 * bytes over channel 6, the lower 64, $200 further on, over channel 7 to the row below. Then what $0FAE asks
 * for: bit 1 the turning layer, else the scrolled layer's map if it is near the screen. Then one block of
 * $800 high bytes if $0352 is set, and the burst's picture to $6200 if $0351 is set and the game is not
 * halted by bit 6 of $1D04. That last request is cleared with a byte. Last the random numbers go on by one.
 * WAITS: no; it must be called in the vertical blank.
 * Entry: nothing. Exit: nothing.
 */
void ActorBlankTransfers(void)
{
    u8 left;            /* the low byte left over at the end, handed to the random numbers */
    u16 wanted;

    if (rd8(tile_copies) != 0) {
        u8 piece = 0;

        wr8(DMAP6, 0x01);
        wr8(DMAP7, 0x01);
        wr8(BBAD6, TO_VRAM_LOW);
        wr8(BBAD7, TO_VRAM_LOW);
        wr8(A1B6, PICTURE_BANK);
        wr8(A1B7, PICTURE_BANK);
        do {
            u8 entry = (u8)(piece << 2);
            u16 from, to;

            wr16(DAS6L, 0x0040);
            wr16(DAS7L, 0x0040);
            from = rd16(tile_copy_from + entry);
            wr16(A1T6L, from);
            wr16(A1T7L, (u16)(from + 0x0200));
            to = rd16(tile_copy_to + entry);
            wr16(VMADDL, to);
            wr8(MDMAEN, CHANNEL_6);
            wr16(VMADDL, (u16)(to + 0x0100));
            wr8(MDMAEN, CHANNEL_7);
            piece++;
        } while (piece != rd8(tile_copies));
    }

    wanted = rd16(actor_layer_wanted);
    left = LO(wanted);
    if (wanted != 0) {
        if ((wanted & 0x0002) != 0) {
            left = ScreenSendTurnLayer();
        } else {
            u16 across = (u16)(rd16(actor_layer_scroll_x) + 0x0120);

            left = LO(across);
            if ((across & 0x8000) == 0) {
                across = (u16)(across - 0x01C0);
                left = LO(across);
                if ((across & 0x8000) != 0) {
                    left = ScreenSendLayerMap();
                }
            }
        }
        wr16(actor_layer_wanted, 0);
    }

    if (rd8(picture_copy_wanted) != 0) {
        u16 from = rd16(picture_copy_from);
        u16 to = rd16(picture_copy_to);

        send_block(0x00, TO_VRAM_HIGH, from, to);
        left = LO(to);
        wr8(picture_copy_wanted, 0);
    }
    if (rd8(burst_copy_wanted) != 0) {
        u16 halted = rd16(text_status);

        left = LO(halted);
        if ((halted & 0x0040) == 0) {
            send_block(0x01, TO_VRAM_LOW, 0x6000, 0x6200);
            left = LO(0x6200);
            wr8(burst_copy_wanted, 0);
        }
    }
    wr8(DMAP7, 0x01);
    (void)ActorRandom(left);
}

/*
 * @routine C2:03D1 ScreenSendLayerMap
 * WHAT IT DOES: Sends the map of the layer a big enemy is drawn on, 16 rows of 32 tiles, to $3800.
 * HOW: The place of the layer from the top, $0FBC, is moved on by 8 dots a row; a row out of sight is sent as
 * 64 bytes of blank tiles from C2:04C1, the others come from $7F:BC00. $0FBC stays 128 higher.
 * WAITS: no; it must be called in the vertical blank.
 * Entry: nothing. Exit: the low byte of the new $0FBC.
 */
u8 ScreenSendLayerMap(void)
{
    u8 row;
    u16 line = 0;

    wr8(BBAD7, TO_VRAM_LOW);
    for (row = 0; row != ROWS; row++) {
        u16 offset = (u16)(row << 5);
        u16 below_top;

        wr16(DAS7L, 0x0040);
        wr16(actor_layer_wanted, offset);
        wr16(VMADDL, (u16)(offset + 0x3800));
        below_top = (u16)(rd16(actor_layer_screen_y) + 0x0010);
        wr8(DMAP7, 0x01);
        if ((below_top & 0x8000) == 0 && ((u16)(below_top - 0x0100) & 0x8000) != 0) {
            wr8(A1B7, PICTURE_BANK);
            offset = rd16(actor_layer_wanted);
            wr16(A1T7L, (u16)((u16)(offset << 1) + 0xBC00));
        } else {
            wr8(A1B7, 0xC2);
            wr16(A1T7L, 0x04C1);
        }
        wr8(MDMAEN, CHANNEL_7);
        line = (u16)(rd16(actor_layer_screen_y) + 0x0008);
        wr16(actor_layer_screen_y, line);
    }
    return LO(line);
}

/*
 * @routine C2:0439 ScreenSendTurnLayer
 * WHAT IT DOES: Sets the turning layer's numbers and sends the big enemy's tile map to it.
 * HOW: The matrix and the centre, $02CD to $02D8, go out byte by byte, low then high. The map is 16 rows
 * of 32 bytes from $7F:BC00, sent to the low bytes of video memory at every 128th word. The video memory
 * counter is set to step on low bytes for that and set back.
 * WAITS: no; it must be called in the vertical blank.
 * Entry: nothing. Exit: the low byte of the last source address.
 */
u8 ScreenSendTurnLayer(void)
{
    u8 row;
    u16 from = 0;

    wr8(M7A, rd8(turn_matrix_a));
    wr8(M7A, rd8(turn_matrix_a + 1));
    wr8(M7B, rd8(turn_matrix_b));
    wr8(M7B, rd8(turn_matrix_b + 1));
    wr8(M7C, rd8(turn_matrix_c));
    wr8(M7C, rd8(turn_matrix_c + 1));
    wr8(M7D, rd8(turn_matrix_d));
    wr8(M7D, rd8(turn_matrix_d + 1));
    wr8(M7X, rd8(turn_centre_x));
    wr8(M7X, rd8(turn_centre_x + 1));
    wr8(M7Y, rd8(turn_centre_y));
    wr8(M7Y, rd8(turn_centre_y + 1));
    wr8(VMAIN, 0x00);
    wr8(BBAD7, TO_VRAM_LOW);
    for (row = 0; row != ROWS; row++) {
        u16 offset = (u16)(row << 7);

        wr16(DAS7L, 0x0020);
        wr16(actor_layer_wanted, offset);
        wr16(VMADDL, offset);
        wr8(DMAP7, 0x00);
        wr8(A1B7, PICTURE_BANK);
        from = (u16)((rd16(actor_layer_wanted) >> 1) + 0xBC00);
        wr16(A1T7L, from);
        wr8(MDMAEN, CHANNEL_7);
    }
    wr8(VMAIN, 0x80);
    return LO(from);
}
