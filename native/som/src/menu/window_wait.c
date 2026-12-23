/* window_wait.c: "New Game +": the sign in the foot of a text's window while the text waits to be read on. */
#include "menu/text.h"

#include "menu/text_inside.h"
#include "plus/plus.h"
#include "video/video.h"

/* A window has the sign in its own style when game.dat has the pictures for it. Without a frame, or without the pictures, it is this one.
   */
enum { TILE_SIGN = 0x05, TILE_FRAMES_SIGN = TILE_FRAME + 5 };

static void send_sign(void)
{
    /* the left half of a small triangle that points down, filled, with a dark edge: two planes a row */
    static const u8 tile[16] = {
        0x3F, 0x00, 0x20, 0x1F, 0x10, 0x0F, 0x08, 0x07, 0x04, 0x03, 0x02, 0x01, 0x01, 0x00, 0x00, 0x00
    };

    video_tiles(TILES_TEXT, TILE_SIGN, tile, 1);
}

static bool in_frame(void) { return data_art(&(u32){ 0 }) != NULL && !WindowHasNoFrame(); }

void WindowWaitSign(bool shown)
{
    const int row = text.top_row + text.rows, column = text.left_column + text.columns / 2 - 1;

    if (shown == text.sign_shown || (shown && (!plus(PLUS_TEXT_BOX_WAIT_INDICATOR)
        || !g.text_window_open || g.text_mode == TEXT_OF_SPRITES)))
        return;
    text.sign_shown = shown;
    if (shown && !in_frame())
        send_sign();
    for (int i = 0; i < COUNT(text.under_sign); i++) {
        const u16 turned = i == 0 ? 0 : TILE_FLIP_X;

        if (shown)
            text.under_sign[i] = WindowPutTile(row, column + i, in_frame() ? TILE_FRAMES_SIGN | TILE_FLIP_Y | turned : TILE_SIGN | turned);
        else
            WindowPutTile(row, column + i, text.under_sign[i]);
    }
}
