/* The picture while a spell effect runs, and the effect's tiles. */
#include "sprite/transfer_queue.h"

#include "system/state.h"
#include "video/video.h"

static KEEP u8 taken;

/*
 * @routine C1:2EEC EffectBlankTake
 * WHAT IT DOES: From now on the effect ends the frames. On a boss's map the ground ends four lines higher.
 */
void EffectBlankTake(void)
{
    enum { GROUND_ENDS = 192 };

    picture.ground_ends = GROUND_ENDS;
    taken++;
}

/*
 * @routine C1:2F33 EffectBlankGive
 * WHAT IT DOES: Hands the end of the frames back to the game.
 */
void EffectBlankGive(void)
{
    if (taken != 0)
        taken--;
}

bool EffectBlankTaken(void) { return taken != 0; }

/*
 * @routine C1:2F5E EffectBlankHandler
 * WHAT IT DOES: The end of a frame while a spell effect runs: sets the layers, and shows the sprites and the first 12 colours.
 * HOW: The other colours belong to the effect, which may have changed them.
 */
void EffectBlankHandler(void)
{
    enum { COLOURS = 12, FULL = 15 };

    picture.main = g.map_main_screens;
    picture.sub = g.map_sub_screens;
    picture.mode = g.map_screen_mode;
    picture.brightness = FULL;
    picture.dark = false;
    g.blank_wanted = 0;
    video_sprites(g.sprites);
    video_colours(0, COLOURS, g.screen_palettes);
}

/*
 * @routine C1:302E EffectSendPictures
 * WHAT IT DOES: Puts the tiles of an effect where its blocks say.
 * HOW: Blocks with bit 7 in their count only saved what the original had there before; the effects' tiles have a set of their
 * own here, so nothing is lost.
 */
void EffectSendPictures(const TileBlock *blocks, int count, const u8 *pictures)
{
    enum { SAVES = 0x80, TILES = 0x7F, TILE_BYTES = 32 };
    static const u8 empty[TILE_BYTES];

    for (const TileBlock *block = blocks; block < blocks + count; block++) {
        int tiles = block->count & TILES;

        if (block->from == EMPTY_TILES) {
            for (int i = 0; i < tiles; i++)
                video_tiles(TILES_EFFECT, block->to + i, empty, 1);
        } else if (!(block->count & SAVES)) {
            video_tiles(TILES_EFFECT, block->to, pictures + block->from * TILE_BYTES, tiles);
        }
    }
}
