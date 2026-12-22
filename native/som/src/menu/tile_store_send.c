/* The shared store of the big enemies' tiles, shown again after another screen has had the sprites' tiles. */
#include "menu/tile_store_send.h"

#include "actor/actor_tiles.h"

/*
 * @routine DB:F900 SpriteStoreSendAgain
 * WHAT IT DOES: Shows every block of the store that a slot holds.
 */
void SpriteStoreSendAgain(void)
{
    for (int slot = 0; slot < TILE_SLOTS; slot++)
        if (!(g.tile_slot_blocks[slot] & TILE_SLOT_FREE))
            ActorSendSlot(slot);
}
