/* held_chain.c: pictures of spells made of a chain of pieces, which come out one a frame and are drawn in again. */
#include "engine/held_pictures.h"

enum { CHAIN_PIECES = 63, TILES_IN_TURN = 10 };

/* All pieces of a chain, in the order in which they come out. Ten of them at most are shown at a time. */
static KEEP Piece waiting[EFFECT_ACTORS][CHAIN_PIECES];

/* A place on the other side of what holds the picture, 112 dots away at most. */
static s8 turn_place(s8 at)
{
    enum { FARTHEST = 0x70 };

    return (s8)(-(at > FARTHEST ? FARTHEST : at) - 16);
}

/*
 * @routine C2:AB54 ObjectHeldDoubleTurned
 * @routine C2:ABA9 ObjectHeldCopyPieces
 * WHAT IT DOES: Makes a list of pieces twice, first turned over both ways, then as they are.
 */
void ObjectHeldDoubleTurned(const Piece *pieces, int count, Piece *doubled)
{
    for (int i = 0; i < count; i++) {
        doubled[count + i] = pieces[i];
        doubled[i] = (Piece){
            turn_place(pieces[i].x), turn_place(pieces[i].y), pieces[i].tile, pieces[i].look ^ (TURNED_ACROSS | TURNED_DOWN)
        };
    }
}

/*
 * @routine C2:ABCA ObjectHeldChainStart
 * WHAT IT DOES: Reads the places of a whole chain of pieces and shows the first.
 * HOW: Ten tiles follow each other, and the eleventh piece has the first one again.
 */
void ObjectHeldChainStart(Actor *a, const HeldPicture *p)
{
    enum { COUNT_BITS = 0x3F };
    Piece *pieces = waiting[actor_number(a)];
    int count = p->places[0] & COUNT_BITS;
    u8 tile = p->tile, look = p->look;

    for (int i = 0; i < count; i++) {
        if (i % TILES_IN_TURN == 0) {
            tile = p->tile;
            look = p->look;
        }
        pieces[i] = held_piece(p, &p->places[1 + 2 * i], tile, look);
        held_next_tile(&tile, &look);
    }

    a->strike_box.w = 0;
    a->strike_box.h = 0;
    a->chain_left = (u8)count;
    a->chain_next = 0;
    a->chain_shown = 0;
    a->chain_place = 0;
    a->held_motion = HELD_IN_CHAIN;
    ObjectHeldChainStep(a);
}

/*
 * @routine C2:ACAC ObjectHeldChainStep
 * @routine C2:ACA8 ObjectHeldChainStepFar
 * WHAT IT DOES: Lets one more piece of the chain come out, or draws it in by one.
 * HOW: While pieces are to come, the next one replaces the oldest of those shown. After that one is shown less each frame, the last ones
 * that came out. At none the picture is over.
 */
void ObjectHeldChainStep(Actor *a)
{
    const Piece *pieces = waiting[actor_number(a)];

    if (a->chain_left != 0) {
        a->held_list_made[a->chain_place] = pieces[a->chain_next];
        a->chain_next++;
        a->chain_left--;
        a->chain_place = (a->chain_place + 1) % HELD_PIECES;
        if (a->chain_shown < HELD_PIECES)
            a->chain_shown++;
        return;
    }
    a->chain_shown--;
    if (a->chain_shown == 0) {
        a->held_motion = HELD_STILL;
        a->held_pieces = 0;
        return;
    }
    for (int i = 0; i < a->chain_shown; i++)
        a->held_list_made[i] = pieces[a->chain_next - a->chain_shown + i];
}
