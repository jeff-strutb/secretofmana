/*
 * effect_sprites.h: the first 64 sprites of the picture, which the spell effects and the wandering sprites draw with.
 * They go into g.sprites at once; whoever ends the frame hands that to the screen.
 */
#ifndef SOM_SPRITE_EFFECT_SPRITES_H
#define SOM_SPRITE_EFFECT_SPRITES_H

#include "data/tables.h"
#include "system/types.h"

enum { EFFECT_SPRITES = 64 };

typedef struct EffectSprite {
    bool taken;
    u8 palette;                 /* 0 to 7, of the sprites' eight */
    u16 tile;
    u16 turned;                 /* turned over across and down: bits 14 and 15, as in Sprite.look */
} EffectSprite;

/* Frees and hides all of them. `eight_bits`: only the low eight bits of a place across are used, so that a sprite
   going out at the left edge shows at the right one; so it is with the wandering sprites. */
void EffectSpritesOpen(bool eight_bits);

/* The last free sprite, in palette 0. The kinds of effect take 64 at most between them, so there always is one. */
EffectSprite *EffectSpriteTake(void);
void EffectSpriteFree(EffectSprite *sprite);                    /* hides it too */
void EffectSpritesTake(EffectSprite *list[], int count, int palette);
void EffectSpritesGive(EffectSprite *const list[], int count);

void EffectSpriteHide(EffectSprite *sprite);                    /* it stays taken */
void EffectSpriteShow(const EffectSprite *sprite, int x, int y);  /* hidden unless x is -16 to 255 and y -16 to 223 */

/* one sprite of a larger picture whose middle is at x, y; a shape without a sprite hides it */
void EffectSpritePieceDraw(EffectSprite *sprite, PieceShape shape, int x, int y);

#endif
