/* Spell effects: bringing in an effect's pictures, its sound, and where an actor stands. */
#include "sprite/effect_colours.h"

#include "audio/sound.h"
#include "data/data.h"
#include "engine/object_tiles.h"
#include "sprite/transfer_queue.h"
#include "video/view.h"

/*
 * @routine C1:376A EffectSoundPlay
 * WHAT IT DOES: Plays a sound of a spell effect.
 * HOW: The side it is heard from is the place across in sixteenths of the screen, rounded, from 1 to 15.
 */
void EffectSoundPlay(u8 sound, u8 across)
{
    enum { PLAY_EFFECT = 2, HALF_A_SIDE = 8, SIDE = 16, LAST_SIDE = 15 };
    int side = (across + HALF_A_SIDE) / SIDE;

    if (sound == 0)
        return;
    if (side < 1)
        side = 1;
    if (side > LAST_SIDE)
        side = LAST_SIDE;
    sound_send(PLAY_EFFECT, sound, 0, (u8)(side << 4 | side));
}

/* Unpacks the tiles of a look and puts them where the look's blocks say. Who casts decides which of the 15 colours of a
   palette they are drawn in: actors 0 and 1 have the first and the second kind, everyone else the third. */
static void bring_tiles(const EffectLookRow *look, const Actor *caster)
{
    enum { TILES_MOST = 64, TILE_BYTES = 32 };      /* the wheel has the most, 53 */
    static KEEP u8 tiles[TILES_MOST * TILE_BYTES];
    int number = actor_number(caster);
    TileColours colours = number == 0 ? COLOURS_0_TO_5 : number == 1 ? COLOURS_6_TO_11 : COLOURS_10_TO_15;

    ObjectTilesUnpackBySet(colours, data_item(SET_HELD_TILES, look->first_tile, PACKED_TILE), tiles, look->tiles);
    EffectSendPictures(&data.effect_tile_blocks[look->first_block], look->blocks, tiles);
}

/*
 * @routine C1:37E7 EffectPicturesOpen
 * @routine C1:37AD EffectSoundStart
 * WHAT IT DOES: Brings in what a spell effect is drawn with: sprites, pictures and colours, and plays its sound.
 */
int EffectPicturesOpen(EffectLook look, Effect *effect)
{
    const EffectLookRow *row = &data.effect_looks[look];

    EffectSpritesOpen(false);
    bring_tiles(row, effect->caster);
    EffectSoundPlay(row->sound, view_side_of(row->sound_at_target ? effect->parts[0].target->screen_x : effect->x));
    EffectColoursOpen(look, effect);
    return effect->colours.sprite_palette;
}

/*
 * @routine C1:38EA EffectActorPlace
 * WHAT IT DOES: Tells where an actor is seen on the screen, for an effect to be drawn there.
 * HOW: The line is less the actor's height over the ground, of which 256 dots and more do not count, and 8 dots.
 */
EffectPlace EffectActorPlace(const Actor *actor)
{
    enum { ABOVE = 8 };

    return (EffectPlace){ actor->screen_x, (s16)(actor->screen_y - (u8)actor->lift - ABOVE) };
}
