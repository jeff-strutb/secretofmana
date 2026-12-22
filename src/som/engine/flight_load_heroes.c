/* The pictures and colours of the three heroes for the flight without the creature. */
#include "som.h"

/* The tumbling heroes are drawn with the frames $86 to $91, four for each of three ways to begin. */
enum { FIRST_FRAME = 0x86, FRAMES = 12, FRAMES_OF_ONE = 4 };

/*
 * @routine C1:FB01 FlightLoadHeroes
 * WHAT IT DOES: Makes the pictures of the heroes who tumble through the air.
 * HOW: Sets the data bank to work RAM round the routine that does it.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FlightLoadHeroes(void)
{
    FlightMakeHeroFrames();
}

static u8 next_way(u8 way)
{
    way += FRAMES_OF_ONE;
    if (way >= FRAMES) {
        way -= FRAMES;
    }
    return way;
}

/*
 * @routine C1:FB0D FlightMakeHeroFrames
 * WHAT IT DOES: Makes four frames for each of the three heroes.
 * HOW: The frame counter decides which hero begins with which four frames; the three always differ. Each
 * hero gets a first tile and a row of colours. Then in four rounds each hero's next frame is made.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FlightMakeHeroFrames(void)
{
    enum {
        HERO_1 = 0x0000, HERO_2 = 0x0200, HERO_3 = 0x0400,
        LOOK_1 = 0x3A00, LOOK_2 = 0x3C08, LOOK_3 = 0x3E20
    };

    u8 way = rd8(frame_counter) & 0x0F;
    while (way >= 3) {
        way -= 3;
    }
    way *= FRAMES_OF_ONE;
    wr8(object_forced_frame, (u8)(way + FIRST_FRAME));
    way = next_way(way);
    wr8(girl_forced_frame, (u8)(way + FIRST_FRAME));
    way = next_way(way);
    wr8(sprite_child_forced_frame, (u8)(way + FIRST_FRAME));

    wr16(object_body_tile, LOOK_1);
    wr16(girl_body_tile, LOOK_2);
    wr16(sprite_child_body_tile, LOOK_3);
    wr16(work_o, FRAMES_OF_ONE);
    wr16(work_m, 0);
    do {
        FlightMakeHeroFrame(HERO_1);
        FlightMakeHeroFrame(HERO_2);
        FlightMakeHeroFrame(HERO_3);
    } while (dec8(work_o) != 0);
}

/*
 * @routine C1:FB79 FlightMakeHeroFrame
 * WHAT IT DOES: Makes the next frame of one hero, loads its tiles and notes its pieces.
 * HOW: The frame's entry in bank D1 gives how the picture is turned over and its number in the hero's own
 * list of pictures. The object routines make the pieces and the list of tiles, at $0E00 and up. After that
 * the first tile moves on by $28, and by $10 more if that would lie in the second of two rows (the
 * carry of the first sum goes into the second, which only counts past the end of the 256 tiles).
 * WAITS: no.
 * Entry: x the hero's record. Exit: nothing.
 */
void FlightMakeHeroFrame(u16 hero)
{
    enum { FRAMES_BANK = 0xD1, TILES_LIST_PAGE = 0x0E, NEXT_PICTURE = 0x28, SECOND_ROW = 0x10 };

    wr8(object_body_tiles + 1 + hero, TILES_LIST_PAGE);
    wr8(object_priority + hero, 0);
    wr8(scratch_c, FRAMES_BANK);
    u16 at = (u16)(rd8(object_forced_frame + hero) << 1);
    wr16(scratch_a, (u16)(at + rd16(object_frame_list + hero)));
    u16 frame = rd16(rd24(scratch_a));
    wr16(scratch_a, (u16)(HI(frame) << 1));
    wr8(object_flips + hero, LO(frame) & 0xC0);
    u8 bank = rd8(object_body_bank + hero);
    wr8(scratch_c, bank);
    wr8(work_c, bank);
    u16 list = rd16(object_body_list + hero);
    list += rd16(scratch_a);
    wr16(scratch_a, list);
    u16 picture = rd16(rd24(scratch_a));
    wr16(object_now, hero);
    ObjectMakeFrameFar(picture);
    FlightSendHeroTiles();

    hero = rd16(object_now);
    inc8(object_forced_frame + hero);
    bool carry = false;
    u8 tile = add8(rd8(object_body_tile + hero), NEXT_PICTURE, &carry);
    if (tile & SECOND_ROW) {
        tile = add8(tile, SECOND_ROW, &carry);
    }
    wr8(object_body_tile + hero, tile);
}

/*
 * @routine C1:FBDC FlightSendHeroTiles
 * WHAT IT DOES: Sends the tiles of the frame just made to video memory and keeps its pieces.
 * HOW: All eight DMA channels are set up, one a tile. The first run sends the upper tiles of the four
 * pieces of 16 by 16 dots, the second the lower ones, a row of tiles further down.
 * WAITS: no; the screen must be off.
 * Entry: the hero's record in $14. Exit: nothing.
 */
void FlightSendHeroTiles(void)
{
    enum {
        CHANNELS = 8, NEXT_CHANNEL = 0x10, STEP_AFTER_HIGH = 0x80, WORDS_TO_VIDEO = 0x1801,
        SPRITE_TILES = 0x6000, TILE_NUMBER = 0x01FF, LOWER_TILES = 4
    };

    u16 hero = rd16(object_now);
    u16 tiles = rd16(object_body_tiles + hero);
    u16 first = rd16(object_body_tile + hero) & TILE_NUMBER;
    wr16(scratch_a, (u16)(first * 16 + SPRITE_TILES));
    u8 bank = LO(rd16(object_body_tile_bank + hero));
    for (int channel = 0; channel < CHANNELS; channel++) {
        wr8(A1B0 + channel * NEXT_CHANNEL, bank);
    }
    wr8(VMAIN, STEP_AFTER_HIGH);
    for (int channel = 0; channel < CHANNELS; channel++) {
        wr16(DMAP0 + channel * NEXT_CHANNEL, WORDS_TO_VIDEO);
    }
    FlightSendEightTiles(tiles);
    inc8(scratch_b);
    FlightSendEightTiles((u16)(tiles + LOWER_TILES));
    FlightKeepHeroPieces(hero);
}

/*
 * @routine C1:FC49 FlightSendEightTiles
 * WHAT IT DOES: Sends eight tiles to a place in video memory, one with each DMA channel.
 * HOW: The list has eight bytes for each piece of 16 by 16 dots, the addresses of its four tiles; two of
 * each of four pieces are taken here.
 * WAITS: no.
 * Entry: y the list in bank 0, the place in video memory in $00. Exit: nothing.
 */
void FlightSendEightTiles(u16 list)
{
    enum { CHANNELS = 8, NEXT_CHANNEL = 0x10, TILE_BYTES = 0x20, ALL_CHANNELS = 0xFF };
    static const u8 places[CHANNELS] = { 0x00, 0x02, 0x08, 0x0A, 0x10, 0x12, 0x18, 0x1A };

    wr16(VMADDL, rd16(scratch_a));
    for (int channel = 0; channel < CHANNELS; channel++) {
        wr16(A1T0L + channel * NEXT_CHANNEL, rd16(scratch_a + list + places[channel]));
    }
    for (int channel = 0; channel < CHANNELS; channel++) {
        wr16(DAS0L + channel * NEXT_CHANNEL, TILE_BYTES);
    }
    wr8(MDMAEN, ALL_CHANNELS);
}

/*
 * @routine C1:FCA3 FlightKeepHeroPieces
 * WHAT IT DOES: Keeps the pieces of the frame just made for the time of the flight.
 * HOW: Room for four pieces, four bytes each, is copied to $7E:E700 and up, one frame behind the other. The
 * ones the frame does not have get a place far outside; a frame of none counts as one piece.
 * WAITS: no.
 * Entry: x the hero's record, $1C where the next frame goes. Exit: nothing.
 */
void FlightKeepHeroPieces(u16 hero)
{
    enum { PIECES = 4, PIECE = 4, OUTSIDE = 0x7F7F, WORDS = 8 };

    wr16(scratch_a, WORDS);
    u16 to = rd16(work_m);
    int pieces = rd16(object_body_pieces + hero) & 0x000F;
    if (pieces == 0) {
        pieces = 1;
    }
    for (int piece = pieces; piece < PIECES; piece++) {
        wr16(object_body_list_made + hero + piece * PIECE, OUTSIDE);
    }
    u16 from = hero;
    do {
        wr16(flight_hero_pieces + to, rd16(object_body_list_made + from));
        from += 2;
        to += 2;
    } while (dec16(scratch_a) != 0);
    wr16(work_m, (u16)(rd16(work_m) + PIECES * PIECE));
}

/*
 * @routine C1:FCF7 FlightLoadHeroColours
 * WHAT IT DOES: Loads the colours of the three heroes for the flight without the creature.
 * HOW: Sets $80, $81 and $82 of the objects' colours go into the sprite rows 5, 6 and 7.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FlightLoadHeroColours(void)
{
    enum { FIRST_HERO = 0x80, ROW_5 = 0xA2, ROW_6 = 0xC2, ROW_7 = 0xE2 };

    FlightLoadObjectColours(FIRST_HERO, ROW_5);
    FlightLoadObjectColours(FIRST_HERO + 1, ROW_6);
    FlightLoadObjectColours(FIRST_HERO + 2, ROW_7);
}

/*
 * @routine C1:FD10 FlightLoadObjectColours
 * WHAT IT DOES: Copies one set of 15 colours into the sprite palettes in work RAM.
 * HOW: A set is 30 bytes from C8:1000 on; the multiplier finds it.
 * WAITS: no.
 * Entry: a the set, y the place in the palettes. Exit: nothing.
 */
void FlightLoadObjectColours(u8 set, u16 to)
{
    enum { COLOURS = 15, SET_BYTES = 30 };

    wr8(WRMPYA, set);
    wr8(WRMPYB, SET_BYTES);
    wr8(scratch_a, COLOURS);
    wr8(scratch_b, 0);
    u16 from = rd16(RDMPYL);
    do {
        wr16(sprite_palettes + to, rd16(object_colour_sets + from));
        to += 2;
        from += 2;
    } while (dec16(scratch_a) != 0);
}
