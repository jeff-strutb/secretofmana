/* Pictures and colours of effects: unpacked into the room of what an object holds. */
#include "engine/effect_pictures.h"

#include "data/data.h"
#include "engine/object_tiles.h"
#include "engine/spells.h"
#include "plus/art.h"
#include "plus/plus.h"

enum { GATHER_TILES = 64, PICTURE_TILES = ROOM_TILES - 1 };

/* The packed tiles of the held pictures and effects, from tile `number` on. */
static const u8 *held_tiles(u32 number)
{
    return data_item(SET_HELD_TILES, number, PACKED_TILE);
}

/*
 * @routine C1:859B EffectColoursLoad
 * WHAT IT DOES: Copies a row of five colours to an object's part of the sprite palettes.
 */
void EffectColoursLoad(Actor *a, u8 row)
{
    enum { COLOURS = 5 };

    for (int i = 0; i < COLOURS; i++)
        a->few_colours_at[i] = data.effect_colours[row * COLOURS + i];
}

/*
 * @routine C1:85D8 EffectColoursOfEffect
 * WHAT IT DOES: Loads the colours of the effect the object is under.
 */
void EffectColoursOfEffect(Actor *a)
{
    EffectColoursLoad(a, a->effect_colours);
}

/*
 * @routine C1:85E4 EffectColoursOfWeapon
 * WHAT IT DOES: Loads the colours of what the object holds. What an ailment puts there has its own, whatever magic is on the weapon.
 */
void EffectColoursOfWeapon(Actor *a)
{
    enum { FIRST_OF_AILMENTS = 0xEB };

    if (plus(PLUS_PERSISTENT_SABER_BUFFS) && a->weapon_in_hand >= FIRST_OF_AILMENTS) {
        a->part_cycle.flags = 0;
        EffectColoursLoad(a, data.weapons[a->weapon_in_hand].colours);
        return;
    }
    EffectColoursLoad(a, a->colours);

    const u16le *own = plus_weapon_colours(a);
    for (int i = 0; own != NULL && i < 5; i++)
        a->few_colours_at[i] = own[i];
}

/*
 * @routine C1:85F1 EffectPictureDigits
 * WHAT IT DOES: Unpacks the digits for numbers over the heads.
 */
void EffectPictureDigits(Actor *a)
{
    enum { DIGIT_TILES = 50 };

    ObjectTilesUnpack(a, ROOM_SECOND_HALF, data_item(SET_DIGIT_TILES, 0, PACKED_TILE), DIGIT_TILES);
}

/*
 * @routine C1:860A EffectPictureCast
 * WHAT IT DOES: Unpacks the picture shown while a hero casts, and loads its colours.
 */
void EffectPictureCast(Actor *hero, int picture)
{
    enum { TILES_APART = 2, CAST_TILES = 64 };

    ObjectTilesUnpack(hero, 0, data_item(SET_CASTING_TILES, (u32)picture * TILES_APART, PACKED_TILE), CAST_TILES);
    EffectColoursOfEffect(hero);
}

/* @routine C1:8634 EffectPictureGather: the tiles common to all gathering of power, without the colours. */
static void gather_tiles(Actor *a)
{
    enum { FIRST_GATHER_TILE = 1984 };

    ObjectTilesUnpack(a, ROOM_SECOND_HALF, held_tiles(FIRST_GATHER_TILE), GATHER_TILES);
}

/*
 * @routine C1:864D EffectPictureGatherFar
 * WHAT IT DOES: The tiles for gathering power and the colours of the effect.
 */
void EffectPictureGather(Actor *a)
{
    gather_tiles(a);
    EffectColoursOfEffect(a);
}

/*
 * @routine C1:8686 EffectPictureOpen
 * @routine C1:86C6 EffectPictureOfItem
 * WHAT IT DOES: Unpacks the picture of a spell or an item: 127 tiles, or 64 and the common ones for gathering power.
 */
void EffectPictureOpen(Actor *a, const EffectPicture *picture)
{
    if (picture->gathers) {
        ObjectTilesUnpack(a, 0, held_tiles(picture->first_tile), GATHER_TILES);
        gather_tiles(a);
    } else {
        ObjectTilesUnpack(a, 0, held_tiles(picture->first_tile), PICTURE_TILES);
    }
}

/*
 * @routine C1:8654 EffectPictureOfSpell
 * WHAT IT DOES: The picture of a spell goes by its level: up to 7, 8, and 8 on several targets.
 */
const EffectPicture *EffectSpellPicture(int spell, int level, bool on_several)
{
    if (level < SPELL_LEVEL_MOST)
        return &data.spells[spell].pictures[0];
    return &data.spells[spell].pictures[on_several ? 2 : 1];
}

/*
 * @routine C1:86DA EffectSpellLook
 * @routine C1:86D1 EffectSpellLookOf
 * WHAT IT DOES: Finds the look that belongs to a spell and its level: one for each two levels, and one of its own for level 8
 * on several targets.
 */
const SpellLook *EffectSpellLook(int spell, int level, bool on_several)
{
    enum { HOLDS_ALL_UP = 12, LAST_WITHOUT = 3 };
    const SpellLook *looks = data.spells[spell].looks;

    /* "New Game +": the fight goes on under a great spell too, so it has none of the shows for which everything stands still */
    if (plus(PLUS_TURBO_MODE))
        return looks[level / 2].flight_kind < HOLDS_ALL_UP ? &looks[level / 2] : &looks[LAST_WITHOUT];
    if (level == SPELL_LEVEL_MOST && on_several)
        return &looks[5];
    return &looks[level / 2];
}
