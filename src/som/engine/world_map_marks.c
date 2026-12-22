/* The map of the world: the frame that shows a place on it and the mark of the goal. */
#include "som.h"

/* The frame is four sprites of 16 dots, one corner turned four ways; the goal is a fifth
   sprite of 8 dots. A sprite word is its line in the high byte, its place across in the low. */
enum {
    HIDDEN = 0xE0FF,
    CORNER_SIZE = 0x10,
    TILE_EMPTY = 0x3FE1, TILE_GOAL = 0x3FE2,
    SPRITE_SIZE = 4,
    SPRITES_BY_CHANNEL_7 = 0x80
};

/* Sends sprites from $0800 on. */
static void send_sprites(u16 bytes)
{
    wr16(OAMADDL, 0);
    wr16(A1T7L, PTR(sprite_table));
    wr16(DMAP7, 0x0400);
    wr8(A1B7, 0);
    wr16(DAS7L, bytes);
    wr8(MDMAEN, SPRITES_BY_CHANNEL_7);
}

/*
 * @routine C2:A801 MapWorldFrameMiddle
 * WHAT IT DOES: Shows the frame in the middle of the screen, blinking.
 * HOW: Hidden for 16 frames of each 32, which hides the goal too. The four sprites are
 * sent.
 * WAITS: no; it is for the vertical blank.
 * Entry: the frame counter. Exit: nothing.
 */
void MapWorldFrameMiddle(u16 a)
{
    if (a & 0x10) {
        wr16(sprite_table, HIDDEN);
        wr16(sprite_table + 4, HIDDEN);
        wr16(sprite_table + 8, HIDDEN);
        wr16(sprite_table + 16, HIDDEN);
        wr16(sprite_table + 12, HIDDEN);
    } else {
        wr16(sprite_table, 0x6070);
        wr16(sprite_table + 4, 0x6080);
        wr16(sprite_table + 8, 0x7070);
        wr16(sprite_table + 12, 0x7080);
    }
    send_sprites(4 * SPRITE_SIZE);
}

/*
 * @routine C2:A852 MapWorldMarksShow
 * WHAT IT DOES: Shows the frame at its place on the map of the world, and the goal.
 * HOW: The goal's tile changes every 8 frames with an empty one; the frame is hidden for
 * 16 frames of each 32. Five sprites are sent.
 * WAITS: no.
 * Entry: the frame counter in $F4. Exit: nothing.
 */
void MapWorldMarksShow(void)
{
    wr16(sprite_table + 18, rd16(frame_counter) & 0x08 ? TILE_GOAL : TILE_EMPTY);
    if (rd16(frame_counter) & 0x10) {
        wr16(sprite_table, HIDDEN);
        wr16(sprite_table + 4, HIDDEN);
        wr16(sprite_table + 8, HIDDEN);
        wr16(sprite_table + 12, HIDDEN);
    } else {
        u16 corner = MapWorldMarksPlace();
        u8 left = LO(corner);
        u8 top = HI(corner);
        u8 right = (u8)(left + CORNER_SIZE);
        u8 bottom = (u8)(top + CORNER_SIZE);
        wr16(sprite_table, corner);
        wr16(sprite_table + 4, W(top, right));
        wr16(sprite_table + 8, W(bottom, left));
        wr16(sprite_table + 12, W(bottom, right));
    }
    send_sprites(5 * SPRITE_SIZE);
}

/*
 * @routine C2:A8C8 MapWorldMarksPlace
 * WHAT IT DOES: Works out where on the screen the frame and the goal are.
 * HOW: The goal is a sixteenth of its place in the world, shown only while bit 6 of $E3 is
 * set; the frame is half of the place in $08 and $0A. The map stands 32 lines higher while
 * $15 is not 0. The borrow of the first subtraction goes into the next.
 * WAITS: no.
 * Entry: the values named. Exit: the frame's upper left corner, line in the high byte.
 */
u16 MapWorldMarksPlace(void)
{
    enum { GOAL_KNOWN = 0x40, HIGHER = 0x20, GOAL_MIDDLE = 8, FRAME_MIDDLE = 0x10 };
    bool carry;

    wr8(scratch_c, rd8(work_f) != 0 ? HIGHER : 0);
    if (rd8(flight_kind) & GOAL_KNOWN) {
        wr16(scratch_a, rd16(flight_hover_x) >> 4);
        u8 line = (u8)(rd16(flight_hover_y) >> 4);
        carry = true;
        line = sub8(line, rd8(scratch_c), &carry);
        line = sub8(line, GOAL_MIDDLE, &carry);
        wr8(sprite_table + 17, line);
        wr8(sprite_table + 16, rd8(scratch_a));
    }

    u8 high = rd8(scratch_i + 1);
    u8 place = (u8)(high << 7 | rd8(scratch_i) >> 1);
    wr8(scratch_a, (u8)(place - FRAME_MIDDLE));
    high = rd8(scratch_k + 1);
    place = (u8)(high << 7 | rd8(scratch_k) >> 1);
    carry = true;
    place = sub8(place, FRAME_MIDDLE, &carry);
    place = sub8(place, rd8(scratch_c), &carry);
    wr8(scratch_b, place);
    return rd16(scratch_a);
}

/*
 * @routine C2:ADEE MapWorldMarksSetUp
 * WHAT IT DOES: Puts the pictures, the sprites and the colour of the marks on the screen.
 * HOW: Writes the tiles by hand to video memory at $7E00 (three tiles) and $7F00 (two), then
 * clears the sprites and sends them.
 * WAITS: no; the screen has to be off.
 * Entry: nothing. Exit: nothing.
 */
void MapWorldMarksSetUp(void)
{
    wr8(VMAIN, 0x80);
    wr8(VMADDL, 0);
    wr8(VMADDH, 0x7E);
    u8 next = MapWorldMarkTile(0);
    next = MapWorldMarkTile(next);
    next = MapWorldMarkTileSecond(next);
    wr8(VMADDL, 0);
    wr8(VMADDH, 0x7F);
    next = MapWorldMarkTile(next);
    (void)MapWorldMarkTile(next);
    MapWorldMarksSprites();
    MapWorldSpritesSend();
}

/* The third and fourth plane of a tile are empty. */
static void send_empty_planes(void)
{
    for (int row = 0; row < 8; row++) {
        wr8(VMDATAL, 0);
        wr8(VMDATAH, 0);
    }
}

/*
 * @routine C2:AE1D MapWorldMarkTile
 * WHAT IT DOES: Sends one tile whose picture is in the first plane, colour 1.
 * HOW: A byte a row from the pictures of the marks.
 * WAITS: no.
 * Entry: the place in the pictures. Exit: the place after the tile.
 */
u8 MapWorldMarkTile(u8 x)
{
    for (int row = 0; row < 8; row++) {
        wr8(VMDATAL, rd8(world_mark_tiles + x));
        wr8(VMDATAH, 0);
        x++;
    }
    send_empty_planes();
    return x;
}

/*
 * @routine C2:AE39 MapWorldMarkTileSecond
 * WHAT IT DOES: Sends one tile whose picture is in the second plane, colour 2.
 * HOW: A byte a row from the pictures of the marks.
 * WAITS: no.
 * Entry: the place in the pictures. Exit: the place after the tile.
 */
u8 MapWorldMarkTileSecond(u8 x)
{
    for (int row = 0; row < 8; row++) {
        wr8(VMDATAL, 0);
        wr8(VMDATAH, rd8(world_mark_tiles + x));
        x++;
    }
    send_empty_planes();
    return x;
}

/*
 * @routine C2:AE55 MapWorldMarksSprites
 * WHAT IT DOES: Hides all sprites, gives the four corners of the frame their tile and sets
 * the frame's colour to white.
 * HOW: The high table is cleared by words that overlap, so one byte after it is cleared
 * too. The first four sprites are large.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MapWorldMarksSprites(void)
{
    enum { SPRITES_END = 0x200, HIGH_TABLE_END = 0x220, FRAME_COLOUR = 0x81 };
    u16 at;

    for (at = 0; at < SPRITES_END; at = (u16)(at + SPRITE_SIZE)) {
        wr16(sprite_table + at, HIDDEN);
    }
    for (; at < HIGH_TABLE_END; at++) {
        wr16(sprite_table + at, 0);
    }
    wr16(sprite_high_table, 0x00AA);
    wr16(sprite_table + 2, 0x3FE0);
    wr16(sprite_table + 6, 0x7FE0);
    wr16(sprite_table + 10, 0xBFE0);
    wr16(sprite_table + 14, 0xFFE0);
    wr8(OBSEL, 0x03);
    wr8(CGADD, FRAME_COLOUR);
    wr8(CGDATA, 0xFF);
    wr8(CGDATA, 0xFF);
}

/*
 * @routine C2:AEA5 MapWorldSpritesSend
 * WHAT IT DOES: Sends the whole sprite table to the screen.
 * HOW: Channel 7 with $220 bytes from $0800.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MapWorldSpritesSend(void)
{
    wr16(OAMADDL, 0);
    wr16(A1T7L, PTR(sprite_table));
    wr16(DMAP7, 0x0400);
    wr16(DAS7L, 0x0220);
    wr8(A1B7, 0);
    wr8(MDMAEN, SPRITES_BY_CHANNEL_7);
}
