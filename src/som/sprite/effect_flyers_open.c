/* Spell effects: the start of effect number 6, spell $28, which makes one part for every
 * target. */
#include "som.h"

enum { TARGET_SIZE = 8, PART_STEP = 0x480B, PART_END = 0x4806 };
enum { PICTURES_STEP = 0x3711, PICTURES_END = 0x345A };

/*
 * @routine D3:F831 EffectKind6OpenFar
 * WHAT IT DOES: Far door to the start of effect number 6.
 * HOW: A call and a far return.
 * WAITS: as the start does.
 * Entry: the effect's record. Exit: nothing.
 */
void EffectKind6OpenFar(u16 effect)
{
    EffectKind6Open(effect);
}

/*
 * @routine D3:F835 EffectKind6Open
 * WHAT IT DOES: Starts effect number 6: loads its pictures and makes its part at every target.
 * HOW: Every part gets the place the effect starts from and an angle, a quarter turn further
 * for each; the first is a quarter turn on from the angle in the effect's record. The parts'
 * records and the routines that move and end them go into the effect's record. With 0 targets
 * the loop would run 256 times.
 * WAITS: until the pictures are loaded, over some vertical blanks.
 * Entry: the effect's record. Exit: nothing.
 */
void EffectKind6Open(u16 effect)
{
    enum { PICTURES = 0xFD4A, QUARTER = 0x40 };
    u16 pictures = EffectDoorPicturesOpen(PICTURES, effect);
    u16 target = effect;
    u16 part;
    u8 targets, angle, line, across;

    wr16(effect_pictures + effect, pictures);
    wr16(effect_frames_most + effect, 0);
    wr16(effect_pictures_step + effect, PICTURES_STEP);
    wr16(effect_pictures_end + effect, PICTURES_END);
    targets = rd8(effect_target_count + effect);
    angle = rd8(effect_heading + effect);
    across = rd8(actor_y + effect);
    line = rd8(actor_x + effect);
    do {
        angle = (u8)(angle + QUARTER);
        part = EffectSparkMake(W(angle, rd8(record_head + target)), pictures, W(line, across));
        wr16(record_head + 2 + target, part);
        wr16(record_head + 4 + target, PART_STEP);
        wr16(record_head + 6 + target, PART_END);
        target = (u16)(target + TARGET_SIZE);
        targets--;
    } while (targets != 0);
}
