/* actor_picture.c: a big enemy's picture: the list of its sprites, or its part of a map for the large ones, and the sprites
   on the screen. */
#include "actor/actor_picture.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "actor/actor.h"
#include "actor/actor_drawing.h"
#include "actor/actor_tiles.h"
#include "data/data.h"
#include "plus/plus.h"
#include "sprite/script_run.h"

KEEP u16 actor_look_seen;

/* ---- the picture ---- */

/*
 * @routine C2:1CCF ActorWriteMapPiece
 * WHAT IT DOES: Writes one piece of a big actor's picture into the map of its layer, and scrolls the layer to where the
 * actor is.
 * HOW: A square of the turning layer is a byte, one of the other a word. A piece's column counts words for both.
 */
static void write_map_piece(Actor *a, const PictureMapPiece *piece)
{
    bool turning = a->boss.look & LOOK_ON_FIRST_LAYER;
    int row_bytes = turning ? piece->width : piece->width * 2;
    const u8 *squares = data_at(SET_ACTOR_MAP_SQUARES, piece->squares);

    walk_on_mark_low((u32)(piece->width * piece->height));
    ActorLayerChanged(turning);
    ActorScrollLayer(a);
    ActorPlaceOnScreen(a);
    for (int row = piece->row; row < piece->row + piece->height; row++, squares += row_bytes) {
        u8 *to = turning ? g.actor_turn_map[row] : (u8 *)g.actor_layer_map[row];

        memcpy(to + piece->column * 2, squares, (size_t)row_bytes);
    }
}

/*
 * @routine C2:1CA4 ActorMapPieces
 * WHAT IT DOES: Writes all the pieces of map a big actor's picture is made of. Gives what lies behind them.
 */
static const u8 *write_map(Actor *a, const u8 *at, int count)
{
    const MapPictureShift *shift = (const MapPictureShift *)at;
    const PictureMapPiece *pieces = (const PictureMapPiece *)(shift + 1);

    g.actor_layer_shift_x = shift->x;
    g.actor_layer_shift_y = shift->y;
    for (int i = 0; i < count; i++)
        write_map_piece(a, &pieces[i]);
    return (const u8 *)(pieces + count);
}

/*
 * @routine C2:1EEB ActorSpriteAcross
 * @routine C2:1F07 ActorSpriteDown
 * WHAT IT DOES: One of a sprite's two places, seen from the actor: the picture's and the shift of the picture; turned over
 * it is minus the sum of that and the sprite's size. All in 8 bits.
 */
static s8 piece_place(s8 place, s8 shift, int size, bool mirror)
{
    int moved = place + shift;

    return (s8)(mirror ? -(moved + size) : moved);
}

/*
 * @routine C2:1F25 ActorSpriteLook
 * WHAT IT DOES: A sprite's tile and look: its tile number, palette and which way it is turned.
 * HOW: For an actor whose tiles are in the shared store the tile is that of the slot its block has now. The actor's own
 * palette and tile are added, and the two mirror bits of its look turn those of the sprite over.
 */
static u16 piece_look_now(const Actor *a, u16 look)
{
    enum { TILE = 0x01FF };
    u16 own = a->boss.tile_and_palette;
    u16 mirrors = (u16)((a->boss.look & (LOOK_MIRROR_ACROSS | LOOK_MIRROR_DOWN)) << 8);

    if (a->boss.look & LOOK_STORE_TILES)
        look = (u16)((look & ~TILE) | ActorTileShown(look & TILE));
    own = (u16)((u16)(own << 8 | own >> 8) << 1);
    return (u16)((u16)(look + own) ^ mirrors);
}

/*
 * @routine C2:1E80 ActorMakeSprites
 * WHAT IT DOES: Makes the list of an actor's sprites out of its picture, turned over as the actor is. Gives what lies
 * behind them.
 * HOW: The size of a sprite, by which its place moves when it is turned over, comes with it; for an actor whose tiles are
 * in the shared store it is always 16.
 */
static const u8 *make_sprites(Actor *a, const u8 *at, int count)
{
    const PicturePiece *from = (const PicturePiece *)at;

    if (count > COUNT(a->boss.pieces.piece)) {
        fprintf(stderr, "Animation %u of the big enemies has a picture of %d sprites\n", a->boss.animation, count);
        exit(EXIT_FAILURE);
    }
    actor_look_seen = a->boss.look;
    for (int i = 0; i < count; i++, from++) {
        int size = a->boss.look & LOOK_STORE_TILES ? 16 : data.sprite_sizes[from->look & PIECE_LARGE ? 1 : 0];

        a->boss.pieces.piece[i] = (SpritePiece){
            .x = piece_place(from->x, a->boss.picture_shift_x, size, a->boss.look & LOOK_MIRROR_ACROSS),
            .y = piece_place(from->y, a->boss.picture_shift_y, size, a->boss.look & LOOK_MIRROR_DOWN),
            .look = piece_look_now(a, from->look)
        };
    }
    return (const u8 *)from;
}

/* The size, and only for a box that is there its place. Turned over with the picture. Gives what lies behind it. */
static const u8 *read_box(const Actor *a, const u8 *at, Box *box)
{
    box->w = *at++;
    box->h = *at++;
    if (box->w != 0 || box->h != 0) {
        box->x = (s8)*at++;
        box->y = (s8)*at++;
    }
    if (a->boss.look & LOOK_MIRROR_ACROSS)
        box->x = (s8)-box->x;
    if (a->boss.look & LOOK_MIRROR_DOWN)
        box->y = (s8)-box->y;
    return at;
}

/*
 * @routine C2:1C37 ActorMakePicture
 * @routine C2:1E06 ActorReadBoxes
 * WHAT IT DOES: Takes a new picture for an actor: makes the list of its sprites, or writes its piece of map, and reads its
 * three boxes.
 * HOW: Behind a picture without sprites nothing is passed over: its boxes are read from its head on. The place of a box that
 * is not there keeps its old value, which is turned over all the same.
 */
void ActorMakePicture(Actor *a)
{
    enum { IS_MAP = 0x80 };
    const PictureHead *head = (const PictureHead *)a->boss.picture;
    const u8 *at = a->boss.picture;

    if (head->is_map & IS_MAP) {
        at = write_map(a, (const u8 *)(head + 1), head->count);
    } else {
        a->boss.pieces.count = head->count;
        if (head->count != 0)
            at = make_sprites(a, (const u8 *)(head + 1), head->count);
    }
    at = read_box(a, at, &a->body_box);
    at = read_box(a, at, &a->strike_box);
    read_box(a, at, &a->guard_box);
}

/* ---- on the screen ---- */

bool ActorCameraBeforeMap(u16 scroll, u16 map_size)
{
    enum { HALF_A_SCREEN = 128 };

    return plus(PLUS_CENTERED_CAMERA) && scroll > map_size - HALF_A_SCREEN;
}

/*
 * @routine C2:2005 ActorPlaceOnScreen
 * WHAT IT DOES: Works out where an actor is on the screen from its place on the map.
 * HOW: The look seen last tells with which layer it scrolls; with none it stands still on the screen. On a map that joins up
 * with itself the map's height is added when the layer is near its end. The line by which the drawing order goes is left alone
 * for an actor that sets its own.
 */
ShownAt ActorPlaceOnScreen(Actor *a)
{
    enum { NEAR_THE_END = 112 };
    int layer = actor_look_seen & LOOK_SCROLLS;
    ShownAt shown = { whole(a->boss.place_x), whole(a->boss.place_y) };

    a->x = shown.x;
    a->y = shown.y;
    if (layer != 0) {
        u16 scroll_x = layer == 1 ? g.map_scroll_x : g.map_second_scroll_x;
        u16 scroll_y = layer == 1 ? g.map_scroll_y : g.map_second_scroll_y;
        u16 height = layer == 1 ? g.map_wrap_height : g.map_second_wrap_height;
        u16 width = layer == 1 ? g.map_wrap_width : g.map_second_wrap_width;

        shown.x = (s16)(shown.x - scroll_x);
        if (ActorCameraBeforeMap(scroll_x, width))
            shown.x = (s16)(shown.x + width);
        shown.y = (s16)(shown.y - scroll_y);
        if (ActorCameraBeforeMap(scroll_y, height) || (u16)(height - NEAR_THE_END) < scroll_y)
            shown.y = (s16)(shown.y + height);
    }
    a->screen_x = shown.x;
    if (!(a->boss.look & LOOK_OWN_LINE))
        a->screen_y = shown.y;
    a->height = (u8)((u16)whole(a->boss.altitude) >> 1);
    return shown;
}

/*
 * @routine C2:206D ActorPieceInFront
 * @routine C2:2081 ActorPieceBehind
 * @routine C2:2095 ActorPieceAcross
 * @routine C2:20C0 ActorPieceDown
 * @routine C2:20ED ActorPieceTileInFront
 * @routine C2:2150 ActorPieceTileBehind
 * WHAT IT DOES: Puts one piece of an actor's picture among the sprites, if any of it can be seen and there is still room.
 * The bit that stands for its size in the piece's word is one of priority in the sprite's: set, or clear for an actor that
 * goes behind.
 */
static void show_piece(const SpritePiece *piece, ShownAt at, bool behind)
{
    enum { MARGIN = 32, SCREEN_WIDTH = 256, SCREEN_LINES = 224, PRIORITY = PIECE_LARGE };
    int x = (s16)(at.x + piece->x);
    int y = (s16)(at.y + piece->y);

    if (x < -MARGIN - view.x || x >= SCREEN_WIDTH + view.x || y < -MARGIN - view.y || y >= SCREEN_LINES + view.y || g.sprite_next >= SPRITES)
        return;
    g.sprites[g.sprite_next++] = (Sprite){
        .x = (s16)x,
        .y = (s16)y,
        .look = (u16)(behind ? piece->look & ~PRIORITY : piece->look | PRIORITY),
        .large = piece->look & PIECE_LARGE
    };
}

/*
 * @routine C2:1F80 ActorShow
 * @routine C2:1FB5 ActorWriteSprites
 * WHAT IT DOES: Puts an actor's sprites among those of the coming frame, the last of its list first, raised by half its
 * height over the ground and one line more.
 */
void ActorShow(Actor *a)
{
    ShownAt at = ActorPlaceOnScreen(a);

    if (a->boss.pieces.count == 0)
        return;
    actor_look_seen = a->boss.look;
    at.y = (s16)(at.y - ((u16)whole(a->boss.altitude) >> 1) - 1);
    for (int i = a->boss.pieces.count - 1; i >= 0; i--)
        show_piece(&a->boss.pieces.piece[i], at, a->boss.flags & ACTOR_BEHIND);
}
