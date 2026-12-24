/* The title program's sprites: 128 records that are taken and given back, and the picture's sprites made from them. */
#include "title/program.h"

#include "video/video.h"

static KEEP_HERE TitleSprite sprites[SPRITES];
static KEEP_HERE Sprite shown[SPRITES];

/*
 * @routine E0:B42B TitleSpriteInit
 * WHAT IT DOES: All sprites are free, and none is shown.
 * HOW: The kind they begin with is a quarter of the one given.
 */
void TitleSpriteInit(u8 kind)
{
    for (int i = 0; i < SPRITES; i++) {
        sprites[i] = (TitleSprite){ .kind = kind >> 2 };
        shown[i] = (Sprite){ .y = SPRITE_OFF };
    }
}

/* Whether any of a sprite's dots can lie on the screen, or in the view that the painting fills. The original goes by a size of 16 dots. */
static bool on_screen(const TitleSprite *s)
{
    enum { MARGIN = 16, COLUMNS = 256 };

    const int across = picture.painting.open > 0 ? view.x : 0, down = picture.painting.open > 0 ? view.y : 0;

    return s->used && !s->hidden && s->y >= -MARGIN - down && s->y < LINES + down && s->x >= -MARGIN - across && s->x < COLUMNS + across;
}

/*
 * @routine E0:B7B9 TitleSpriteDraw
 * @routine E0:B53D TitleSpriteDrawNow
 */
void TitleSpriteDraw(TitleSprite *s)
{
    Sprite *to;

    if (s == NULL) {
        shown[0].y = SPRITE_OFF;
        return;
    }
    to = &shown[s - sprites];
    if (!on_screen(s)) {
        to->y = SPRITE_OFF;
        return;
    }
    to->x = s->x;
    to->y = s->y;
    to->look = (u16)((s->tile & 0x1FF) | (s->palette & 7) << 9 | (s->kind & 3) << 12 | s->flip_x << 14 | s->flip_y << 15);
}

/*
 * @routine E0:B6D0 TitleSpriteTake
 * @routine E0:B612 TitleSpriteFindFree
 */
TitleSprite *TitleSpriteTake(u8 kind)
{
    TitleSprite *found = NULL;

    for (int i = SPRITES - 1; i >= 0; i--) {
        if (sprites[i].used)
            continue;
        if (sprites[i].kind == kind) {
            found = &sprites[i];
            break;
        }
        if (found == NULL)
            found = &sprites[i];
    }
    if (found != NULL) {
        found->used = true;
        found->kind = kind;
    }
    return found;
}

/*
 * @routine E0:B786 TitleSpriteGive
 * @routine E0:B75F TitleSpriteGiveOne
 */
void TitleSpriteGive(TitleSprite *s)
{
    if (s == NULL) {
        shown[0].y = SPRITE_OFF;
        return;
    }
    s->used = false;
    s->hidden = false;
    s->x = 0;
    s->y = -16;
    shown[s - sprites].y = SPRITE_OFF;
}

/*
 * @routine E0:B804 TitleSpriteSend
 */
void TitleSpriteSend(void)
{
    video_sprites(shown);
}
