/* Small sprites that wander over the screen, up to 24 of them, drawn over the game's own. They
 * use the sprites and the memory of the spell effects. */
#include "som.h"

/*
 * @routine C1:481F EffectWanderersOpen
 * WHAT IT DOES: Gets everything ready for the wandering sprites.
 * HOW: Clears the effects' variables and the memory they share out, opens the sprite records
 * (single sprites, layer 3, the table of high bits left alone) and makes the wanderers' record,
 * whose address it keeps.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EffectWanderersOpen(void)
{
    enum { VARIABLES = 0x8200, VARIABLES_END = 0x8438, SPRITES_AND_LAYER = 0x0F03 };
    u16 given;

    EffectMemoryOpen(VARIABLES_END - VARIABLES);
    given = EffectSpritesOpen(SPRITES_AND_LAYER);
    wr16(effect_wanderers, EffectWanderersMake(given));
}

/*
 * @routine C1:4848 EffectWanderersReserve
 * WHAT IT DOES: Sets the first 24 sprites of the table aside for the wanderers.
 * HOW: Moves them off the screen with $F0 in their $60 bytes, clears their high bits, and has
 * the game's own sprites begin behind them.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EffectWanderersReserve(void)
{
    enum { ENTRIES = 0x60, HIGH_BITS = 6 };

    wr16(sprite_table, 0xF0F0);
    move_up(sprite_table + 1, sprite_table, ENTRIES - 1);
    wr16(sprite_high_table, 0);
    move_up(sprite_high_table + 1, sprite_high_table, HIGH_BITS - 1);
    wr16(sprite_next, ENTRIES);
    wr16(sprite_high_byte, HIGH_BITS);
}

/*
 * @routine C1:4892 EffectWanderersUpdate
 * WHAT IT DOES: Moves and draws the wandering sprites, if there are to be any.
 * HOW: The low four bits of $CFF7 tell how lively they are, 0 for none: the table at DC:FE8A
 * has the time between two new ones. A shorter time cuts the wait that is running short. Bit 3
 * of the flags for the vertical blank asks for the sprites to be sent.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EffectWanderersUpdate(void)
{
    u16 grade = rd16(wanderer_rate) & 0x000F;
    u16 interval, record;

    if (grade == 0) {
        return;
    }
    interval = rd16(wanderer_intervals + (grade - 1u) * 2);
    record = rd16(effect_wanderers);
    wr16(wanderer_interval + record, interval);
    if (interval < rd16(wanderer_wait + record)) {
        wr16(wanderer_wait + record, interval);
    }
    EffectWanderersReserve();
    EffectWanderersStep(rd16(effect_wanderers));
    set8(blank_wanted, 0x08);
}
