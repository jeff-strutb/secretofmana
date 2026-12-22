/* Spell effects: bringing in an effect's pictures, its sound, and where an actor stands. */
#include "som.h"

/*
 * The table of an effect's pictures, 16 bytes at DC:F800 and up:
 *     +0 tiles to make room for   +1 which packed pictures   +3 how many blocks of tiles
 *     +4 the list of the blocks   +6 how the colours move   +7 frames between their steps
 *     +8 the colours, in bank D1   +10 frames between the blending's steps   +11 the blending
 *     +12 the targets' colours, in bank C8, or 0   +14 the sound   +15 where it is heard from
 */
enum { TABLES = 0xF800, TILE_BYTES = 32 };

/*
 * @routine C1:3312 EffectScreenColoursKeep
 * WHAT IT DOES: Calls the common code that saves the screen's colours; nothing calls it.
 * HOW: A far call.
 * WAITS: for the vertical blank.
 * Entry: nothing. Exit: nothing.
 */
void EffectScreenColoursKeep(void)
{
    RingScreenPutAwayDoor();
}

/*
 * @routine C1:331F EffectScreenColoursRestore
 * WHAT IT DOES: Calls the common code that brings the screen's colours back; nothing calls it.
 * HOW: A far call.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EffectScreenColoursRestore(void)
{
    RingScreenBringBackDoor();
}

/*
 * @routine C1:376A EffectSoundPlay
 * WHAT IT DOES: Plays a sound of a spell effect.
 * HOW: Fills in the order for the sound program: 2, the sound, 0, and the side it is heard
 * from. The side is the place across in sixteenths of the screen, rounded, from 1 to 15, and
 * stands in both halves of the byte. Sound 0 is none.
 * WAITS: as the sound program's call does.
 * Entry: the sound in the low byte, the place across in the high one. Exit: nothing.
 */
void EffectSoundPlay(u16 order)
{
    enum { PLAY_EFFECT = 2 };
    u8 sound = LO(order);
    u16 across = HI(order) + 8;
    u8 side;

    if (sound == 0) {
        return;
    }
    wr8(sound_order + 1, sound);
    wr8(sound_order, PLAY_EFFECT);
    wr8(sound_order + 2, 0);
    if (across > 0xFF) {
        across = 0xFF;
    }
    side = (u8)(across >> 4);
    if (side == 0) {
        side = 1;
    }
    wr8(sound_order + 3, side);
    side = (u8)(side << 4) | rd8(sound_order + 3);
    wr8(sound_order + 3, side);
    SoundOrderDoor();
}

/*
 * @routine C1:37AD EffectSoundStart
 * WHAT IT DOES: Plays the sound that belongs to an effect's pictures.
 * HOW: It is heard from where the first target stands, or from where the effect starts, as
 * the table says.
 * WAITS: as the sound program's call does.
 * Entry: the sound in the low byte, 0 for none, and in the high one 0 for the effect's start
 * and anything else for the target; the effect's record. Exit: nothing.
 */
void EffectSoundStart(u16 order, u16 effect)
{
    u8 sound = LO(order);
    u8 across;
    u16 actor;

    if (sound == 0) {
        return;
    }
    if (HI(order) != 0) {
        actor = W(LO(rd8(record_head + effect) << 1) | 0xE0, 0);
        across = rd8(actor_x + actor);
    } else {
        across = rd8(actor_y + effect);
    }
    EffectSoundPlay(W(across, sound));
}

/*
 * @routine C1:37E7 EffectPicturesOpen
 * WHAT IT DOES: Brings in what a spell effect is drawn with: sprites, pictures and colours,
 * and plays its sound.
 * HOW: Makes the sprites, unpacks the pictures into work RAM, puts them on the list of
 * transfers to video memory in the blocks the table names, starts the sound and sets up the
 * colours. The memory of the unpacked pictures is not given back; the next effect starts with
 * fresh memory.
 * WAITS: for the vertical blanks of the steps, three in all, and longer if the list of
 * transfers is full.
 * Entry: the address of the table in bank DC, the effect's record. Exit: the record of the
 * colours.
 */
u16 EffectPicturesOpen(u16 pictures, u16 effect)
{
    enum { SINGLE_SPRITES = 0x0F01 };
    u16 table = (u16)(pictures - TABLES);
    u16 tiles, memory, packed, blocks, list, sound;
    u8 caster;

    (void)EffectSpritesOpen(SINGLE_SPRITES);
    tiles = rd16(effect_look_tiles + table) & 0x00FF;
    memory = EffectMemoryTake((u16)(tiles * TILE_BYTES));
    packed = rd16(effect_look_packed + table);
    caster = (u8)(rd8(effect_caster + 1 + effect) - 0xE0) >> 1;
    EffectUnpackPictures(W(caster, tiles), memory, packed);
    (void)EffectWaitBlank();
    list = rd16(effect_look_block_list + table);
    blocks = rd16(effect_look_blocks + table);
    EffectSendPictures(blocks, memory, list);
    sound = rd16(effect_look_sound + table);
    EffectSoundStart(sound, effect);
    return EffectColoursOpen(table, effect);
}

/*
 * @routine C1:38EA EffectActorPlace
 * WHAT IT DOES: Reads where an actor stands on the screen, for an effect to be drawn there.
 * HOW: The place across as it is; the line less the actor's height over the ground and 8 dots.
 * WAITS: no.
 * Entry: the actor's number in the low byte, where to write the line and, behind it, the place
 * across. Exit: the high byte of the line, above a 0; the actor's record, counted from $E000.
 */
struct r_a16_x16 EffectActorPlace(u16 who, u16 place)
{
    enum { ABOVE = 8 };
    u16 twice = (u16)(LO(who) << 1);
    u16 actor = W(twice, HI(twice));
    u16 lift = rd16(object_lift + actor) & 0x00FF;
    u16 line;

    wr16(record_head + 2 + place, rd16(object_screen_x + actor));
    line = (u16)(rd16(object_screen_y + actor) - lift - ABOVE);
    wr16(record_head + place, line);
    return (struct r_a16_x16){ W(HI(line), 0), actor };
}
