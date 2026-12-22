/* text_sprite_page.c: a text without a window, made of sprites: the flight's. */
#include <string.h>

#include "menu/text_inside.h"
#include "video/video.h"

/*
 * @routine C0:11B6 TextSpritesNextBlock
 * @routine C0:11CB TextSpritesCutBlock
 * @routine C0:1235 TextSpritesCopyTiles
 * @routine C0:1257 TextSpritesReadOn
 * @routine C0:14DB TextClearTile
 * WHAT IT DOES: Shows a quarter of the line's tiles: a row of upper ones, a row of lower ones. After the fourth the line is shown.
 * HOW: The outer blocks are 6 tiles wide, the two between them 8. A sprite's tile has four planes, a letter's two: the others are
 * empty. The actor that stands for the text is told that it is not ready.
 */
void TextSpritesNextBlock(void)
{
    enum { BLOCKS = 4, WIDEST = 8, ROW_APART = 16 };
    int width = data.text_sprite_tiles[text.line_shown];
    ScreenPlace place = data.text_sprite_places[text.line_shown];

    if (width > WIDEST)
        TextFail("a block of a text of sprites has too many tiles:", width);
    text.owner->state = 0;
    for (int half = 0; half < 2; half++) {
        u8 tiles[WIDEST][32] = { { 0 } };

        for (int i = 0; i < width; i++)
            memcpy(tiles[i], text.drawn.tile[text.reading_column + i][half], sizeof(text.drawn.tile[0][0]));
        video_send(place, tiles, width);
        place.at += ROW_APART;
    }
    text.reading_column += width;
    text.line_shown++;
    if (text.line_shown == BLOCKS) {
        text.line_shown = 0;
        text.print_step = PRINT_LINE_SHOWN;
    }
    TextAskScreenUpdate((TextStatus){ .runs = true, .tiles = true, .update = true, .map_changed = true });
}

/*
 * @routine C0:133C TextSpritesPlace
 * WHAT IT DOES: Places the eight sprites of the line, unless the actor that stands for the text shows them.
 */
static void place_sprites(void)
{
    enum { EIGHT = 8, FIRST = 10, MOVED_LEFT = 0x98 };

    if (text.owner->state != 0)
        return;
    for (int i = 0; i < EIGHT; i++) {
        const SpritePiece *piece = &text.owner->boss.pieces.piece[i];

        g.sprites[FIRST - i] = (Sprite){
            .x = (u8)(piece->x - MOVED_LEFT), .y = (u8)piece->y, .look = piece->look, .large = true
        };
    }
}

/*
 * @routine C0:1322 TextSpritesReport
 * WHAT IT DOES: Shows the finished line for a ring's text; else tells the actor that stands for the text that it is ready.
 */
void TextSpritesReport(void)
{
    if (text.caller == CALLER_RING)
        place_sprites();
    else
        text.owner->state = 1;
}
