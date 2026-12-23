/* Spell effects: the sprites the effects draw with, the first 64 of the picture. */
#include "sprite/effect_sprites.h"

#include "system/state.h"
#include "video/video.h"

enum { IN_FRONT = 3 << 12 };            /* the priority all of them have */

static KEEP EffectSprite effect_sprites[EFFECT_SPRITES];
static KEEP bool only_eight_bits;       /* of the place across */

static Sprite *shown_as(const EffectSprite *sprite)
{
    return &g.sprites[sprite - effect_sprites];
}

/*
 * @routine C1:3D8F EffectSpritesOpen
 * WHAT IT DOES: Makes the 64 sprites ready: nobody has one, and all are hidden.
 * HOW: Each stands for the sprite of the picture with the same number. The original can also hand them out in groups of
 * four, which nothing asks for.
 */
void EffectSpritesOpen(bool eight_bits)
{
    only_eight_bits = eight_bits;
    for (int number = 0; number < EFFECT_SPRITES; number++) {
        effect_sprites[number] = (EffectSprite){ .taken = false };
        g.sprites[number].y = SPRITE_OFF;
    }
}

/*
 * @routine C1:402F EffectSpriteTake
 * @routine C1:3F71 EffectSpriteFindSingle
 * WHAT IT DOES: Takes the last free sprite.
 */
EffectSprite *EffectSpriteTake(void)
{
    EffectSprite *sprite = &effect_sprites[EFFECT_SPRITES - 1];

    while (sprite->taken) {             /* nobody takes more than the 64 there are */
        sprite--;
    }
    *sprite = (EffectSprite){ .taken = true };
    return sprite;
}

/*
 * @routine C1:4090 EffectSpriteHide
 * WHAT IT DOES: Takes a sprite off the screen; whoever has it keeps it.
 */
void EffectSpriteHide(EffectSprite *sprite)
{
    Sprite *shown = shown_as(sprite);

    shown->y = SPRITE_OFF;
    shown->from = SPRITE_COMMON;              /* the game's own use it again after the effect */
}

/*
 * @routine C1:40E5 EffectSpriteFree
 * @routine C1:40BE EffectSpriteFreeOne
 * WHAT IT DOES: Takes a sprite off the screen and gives it back.
 */
void EffectSpriteFree(EffectSprite *sprite)
{
    EffectSpriteHide(sprite);
    sprite->taken = false;
}

/*
 * @routine C1:392B EffectSpritesTake
 * WHAT IT DOES: Takes several sprites and gives them a palette.
 */
void EffectSpritesTake(EffectSprite *list[], int count, int palette)
{
    for (int i = 0; i < count; i++) {
        list[i] = EffectSpriteTake();
        list[i]->palette = (u8)palette;
    }
}

/*
 * @routine C1:395B EffectSpritesGive
 * WHAT IT DOES: Gives several sprites back.
 */
void EffectSpritesGive(EffectSprite *const list[], int count)
{
    for (int i = 0; i < count; i++) {
        EffectSpriteFree(list[i]);
    }
}

/*
 * @routine C1:3E9C EffectSpriteDraw
 * @routine C1:4118 EffectSpriteShow
 * WHAT IT DOES: Shows a sprite at a place, or hides it if that is outside the screen by more than 16 dots.
 * HOW: The spell effects' tiles are in a set of their own; the wandering sprites, the only ones with eight bits across, use
 * the game's.
 */
void EffectSpriteShow(const EffectSprite *sprite, int x, int y)
{
    enum { MARGIN = 16, WIDTH = 256, HEIGHT = 224 };
    Sprite *shown = shown_as(sprite);

    if (!sprite->taken || x < -MARGIN - view.x || x >= WIDTH + view.x || y < -MARGIN - view.y
        || y >= HEIGHT + view.y) {
        shown->y = SPRITE_OFF;
        return;
    }
    shown->x = (s16)(only_eight_bits && view.x == 0 ? x & 0xFF : x);
    shown->y = (s16)y;
    shown->look = (u16)(sprite->turned | IN_FRONT | sprite->palette << 9 | sprite->tile);
    shown->large = false;
    shown->from = only_eight_bits ? SPRITE_COMMON : SPRITE_EFFECT;
}

/*
 * @routine C1:386F EffectSpritePieceDraw
 * WHAT IT DOES: Draws one sprite of a larger picture.
 * HOW: The shape's place counts in steps of 4 dots from 32 dots before the middle on, both ways. Its tiles lie 16 to a
 * row, with a row left out after tile $2F.
 */
void EffectSpritePieceDraw(EffectSprite *sprite, PieceShape shape, int x, int y)
{
    enum { NO_SPRITE = 0xFF, STEP = 4, HALF_SIZE = 32, ROWS_END = 0x30, ROW = 0x10 };
    int tile = shape.look & 0x3F;

    if (shape.look == NO_SPRITE) {
        EffectSpriteHide(sprite);
        return;
    }
    if (tile >= ROWS_END) {
        tile += ROW;
    }
    sprite->tile = (u16)tile;
    sprite->turned = (u16)((shape.look & 0xC0) << 8);
    EffectSpriteShow(sprite, x + (shape.place & 0x0F) * STEP - HALF_SIZE, y + (shape.place >> 4) * STEP - HALF_SIZE);
}
