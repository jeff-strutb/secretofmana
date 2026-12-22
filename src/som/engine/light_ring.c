/* A round of light that spreads from the hero over the screen and shrinks again, with sparks around it. */
#include "som.h"

/* Half the size of the round is at $18, whether it shrinks at $19, its middle at $1E and $1F. */
enum { LINES = 224, SPARKS = 20, SPARK_BYTES = 8 };
/* Bits of $EC, which the vertical blank interrupt clears. */
enum { NEXT_BLANK = 0x02, NEXT_TWO = 0x0C };
enum { TO_VRAM_WORDS = 0x1801, CHANNEL_6 = 0x40, CHANNEL_7 = 0x80 };

static void wait_blank(u8 bits)
{
    wr8(blank_wanted, bits);
    while (rd8(blank_wanted) & bits) {
    }
}

/* High byte of a product made by the hardware, whose first factor stands already. */
static u8 share_of_factor(u8 value)
{
    wr8(WRMPYB, value);
    return rd8(RDMPYH);
}

/*
 * @routine C2:C976 EffectLightRing
 * WHAT IT DOES: The whole show of the round of light, which stops the game until it is over.
 * HOW: Line effect, tiles and sparks are set up and the table of the circle is made, then it runs.
 * WAITS: for some hundred vertical blanks, as the frames of the show do.
 * Entry: nothing. Exit: nothing.
 */
void EffectLightRing(void)
{
    EffectLightRingPrepare();
    EffectSparksPrepare();
    EffectLightRingCircle();
    EffectLightRingRun();
}

/*
 * @routine C2:C98B EffectLightRingRun
 * WHAT IT DOES: Lets the round of light grow and shrink, then puts the screen back.
 * HOW: One frame for each size from 0 to 255 and one for each back to 0. At the end the window is off, the
 * layers and the colour sums are those of $21 and $23, and the fixed colour is black.
 * WAITS: as each frame does.
 * Entry: nothing. Exit: nothing.
 */
void EffectLightRingRun(void)
{
    wr16(work_i, 0);
    while (true) {
        EffectLightRingFrame();
        u8 size = rd8(work_i);
        if (size == 0xFF) {
            break;
        }
        wr8(work_i, (u8)(size + 1));
    }
    (void)dec8(work_j);
    while (true) {
        EffectLightRingFrame();
        u8 size = rd8(work_i);
        if (size == 0) {
            break;
        }
        wr8(work_i, (u8)(size - 1));
    }

    EffectSparksHide();
    wr8(line_effect_channels, 0);
    wr8(WOBJSEL, 0);
    wr8(TM, rd8(map_main_screens));
    wr8(CGWSEL, 0x02);
    wr8(CGADSUB, rd8(map_colour_sums));
    wr8(COLDATA, 0xE0);
}

/*
 * @routine C2:C9D7 EffectLightRingFrame
 * WHAT IT DOES: One frame of the show.
 * HOW: The round, then the old sparks away, then the new ones.
 * WAITS: as the round does.
 * Entry: nothing. Exit: nothing.
 */
void EffectLightRingFrame(void)
{
    EffectLightRingDraw();
    EffectSparksHide();
    EffectSparksStep();
}

/* The edges of the window in one line, from half the width there. Half a width of 0 makes an empty window. */
static void set_edges(u16 line, u16 from_middle)
{
    u8 middle = rd8(work_o);
    u8 half = rd8(light_ring_widths + from_middle);
    u8 left = middle < half ? 0 : (u8)(middle - half);
    wr8(light_ring_next_edges + line, left);

    u8 right;
    if (left == middle) {
        right = (u8)(left - 1);
    } else {
        right = middle + half > 0xFF ? 0xFF : (u8)(middle + half);
    }
    wr8(light_ring_next_edges + 1 + line, right);
}

/*
 * @routine C2:C9E0 EffectLightRingDraw
 * WHAT IT DOES: Works out the round of light for its size now and shows it.
 * HOW: The edge of a circle of 256 dots stands at $F700. One line of the wanted size is 255 * 256 / size
 * there, in parts of 256; every second line is worked out with the hardware's product and the lines
 * between are the mean of their neighbours. Beyond the end the widths are 0. From the middle's line the
 * left and right edges of the window are put into the table at $F220, first upwards, then downwards. After
 * the wait the light, an eighth of the size, is set for all three colours and the table is copied to
 * $F020, which the line effect reads.
 * WAITS: until the interrupt has cleared bits 2 and 3 of $EC.
 * Entry: nothing. Exit: nothing.
 */
void EffectLightRingDraw(void)
{
    wr8(WRDIVL, 0x00);
    wr8(WRDIVH, 0xFF);
    u8 size = rd8(work_i);
    wr8(WRDIVB, size != 0 ? size : 1);
    u8 part = rd8(RDDIVL);
    wr8(scratch_g, part);
    wr8(scratch_h, part);
    u8 whole = rd8(RDDIVH);
    wr8(scratch_i, whole);
    wr8(scratch_i + 1, 0);

    wr8(WRMPYA, rd8(work_i));
    wr8(light_ring_widths, share_of_factor(rd8(circle_table)));
    u8 height = whole;
    u8 height_part = part;
    u16 line = 2;
    while (true) {
        u8 half = share_of_factor(rd8(circle_table + height));
        wr8(light_ring_widths + line, half);
        wr8(flight_moving_pictures + 1279 + line, (u8)((half + rd8(flight_moving_pictures + 1278 + line)) >> 1));
        line += 2;
        if (line >= LINES) {
            break;
        }
        bool carry = false;
        height_part = add8(height_part, part, &carry);
        wr8(scratch_g, height_part);
        height = add8(height, whole, &carry);
        if (carry) {
            for (line--; line < LINES; line++) {
                wr8(light_ring_widths + line, 0);
            }
            break;
        }
    }

    int middle_line = rd8(work_p) * 2;
    u16 from_middle = 0;
    for (int at = middle_line; at >= 0; at -= 2) {
        set_edges((u16)at, from_middle);
        from_middle++;
    }
    wr8(scratch_i, (u8)(LINES - rd8(work_p)));
    from_middle = 0;
    do {
        set_edges((u16)(middle_line + from_middle * 2), from_middle);
        from_middle++;
    } while (dec8(scratch_i) != 0);

    wr8(line_effect_channels, 0x04);
    u8 light = (rd8(work_i) >> 3) | 0xE0;
    wait_blank(NEXT_TWO);
    wr8(COLDATA, light);
    wr8(WOBJSEL, 0x30);
    wr8(CGWSEL, 0x20);
    wr8(TM, 0x13);
    wr8(CGADSUB, 0x33);
    for (u32 i = 0; i < LINES * 2; i += 2) {
        wr16(light_ring_edges + i, rd16(light_ring_next_edges + i));
    }
}

/*
 * @routine C2:CB1A EffectLightRingPrepare
 * WHAT IT DOES: Sets up the line effect of the round of light and finds its middle.
 * HOW: Channel 2 writes both edges of the first window from the table at $7E:F018: 127 lines from $F020
 * and 96 from $F11E. The middle is the first hero's place on the screen, at the height of his body.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EffectLightRingPrepare(void)
{
    wr16(DMAP2, 0x2641);
    wr16(A1T2L, PTR(light_ring_table));
    wr16(A1B2, 0x007E);
    wr16(DAS2H, 0x7E00);
    wr16(flight_moving_pictures + 25, PTR(light_ring_edges));
    wr16(flight_moving_pictures + 28, 0xF11E);
    wr16(flight_moving_pictures + 30, 0);

    wr16(work_o, rd16(object_screen_x));
    u16 height = rd16(object_height) & 0x007F;
    height = (u16)(height + rd16(object_lift));
    wr8(work_p, (u8)(rd16(object_screen_y) - height));
    wr8(light_ring_table, 0x80 | 127);
    wr8(flight_moving_pictures + 27, 0x80 | 96);
}

/* A sine of up to 256, brought to a byte with 255 for 1. */
static u8 sine_to_byte(u32 place)
{
    u8 value = rd8(place + 1) != 0 ? 0xFF : share_of_factor(rd8(place));
    wr8(place, value);
    return value;
}

/*
 * @routine C2:CB6F EffectLightRingCircle
 * WHAT IT DOES: Makes the table of a quarter of a circle: for each height half the width there, both up to
 * 255.
 * HOW: For 256 angles the sine is the height and the cosine the width written there. Heights that no angle
 * hit hold 0 and take the width of the height before; only the first 208 are looked at.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EffectLightRingCircle(void)
{
    enum { TURN_BYTES = 0x200, FILLED = 208 };

    for (u32 angle = 0; angle < TURN_BYTES; angle += 2) {
        wr16(scratch_i, rd16(quarter_sine + angle));
        wr16(scratch_k, rd16(quarter_sine + TURN_BYTES - angle));
        wr8(WRMPYA, 0xFF);
        u8 height = sine_to_byte(scratch_i);
        u8 width = sine_to_byte(scratch_k);
        wr8(circle_table + height, width);
    }

    wr8(scratch_i, 0xFF);
    for (u32 height = 0; height < FILLED; height++) {
        u8 width = rd8(circle_table + height);
        if (width == 0) {
            width = rd8(scratch_i);
            wr8(circle_table + height, width);
        }
        wr8(scratch_i, width);
    }
}

/*
 * @routine C2:CBEF EffectSparksStep
 * WHAT IT DOES: Moves and draws the twenty sparks of the round of light.
 * HOW: $08 counts the bytes of the sprites written.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EffectSparksStep(void)
{
    wr16(scratch_i, 0);
    for (u16 spark = 0; spark < SPARKS * SPARK_BYTES; spark += SPARK_BYTES) {
        EffectSparkMove(spark);
    }
}

/* A sine from the table, at most 255. */
static u16 sine_at(u16 angle_bytes)
{
    u16 sine = rd16(quarter_sine + angle_bytes);
    return sine >= 0x100 ? 0xFF : sine;
}

static void turn_over(u32 place)
{
    wr8(place, rd8(place) ^ 0xFF);
    wr8(place + 1, rd8(place + 1) ^ 0xFF);
}

/*
 * @routine C2:CC07 EffectSparkMove
 * WHAT IT DOES: One frame of one spark: it flies out from the middle, slower and slower, and starts again.
 * HOW: Its eight bytes from $F640 on: how far it flies, its time and what is added to it each frame, its
 * direction in 256 parts of a circle, a byte not used, the time of its picture and its sprite's tile and
 * look. When its time is up it starts again, turned by a 32nd of the circle and with another distance;
 * while the round shrinks and is less than half its size it stays out at 255 instead. Sine and cosine of
 * the direction times the distance give the place. A spark whose place across or down does not fit in a
 * byte is not drawn.
 * WAITS: no.
 * Entry: the spark's offset. Exit: nothing.
 */
void EffectSparkMove(u16 spark)
{
    enum { NEAR_OR_FAR = 0x10, OTHER_WAY = 0x08, PICTURE_SPEED = 0x55, FIRST_TILE = 0x20 };
    enum { SECOND_QUARTER = 0x40, HALF_TURN = 0x80, QUARTER_BYTES = 0x200, HALF_SPRITE = 4 };

    if ((rd8(work_i) & 3) == 0) {
        u8 picture = (u8)(rd8(spark_picture_time + spark) + PICTURE_SPEED);
        wr8(spark_picture_time + spark, picture);
        wr8(spark_tile + spark, (u8)((picture & 3) << 1) | FIRST_TILE);
    }

    u16 time = rd8(spark_time + spark);
    time = (u16)(time + rd8(spark_speed + spark));
    if (time > 0xFF) {
        wr8(spark_direction + spark, rd8(spark_direction + spark) ^ OTHER_WAY);
        wr8(spark_distance + spark, rd8(spark_distance + spark) ^ NEAR_OR_FAR);
        time = 0;
        if ((rd8(work_j) & 0x80) && !(rd8(work_i) & 0x80)) {
            wr8(spark_speed + spark, 0);
            time = 0xFF;
            wr8(spark_distance + spark, 0xFF);
        }
    }
    wr8(spark_time + spark, (u8)time);

    u16 way_out = (u16)(0x100 - rd16(quarter_sine + (time ^ 0xFF) * 2u));
    u8 distance;
    if (way_out >= 0x100) {
        distance = rd8(spark_distance + spark);
    } else {
        wr8(WRMPYA, (u8)way_out);
        distance = share_of_factor(rd8(spark_distance + spark));
    }
    wr8(scratch_a, distance);

    u8 direction = rd8(spark_direction + spark);
    u16 angle = direction & 0x3F;
    if (direction & SECOND_QUARTER) {
        angle ^= 0x3F;
    }
    angle = (u16)(angle << 3);
    wr16(scratch_c, sine_at(angle));
    wr16(scratch_e, sine_at((u16)(QUARTER_BYTES - angle)));

    wr8(WRMPYA, rd8(scratch_a));
    wr8(scratch_c, share_of_factor(rd8(scratch_c)));
    wr8(scratch_e, share_of_factor(rd8(scratch_e)));
    if (direction >= SECOND_QUARTER && direction < HALF_TURN + SECOND_QUARTER) {
        turn_over(scratch_e);
    }
    if (direction & HALF_TURN) {
        turn_over(scratch_c);
    }

    u16 across = (u16)(rd8(work_o) - HALF_SPRITE);
    across = (u16)(across + rd16(scratch_c));
    if (across >= 0x100) {
        return;
    }
    wr16(scratch_c, across);
    u16 down = (u8)(rd8(work_p) - HALF_SPRITE);
    down = (u16)(down + rd16(scratch_e));
    if (down >= 0x100) {
        return;
    }
    wr16(scratch_d, down);
    u16 sprite = rd16(scratch_i);
    wr16(sprite_table + 256 + sprite, rd16(scratch_c));
    wr16(sprite_table + 258 + sprite, rd16(spark_tile + spark));
    wr16(scratch_i, (u16)(sprite + 4));
}

/*
 * @routine C2:CD55 EffectSparksHide
 * WHAT IT DOES: Takes the sprites of the twenty sparks off the screen.
 * HOW: Writes a place below the picture, the last sprite first.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EffectSparksHide(void)
{
    for (int i = (SPARKS - 1) * 4; i >= 0; i -= 4) {
        wr16(sprite_table + 256 + (u32)i, 0xE0FF);
    }
}

/*
 * @routine C2:CD67 EffectSparksPrepare
 * WHAT IT DOES: Gets the sparks ready.
 * HOW: Their tiles and colours, then their records.
 * WAITS: as sending the tiles does.
 * Entry: nothing. Exit: nothing.
 */
void EffectSparksPrepare(void)
{
    EffectSparksSendTiles();
    EffectSparksStart();
}

/*
 * @routine C2:CD70 EffectSparksSendTiles
 * WHAT IT DOES: Loads the sparks' colours and sends their four tiles.
 * HOW: The colour set $83 is loaded the way an effect on the second hero gets his, and five of its colours
 * are copied to the palettes at $BE00 as well. In the vertical blank four tiles from $7E:39E0 on go to
 * $7200 in the video memory, an empty one from $7E:CB00 behind each, and eight empty ones to $7300, the
 * row below.
 * WAITS: until the interrupt has cleared bit 1 of $EC.
 * Entry: nothing. Exit: nothing.
 */
void EffectSparksSendTiles(void)
{
    enum { SECOND_HERO = 0x0200, SPARK_COLOURS = 0x83, TILE_BYTES = 32 };
    enum { SPARK_TILES = 0x39E0, EMPTY_TILE = 0xCB00 };

    wr16(object_now, SECOND_HERO);
    wr8(object_effect_colours + SECOND_HERO, SPARK_COLOURS);
    EffectPictureGatherFar();
    wr16(moved_palettes + 396, rd16(sprite_palettes + 140));
    wr16(moved_palettes + 398, rd16(sprite_palettes + 142));
    wr16(moved_palettes + 400, rd16(sprite_palettes + 144));
    wr16(moved_palettes + 402, rd16(sprite_palettes + 146));
    wr16(moved_palettes + 404, rd16(sprite_palettes + 148));

    wr16(DMAP7, TO_VRAM_WORDS);
    wr16(DMAP6, TO_VRAM_WORDS);
    wr8(A1B7, 0x7E);
    wr8(A1B6, 0x7E);
    wait_blank(NEXT_BLANK);

    wr16(A1T7L, SPARK_TILES);
    wr8(VMAIN, 0x80);
    wr16(VMADDL, 0x7200);
    for (int i = 0; i < 4; i++) {
        wr16(DAS7L, TILE_BYTES);
        wr16(DAS6L, TILE_BYTES);
        wr8(MDMAEN, CHANNEL_7);
        wr16(A1T6L, EMPTY_TILE);
        wr8(MDMAEN, CHANNEL_6);
    }
    wr16(VMADDL, 0x7300);
    for (int i = 0; i < 8; i++) {
        wr16(A1T6L, EMPTY_TILE);
        wr16(DAS6L, TILE_BYTES);
        wr8(MDMAEN, CHANNEL_6);
    }
}

/*
 * @routine C2:CE11 EffectSparksStart
 * WHAT IT DOES: Gives the twenty sparks their first records.
 * HOW: Copies 160 bytes from the ROM, the last first, as words that overlap by a byte.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EffectSparksStart(void)
{
    for (int i = SPARKS * SPARK_BYTES - 2; i >= 0; i--) {
        wr16(spark_distance + (u32)i, rd16(spark_starts + (u32)i));
    }
}
