/* The moving tiles of a map: setting up their records and having their frames made. */
#include "som.h"

enum { MOST_TILES = 0x10, RECORD_BYTES = 0x10, FRAMES_START = 0x8400, FRAMES_BANK = 0x7F };

/* A tile's word in the ROM: its number, how fast it moves and how. */
enum { TILE_NUMBER = 0x03FF, SPEED_SHIFT = 10, KIND_SHIFT = 12, WORDS_A_TILE_SHIFT = 4 };

/*
 * @routine C1:B17E MapTilesSetUp
 * WHAT IT DOES: Sets up the moving tiles of a map that is being loaded.
 * HOW: $1C is the map's setting: bit 6 says that there are moving tiles, the low
 * six bits which set. The table at $C8:0600 gives the offset of each set's
 * words in bank $C8, and the set ends where the next one begins. No more than 16
 * tiles are taken; their number goes to $9A. An empty set would run through
 * 65536 tiles.
 * WAITS: no.
 * Entry: the setting in $1C; a, of which the high byte is handed on. Exit: a, or what
 * the last tile's frames left in it.
 */
u16 MapTilesSetUp(u16 a)
{
    u8 setting = rd8(work_m);
    if (!(setting & 0x40)) {
        wr8(moving_tiles, 0);
        return a;
    }
    wr8(work_c, 0);

    u16 set = (u16)((setting & 0x3F) * 2);
    u16 end = rd16(moving_tile_sets + 2 + set);
    u16 tiles = (u16)(end - rd16(moving_tile_sets + set)) >> 1;
    if (tiles > MOST_TILES) {
        tiles = MOST_TILES;
    }
    wr16(work_a, tiles);
    wr8(moving_tiles, LO(tiles));

    u16 word = rd16(moving_tile_sets + set);
    wr16(scratch_g, FRAMES_START);
    wr16(object_now, 0);
    u16 left;
    do {
        left = MapTileSetUp(word);
        word = (u16)(word + 2);
    } while (dec16(work_a) != 0);
    return left;
}

/* Copies the tile, with the five behind it, from video memory to where its frames are made. */
static void fetch_tile(u16 place)
{
    enum { WORDS_FROM_VIDEO = 0x3981, BYTES = 0xC0, CHANNEL_7 = 0x80 };

    wr8(VMAIN, 0x80);
    wr16(VMADDL, place);
    wr16(DMAP7, WORDS_FROM_VIDEO);
    wr16(A1T7L, rd16(scratch_g));
    wr16(DAS7L, BYTES);
    (void)rd16(RDVRAML);        /* after the address is set the first word comes twice */
    wr8(A1B7, FRAMES_BANK);
    wr8(MDMAEN, CHANNEL_7);
}

/*
 * @routine C1:B1D0 MapTileSetUp
 * WHAT IT DOES: Fills the record of one moving tile and makes all its frames.
 * HOW: The tile's word in bank $C8 holds the tile's number (bits 0 to 9), its speed (10
 * and 11) and the kind of movement (12 to 15). The speeds take a step every 2, 4, 6 or 8
 * frames; the first step comes earlier for some tiles, by their count in $12, so that not
 * all move at once. The tile is read back from video memory to $7F, at $06, and the
 * routine for its kind makes the other frames behind it and moves $06 on: kinds 0 to 7
 * here, the others in MapTilesMoveByKind.
 * WAITS: no.
 * Entry: the offset of the word; the record's offset in $14, which moves on by 16. Exit:
 * what the making of the frames leaves.
 */
u16 MapTileSetUp(u16 x)
{
    static const u8 first_step_mask[4] = { 1, 3, 3, 7 };

    u16 word = rd16(layer_movements + x);
    u16 record = rd16(object_now);
    wr16(moving_tile_vram + record, (u16)((word & TILE_NUMBER) << WORDS_A_TILE_SHIFT));
    wr16(moving_tile_send + record, W(word >> KIND_SHIFT, 0));

    u8 speed = (u8)(word >> SPEED_SHIFT) & 3;
    u8 timer = rd8(work_c) & first_step_mask[speed];
    inc8(work_c);
    wr16(moving_tile_timer + record, W(speed * 2 + 1, timer));
    wr16(moving_tile_frames + record, rd16(scratch_g));
    wr16(moving_tile_at + record, 0);
    wr16(object_now, (u16)(rd16(object_now) + RECORD_BYTES));

    fetch_tile(rd16(moving_tile_vram + record));

    u16 left = 0;
    u8 kind = rd8(moving_tile_kind + LO(record));
    switch (kind) {
    case 0:
        for (u8 step = 8; step != 0; step--) {
            MapTileRollLeftFirstBytes();
            left = MapTileRollLeftLastBytes();
        }
        return left;
    case 1:
        for (u8 step = 8; step != 0; step--) {
            MapTileRollRightFirstBytes();
            left = MapTileRollRightLastBytes();
        }
        return left;
    case 2:
        for (u8 step = 7; step != 0; step--) {
            MapTileRollLeft();
        }
        return MapTileFramesEnd();
    case 3:
        for (u8 step = 7; step != 0; step--) {
            MapTileRollRight();
        }
        return MapTileFramesEnd();
    case 4:
        return MapTileWave();
    case 5:
        return MapTileWaveUpright();
    case 6:
        for (u8 step = 7; step != 0; step--) {
            MapTileRollUpOddDots();
            MapTileRollUpEvenDots();
        }
        MapTileRollUpOddDots();
        return MapTileFramesEnd();
    case 7:
        for (u8 step = 7; step != 0; step--) {
            MapTileRollDownOddDots();
            MapTileRollDownEvenDots();
        }
        MapTileRollDownOddDots();
        return MapTileFramesEnd();
    default:
        return MapTilesMoveByKind(kind);
    }
}
