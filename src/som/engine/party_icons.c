/* The little icon beside each hero's hit points: its tiles and its sprite. */
#include "som.h"

/*
 * @routine C1:E61D ScreenIconsDrawFar
 * WHAT IT DOES: Draws the heroes' icons in the status line.
 * HOW: A far door to the routine that follows.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void ScreenIconsDrawFar(void)
{
    ScreenIconsDraw();
}

/*
 * @routine C1:E621 ScreenIconsDraw
 * WHAT IT DOES: Puts the sprites of the heroes' icons beside their hit points.
 * HOW: Nothing before the first flag of the game is set, while $52 is not 0, or while $E8 is 3. Then one
 * sprite for every hero that has a place in the status line, with the palette of his body.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void ScreenIconsDraw(void)
{
    if (rd8(event_flags) == 0 || rd8(logo_stage) != 0 || rd8(map_arrival_kind) == 3) {
        return;
    }
    u8 place = rd8(status_line_place);
    if (place != 0) {
        ScreenIconDraw(W(place, rd8(object_body_list_made + 3)), 0x1E8);
    }
    place = rd8(recharge_tiles + 21);
    if (place != 0) {
        ScreenIconDraw(W(place, rd8(girl_body_list_made + 3)), 0x1EA);
    }
    place = rd8(recharge_tiles + 37);
    if (place != 0) {
        ScreenIconDraw(W(place, rd8(sprite_child_body_list_made + 3)), 0x1EC);
    }
}

/*
 * @routine C1:E668 ScreenIconDraw
 * WHAT IT DOES: Adds the sprite of one hero's icon to the sprite table.
 * HOW: Two cells left of the hero's place, on line $C7, in front of everything, with the palette bits of
 * the attributes given. Then the next sprite's place, and the next pair of bits in the table's second
 * part, are counted on.
 * WAITS: no.
 * Entry: a high byte the place in the status line, low byte the attributes of the hero's body; y the
 * tile. Exit: nothing.
 */
void ScreenIconDraw(u16 a, u16 y)
{
    enum { LINE = 0xC7, PALETTE_BITS = 0x0E, IN_FRONT = 0x3000 };
    u8 place = HI(a);
    u8 attributes = LO(a);

    wr8(scratch_c, (u8)(((place & 0x1F) - 2) * 8));
    wr8(scratch_d, LINE);
    wr16(scratch_a, W(attributes & PALETTE_BITS, 0) | IN_FRONT);
    u16 sprite = rd16(sprite_next);
    wr16(sprite_table + 2 + sprite, y | rd16(scratch_a));
    wr16(sprite_table + sprite, rd16(scratch_c));
    wr16(sprite_next, (u16)(sprite + 4));

    u8 bit = rd8(sprite_high_bit);
    if (bit & 0x40) {
        inc8(sprite_high_byte);
        wr8(sprite_high_bit, 1);
    } else {
        wr8(sprite_high_bit, (u8)(bit << 2));
    }
}

/*
 * @routine C1:E6A4 ScreenIconsSendFar
 * WHAT IT DOES: Sends the tiles of the heroes' icons. Nothing calls it.
 * HOW: A far door.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void ScreenIconsSendFar(void)
{
    (void)ScreenIconsSend();
}

/*
 * @routine C1:E6A8 ScreenIconsRefreshFar
 * WHAT IT DOES: Sends the tiles of the heroes' icons at the next vertical blank.
 * HOW: A far door to the routine that follows.
 * WAITS: for the vertical blank.
 * Entry: nothing. Exit: nothing.
 */
void ScreenIconsRefreshFar(void)
{
    ScreenIconsRefresh();
}

/*
 * @routine C1:E6AC ScreenIconsRefresh
 * WHAT IT DOES: Waits for the vertical blank and sends the tiles of the heroes' icons.
 * HOW: Sets bit 1 of $EC and waits until the interrupt clears it.
 * WAITS: for the vertical blank.
 * Entry: nothing. Exit: nothing.
 */
void ScreenIconsRefresh(void)
{
    enum { ASKED = 2 };

    wr8(blank_wanted, ASKED);
    while (rd8(blank_wanted) & ASKED) {
    }
    (void)ScreenIconsSend();
}

/*
 * @routine C1:E6B6 ScreenIconsSend
 * WHAT IT DOES: Sends the tiles of the three heroes' icons to video memory.
 * HOW: One after another from $7E80, the sprite tiles $1E8, $1EA and $1EC, each by the kind of the hero.
 * WAITS: no; the caller sees to the vertical blank.
 * Entry: nothing. Exit: a the low byte of the place behind the last icon.
 */
u8 ScreenIconsSend(void)
{
    enum { ICONS_VRAM = 0x7E80 };

    wr8(VMAIN, 0x80);
    wr16(scratch_a, ICONS_VRAM);
    (void)ScreenIconSend(rd8(object_body_kind));
    (void)ScreenIconSend(rd8(girl_body_kind));
    return ScreenIconSend(rd8(sprite_child_body_kind));
}

/*
 * @routine C1:E6DA ScreenIconSend
 * WHAT IT DOES: Sends one icon of two by two tiles to video memory.
 * HOW: The kind chooses a line of four tile words in the table at D2:C600: the low two bits, or for
 * kinds from $EC on the lines from 3. The two lower tiles go one row of 16 tiles further.
 * WAITS: no.
 * Entry: a the hero's kind; $0000 the place in video memory. Exit: a the low byte of the next place.
 */
u8 ScreenIconSend(u8 a)
{
    u8 icon = a >= 0xEC ? (u8)(a - 0xE9) : a & 3;
    u16 line = (u16)(icon * 8);

    wr16(VMADDL, rd16(scratch_a));
    ScreenIconSendTile(rd16(status_icon_tiles + line));
    ScreenIconSendTile(rd16(status_icon_tiles + 2 + line));
    wr16(VMADDL, (u16)(rd16(scratch_a) + 0x100));
    ScreenIconSendTile(rd16(status_icon_tiles + 4 + line));
    ScreenIconSendTile(rd16(status_icon_tiles + 6 + line));
    u16 next = (u16)(rd16(scratch_a) + 0x20);
    wr16(scratch_a, next);
    return LO(next);
}

/*
 * @routine C1:E723 ScreenIconSendTile
 * WHAT IT DOES: Sends one tile of 32 bytes from ROM to the place in video memory that is set.
 * HOW: DMA channel 7. The low 11 bits of the word are the tile inside a bank, bits 12 to 14 the bank
 * from $D5.
 * WAITS: no.
 * Entry: a the tile word. Exit: nothing.
 */
void ScreenIconSendTile(u16 a)
{
    enum { TILE_BYTES = 0x20, TO_VMDATA = 0x1801, FIRST_BANK = 0xD5, CHANNEL_7 = 0x80 };

    wr16(A1T7L, (u16)((a & 0x07FF) * TILE_BYTES));
    wr16(DMAP7, TO_VMDATA);
    wr16(DAS7L, TILE_BYTES);
    wr8(A1B7, (u8)((a >> 12 & 7) + FIRST_BANK));
    wr8(MDMAEN, CHANNEL_7);
}
