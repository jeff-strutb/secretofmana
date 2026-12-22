/* The sprites in the show of Flammie's coming. */
#include "mode7/flammie_parts.h"

#include "video/video.h"

static KEEP Sprite sprites[SPRITES];    /* those of the next frame */
static KEEP int added;

void FlightFlammieSpritesBegin(void)
{
    for (int i = 0; i < SPRITES; i++)
        sprites[i] = (Sprite){ .y = SPRITE_OFF };
    added = 0;
}

/*
 * @routine C6:4604 FlightFlammieAddSprite
 * @routine C6:462B FlightFlammieBuildSprites
 */
void FlightFlammieAddSprite(u8 x, u8 y, u8 tile, bool large)
{
    sprites[added++] = (Sprite){ .x = x, .y = y, .look = tile, .large = large };
}

/*
 * @routine C6:46C5 FlightFlammieSendSprites
 */
void FlightFlammieSendSprites(void)
{
    video_sprites(sprites);
}
