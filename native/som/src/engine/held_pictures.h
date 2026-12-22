/* held_pictures.h: what an object holds or is under when its pieces move by themselves: glides, chains, a spell's shots. */
#ifndef SOM_HELD_PICTURES_H
#define SOM_HELD_PICTURES_H

#include "engine/object_draw.h"
#include "system/state.h"

/* Who can have such pictures: the three heroes, and the three enemies of a map with fights. */
enum { EFFECT_ACTORS = HEROES + ENEMIES };

/* A held picture whose tiles are listed and whose pieces are still to be made (ObjectMakeHeldFrame). */
typedef struct HeldPicture {
    const u8 *places;                   /* two bytes a piece, down and across; for a chain first their number */
    int pieces;
    u8 turned;                          /* TURNED_ bits of the whole picture */
    bool full_dots;                     /* the places are in dots, not in halves of them */
    s8 shift_x, shift_y;
    u8 tile, look;                      /* of the first piece */
} HeldPicture;

/* One byte of a piece's place in the data, the piece's own turning in the top bit left out: turned round with the whole picture, where the
   near edge of a piece of 16 dots is what was the far one. All of it in a byte. */
static inline s8 held_place(u8 coded, bool full_dots, s8 shift, bool turned)
{
    int dots = (s8)(coded << 1);

    if (!full_dots)
        dots /= 2;
    dots += shift;
    return (s8)(turned ? -dots - 16 : dots);
}

/* A piece of the picture, by its two bytes in the data. */
static inline Piece held_piece(const HeldPicture *p, const u8 *place, u8 tile, u8 look)
{
    u8 own = (u8)((place[0] & 0x80) | (place[1] & 0x80) >> 1);

    return (Piece){
        held_place(place[1], p->full_dots, p->shift_x, p->turned & TURNED_ACROSS),
        held_place(place[0], p->full_dots, p->shift_y, p->turned & TURNED_DOWN),
        tile, (u8)(((own ^ p->turned) & (TURNED_ACROSS | TURNED_DOWN)) | look)
    };
}

/* On to the tile of the next piece: two further, and past every second row, which has the lower halves. */
static inline void held_next_tile(u8 *tile, u8 *look)
{
    *tile += 2;
    if (*tile & 0x10) {
        *tile += 0x10;
        if (*tile < 0x10)
            ++*look;
    }
}

void MagicShotPieces(Actor *a, const HeldPicture *p);       /* effect $E0: the pieces for the shots, in all ways they can fly */
void ObjectHeldChainStart(Actor *a, const HeldPicture *p);  /* landed_kind SPELL_CHAIN, a picture that moves: the first piece comes out */
void ObjectHeldStart(Actor *a);                             /* effect $C0, a picture that moves: plans the glide to the next step of its
                                                               script, or lets the chain or the double be drawn in */
void MagicLandedMove(Actor *a);                             /* one frame of the picture of a spell on its target */
void MagicTrailTilesEmpty(Actor *a);                        /* the first 16 tiles kept for a SPELL_TRAIL become empty (MagicTrailPrepare) */

/* ---- between the files of the drawing ---- */
enum { SHOT_PIECES = 32 };
typedef struct HeldPart { const Piece *pieces; int count; int x, y; } HeldPart;   /* count 0: nothing to draw */
HeldPart MagicShotSprites(const Actor *a, int shot);
HeldPart MagicGatherSpot(const Actor *a);                  /* the sparks before the caster */
void ObjectHeldDoubleTurned(const Piece *pieces, int count, Piece *doubled);   /* twice `count`: turned over both ways, then as they are */
void ObjectHeldGlideStep(Actor *a);
void ObjectHeldChainStep(Actor *a);
void MagicShotTurnPictures(const Actor *a);
extern Piece shot_pieces[EFFECT_ACTORS][SHOT_PIECES];       /* the pieces of a caster's shots, in all ways they can fly */

#endif
