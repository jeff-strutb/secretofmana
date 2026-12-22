/* ring_icons.c: the ring's icons and its frame: from their packed form to the sprites' tiles. */
#include "menu/ring_look.h"

#include "data/data.h"
#include "menu/ring.h"
#include "video/video.h"

enum {
    TILE_ROWS = 8, TILE = 32,           /* bytes of a tile of 16 colours */
    PACKED_TILE = 3 * TILE_ROWS,        /* the same in the data: three planes, 8 colours */
    ICON_TILES = 4, ICONS_IN_A_ROW = 8, TILES_IN_A_ROW = 16
};
enum { FIRST_TILE = 0xE0, SECOND_PICTURE = 0x20 };

/*
 * @routine D0:CA8B RingUnpackIconTile
 * @routine D0:CAD6 RingTileToFourPlanes
 * WHAT IT DOES: Turns a tile of 8 colours into one of 16 that uses the icon's own five colours of a palette.
 * HOW: Colour 7 becomes 0, which is clear; to any other the number of the colour before the icon's first is added.
 */
static void unpack_tile(u8 *to, const u8 *from, int first_colour)
{
    for (int row = 0; row < TILE_ROWS; row++, from += 3, to += 2) {
        to[0] = to[1] = to[TILE / 2] = to[TILE / 2 + 1] = 0;
        for (int dot = 7; dot >= 0; dot--) {
            int colour = (from[0] >> dot & 1) | (from[1] >> dot & 1) << 1 | (from[2] >> dot & 1) << 2;
            colour = colour == 7 ? 0 : colour + first_colour;
            to[0] |= (colour & 1) << dot;
            to[1] |= (colour >> 1 & 1) << dot;
            to[TILE / 2] |= (colour >> 2 & 1) << dot;
            to[TILE / 2 + 1] |= (colour >> 3 & 1) << dot;
        }
    }
}

/*
 * @routine D0:C986 RingSendIcon
 * @routine D0:C9FC RingNextIconColors
 * @routine D0:CA6E RingUnpackIcon
 * WHAT IT DOES: Unpacks an icon and sends it: two tiles for its upper half, and the lower two one row of tiles further.
 * HOW: Three icons share a palette, five colours each; `place` on the ring says which five.
 */
static void RingSendIcon(TileSet set, int tile, int icon, int place)
{
    enum { ICONS_PER_PALETTE = 3, ICON_COLOURS = 5 };
    const u8 *packed = &data.ring_icon_pictures[icon * ICON_TILES * PACKED_TILE];
    u8 made[ICON_TILES * TILE];

    for (int i = 0; i < ICON_TILES; i++)
        unpack_tile(made + i * TILE, packed + i * PACKED_TILE, place % ICONS_PER_PALETTE * ICON_COLOURS);
    video_tiles(set, tile, made, 2);
    video_tiles(set, tile + TILES_IN_A_ROW, made + 2 * TILE, 2);
}

/* The tile an icon begins at: eight stand side by side, two tiles each, and the next begin behind their lower halves. */
static int tile_of_place(int first, int place)
{
    return first + place / ICONS_IN_A_ROW * 2 * TILES_IN_A_ROW + place % ICONS_IN_A_ROW * 2;
}

/*
 * @routine D0:C856 RingLoadTwelveIcons
 * @routine D0:C86C RingListByNumbers
 * @routine D0:C8A3 RingSendTwelveIcons
 * WHAT IT DOES: Sends up to twelve icons, given by their numbers, together with their colours.
 */
void RingLoadTwelveIcons(const u8 icons[12], int tile)
{
    RingIcon list[12];
    int count = 0;

    while (count < COUNT(list) && icons[count] != NO_RING_ICON) {
        list[count] = data.ring_icons[ICONS_ELEMENTS + icons[count]];
        RingSendIcon(TILES_MENU_SPRITES, tile_of_place(tile, count), list[count].picture, count);
        count++;
    }
    RingColorsOfTwelve(list, count);
}

/*
 * @routine D0:C8FB RingSendIcons
 * @routine D0:C90B RingSendSpellIcons
 * @routine D0:C91E RingSendSpellIcon
 * @routine D0:C94B RingSendTwelve
 * @routine D0:C976 RingSendIconTo
 * @routine D0:C979 RingSendEntryIcon
 * WHAT IT DOES: Sends the icons of the ring that is being built.
 * HOW: The second picture of a spell that has two is the next icon in the data, and goes two rows of tiles further. There
 * are only three spells, so nothing else is there.
 */
void RingSendIcons(void)
{
    for (int i = 0; i < ring.count; i++) {
        const RingListed *entry = &ring.list[i];
        int tile = tile_of_place(FIRST_TILE, i);

        RingSendIcon(TILES_SPRITES, tile, entry->icon.picture, i);
        if (entry->two_pictures)
            RingSendIcon(TILES_SPRITES, tile + SECOND_PICTURE, entry->icon.picture + 1, i);
    }
}

/*
 * @routine D0:CDF9 RingSendFrameTiles
 * WHAT IT DOES: Sends the pictures of the frame and of the marks: ten pieces of two tiles.
 */
void RingSendFrameTiles(void)
{
    enum { PIECES = 10 };

    for (int i = 0; i < PIECES; i++)
        video_tiles(TILES_SPRITES, 256 + data.ring_frame_tiles[i], &data.ring_frame_pictures[i * 2 * TILE], 2);
}
