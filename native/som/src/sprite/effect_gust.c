/* Spell effects: the pieces that fly past the target from the right, an effect without a number: it is shown in place of
 * effect number 2, one time in 64. */
#include "sprite/effect_kinds.h"
#include "sprite/effects.h"

#include "data/data.h"
#include "video/view.h"

enum { DOT = 256 };

static KEEP u16 last_distance;  /* how many dots further off the next target's last piece starts */

/*
 * @routine D3:FE71 EffectGustMove
 * WHAT IT DOES: Moves and draws all pieces that are under way, and says whether any is.
 * HOW: A piece shows its four pictures in turn, four frames each. One that is more than 8 dots past the left edge is taken
 * out; its sprite stays where it was drawn last.
 */
static bool move_pieces(EffectGust *gust)
{
    enum { PICTURES = 4, PICTURE_FRAMES = 4, EDGE = -8 };
    bool any = false;

    for (int i = 0; i < EFFECT_GUST_PIECES; i++) {
        EffectGustPiece *piece = &gust->pieces[i];

        if (!piece->under_way) {
            continue;
        }
        if (--piece->picture_wait == 0) {
            piece->picture = (u8)((piece->picture + 1) % PICTURES);
            piece->picture_wait = PICTURE_FRAMES;
        }
        piece->x += piece->speed_x;
        if (piece->x < (EDGE - view.x) * DOT) {
            piece->under_way = false;
        } else {
            any = true;
            EffectSpritePieceDraw(piece->sprite, data.gust_shapes[piece->picture], piece->x >> 8, piece->y);
        }
    }
    return any;
}

/*
 * @routine D3:FEFB EffectGustSend
 * WHAT IT DOES: Sends the next piece out from the right edge of the screen.
 * HOW: The pieces are used in turn; if the next is still under way nothing is sent. It starts 16 dots off the screen, up to
 * 32 dots above or below the target, 1 to 2 dots a frame to the left. The next follows in 4 to 35 frames. The last of the 20
 * starts further off by a distance that is 16 times as long for each target that comes to its last piece, and flies at 2
 * dots a frame.
 */
static void send_piece(EffectGust *gust)
{
    enum { START = 0x110, SPREAD = 64, LONGEST_WAIT = 32, SHORTEST_WAIT = 4, FASTEST = -2 * DOT };
    EffectGustPiece *piece;
    int start = START + view.x;

    gust->piece_last = (u8)((gust->piece_last + 1) % EFFECT_GUST_PIECES);
    piece = &gust->pieces[gust->piece_last];
    if (piece->under_way) {
        return;
    }
    piece->under_way = true;
    piece->picture = 0;
    piece->picture_wait = 1;
    piece->speed_x = (s16)(FASTEST + EffectRandomBelow(256));
    piece->y = (s16)(gust->target.y + EffectRandomBelow(SPREAD) - SPREAD / 2);
    gust->wait = (u8)(EffectRandomBelow(LONGEST_WAIT) + SHORTEST_WAIT);
    gust->pieces_left--;
    if (gust->pieces_left == 0) {
        gust->wait = 0;
        start += last_distance;
        last_distance = (u16)(last_distance << 4);
        piece->speed_x = FASTEST;
    }
    piece->x = start * DOT + (piece->x & 0xFF);         /* the fraction stays */
}

/*
 * @routine D3:FFBD EffectGustStep
 * @routine D3:FFB9 EffectGustStepFar
 * WHAT IT DOES: One frame of the pieces that fly past a target.
 * HOW: When the wait has run out the next one is sent; if it cannot be, the one behind it is tried in the next frame. Then
 * all are moved. It is over when none is left to send and none is under way.
 */
static bool gust_step(EffectPart *part)
{
    EffectGust *gust = &part->own.gust;
    bool any;

    if (gust->wait != 0 && --gust->wait == 0) {
        gust->wait = 1;
        send_piece(gust);
    }
    any = move_pieces(gust);
    return any || gust->pieces_left != 0;
}

/*
 * @routine D3:FE3D EffectGustClose
 * @routine D3:FE39 EffectGustCloseFar
 * WHAT IT DOES: Gives back the 20 sprites of the pieces at one target.
 */
static void gust_end(EffectPart *part)
{
    for (int i = 0; i < EFFECT_GUST_PIECES; i++) {
        EffectSpriteFree(part->own.gust.pieces[i].sprite);
    }
}

/*
 * @routine D3:FDBD EffectGustMake
 * WHAT IT DOES: Makes the pieces that fly past one target, each with a sprite in the colours of the effect's pictures. None
 * is under way; the first is due at once.
 */
static void make_gust(EffectGust *gust, const Actor *target, int palette)
{
    gust->target = EffectActorPlace(target);
    for (int i = 0; i < EFFECT_GUST_PIECES; i++) {
        EffectSpritesTake(&gust->pieces[i].sprite, 1, palette);
    }
    gust->wait = 1;
    gust->pieces_left = EFFECT_GUST_PIECES;
}

/*
 * @routine D3:FD43 EffectGustOpen
 * @routine D3:FD3F EffectGustOpenFar
 * WHAT IT DOES: Starts the effect: loads its pictures and makes the pieces for every target.
 */
void EffectGustOpen(Effect *effect)
{
    int palette;

    last_distance = 1;
    palette = EffectPicturesOpen(LOOK_GUST, effect);
    effect->frames_most = 0;
    for (int i = 0; i < effect->targets; i++) {
        EffectPart *part = &effect->parts[i];

        make_gust(&part->own.gust, part->target, palette);
        part->step = gust_step;
        part->end = gust_end;
    }
}
