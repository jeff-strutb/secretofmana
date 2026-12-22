/* The game's logo, which slides in over the picture and out again. */
#include "som.h"

/* What the logo does, at $52; bit 7 holds it still. */
enum {
    LOGO_OFF = 0,
    LOGO_COMES = 1,
    LOGO_GOES = 2,
    LOGO_COMES_BACK = 3,
    LOGO_GOES_BACK = 4
};
enum {
    LOGO_COLUMNS = 24,
    LOGO_ROWS = 12,
    EMPTY_TILE = 0x20
};

/*
 * @routine C0:A462 ScreenLogoStep
 * WHAT IT DOES: Moves the logo on by one frame.
 * HOW: The third layer is scrolled 8 dots a frame by $3E, and a column of the logo
 * is written or emptied at each step. The first way round the scroll counts up:
 * when the logo is in full, the scene that follows it is called; when it is
 * out, the colours are put back, the layer's map is set to its usual place and
 * the scrolling is cleared. The second way round it counts down, and when the
 * logo is in full the screen begins to fade out.
 * WAITS: for the vertical blank once, when the logo has gone.
 * Entry: nothing. Exit: nothing.
 */
void ScreenLogoStep(void)
{
    u8 stage = rd8(logo_stage);
    if (stage == LOGO_OFF || stage & 0x80) {
        return;
    }
    if (stage >= LOGO_COMES_BACK) {
        u8 scroll = (u8)(rd8(text_or_ground_scroll_x) - 8);
        wr8(text_or_ground_scroll_x, scroll);
        if (scroll == 0) {
            stage = (u8)(rd8(logo_stage) + 1);
            wr8(logo_stage, stage);
            if (stage > LOGO_GOES_BACK) {
                wr8(logo_stage, LOGO_OFF);
                return;
            }
            wr8(leave_state, 0x80);
            wr8(leave_way_and_facing, 0);
            ScreenFadeOut();
        }
        ScreenLogoColumn();
        return;
    }

    u8 scroll = (u8)(rd8(text_or_ground_scroll_x) + 8);
    wr8(text_or_ground_scroll_x, scroll);
    if (scroll == 0) {
        inc8(logo_stage);
        ScreenLogoColumn();
        return;
    }
    if (scroll != LOGO_COLUMNS * 8) {
        ScreenLogoColumn();
        return;
    }
    if (rd8(logo_stage) < LOGO_GOES) {
        ScreenLogoColumn();
        MapScrollAtOpening();
        return;
    }

    wr8(logo_stage, LOGO_OFF);
    for (int i = 0x1D; i >= 0; i--) {
        wr8(screen_palettes + 2 + (u32)i, 0);
        wr8(map_colours + 2 + (u32)i, 0);
    }
    for (int i = 3; i >= 0; i--) {
        u8 colour = rd8(recharge_colours + (u32)i);
        wr8(screen_palettes + 4 + (u32)i, colour);
        wr8(map_colours + 4 + (u32)i, colour);
    }
    wr8(text_or_ground_scroll_x, 0);
    wr8(text_or_ground_scroll_y, 0);
    wr8(blank_wanted, 2);
    while (rd8(blank_wanted) & 2) {
    }
    wr8(BG3SC, 0x58);
    wr8(BG3HOFS, 0);
    wr8(BG3HOFS, 0);
    wr8(BG3VOFS, 0);
    wr8(BG3VOFS, 0);
}

/* Where the column goes in video memory. */
static void aim_column(u8 map_column)
{
    wr16(row_from_or_logo_column_to, (u16)(map_column + 0x5D00));
}

/*
 * @routine C0:A4EE ScreenLogoColumn
 * WHAT IT DOES: Makes the column of the logo ready that comes to the edge of the screen.
 * HOW: The scroll by eights gives the column. While the logo comes the layer also
 * moves up and down a little, by the number at $40, which falls to 0 in the first
 * half of the way and grows again in the second. A column is 12 tiles from a table at
 * C6:7400, $FF for an empty one, and their looks from a table of half bytes at
 * C6:7520: two bits of colours and two that turn the tile over. The logo coming
 * back takes the opposite turn. A column outside the logo, and every one while
 * it goes, is filled with 0. It is left at $7F:FF00 for the vertical blank, and
 * its place at $74. The loop over the tiles makes 18 of them, six more than the
 * logo has, which nobody sends.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void ScreenLogoColumn(void)
{
    if (rd8(logo_stage) & 1) {
        u8 way = rd8(text_or_ground_scroll_x);
        if (way & 0x80) {
            way ^= 0xFF;
        }
        wr8(text_or_ground_scroll_y, (way ^ 0x7F) >> 3);
    }

    u8 column, map_column, turn;
    bool empty;
    if (rd8(logo_stage) < LOGO_COMES_BACK) {
        column = rd8(text_or_ground_scroll_x) >> 3;
        map_column = (column + 0x1F) & 0x1F;
        empty = rd8(logo_stage) == LOGO_GOES;
        turn = 0;
    } else {
        map_column = rd8(text_or_ground_scroll_x) >> 3;
        column = map_column ^ 0x1F;
        empty = rd8(logo_stage) == LOGO_GOES_BACK;
        turn = 4;
    }
    if (empty || column >= LOGO_COLUMNS) {
        for (u8 at = 0; at < 0x24; at += 2) {
            wr16(map_work_area + at, 0);
        }
        aim_column(map_column);
        return;
    }

    wr8(scratch_e, turn);
    aim_column(map_column);
    wr8(scratch_c, column);
    u16 from = column;
    for (u8 at = 0; at < 0x24; at += 2) {
        u8 tile = rd8(logo_tiles + from);
        wr8(map_work_area + at, tile & 0x80 ? EMPTY_TILE : (u8)(tile + 0x20));
        from += LOGO_COLUMNS;
    }

    wr8(scratch_a, 0);
    u8 pair = rd8(scratch_c);
    wr8(scratch_a, (u8)(rd8(scratch_a) >> 1 | pair << 7));
    pair >>= 1;
    for (u8 at = 1; at < 2 * LOGO_ROWS; at += 2) {
        u8 look = rd8(logo_looks + pair);
        if (rd8(scratch_a) & 0x80) {
            look >>= 4;
        }
        look = (look & 0x0F) ^ rd8(scratch_e);
        wr8(scratch_c, look);
        wr8(scratch_d, look & 3);
        look = (rd8(scratch_c) & 0x0C) | 2;
        look = (u8)(look << 2);
        look |= rd8(scratch_d);
        wr8(map_work_area + at, (u8)(look << 2 | 1));
        pair += LOGO_COLUMNS / 2;
    }
}
