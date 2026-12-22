/* The ring's icons: from their packed form in ROM to video memory. */
#include "som.h"

enum { ICONS = 12, NO_ICON = 0xFF, NO_ENTRY = 0xFFFF };
enum { ICON_LIST = 0x1880, NUMBER_LIST = 0x18C0 };
enum { INNER_CHOICE = 0x80 };                   /* bit of $1803: an element's spells are open */
/* Where a tile is unpacked, and where it is put together. */
enum { PACKED_TILE = 0x18C0, MADE_TILE = 0x18E0 };
enum { TILE_ROWS = 8, PACKED_TILE_SIZE = 24, TILE_WORDS = 16 };
/* The finished icon: two tiles for its upper half, two for its lower one. */
enum { ICON_UPPER = 0x1900, ICON_LOWER = 0x1940, HALF_SIZE = 0x40 };
enum { ICON_WIDTH = 0x20, ROW_BELOW = 0x100 };  /* in words of video memory */
enum { COLORS_PER_ICON = 5, COLORS_PER_PALETTE = 15, BEFORE_FIRST = 0xFB };

/*
 * @routine D0:C856 RingLoadTwelveIcons
 * WHAT IT DOES: Sends twelve icons, given by their numbers, to video memory together with their colors.
 * HOW: The numbers at $18C0 become the list of icons at $1880; then pictures and colors are sent.
 * WAITS: for the vertical blank, for each icon.
 * Entry: where in video memory they go; the numbers at $18C0, $FF for none. Exit: nothing.
 */
void RingLoadTwelveIcons(u16 vram)
{
    RingSetBanks();
    wr16(ring_out_of_sight, vram);
    RingListByNumbers();
    RingSendTwelveIcons();
    RingIconsReturn();
}

/*
 * @routine D0:C868 RingIconsReturn
 * WHAT IT DOES: The common way out of the far routines for icons.
 * HOW: The original pulls the direct page, the data bank and the flags saved at the start. Nothing of that
 * is left in the C.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void RingIconsReturn(void)
{
}

/*
 * @routine D0:C86C RingListByNumbers
 * WHAT IT DOES: Turns twelve numbers into the list of icons.
 * HOW: The second word of the table at D8:FD60 is the place of the magic ring's icons behind that table;
 * the numbers count from there. $FF becomes $FFFF, no icon.
 * WAITS: no.
 * Entry: the numbers at $18C0. Exit: the list at $1880.
 */
void RingListByNumbers(void)
{
    for (u16 i = 0; i < ICONS; i++) {
        u8 number = rd8(at_pointer + (u16)(NUMBER_LIST + i));
        u16 icon = NO_ENTRY;
        if (number != NO_ICON) {
            u16 place = (u16)((number << 1) + rd16(ring_icon_tables + 2));
            icon = rd16(ring_icon_tables + place);
        }
        wr16(DP(at_pointer, ICON_LIST + i * 2), icon);
    }
}

/*
 * @routine D0:C8A3 RingSendTwelveIcons
 * WHAT IT DOES: Sends the twelve icons of the list to video memory, then their colors.
 * HOW: Behind the eighth icon the place skips the row that the lower halves have taken. The colors are
 * made at $0780 and go straight to the last four sprite palettes.
 * WAITS: for the vertical blank, for each icon.
 * Entry: the list at $1880, the place in $180C. Exit: nothing.
 */
void RingSendTwelveIcons(void)
{
    enum { SPRITE_COLORS = 0xC0, COLOR_BYTES = 0x80, ROW_FULL = 5 };

    wr8(ring_entry_word, BEFORE_FIRST);
    u16 entry = ICON_LIST;
    for (u8 left = ICONS; left != 0; left--) {
        entry = RingSendEntryIcon(entry).x;
        if (left == ROW_FULL) {
            wr16(ring_out_of_sight, (u16)(rd16(ring_out_of_sight) + ROW_BELOW));
        }
    }
    RingColorsOfTwelve();
    wr8(CGADD, SPRITE_COLORS);
    wr8(DMAP5, 0);
    wr8(BBAD5, 0x22);
    wr16(A1T5L, 0x0780);
    wr8(A1B5, 0);
    wr16(DAS5L, COLOR_BYTES);
    wr8(MDMAEN, 0x20);
}

/*
 * @routine D0:C8FB RingSendIcons
 * WHAT IT DOES: Sends the icons of the ring that is being built to video memory.
 * HOW: Begins with the first five colors of a palette and the head of the list.
 * WAITS: for the vertical blank, for each icon.
 * Entry: the list at $1880. Exit: only the high byte means anything.
 */
u16 RingSendIcons(void)
{
    wr8(ring_entry_word, BEFORE_FIRST);
    return RingSendSpellIcons(ICON_LIST);
}

/*
 * @routine D0:C90B RingSendSpellIcons
 * WHAT IT DOES: Sends the three spells of an element, or, when none is open, the twelve icons of a ring.
 * HOW: Spells have two pictures each. Three passes, one for each spell, starting at $6E00.
 * WAITS: for the vertical blank, for each icon.
 * Entry: the first entry's address. Exit: only the high byte means anything.
 */
u16 RingSendSpellIcons(u16 entry)
{
    if (!(rd8(ring_pick_flags) & INNER_CHOICE)) {
        return RingSendTwelve(entry);
    }
    wr16(ring_out_of_sight, 0x6E00);
    entry = RingSendSpellIcon(entry).x;
    entry = RingSendSpellIcon(entry).x;
    return RingSendSpellIcon(entry).a;
}

/*
 * @routine D0:C91E RingSendSpellIcon
 * WHAT IT DOES: Sends a spell's icon and, for one that blinks, its second picture.
 * HOW: The high byte of the entry's word at $18A0 not being zero asks for the second picture. It is the
 * next icon in ROM and goes $200 words behind the first one. Then the place is put back to the one for the
 * next entry's first picture.
 * WAITS: for the vertical blank, for each picture.
 * Entry: the entry's address. Exit: the place, and the next entry's address.
 */
struct r_a16_x16 RingSendSpellIcon(u16 entry)
{
    enum { TO_SECOND = 0x01E0 };

    u16 next = RingSendEntryIcon(entry).x;
    u16 place = rd16(ring_out_of_sight);
    wr16(ring_out_of_sight, (u16)(place + TO_SECOND));
    u16 sent = (u16)(next - 2);
    if (rd16(DP(at_pointer, sent)) != NO_ENTRY && (rd16(DP(at_pointer + 32, sent)) & 0xFF00)) {
        u16 icon = rd16(DP(at_pointer, sent));
        (void)RingSendIcon((u8)(icon + 1), sent);
    }
    wr16(ring_out_of_sight, place);
    return (struct r_a16_x16){ place, next };
}

/*
 * @routine D0:C94B RingSendTwelve
 * WHAT IT DOES: Sends the twelve icons of a ring to video memory.
 * HOW: Eight in a row from $6E00 on, and four from $7000 on.
 * WAITS: for the vertical blank, for each icon.
 * Entry: the first entry's address. Exit: only the high byte means anything.
 */
u16 RingSendTwelve(u16 entry)
{
    entry = RingSendIconTo(0x6E00, entry);
    for (int i = 0; i < 7; i++) {
        entry = RingSendEntryIcon(entry).x;
    }
    entry = RingSendIconTo(0x7000, entry);
    entry = RingSendEntryIcon(entry).x;
    entry = RingSendEntryIcon(entry).x;
    return RingSendEntryIcon(entry).a;
}

/*
 * @routine D0:C976 RingSendIconTo
 * WHAT IT DOES: Sends one icon to a new place in video memory.
 * HOW: Sets the place and goes on.
 * WAITS: for the vertical blank.
 * Entry: the place, the entry's address. Exit: the next entry's address.
 */
u16 RingSendIconTo(u16 vram, u16 entry)
{
    wr16(ring_out_of_sight, vram);
    return RingSendEntryIcon(entry).x;
}

/*
 * @routine D0:C979 RingSendEntryIcon
 * WHAT IT DOES: Sends the icon of an entry of the list to video memory.
 * HOW: Goes on to the next five colors. The icon's number is the low byte of the entry; for no entry icon
 * 0 is sent.
 * WAITS: for the vertical blank.
 * Entry: the entry's address. Exit: as RingSendIcon.
 */
struct r_a16_x16 RingSendEntryIcon(u16 entry)
{
    RingNextIconColors();
    u8 icon = rd8(AT(0x00, entry));
    if (icon != NO_ICON) {
        return RingSendIcon(icon, entry);
    }
    return RingSendIcon(0, entry);
}

/* Two of the icon's tiles to video memory. */
static void send_half(u16 vram, u16 from)
{
    wr16(VMADDL, vram);
    wr8(DMAP5, 1);
    wr8(BBAD5, 0x18);
    wr16(A1T5L, from);
    wr8(A1B5, 0);
    wr16(DAS5L, HALF_SIZE);
    wr8(MDMAEN, 0x20);
}

/*
 * @routine D0:C986 RingSendIcon
 * WHAT IT DOES: Unpacks an icon and sends it to video memory.
 * HOW: The four tiles are made at $1900. The upper two go to the place in $180C, the lower two one row of
 * 16 tiles further. It waits for the blank only if none is going on, and not at all when the menu's result
 * at $19F0 is a window menu. Then the place goes on by two tiles.
 * WAITS: for the vertical blank.
 * Entry: the icon's number, the entry's address. Exit: the new place, and the next entry's address.
 */
struct r_a16_x16 RingSendIcon(u8 icon, u16 entry)
{
    enum { FROM_WINDOW_MENU = 0xC0 };

    RingUnpackIcon(icon);
    if (rd8(menu_action) != FROM_WINDOW_MENU) {
        while (!(rd8(HVBJOY) & 0x80)) {
        }
    }
    send_half(rd16(ring_out_of_sight), ICON_UPPER);
    send_half((u16)(rd16(ring_out_of_sight) + ROW_BELOW), ICON_LOWER);
    u16 place = (u16)(rd16(ring_out_of_sight) + ICON_WIDTH);
    wr16(ring_out_of_sight, place);
    return (struct r_a16_x16){ place, (u16)(entry + 2) };
}

/*
 * @routine D0:C9FC RingNextIconColors
 * WHAT IT DOES: Goes on to the five colors of a palette that the next icon uses.
 * HOW: $1810 goes 0, 5, 10 and round again; three icons share a palette.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void RingNextIconColors(void)
{
    u8 first = (u8)(rd8(ring_entry_word) + COLORS_PER_ICON);
    if (first >= COLORS_PER_PALETTE) {
        first = 0;
    }
    wr8(ring_entry_word, first);
}

/* Fetches a tile of three planes and lays it out like one of four, the planes 0 and 1 side by side. */
static void fetch_packed_tile(u32 table, u16 from)
{
    u16 row = PACKED_TILE;

    for (int i = 0; i < TILE_ROWS; i++) {
        u8 plane = rd8(table + from);
        wr8(at_pointer + row, plane);
        from++;
        plane = rd8(table + from);
        wr8(at_pointer + 1 + row, plane);
        from++;
        plane = rd8(table + from);
        wr8(at_pointer + 16 + row, plane);
        from++;
        row = (u16)(row + 2);
    }
}

/*
 * @routine D0:CA10 RingUnpackTile
 * WHAT IT DOES: Unpacks a tile of three planes from bank D4 for another part of the game.
 * HOW: As for the icons, with the first color given. Nothing found gets here.
 * WAITS: no.
 * Entry: the first color less one in the low byte, the tile's place in bank D4, where in work RAM it goes.
 * Exit: nothing.
 */
void RingUnpackTile(u16 first_color, u16 from, u16 to)
{
    RingSetBanks();
    wr8(ring_entry_word, LO(first_color));
    wr16(ring_scratch_word, to);
    fetch_packed_tile(held_picture_tiles, from);
    RingTileToFourPlanes();
    u16 out = rd16(ring_scratch_word);
    u16 made = MADE_TILE;
    for (int i = 0; i < TILE_WORDS; i++) {
        wr16(at_pointer + out, rd16(at_pointer + made));
        out = (u16)(out + 2);
        made = (u16)(made + 2);
    }
    RingIconsReturn();
}

/*
 * @routine D0:CA6E RingUnpackIcon
 * WHAT IT DOES: Unpacks the four tiles of an icon to $1900.
 * HOW: An icon takes 96 bytes at D2:8400, four tiles of 24.
 * WAITS: no.
 * Entry: the icon's number. Exit: nothing.
 */
void RingUnpackIcon(u8 icon)
{
    struct r_x16_y16 at = { (u16)(icon * 4 * PACKED_TILE_SIZE), ICON_UPPER };

    for (int i = 0; i < 4; i++) {
        at = RingUnpackIconTile(at.x, at.y);
    }
}

/*
 * @routine D0:CA8B RingUnpackIconTile
 * WHAT IT DOES: Unpacks one tile of an icon.
 * HOW: Fetched to $18C0, turned into four planes at $18E0, and copied from there.
 * WAITS: no.
 * Entry: the tile's place behind D2:8400, where in work RAM it goes. Exit: both places for the next tile.
 */
struct r_x16_y16 RingUnpackIconTile(u16 from, u16 to)
{
    fetch_packed_tile(ring_icon_pictures, from);
    RingTileToFourPlanes();
    u16 made = MADE_TILE;
    for (int i = 0; i < TILE_WORDS; i++) {
        wr16(AT(0x00, to), rd16(DP(at_pointer, made)));
        made = (u16)(made + 2);
        to = (u16)(to + 2);
    }
    return (struct r_x16_y16){ (u16)(from + PACKED_TILE_SIZE), to };
}

/* Takes the leftmost dot's bit out of a plane. */
static u8 take_bit(u32 plane)
{
    u8 bits = rd8(plane);
    wr8(plane, (u8)(bits << 1));
    return bits >> 7;
}

/* Puts a dot's bit into a plane from the right. */
static void put_bit(u32 plane, u8 bit)
{
    u8 bits = rd8(plane);
    wr8(plane, (u8)(bits << 1 | bit));
}

/*
 * @routine D0:CAD6 RingTileToFourPlanes
 * WHAT IT DOES: Turns a tile of three planes into one of four that uses the icon's own five colors of a
 * palette.
 * HOW: Dot by dot. Color 7 becomes 0, which is clear; to any other the first color in $1810 is added. The
 * planes are shifted out at $18C0 and in at $18E0.
 * WAITS: no.
 * Entry: the tile at $18C0. Exit: the tile at $18E0.
 */
void RingTileToFourPlanes(void)
{
    enum { CLEAR = 7 };

    u16 row = PACKED_TILE;
    for (int i = 0; i < TILE_ROWS; i++) {
        for (int dot = 0; dot < 8; dot++) {
            u8 color = take_bit(DP(at_pointer + 16, row));
            color = (u8)(color << 1 | take_bit(DP(at_pointer + 1, row)));
            color = (u8)(color << 1 | take_bit(DP(at_pointer, row)));
            color = color == CLEAR ? 0 : (u8)(color + rd8(ring_entry_word));
            put_bit(DP(at_pointer + 32, row), color & 1);
            put_bit(DP(at_pointer + 33, row), color >> 1 & 1);
            put_bit(DP(icon_upper_planes, row), color >> 2 & 1);
            put_bit(DP(icon_upper_planes + 1, row), color >> 3 & 1);
        }
        row = (u16)(row + 2);
    }
}

/*
 * @routine D0:CDF9 RingSendFrameTiles
 * WHAT IT DOES: Sends the pictures of the frame and the marks to video memory.
 * HOW: Ten pieces of two tiles from D2:C680 on. The bytes at D0:CE53 give the tile each goes to, counted
 * from the 256th sprite tile on.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void RingSendFrameTiles(void)
{
    enum { TILES = 0xC680, TILES_BANK = 0xD2, PIECE = 0x40, ALL = 0x0280 };

    wr16(ring_scratch_word, TILES_BANK);
    u16 piece = 0;
    for (u16 done = 0; done < ALL; done = (u16)(done + PIECE)) {
        u16 tile = (u16)((rd16(ring_frame_tiles + piece) & 0xFF) + 0x0100);
        wr16(VMADDL, (u16)((tile << 4) + 0x6000));
        wr16(A1T5L, (u16)(done + TILES));
        wr16(DAS5L, PIECE);
        wr8(DMAP5, 1);
        wr8(BBAD5, 0x18);
        wr8(A1B5, rd8(ring_scratch_word));
        wr8(MDMAEN, 0x20);
        piece++;
    }
}
