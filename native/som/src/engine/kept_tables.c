/* The colours of the sprites, kept while a menu has their place. */
#include "engine/screen_colours.h"

#include <string.h>

static KEEP u16 kept[COUNT(g.sprite_palettes)];

/*
 * @routine C2:AB42 ScreenSpriteColoursKeep
 */
void ScreenSpriteColoursKeep(void) { memcpy(kept, g.sprite_palettes, sizeof kept); }

/*
 * @routine C2:AB30 ScreenSpriteColoursBack
 */
void ScreenSpriteColoursBack(void) { memcpy(g.sprite_palettes, kept, sizeof kept); }

void ScreenSpriteColoursKeepSome(int first, int count) { memcpy(&kept[first], &g.sprite_palettes[first], (size_t)count * sizeof kept[0]); }
