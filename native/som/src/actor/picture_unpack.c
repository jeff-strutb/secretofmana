/* picture_unpack.c: loading the big enemies' tiles. The converter has unpacked them. */
#include "actor/actor_tiles.h"

#include <string.h>

#include "data/data.h"
#include "menu/battle_messages.h"
#include "video/video.h"

enum { TILE_BYTES = 32 };

static void to_sheet(int first, const u8 *tiles, int count)
{
    memcpy(g.actor_sheet[first], tiles, (size_t)count * TILE_BYTES);
}

/*
 * @routine C2:24C3 ActorUnpackToRam
 * @routine C2:2534 ActorUnpackToVram
 * @routine C2:25AD ActorUnpackTurnPicture
 * @routine C2:2614 ActorUnpackTwiceToVram
 * @routine C2:2660 ActorUnpackTwiceTurnPicture
 * WHAT IT DOES: Brings tiles that belong together to where they are used.
 */
void ActorTilesLoad(int number)
{
    const ActorTileLoad *load = &data.actor_tile_loads[number];
    const u8 *tiles = data_item(SET_ACTOR_TILES, load->first, TILE_BYTES);

    if (load->to_sheet)
        to_sheet(load->to.at, tiles, load->count);
    else if (load->to.which == TILES_GROUND)
        video_ground_tiles(TILES_GROUND, load->to.at, tiles, load->count);
    else
        video_send(load->to, tiles, load->count);
    TextTilesUnpacked(number);
}

/*
 * @routine C2:2476 EffectUnpackPieces
 * @routine C2:2482 EffectUnpackNextPiece
 * @routine C2:249D EffectUnpackPiece
 * WHAT IT DOES: Brings the pieces of picture an effect needs into the last quarter of the sheet.
 * HOW: Each effect has a list of pieces. The first goes to tile 384 and each further one 32 tiles on. The lists begin at
 * every fourth place, so one of four pieces would run on into the next.
 */
void EffectUnpackPieces(int effect)
{
    enum { LIST_END = 0xFF, LIST = 4, FIRST_TILE = 384, PIECE_TILES = 32 };

    for (int at = data.effect_piece_lists[effect] * LIST; data.picture_piece_lists[at] != LIST_END; at++) {
        const u8 *tiles = data_item(SET_EFFECT_PIECES, data.picture_piece_lists[at], PIECE_TILES * TILE_BYTES);

        to_sheet(FIRST_TILE + at % LIST * PIECE_TILES, tiles, PIECE_TILES);
    }
}
