/* The sprites in the show of Flammie's coming: a list of five bytes each, and the form the hardware wants. */
#include "som.h"

enum { ENTRY_BYTES = 5, SPRITES = 0x80, SPRITE_BYTES = 4, BIT_BYTES = 0x20 };

/*
 * @routine C6:4604 FlightFlammieAddSprite
 * WHAT IT DOES: Puts one sprite at the end of the list.
 * HOW: The list is at $1100, $4E counts what is in it. An entry has the two upper bits (size, ninth bit of
 * the column), the column, the line, the tile and the attributes, taken from $21, $20, $22, $24, $25.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FlightFlammieAddSprite(void)
{
    u16 entry = (u16)(rd16(flammie_sprite_count) * ENTRY_BYTES);

    inc16(flammie_sprite_count);
    wr8(DP(flammie_sprite_list, entry), rd8(flammie_sprite_size));
    wr8(DP(flammie_sprite_list, entry + 1), rd8(flammie_sprite_column));
    wr8(DP(flammie_sprite_list, entry + 2), rd8(flammie_sprite_line));
    wr8(DP(flammie_sprite_list, entry + 3), rd8(flammie_sprite_tile));
    wr8(DP(flammie_sprite_list, entry + 4), rd8(flammie_sprite_attributes));
}

/*
 * @routine C6:462B FlightFlammieBuildSprites
 * WHAT IT DOES: Turns the list of sprites into the table that is sent to the hardware.
 * HOW: Puts all 128 sprites of the table at $15E0 below the screen and clears the 32 bytes of upper bits
 * at $17E0. Then copies each entry's four bytes and packs its two upper bits, four sprites a
 * byte from the lowest bits up. $30 counts the entries, $32 is the byte of upper bits, $34 the place in it.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FlightFlammieBuildSprites(void)
{
    u32 sprite = flammie_sprite_table;

    for (int i = 0; i < SPRITES; i++) {
        wr16(sprite, 0xE000);
        wr16(sprite + 2, 0);
        sprite += SPRITE_BYTES;
    }
    for (int i = 0; i < BIT_BYTES; i += 4) {
        wr16(sprite + i, 0);
        wr16(sprite + i + 2, 0);
    }

    u16 count = rd16(flammie_sprite_count);
    if (count == 0) {
        return;
    }
    wr16(flammie_scratch_number, count);
    wr16(flammie_scratch_factor, PTR(flammie_sprite_upper_bits));
    wr16(flammie_scratch_quotient, 0);

    u16 entry_at = PTR(flammie_sprite_list), sprite_at = PTR(flammie_sprite_table);
    do {
        u32 entry = AT(0x00, entry_at);
        wr16(AT(0x00, sprite_at), rd16(entry + 1));
        wr16(AT(0x00, sprite_at + 2), rd16(entry + 3));

        u16 packed = rd16(flammie_scratch_factor);
        u8 place = rd8(flammie_scratch_quotient);
        u8 bits = (u8)(rd8(entry) << (place * 2));
        if (place != 0) {
            bits |= rd8(AT(0x00, packed));
        }
        wr8(AT(0x00, packed), bits);
        if (place == 3) {
            wr16(flammie_scratch_factor, (u16)(packed + 1));
            wr8(flammie_scratch_quotient, 0);
        } else {
            inc8(flammie_scratch_quotient);
        }
        sprite_at = (u16)(sprite_at + SPRITE_BYTES);
        entry_at = (u16)(entry_at + ENTRY_BYTES);
    } while (dec16(flammie_scratch_number) != 0);
}

/*
 * @routine C6:46C5 FlightFlammieSendSprites
 * WHAT IT DOES: Sends the sprite table to the hardware.
 * HOW: One transfer of $220 bytes from $15E0 on channel 0.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FlightFlammieSendSprites(void)
{
    wr8(OAMADDL, 0);
    wr8(OAMADDH, 0);
    wr8(DMAP0, 0);
    wr8(BBAD0, LO(OAMDATA));
    wr16(A1T0L, PTR(flammie_sprite_table));
    wr8(A1B0, 0);
    wr16(DAS0L, SPRITES * SPRITE_BYTES + BIT_BYTES);
    wr8(MDMAEN, 1);
}
