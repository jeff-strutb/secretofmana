/* The flight: the far hills and the sky above the ground, which move past as the flyer turns. */
#include "som.h"

/* The two layers above the horizon turn at different speeds. For each, its places in work RAM. */
struct horizon_layer {
    u32 scroll;             /* the scroll in 256ths of a dot, low word */
    u32 scroll_high;        /* its high word */
    u32 scroll_dots;        /* the same number in whole dots */
    u32 step;               /* how far it moves now */
    u32 shown;              /* scroll of the last column sent */
    u32 picture;            /* where the vertical blank finds a new column, 0 for none */
    u32 target;             /* where in video memory it goes */
    u32 column;             /* number of the picture's column at the left edge */
    u16 screen;             /* the layer's tile map in video memory, two screens wide */
    u16 pictures;           /* the picture in bank C6, 16 bytes a column */
    u8 columns;             /* how many columns it has before it comes round */
};

static const struct horizon_layer near_layer = {
    map_scroll_x, map_scroll_y, map_scroll_x + 1, scratch_c, layer_1_shown_x, layer_2_shown_x, layer_2_shown_y, place_count, 0x5000, 0x5700, 0xE0
};
static const struct horizon_layer far_layer = {
    map_second_scroll_x, map_second_scroll_y, map_second_scroll_x + 1, scratch_e, layer_1_shown_y, map_header_marks, leader_record, place_next, 0x5800, 0x4A00, 0xA0
};

/* Moves a layer and, if a new column of tiles comes into sight, has it sent. */
static void turn_layer(const struct horizon_layer *layer, bool right)
{
    u16 scroll = rd16(layer->scroll);
    u16 step = rd16(layer->step);
    if (right) {
        u16 sum = (u16)(scroll + step);
        wr16(layer->scroll, sum);
        if (sum < scroll) {
            inc16(layer->scroll_high);
        }
    } else {
        wr16(layer->scroll, (u16)(scroll - step));
        if (scroll < step) {
            dec16(layer->scroll_high);
        }
    }

    u16 shown = rd16(layer->scroll_dots) & 0x1F8;
    if (shown == rd16(layer->shown)) {
        wr16(layer->picture, 0);
        return;
    }
    wr16(layer->shown, shown);
    u8 place = (u8)((shown >> 3) + rd8(scratch_a)) & 0x3F;
    u16 target = place < 0x20 ? layer->screen | place : (u16)(layer->screen + 0x400) | (place & 0x1F);
    wr16(layer->target, target);

    u8 column;
    if (rd8(scratch_a) == 0) {
        column = rd8(layer->column);
        column = column == 0 ? (u8)(layer->columns - 1) : (u8)(column - 1);
        wr8(layer->column, column);
    } else {
        column = (u8)(rd8(layer->column) + 1);
        if (column >= layer->columns) {
            column -= layer->columns;
        }
        wr8(layer->column, column);
        column = (u8)(column + rd8(scratch_a));
        if (column >= layer->columns) {
            column -= layer->columns;
        }
    }
    wr16(layer->picture, (u16)(layer->pictures + column * 16));
}

/*
 * @routine C0:8455 FlightTurnHorizon
 * WHAT IT DOES: Moves the two layers above the horizon by one frame's turn.
 * HOW: The near one goes by 7 dots, the far one by 5, or half of that for a slow
 * turn. Every 8 dots a new column of 16 tiles is needed at the edge that comes
 * into sight: at the left one, or 32 columns further. The pictures are $E0
 * and $A0 columns wide and come round. Between the two layers a factor is
 * written to the multiplier that nobody uses.
 * WAITS: no.
 * Entry: x is 0 for a turn to the left, $20 for one to the right; y is 4 for the full
 * speed, else half. Exit: nothing.
 */
void FlightTurnHorizon(u8 x, u8 y)
{
    wr8(scratch_a, x);
    wr16(scratch_c, 0x0700);
    wr16(scratch_e, 0x0500);
    if (y != 4) {
        wr16(scratch_c, rd16(scratch_c) >> 1);
        wr16(scratch_e, rd16(scratch_e) >> 1);
    }
    turn_layer(&near_layer, rd8(scratch_a) != 0);
    wr8(WRMPYB, 0xA0);
    turn_layer(&far_layer, rd8(scratch_a) != 0);
}

/*
 * @routine C0:8566 FlightPlaceHorizon
 * WHAT IT DOES: Finds the columns of the two layers above the horizon for the heading.
 * HOW: The heading is made a multiple of 4. What it lacks to a full circle, in
 * 256ths, times the width of each picture gives its column.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FlightPlaceHorizon(void)
{
    u16 heading = rd16(flight_heading) & 0x3FC;
    wr16(flight_heading, heading);
    wr8(WRMPYA, (u8)((heading ^ 0x3FF) >> 2));
    wr8(WRMPYB, near_layer.columns);
    wr8(place_count, rd8(RDMPYH));
    wr8(WRMPYB, far_layer.columns);
    wr8(place_next, rd8(RDMPYH));
}
