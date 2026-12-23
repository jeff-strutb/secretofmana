/* object_shot_pictures.c: the pictures of the three shots a spell sends out, made from one held picture. */
#include "engine/held_pictures.h"

enum { RING = 16 };                     /* a trail's pictures begin at these places in turn */

KEEP Piece shot_pieces[EFFECT_ACTORS][SHOT_PIECES];

/* The tiles of a trail's three pictures, four for each of their pieces. */
static KEEP TileRef kept_tiles[EFFECT_ACTORS][SHOT_PIECES * 4];
KEPT_LINK(kept_tiles);

void MagicTrailTilesEmpty(Actor *a)
{
    for (int i = 0; i < RING; i++)
        kept_tiles[actor_number(a)][i] = NULL;
}

/* The tiles of one of the two older pictures go behind those that are to be sent already. */
static int add_kept_tiles(Actor *a, int part, int to)
{
    const TileRef *kept = &kept_tiles[actor_number(a)][a->trail.part[part].first * 4];

    for (int i = 0; i < a->trail.part[part].count * 4; i++)
        a->held_tiles[to++] = kept[i];
    return to;
}

/* The pieces of an older picture get the tiles that follow the one given. */
static int number_tiles(const Actor *a, int part, int tile)
{
    Piece *pieces = &shot_pieces[actor_number(a)][a->trail.part[part].first];

    for (int i = 0; i < a->trail.part[part].count; i++) {
        tile += 2;
        if (tile & 0x10)
            tile += 0x10;
        pieces[i].tile = (u8)tile;
        pieces[i].look = (u8)((pieces[i].look & 0xFE) | tile >> 8);
    }
    return tile;
}

/*
 * The pictures of a trail are made one at a time, in turn. The tiles of the new one are kept, those of the other two are put behind it so
 * that all are sent, and the pieces of these are numbered anew. No spell of either version flies like this; the pictures of one that
 * does must not have more than ten pieces together, as no more are sent.
 */
static void join_trail(Actor *a)
{
    Trail *trail = &a->trail;
    int number = actor_number(a);

    trail->part[0].count = a->held_pieces;
    for (int i = 0; i < a->held_pieces * 4; i++)
        kept_tiles[number][trail->part[0].first * 4 + i] = a->held_tiles[i];
    int tiles = add_kept_tiles(a, 1, a->held_pieces * 4);
    add_kept_tiles(a, 2, tiles);

    const Piece *last = &shot_pieces[number][trail->part[0].first + trail->part[0].count - 1];
    int tile = number_tiles(a, 1, piece_look(*last) & 0x1FF);
    number_tiles(a, 2, tile);
    a->held_pieces = trail->part[0].count + trail->part[1].count + trail->part[2].count;
}

/*
 * @routine C0:F9F1 MagicShotPieces
 * WHAT IT DOES: Makes the pieces of a held picture for a spell's shots, and puts the three pictures of a trail together.
 * HOW: The first shot's kind counts. When it has arrived, which is kind 0, the pieces for other ways to fly are made too, though the shots
 * that still fly may show the whole picture; its tenth piece is lost then, as in the original.
 */
void MagicShotPieces(Actor *a, const HeldPicture *p)
{
    u8 kind = a->shots[0].kind;
    Piece *pieces = &shot_pieces[actor_number(a)][kind == SPELL_TRAIL ? a->trail.part[0].first : 0];
    u8 tile = p->tile, look = p->look;

    for (int i = 0; i < p->pieces; i++) {
        pieces[i] = held_piece(p, &p->places[2 * i], tile, look);
        held_next_tile(&tile, &look);
    }
    if (kind == SPELL_TRAIL)
        join_trail(a);
    else if (kind < SPELL_TRAIL && kind != SPELL_WHOLE)
        MagicShotTurnPictures(a);
}
