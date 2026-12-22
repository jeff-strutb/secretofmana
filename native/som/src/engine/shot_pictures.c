/* shot_pictures.c: which pieces a shot of a spell shows, those turned over for the eight ways it can fly, the sparks while power gathers,
   and the movement of a spell that has landed. */
#include "engine/held_pictures.h"

#include "engine/objects.h"

enum { SHOT_PIECES_EACH = 3, FIRST_SPARK_PIECE = 9 };

/* What the sparks of each caster look like: the tenth piece of the picture, before one that is turned over takes its place. */
static KEEP Piece spark_piece[EFFECT_ACTORS];

/* Moves one shot's spark to where it belongs. False: it has none, as it waits, is of another kind or is fast already. */
static bool place_spark(const Shot *shot, int number, Piece *spark)
{
    enum { FAST = 0x50 };
    static const struct { s8 x, y; } beside[SPELL_SHOTS] = { { 0, -8 }, { 8, 5 }, { -8, 8 } };

    if (shot->wait != 0 || shot->kind != SPELL_SPARKING || shot->speed >= FAST)
        return false;
    spark->x = (s8)(spark->x + beside[number].x);
    spark->y = (s8)(spark->y + beside[number].y);
    return true;
}

/*
 * @routine C1:9017 MagicGatherSpot
 * @routine C1:90B7 MagicGatherSpark
 * WHAT IT DOES: Sets out the sparks before the caster, 24 dots from him the way he faces: one for each shot that has started slowly.
 */
HeldPart MagicGatherSpot(const Actor *a)
{
    enum { REACH = 24 };
    static KEEP Piece sparks[SPELL_SHOTS];
    HeldPart part = { sparks, 0, a->screen_x, a->screen_y - a->height - a->lift };

    if ((a->shots[0].kind | a->shots[1].kind | a->shots[2].kind) != SPELL_SPARKING)
        return part;

    if (a->facing == FACING_UP)
        part.y -= REACH;
    else if (a->facing & FACES_LEFT)
        part.x -= REACH;
    else if (a->facing == FACING_DOWN)
        part.y += REACH;
    else
        part.x += REACH;

    for (int i = 0; i < SPELL_SHOTS; i++) {
        sparks[part.count] = spark_piece[actor_number(a)];
        if (place_spark(&a->shots[i], i, &sparks[part.count]))
            part.count++;
    }
    return part;
}

/*
 * @routine C1:918A MagicShotHeading
 * WHAT IT DOES: Picks the three pieces that show a shot flying in a direction, rounded to one of eight ways.
 */
static const Piece *MagicShotHeading(u8 heading, const Piece *pieces)
{
    static const u8 first[8] = { 6, 18, 9, 21, 15, 12, 0, 3 };

    return &pieces[first[(u8)(heading + 0x10) >> 5]];
}

/*
 * @routine C1:9106 MagicShotSprites
 * WHAT IT DOES: Finds the pieces that show one shot of a spell, and the point they are drawn from.
 */
HeldPart MagicShotSprites(const Actor *a, int number)
{
    const Shot *shot = &a->shots[number];
    const Piece *pieces = shot_pieces[actor_number(a)];
    ScreenSpot at = spot_beside(a, shot->x, shot->y);

    switch (shot->kind) {
    case SPELL_WHOLE:
        if (shot->wait == 0)
            return (HeldPart){ pieces, a->held_pieces, at.x, at.y };
        break;
    case SPELL_TURNED:
    case SPELL_SPARKING:
        if (shot->wait == 0)
            return (HeldPart){ MagicShotHeading(shot->heading, pieces), SHOT_PIECES_EACH, at.x, at.y };
        break;
    case SPELL_TRAIL:
        return (HeldPart){ &pieces[a->trail.part[number].first], a->trail.part[number].count, at.x, at.y };
    }
    return (HeldPart){ pieces, 0, at.x, at.y };
}

/*
 * @routine C1:91E1 MagicLandedMove
 * WHAT IT DOES: One frame of the picture of a spell that has landed: its place moves, and its pieces go on in their own way.
 */
void MagicLandedMove(Actor *a)
{
    bool moves = true;

    if (a->free_pause != 0) {
        a->free_pause_left--;
        moves = (a->free_pause_left & 0x80) != 0;
        if (moves)
            a->free_pause_left = a->free_pause;
    }
    if (moves) {
        a->free_x += a->free_speed_x;
        a->free_y += a->free_speed_y;
    }

    if (a->held_motion == HELD_GLIDES)
        ObjectHeldGlideStep(a);
    else if (a->held_motion == HELD_IN_CHAIN && a->landed_kind == SPELL_CHAIN)
        ObjectHeldChainStep(a);
    else if (a->held_motion == HELD_IN_CHAIN)
        a->chain_shown++;               /* its next picture comes before more pieces are shown than there are */
}

/* A piece turned over in one or both ways, at the middle of the picture. */
static Piece turned_piece(Piece p, u8 ways)
{
    if (ways & TURNED_ACROSS)
        p.x = (s8)(-p.x - 16);
    if (ways & TURNED_DOWN)
        p.y = (s8)(-p.y - 16);
    p.look ^= ways;
    return p;
}

/*
 * @routine C1:924C MagicShotTurnPictures
 * WHAT IT DOES: Makes the pictures of a shot for all eight ways it can fly from the three that are drawn: straight up, at a slant, level.
 * HOW: Each has three pieces. Behind them come straight ones upside down, the slanted turned left to right, the level turned left to right,
 * the slanted upside down, and the slanted turned both ways.
 */
void MagicShotTurnPictures(const Actor *a)
{
    enum { STRAIGHT = 0, SLANTED = 3, LEVEL = 6 };
    static const struct { u8 from, ways; } turned[5] = {
        { STRAIGHT, TURNED_DOWN }, { SLANTED, TURNED_ACROSS }, { LEVEL, TURNED_ACROSS }, { SLANTED, TURNED_DOWN },
        { SLANTED, TURNED_ACROSS | TURNED_DOWN }
    };
    Piece *pieces = shot_pieces[actor_number(a)];

    spark_piece[actor_number(a)] = pieces[FIRST_SPARK_PIECE];
    for (int i = 0; i < 5; i++)
        for (int n = 0; n < SHOT_PIECES_EACH; n++)
            pieces[9 + i * SHOT_PIECES_EACH + n] = turned_piece(pieces[turned[i].from + n], turned[i].ways);
}
