/* Pictures and colours of effects: opened out from ROM into the room of the held weapon.
 *
 * The unpacker takes the bank of the packed tiles: $D1 for the digits, $D0 for the picture
 * that goes with casting, $D4 for the others. The number of tiles goes to $08 and the
 * place, counted from the start of the object's room, to $00. A packed tile has 24 bytes. */
#include "som.h"

enum { ROOM_SECOND_HALF = 0x0800, TILE_BYTES = 24 };

/* What is to be opened out for the object in $14 or x. */
static void ask_tiles(u16 count, u16 place)
{
    wr16(scratch_i, count);
    wr16(scratch_a, place);
}

/*
 * @routine C1:859B EffectColoursLoad
 * WHAT IT DOES: Copies a row of five colours to an object's part of the sprite palettes.
 * HOW: The rows, 10 bytes each, are at $D1:F600; the hardware multiplies. $E0FA of the record says where
 * in the palettes the five go.
 * WAITS: no.
 * Entry: the number of the row, the object's record. Exit: the last colour, the place in the palettes.
 */
struct r_a16_y16 EffectColoursLoad(u8 row, u16 who)
{
    wr8(WRMPYA, row);
    wr8(WRMPYB, 10);
    u16 to = rd16(object_few_colours_at + who);
    u16 from = rd16(RDMPYL);
    wr16(sprite_palettes + to, rd16(effect_colours + from));
    wr16(sprite_palettes + 2 + to, rd16(effect_colours + 2 + from));
    wr16(sprite_palettes + 4 + to, rd16(effect_colours + 4 + from));
    wr16(sprite_palettes + 6 + to, rd16(effect_colours + 6 + from));
    u16 last = rd16(effect_colours + 8 + from);
    wr16(sprite_palettes + 8 + to, last);
    struct r_a16_y16 end = { last, to };
    return end;
}

/*
 * @routine C1:85D8 EffectColoursOfEffect
 * WHAT IT DOES: Loads the colours of the effect the current object is under.
 * HOW: The row is in $E04F of the record.
 * WAITS: no.
 * Entry: the record at $14. Exit: the last colour, the record, the place in the palettes.
 */
struct r_a16_x16_y16 EffectColoursOfEffect(void)
{
    u16 who = rd16(object_now);
    struct r_a16_y16 loaded = EffectColoursLoad(rd8(object_effect_colours + who), who);
    struct r_a16_x16_y16 end = { loaded.a, who, loaded.y };
    return end;
}

/*
 * @routine C1:85E4 EffectColoursOfWeapon
 * WHAT IT DOES: Loads the colours of what the current object holds.
 * HOW: The row is in $E069 of the record.
 * WAITS: no.
 * Entry: the record at $14. Exit: the last colour, the record, the place in the palettes.
 */
struct r_a16_x16_y16 EffectColoursOfWeapon(void)
{
    u16 who = rd16(object_now);
    struct r_a16_y16 loaded = EffectColoursLoad(rd8(object_colours + who), who);
    struct r_a16_x16_y16 end = { loaded.a, who, loaded.y };
    return end;
}

/*
 * @routine C1:85F1 EffectPictureDigits
 * WHAT IT DOES: Opens out the tiles of the digits for numbers over the heads.
 * HOW: 50 tiles from $D1:F100, to the second half of the object's room.
 * WAITS: no.
 * Entry: the object's record. Exit: nothing.
 */
void EffectPictureDigits(u16 who)
{
    wr16(object_now, who);
    ask_tiles(50, ROOM_SECOND_HALF);
    (void)ObjectTilesUnpack(0xD1, who, 0xF100);
}

/*
 * @routine C1:860A EffectPictureCast
 * WHAT IT DOES: Opens out the picture shown while a hero casts, and loads its colours.
 * HOW: 64 tiles from $D0:DF00 on plus 48 bytes, two tiles, for each step of the byte at $01.
 * WAITS: no.
 * Entry: the caster's record; the number at $01. Exit: the last colour, the record, the place in the
 * palettes, carry and overflow as the unpacker leaves them.
 */
struct r_a16_x16_y16_c_v EffectPictureCast(u16 who)
{
    wr16(object_now, who);
    wr16(scratch_i, 64);
    u16 sixteen = (u16)((rd16(scratch_b) & 0xFF) << 4);
    wr16(scratch_a, sixteen);
    u16 from = (u16)(sixteen * 2 + sixteen + 0xDF00);
    wr16(scratch_a, 0);
    struct r_c_v flags = ObjectTilesUnpack(0xD0, who, from);
    struct r_a16_x16_y16 loaded = EffectColoursOfEffect();
    struct r_a16_x16_y16_c_v end = { loaded.a, loaded.x, loaded.y, flags.c, flags.v };
    return end;
}

/*
 * @routine C1:8634 EffectPictureGather
 * WHAT IT DOES: Opens out the common tiles for the gathering of power before a spell.
 * HOW: 64 tiles from $D4:BA00, to the second half of the object's room.
 * WAITS: no.
 * Entry: the record at $14. Exit: carry and overflow as the unpacker leaves them.
 */
struct r_c_v EffectPictureGather(void)
{
    u16 who = rd16(object_now);

    ask_tiles(64, ROOM_SECOND_HALF);
    return ObjectTilesUnpack(0xD4, who, 0xBA00);
}

/*
 * @routine C1:864D EffectPictureGatherFar
 * WHAT IT DOES: The tiles for gathering power and the colours of the effect, for code of other banks.
 * HOW: EffectPictureGather, then EffectColoursOfEffect.
 * WAITS: no.
 * Entry: the record at $14. Exit: nothing.
 */
void EffectPictureGatherFar(void)
{
    (void)EffectPictureGather();
    (void)EffectColoursOfEffect();
}

/*
 * @routine C1:8654 EffectPictureOfSpell
 * WHAT IT DOES: Opens out the picture of a spell.
 * HOW: The spell's record at $D0:2AA0, 64 bytes, has three picture words after its first word: at 2 for a
 * power up to 7, at 4 for 8 and more, at 6 for the latter with bit 7, which a spell on several targets has.
 * WAITS: no.
 * Entry: the spell in the low byte of a, its power in the high byte; the object's record. Exit: the
 * record, the overflow flag as the unpacker leaves it.
 */
struct r_x16_v EffectPictureOfSpell(u16 spell_and_power, u16 who)
{
    u8 power = HI(spell_and_power);
    u16 which = 2;

    wr16(object_now, who);
    wr16(scratch_i, (u16)((spell_and_power & 0x7F) << 6));
    wr8(scratch_k, power);
    if ((power & 0x0F) >= 8) {
        which = rd8(scratch_k) & 0x80 ? 6 : 4;
    }
    u16 at = (u16)(which + rd16(scratch_i));
    struct r_x16_c_v opened = EffectPictureOpen(rd16(spell_cast_script + at));
    struct r_x16_v end = { opened.x, opened.v };
    return end;
}

/*
 * @routine C1:8686 EffectPictureOpen
 * WHAT IT DOES: Opens out a picture by its word.
 * HOW: The low eleven bits are the first of its tiles in bank $D4. With bit 11 set it has 64 tiles and the
 * common ones for gathering power follow; else it has 127 of its own.
 * WAITS: no.
 * Entry: the word; the record at $14. Exit: the record, carry and overflow as the unpacker leaves them.
 */
struct r_x16_c_v EffectPictureOpen(u16 picture)
{
    u16 who = rd16(object_now);
    u16 eight = (u16)((picture & 0x07FF) << 3);
    struct r_c_v flags;

    wr16(scratch_a, eight);
    u16 from = (u16)(eight * (TILE_BYTES / 8));
    if (picture & 0x0800) {
        ask_tiles(64, 0);
        (void)ObjectTilesUnpack(0xD4, who, from);
        flags = EffectPictureGather();
    } else {
        ask_tiles(127, 0);
        flags = ObjectTilesUnpack(0xD4, who, from);
    }
    struct r_x16_c_v end = { rd16(object_now), flags.c, flags.v };
    return end;
}

/*
 * @routine C1:86C6 EffectPictureOfItem
 * WHAT IT DOES: Opens out the picture whose word stands in a record of the table at $D0:4158.
 * HOW: Reads the word and goes on in EffectPictureOpen.
 * WAITS: no.
 * Entry: the offset in the table, the object's record. Exit: carry and overflow as the unpacker leaves them.
 */
struct r_c_v EffectPictureOfItem(u16 at, u16 who)
{
    wr16(object_now, who);
    struct r_x16_c_v opened = EffectPictureOpen(rd16(item_effect_picture + at));
    struct r_c_v end = { opened.c, opened.v };
    return end;
}

/*
 * @routine C1:86D1 EffectSpellLookOf
 * WHAT IT DOES: Finds the look of the spell an actor is casting.
 * HOW: Takes spell and power from its record and goes on in EffectSpellLook.
 * WAITS: no.
 * Entry: the caster's record, the overflow flag. Exit: as EffectSpellLook.
 */
struct r_a16_c_v EffectSpellLookOf(u16 who, bool v)
{
    u8 power = rd8(object_cast_power + who);
    u8 spell = rd8(object_cast_spell + who);

    return EffectSpellLook(W(power, spell), v);
}

/*
 * @routine C1:86DA EffectSpellLook
 * WHAT IT DOES: Finds the look that belongs to a spell and its power.
 * HOW: A spell's 64-byte record holds looks of 8 bytes (colours, kind of flight, list of pictures, script
 * on the way, script on the target) from byte 8 on, one for each two steps of power. Power 8 on several
 * targets ($88) has the one at $30.
 * WAITS: no.
 * Entry: the spell in the low byte of a, its power in the high byte; the overflow flag. Exit: the offset
 * from $D0:2AA0; carry set and overflow untouched for $88, else both clear.
 */
struct r_a16_c_v EffectSpellLook(u16 spell_and_power, bool v)
{
    enum { EIGHT_ON_ALL = 0x88 };
    u8 power = HI(spell_and_power);
    bool great = power == EIGHT_ON_ALL;
    u16 look = 0x30;

    wr16(work_i, (u16)((spell_and_power & 0x7F) << 6));
    if (!great) {
        look = (u16)((power & 0x0E) * 4 + 8) & 0x3F;
    }
    look |= rd16(work_i);
    struct r_a16_c_v end = { look, great, great && v };
    return end;
}
