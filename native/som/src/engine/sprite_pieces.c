/* sprite_pieces.c: an object's pieces, and its shadow, into the sprites. */
#include "engine/held_pictures.h"
#include "engine/object_draw.h"

#include "engine/objects.h"
#include "plus/feedback.h"

enum { PICTURE_WIDTH = 0x100, PICTURE_HEIGHT = 0xE0 };

/*
 * @routine C0:E640 SpritePutPieces
 * @routine C0:E324 SpritePutPiecesFar
 * WHAT IT DOES: Puts pieces of a picture into the sprites, those that can be seen, until all sprites are in use.
 * HOW: The line of a piece that lies only too far to the side is written all the same, though the sprite is not used up. In a map's frame
 * that sprite is hidden at the end.
 */
void SpritePutPieces(const Piece *pieces, int count, int x, int y)
{
    for (int i = 0; i < count && g.sprite_next < SPRITES; i++) {
        Sprite *s = &g.sprites[g.sprite_next];
        s16 across = (s16)(x + pieces[i].x);
        s16 down = (s16)(y + pieces[i].y);

        if (down < -16 - view.y || down >= PICTURE_HEIGHT + view.y)
            continue;
        s->y = down;
        if (across < -16 - view.x || across >= PICTURE_WIDTH + view.x)
            continue;
        s->x = across;
        s->look = piece_look(pieces[i]);
        s->large = false;
        s->from = SPRITE_COMMON;
        g.sprite_next++;
    }
}

/*
 * @routine C0:E5CE SpritePutObjectBody
 * WHAT IT DOES: Puts the body of an object into the sprites. One that flickers is left out in every other frame.
 */
void SpritePutObjectBody(Actor *a)
{
    if ((a->look_flags & OBJECT_BODY_FLICKERS) && (g.frame_counter & 1))
        return;
    SpritePutPiecesAtObject(a, a->body_list_made, a->body_pieces);
}

/*
 * @routine C0:E8C6 SpritePutBodyUnlessDone
 * WHAT IT DOES: Goes on to the body of an object, but not for one that the actors' own code draws.
 */
void SpritePutBodyUnlessDone(Actor *a)
{
    if (g.boss_in_play && !actor_is_hero(a))
        return;
    SpritePutObjectBody(a);
}

/*
 * @routine C0:E5F5 SpritePutPiecesAtObject
 * WHAT IT DOES: Puts pieces into the sprites at the place where an object stands, less its height over the ground.
 */
void SpritePutPiecesAtObject(Actor *a, const Piece *pieces, int count)
{
    SpritePutPieces(pieces, count, a->screen_x, a->screen_y - a->height - a->lift);
}

/* The line of a picture so many dots over an object. By a slip of the original it is a dot too high, but not for an enemy whose lift is below
   0 and does not take it under the ground. */
static int line_over(const Actor *a, int dots)
{
    bool slip = (u16)(a->height + dots) + (u16)a->lift <= 0xFFFF;

    return a->screen_y - (a->height + dots + a->lift) - slip;
}

/* A chain of pieces stands 96 dots over the one it is on. */
static void put_chain(Actor *a)
{
    enum { OVER = 0x60 };

    SpritePutPieces(a->held_list_made, a->chain_shown, a->screen_x, line_over(a, OVER));
}

/* The last five of the pieces shown, and the same turned over both ways. */
static void put_with_double(Actor *a)
{
    enum { MOST = 5, AT_CASTER = 0x30 };
    Piece doubled[2 * MOST];
    int count = a->chain_shown;
    const Piece *first = a->held_list_made;
    const Actor *at = a;
    int over = 0;

    if (count > MOST) {
        first += count - MOST;
        count = MOST;
    }
    if ((a->flags & AT_CASTER) == AT_CASTER) {
        at = a->spell_caster;
        over = 1;
    }
    ObjectHeldDoubleTurned(first, count, doubled);
    SpritePutPieces(doubled, 2 * count, at->screen_x, line_over(at, over));
}

/*
 * @routine C0:E6CF SpritePutHeldFlipped
 * WHAT IT DOES: Puts the picture of a spell that comes out piece by piece into the sprites, then the body.
 * HOW: By a slip of the original it stands a dot higher than other pictures, and two at the caster.
 */
void SpritePutHeldFlipped(Actor *a)
{
    if (a->landed_kind == SPELL_CHAIN)
        put_chain(a);
    else
        put_with_double(a);
    SpritePutBodyUnlessDone(a);
}

/*
 * @routine C0:E88A SpritePutHeldParts
 * WHAT IT DOES: Puts the three shots of a spell and the sparks before its caster into the sprites, then his body.
 */
void SpritePutHeldParts(Actor *a)
{
    for (int i = 0; i < SPELL_SHOTS; i++) {
        HeldPart shot = MagicShotSprites(a, i);
        SpritePutPieces(shot.pieces, shot.count, shot.x, shot.y);
    }
    HeldPart sparks = MagicGatherSpot(a);
    SpritePutPieces(sparks.pieces, sparks.count, sparks.x, sparks.y);
    SpritePutBodyUnlessDone(a);
}

/* Whether a sprite at this place is in the picture, which reaches `beyond` past the original's; `before` is how far it may lie before the
   edge. One that lies further before it is moved round the map. */
static bool can_be_seen(int *at, int before, int size, int beyond, int map_size)
{
    if (*at >= -before - beyond)
        return *at < size + beyond;
    *at += map_size;
    return *at >= 0 && *at < size + beyond;
}

/*
 * @routine C0:E807 SpritePutOneAtObject
 * WHAT IT DOES: Puts one sprite into the picture at an object's place on the ground.
 * HOW: A place left of or above the screen is tried again on the other side of a map that joins up with itself.
 */
static void SpritePutOneAtObject(const Actor *a, u16 look, int x)
{
    int down = a->screen_y - 8;
    int across = a->screen_x + x;

    if (!can_be_seen(&down, 16, PICTURE_HEIGHT, view.y, g.map_wrap_height)
        || !can_be_seen(&across, 32, PICTURE_WIDTH, view.x, g.map_wrap_width))
        return;
    if (g.sprite_next >= SPRITES)
        return;
    g.sprites[g.sprite_next++] = (Sprite){ .x = (s16)across, .y = (s16)down, .look = look };
}

/* Whether the running event leaves this shadow out: event flag 1 has a bit for the led hero's alone and one for those of all heroes. */
static bool event_hides_shadow(const Actor *a)
{
    if (g.event_flags[1] & 4)
        return a == g.led_hero;
    return (g.event_flags[1] & 2) && actor_is_hero(a);
}

/*
 * @routine C0:E760 SpritePutShadow
 * WHAT IT DOES: Puts the shadow of an object into the sprites.
 * HOW: Four sizes: one sprite, two halves (two widths), or a middle of two and two ends.
 */
void SpritePutShadow(const Actor *a)
{
    enum { OTHER_HALF = TURNED_ACROSS << 8, PALETTES_SWAPPED = 0x0800 };

    if (a->hidden != 0 || event_hides_shadow(a) || (a->look_flags & OBJECT_HIDDEN) || !a->has_shadow || plus_no_shadow(a))
        return;

    u16 look = (u16)(((a->priority != 0 ? a->priority << 4 : a->body_tile >> 8) & 0x30) << 8);
    if (g.object_palettes_swapped)
        look |= PALETTES_SWAPPED;

    switch (a->shadow_size & 3) {
    case 0:
        SpritePutOneAtObject(a, look | 0x0200, -8);
        break;
    case 1:
        SpritePutOneAtObject(a, look | 0x0202, -16);
        SpritePutOneAtObject(a, look | OTHER_HALF | 0x0202, 0);
        break;
    case 2:
        SpritePutOneAtObject(a, look | 0x0204, -16);
        SpritePutOneAtObject(a, look | OTHER_HALF | 0x0204, 0);
        break;
    case 3:
        SpritePutOneAtObject(a, look | 0x0206, -24);
        SpritePutOneAtObject(a, look | 0x0208, -8);
        SpritePutOneAtObject(a, look | OTHER_HALF | 0x0206, 8);
        break;
    }
}
