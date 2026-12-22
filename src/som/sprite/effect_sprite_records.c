/* Spell effects: the sprites the effects draw with.
 *
 * A sprite has a record of 16 bytes:
 *     +0 mirroring in bits 7 and 6, size in bit 1   +1 palette   +2 line, 16 bits
 *     +4 place across, 16 bits   +6 tile, 9 bits   +8 not 0 while somebody has it
 *     +10 number in the sprite table   +11 kind, whose low two bits are the priority
 *     +12 the group it belongs to
 * A group has one too, which starts with the addresses of its four sprites.
 */
#include "som.h"

enum { SINGLES = 64, GROUPS = 16, GROUP_OF = 4, RECORD_SIZE = 16 };
enum { OUT_OF_SIGHT = 0xFFF0, BELOW_SCREEN = 0xF0 };

/*
 * @routine C1:386F EffectSpritePieceDraw
 * WHAT IT DOES: Draws one sprite of a larger picture.
 * HOW: Two bytes from the table say which: the tile in the low six bits, mirroring in the
 * high two; then the place inside the picture in steps of 4 dots, the line in the high half
 * and the place across in the low one, both from 32 dots before the middle on. Tiles are
 * those of $100 and up, 16 to a row, with a row left out after $2F. A first byte of $FF hides
 * the sprite.
 * WAITS: no.
 * Entry: the offset of the two bytes from DC:F800, the place that holds the sprite's address,
 * the picture's place across and its line. Exit: the offset of the next two bytes.
 */
u16 EffectSpritePieceDraw(u16 shape, u16 piece, u16 across, u16 line)
{
    enum { NO_SPRITE = 0xFF, FIRST_TILE = 0x0100, HALF_SIZE = 0x20 };
    u16 bytes = rd16(effect_look_tiles + shape);
    u16 sprite = rd16(record_head + piece);
    u16 tile;

    if (LO(bytes) == NO_SPRITE) {
        EffectSpriteHide(sprite);
    } else {
        tile = bytes & 0x003F;
        if (tile >= 0x30) {
            tile += 0x10;
        }
        wr16(record_head + 6 + sprite, (u16)(tile + FIRST_TILE));
        wr8(record_head + sprite, LO(bytes) & 0xC0);
        wr16(record_head + 2 + sprite, (u16)(((HI(bytes) >> 2) & 0x3C) - HALF_SIZE + line));
        wr16(record_head + 4 + sprite, (u16)(((HI(bytes) << 2) & 0x3C) - HALF_SIZE + across));
        EffectSpriteShow(sprite);
    }
    return (u16)(shape + 2);
}

/*
 * @routine C1:392B EffectSpritesTake
 * WHAT IT DOES: Takes several sprites and gives them a palette.
 * HOW: One after the other, all of kind $0F; their addresses go into a list. With no sprite
 * free the palette goes to $7E:0001 and the list gets a 0. A count of 0 means 256.
 * WAITS: no.
 * Entry: how many in the low byte and the palette in the high one; the list. Exit: nothing.
 */
void EffectSpritesTake(u16 order, u16 list)
{
    enum { KIND = 0x0F };
    u8 left = LO(order);
    u8 palette = HI(order);
    u16 sprite;

    do {
        sprite = EffectDoorSpriteTake(KIND, list);
        wr8(record_head + 1 + sprite, palette);
        wr16(record_head + list, sprite);
        list = (u16)(list + 2);
        left--;
    } while (left != 0);
}

/*
 * @routine C1:395B EffectSpritesGive
 * WHAT IT DOES: Gives several sprites back.
 * HOW: Goes through the list of their addresses. A count of 0 means 256.
 * WAITS: no.
 * Entry: how many in the low byte, the list. Exit: nothing.
 */
void EffectSpritesGive(u16 count, u16 list)
{
    u8 left = LO(count);

    do {
        EffectDoorSpriteGive(rd16(record_head + list));
        list = (u16)(list + 2);
        left--;
    } while (left != 0);
}

/*
 * @routine C1:3D8F EffectSpritesOpen
 * WHAT IT DOES: Makes the 64 sprites and the 16 groups of four that the effects draw with.
 * HOW: Takes $400 cleared bytes for the sprites and $100 for the groups; the copy of the
 * sprite table is the one at $7E:0800. Every sprite gets its number in the table, a place
 * out of sight and a quarter of the kind given, and is hidden at once. Then the groups and
 * their sprites are told of each other.
 * WAITS: no.
 * Entry: in the low byte bit 0 for single sprites instead of groups, bit 1 to leave size and
 * the ninth bit across alone; in the high byte the kind. Exit: nothing of use: the high byte
 * of the address behind the last group, and the kind.
 */
u16 EffectSpritesOpen(u16 order)
{
    enum { SPRITE_TABLE = 0x0800, SINGLE = 0x01, LOW_ONLY = 0x02 };
    u8 kind = HI(order);
    u16 sprite, group;

    wr8(effect_sprites_low_only, LO(order) & LOW_ONLY);
    wr8(effect_sprites_single, LO(order) & SINGLE);
    wr8(effect_sprites_unread, 0);
    wr16(effect_sprites, EffectMemoryTakeFilled(0, SINGLES * RECORD_SIZE));
    wr16(effect_sprite_table, SPRITE_TABLE);
    wr16(effect_sprite_groups, EffectMemoryTakeFilled(0, GROUPS * RECORD_SIZE));

    sprite = rd16(effect_sprites);
    for (u8 number = 0; number < SINGLES; number++) {
        wr16(record_head + 2 + sprite, OUT_OF_SIGHT);
        wr16(record_head + 4 + sprite, 0);
        wr8(record_head + 10 + sprite, number);
        wr8(record_head + 11 + sprite, kind >> 2);
        wr8(record_head + 8 + sprite, 0);
        EffectSpriteDraw(sprite);
        sprite = (u16)(sprite + RECORD_SIZE);
    }

    group = rd16(effect_sprite_groups);
    sprite = rd16(effect_sprites);
    for (u8 number = 0; number < GROUPS; number++) {
        for (u16 member = 0; member < GROUP_OF; member++) {
            wr16(record_head + group + 2u * member, sprite);
            wr16(record_head + 12 + sprite, group);
            sprite = (u16)(sprite + RECORD_SIZE);
        }
        wr8(record_head + 9 + group, (u8)(number * 4));
        wr8(record_head + 10 + group, (u8)(number * 8));
        wr8(record_head + 11 + group, kind);
        group = (u16)(group + RECORD_SIZE);
    }
    return W(HI(group), kind);
}

/*
 * @routine C1:3E7B EffectSpritesClose
 * WHAT IT DOES: Gives back the memory of the sprites and groups; nothing calls it.
 * HOW: Original bug: it also gives back the sprite table's copy, which was never taken. For
 * its address $0800 the memory's map is changed at block $18.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EffectSpritesClose(void)
{
    EffectMemoryGive(rd16(effect_sprites));
    EffectMemoryGive(rd16(effect_sprite_groups));
    EffectMemoryGive(rd16(effect_sprite_table));
}

/*
 * @routine C1:3E9C EffectSpriteDraw
 * WHAT IT DOES: Writes a sprite into the copy of the sprite table.
 * HOW: A sprite that nobody has, or that lies outside the screen by more than 16 dots, goes
 * below the picture. Else its four bytes are put together, attributes first. Unless that is
 * switched off, its size and the ninth bit of its place across then go into the two bits it
 * has behind the table, at $200.
 * WAITS: no.
 * Entry: the sprite's record. Exit: nothing.
 */
void EffectSpriteDraw(u16 sprite)
{
    enum { MARGIN = 0x10, LINES = 0xF0, DOTS = 0x0110, HIGH_BITS = 0x001F };
    u8 number = rd8(record_head + 10 + sprite);
    u16 entry = (u16)((number << 2) + rd16(effect_sprite_table));
    bool seen = false;
    u8 attributes, bits, shift;
    u16 high;

    if ((rd16(record_head + 8 + sprite) & 0x00FF) != 0 &&
        (u16)(rd16(record_head + 2 + sprite) + MARGIN) < LINES) {
        seen = (u16)(rd16(record_head + 4 + sprite) + MARGIN) < DOTS;
    }
    if (!seen) {
        wr8(record_head + 1 + entry, BELOW_SCREEN);
        return;
    }

    attributes = LO((rd8(record_head + 11 + sprite) & 0x03) << 3);
    attributes |= rd8(record_head + 1 + sprite) & 0x07;
    attributes = LO(attributes << 1);
    attributes |= rd8(record_head + 7 + sprite) & 0x01;
    attributes |= rd8(record_head + sprite) & 0xC0;
    wr8(record_head + 3 + entry, attributes);
    wr8(record_head + 2 + entry, rd8(record_head + 6 + sprite));
    wr8(record_head + 1 + entry, rd8(record_head + 2 + sprite));
    wr8(record_head + entry, rd8(record_head + 4 + sprite));
    if (rd8(effect_sprites_low_only) != 0) {
        return;
    }

    bits = rd8(record_head + sprite) & 0x02;
    bits |= rd8(record_head + 5 + sprite) & 0x01;
    shift = (u8)((number & 0x03) * 2);
    high = (u16)(((number >> 2) & HIGH_BITS) + rd16(effect_sprite_table));
    wr8(sprite_table_upper_part + high, (u8)((rd8(sprite_table_upper_part + high) & ~(0x03 << shift)) | bits << shift));
}
