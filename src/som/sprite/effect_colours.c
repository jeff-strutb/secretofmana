/* Spell effects: the palettes an effect uses, and the start and end of its colours.
 *
 * The effects keep a copy of all 16 palettes in work RAM and hand them out; 0 to 7 belong to
 * the background, 8 to 15 to the sprites. The record of an effect's pictures and colours
 * starts with the addresses of up to eight of them and goes on:
 *     +16 how the colours move, low half the effect's own, high half the blending
 *     +18 frames to the next step, +20 frames between steps   +22 picture of the colours
 *     +24 number that says where the changing colours lie   +26 their address in bank D1
 *     +30 frames to the next blending step, +32 frames between   +34 step of the flicker
 *     +36 the blending asked for   +38 frames to the next turn of the targets' colours
 */
#include "som.h"

enum { FOR_BACKGROUND = 0, FOR_SPRITES = 8, HALF = 8 };
enum { HIGH_NUMBERS = 0xC0 };
enum { ACTORS = 0xE000, ACTOR_SHIFT = 9 };
enum { ALL_SETS = 0xFF };
enum { BLEND_SELECT = 0x30, BLEND_LAYERS = 0x31, BLEND_COLOUR = 0x32, BLEND_NONE = 0xE0 };

/* Has a picture register, counted from $2100, set at the next vertical blank. */
static void set_register(u8 number, u8 value)
{
    u16 record = EffectRegisterTake(number);

    wr8(record_head + 2 + record, value);
    EffectRegisterAdd(record);
}

/*
 * @routine C1:30E2 EffectPalettesDrop
 * WHAT IT DOES: Gives back some of the palettes of a list.
 * HOW: Bit 0 stands for the first address in the list and so on. An entry of 0 is passed
 * over; the others are set to 0.
 * WAITS: no.
 * Entry: the bits in the low byte, the list. Exit: nothing.
 */
void EffectPalettesDrop(u16 which, u16 list)
{
    for (u8 bits = LO(which); bits != 0; bits >>= 1) {
        if ((bits & 1) != 0) {
            u16 palette = rd16(record_head + list);

            if (palette != 0) {
                EffectPaletteGive(palette);
                wr16(record_head + list, 0);
            }
        }
        list = (u16)(list + 2);
    }
}

/*
 * @routine C1:3113 EffectPalettesForBoss
 * WHAT IT DOES: Chooses the palettes for an effect on one of the big enemies: one for the
 * effect and those the enemy is drawn with.
 * HOW: Takes every palette that is free, picks the effect's own and the up to four whose
 * numbers stand in the target's record, and gives the rest back. The effect gets palette 8,
 * or 12 for numbers from $C0 up; the only caller never gives one so high. Original bug: the
 * $20 bytes for the list of all palettes are not given back; the next effect starts with
 * fresh memory anyway.
 * WAITS: no.
 * Entry: the number in the low byte, the list of palettes to fill, the effect's record.
 * Exit: nothing.
 */
void EffectPalettesForBoss(u16 number, u16 list, u16 effect)
{
    enum { ALL = 2 * HALF, LIST_BYTES = 2 * ALL, PALETTES_USED = 4 };
    enum { EFFECT_LOW = 8, EFFECT_HIGH = 12 };
    u16 actor = (u16)((rd8(record_head + effect) << ACTOR_SHIFT) + ACTORS);
    u16 all = EffectMemoryTakeFilled(0, LIST_BYTES);
    u16 at = all;
    u16 own, used, palette;

    for (u16 left = HALF; left != 0; left--) {
        wr16(record_head + at, EffectPaletteTake(FOR_BACKGROUND));
        at = (u16)(at + 2);
    }
    for (u16 left = HALF; left != 0; left--) {
        wr16(record_head + at, EffectPaletteTake(FOR_SPRITES));
        at = (u16)(at + 2);
    }

    own = LO(number) >= HIGH_NUMBERS ? 2 * EFFECT_HIGH : 2 * EFFECT_LOW;
    wr16(record_head + list, rd16(record_head + all + own));
    wr16(record_head + all + own, 0);
    list = (u16)(list + 2);

    for (u16 left = PALETTES_USED; left != 0; left--) {
        used = rd16(effect_colours_place + actor) & 0x00FF;
        actor++;
        if (used == 0) {
            continue;
        }
        at = (u16)((used << 1) + all);
        palette = rd16(record_head + at);
        if (palette != 0) {
            wr16(record_head + list, palette);
            list = (u16)(list + 2);
            wr16(record_head + at, 0);
        }
    }

    at = all;
    for (u16 left = ALL; left != 0; left--) {
        palette = rd16(record_head + at);
        if (palette != 0) {
            EffectPaletteGive(palette);
        }
        at = (u16)(at + 2);
    }
}

/*
 * @routine C1:31E4 EffectPalettesForTargets
 * WHAT IT DOES: Chooses the palettes for an effect on heroes or common enemies: one for the
 * effect and one for each target that is an enemy.
 * HOW: Takes all eight sprite palettes. The first stays the effect's own and those of the
 * heroes, 1 to 4, go back. Palettes 5 to 7 are those of the actors 3 to 5, the enemies; the
 * ones of the targets move up behind the effect's own and the rest go back. For numbers from
 * $C0 up it keeps 1 to 4 instead, moved about; the only caller never gives one so high.
 * WAITS: no.
 * Entry: the number in the low byte, the list of palettes to fill, the effect's record.
 * Exit: nothing.
 */
void EffectPalettesForTargets(u16 number, u16 list, u16 effect)
{
    enum { FIRST_AND_ENEMIES = 0xE1, HEROES = 0x1E, UPPER_HALF = 0xF0, TARGET_SIZE = 8 };
    u16 at = list;
    u16 target, targets, theirs, palette;

    for (u16 left = HALF; left != 0; left--) {
        wr16(record_head + at, EffectPaletteTake(FOR_SPRITES));
        at = (u16)(at + 2);
    }
    if (LO(number) >= HIGH_NUMBERS) {
        EffectPalettesDrop(FIRST_AND_ENEMIES, list);
        wr16(record_head + list, rd16(record_head + 8 + list));
        wr16(record_head + 10 + list, rd16(record_head + 2 + list));
        wr16(record_head + 12 + list, rd16(record_head + 4 + list));
        wr16(record_head + 14 + list, rd16(record_head + 6 + list));
        wr16(record_head + 2 + list, 0);
        wr16(record_head + 4 + list, 0);
        wr16(record_head + 6 + list, 0);
        wr16(record_head + 8 + list, 0);
    }
    EffectPalettesDrop(HEROES, list);

    at = (u16)(list + 2);
    target = effect;
    targets = rd16(effect_target_count + effect) & 0x00FF;
    do {
        /* the palette of actor n is number n + 2 of the list */
        theirs = (u16)((((rd16(record_head + target) & 0x0007) - 2) * 2) + list);
        palette = rd16(record_head + 8 + theirs);
        if (palette != 0) {
            wr16(record_head + at, palette);
            wr16(record_head + 8 + theirs, 0);
            at = (u16)(at + 2);
        }
        target = (u16)(target + TARGET_SIZE);
        targets--;
    } while (targets != 0);
    EffectPalettesDrop(UPPER_HALF, list);
}

/*
 * @routine C1:3297 EffectPalettesChoose
 * WHAT IT DOES: Chooses an effect's palettes and keeps the colours they have now, to bring
 * them back at the end.
 * HOW: What the first target is decides the way of choosing: kinds $57 to $7F are the big
 * enemies with palettes of their own. The colours are read out of the picture hardware at
 * the vertical blank and then copied to where the kept ones lie.
 * WAITS: for a vertical blank.
 * Entry: the number in the low byte, the list of palettes to fill, the effect's record.
 * Exit: nothing.
 */
void EffectPalettesChoose(u16 number, u16 list, u16 effect)
{
    enum { FIRST_BOSS = 0x57, BEHIND_BOSSES = 0x80 };
    u16 actor = (u16)(rd8(record_head + effect) << ACTOR_SHIFT);
    u8 kind = rd8(object_body_kind + actor);
    u16 at, palette;

    if (kind >= FIRST_BOSS && kind < BEHIND_BOSSES) {
        EffectPalettesForBoss(LO(number), list, effect);
    } else {
        EffectPalettesForTargets(LO(number), list, effect);
    }

    at = list;
    for (u8 left = HALF; left != 0; left--) {
        palette = rd16(record_head + at);
        if (palette != 0) {
            EffectPaletteFetch(palette);
        }
        at = (u16)(at + 2);
    }
    (void)EffectWaitBlank();
    at = list;
    for (u8 left = HALF; left != 0; left--) {
        palette = rd16(record_head + at);
        if (palette != 0) {
            EffectPaletteKeep(palette);
        }
        at = (u16)(at + 2);
    }
}

/*
 * @routine C1:332C EffectColoursOpen
 * WHAT IT DOES: Sets up the colours of a spell effect: the blending of the screen, the
 * effect's palettes and the colours in them.
 * HOW: Which five colours of a palette change goes by who casts: 5 * the actor's number + 1,
 * plus $40 if bit 2 is set at +38 of the effect's record, where the start of the effect only
 * ever writes bit 3. The fourth actor's number comes to 16, which is used as 0. The blending
 * is set through three registers, unless this is the second showing of the effect. If the
 * table gives colours for the targets, they are put in every palette but the effect's own, 15
 * of them from bank C8, and are turned in the coming frames.
 * WAITS: for two vertical blanks.
 * Entry: the offset of the effect's table from DC:F800, the effect's record. Exit: the record
 * of the colours.
 */
u16 EffectColoursOpen(u16 table, u16 effect)
{
    enum { FLAG = 0x0004, CASTER = 0x0600, COLOURS_EACH = 5, RECORD_SIZE = 0x28 };
    enum { TARGET_COLOURS = 0xC81E, OWN_COLOURS = 0xD104, LAYERS = 0x03, FIRST_TURN = 2 };
    u16 number = (u16)((rd16(effect_palette_flag + effect) & FLAG) << 4);
    u16 caster = (rd16(effect_caster + effect) & CASTER) >> 9;
    u16 record, target_colours, targets, at, palette, value;
    u8 blend, layers, colour;

    wr16(WRMPYA, W(caster, COLOURS_EACH));
    number = (u16)(number + rd16(RDMPYL) + 1);
    record = EffectMemoryTakeFilled(0, RECORD_SIZE);

    blend = rd8(effect_look_blend + table);
    wr8(effect_heading + record, blend);
    if (blend != 0) {
        layers = (blend & 0xC0) | LAYERS;
        colour = rd8(effect_heading + record) | BLEND_NONE;
        if (rd8(effect_once_more + effect) == 0) {
            set_register(BLEND_SELECT, 0);
            set_register(BLEND_LAYERS, layers);
            set_register(BLEND_COLOUR, colour);
        }
    }
    (void)EffectWaitBlank();
    EffectPalettesChoose(number, record, effect);

    target_colours = rd16(effect_look_target_colours + table);
    targets = rd16(effect_target_count + effect) & 0x00FF;
    at = record;
    do {
        at = (u16)(at + 2);
        palette = rd16(record_head + at);
        if (palette == 0) {
            break;
        }
        if (target_colours != 0) {
            EffectPaletteCopyColours(TARGET_COLOURS, palette, target_colours);
        }
        targets--;
    } while (targets != 0);

    wr16(actor_facing + record, rd16(effect_look_motion + table) & 0x00FF);
    value = rd16(effect_look_colour_pause + table) & 0x00FF;
    wr16(effect_colours_wait + record, value);
    wr16(effect_colours_pause + record, value);
    value = rd16(effect_look_blend_pause + table) & 0x00FF;
    wr16(effect_pictures_end + record, value);
    wr16(actor_x + record, value);
    wr16(effect_pictures + record, rd16(effect_look_colours + table));
    wr16(effect_colours_place + record, number);
    palette = (u16)(((number & 0x000F) << 1) + rd16(record_head + record));
    EffectPaletteCopyColours(OWN_COLOURS, palette, rd16(effect_look_colours + table));
    EffectPaletteSend(rd16(record_head + record));
    if (target_colours != 0) {
        wr16(effect_palette_flag + record, FIRST_TURN);
    }
    return record;
}

/*
 * @routine C1:345A EffectColoursClose
 * WHAT IT DOES: Ends the colours of a spell effect: brings back what the palettes held, ends
 * the blending and gives the memory back.
 * HOW: Of the first four palettes, up to the first missing one, the kept colours are copied
 * back and sent. The blending goes back to the game's own setting for the layers, which is
 * at $7E:0023, unless the effect is to be shown a second time. It is reached only through
 * its address in the effect's record.
 * WAITS: for a vertical blank.
 * Entry: the record of the colours, the effect's record. Exit: nothing.
 */
void EffectColoursClose(u16 record, u16 effect)
{
    enum { SELECT_NORMAL = 0x02, PALETTES = 4 };
    u16 at = record;
    u16 palette;

    for (u8 left = PALETTES; left != 0; left--) {
        palette = rd16(record_head + at);
        if (palette == 0) {
            break;
        }
        EffectPaletteRestore(palette);
        EffectPaletteSend(rd16(record_head + at));
        at = (u16)(at + 2);
    }
    if (rd8(effect_heading + record) != 0 && rd8(effect_once_more + effect) == 0) {
        set_register(BLEND_SELECT, SELECT_NORMAL);
        set_register(BLEND_LAYERS, rd8(actor_y + 1));
        set_register(BLEND_COLOUR, BLEND_NONE);
    }
    (void)EffectWaitBlank();
    EffectPalettesDrop(ALL_SETS, record);
    EffectMemoryGive(record);
}
