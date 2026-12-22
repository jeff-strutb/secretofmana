/*
 * effect_kinds.h: the kinds of spell effect made of sprites that fly about a target: the stars, the wheel, the spark
 * and the gust. Each has what it keeps for one target, a routine that starts the effect at all its targets, one that
 * moves one target's part on by a frame (true while there is more to show) and one that ends the part.
 */
#ifndef SOM_SPRITE_EFFECT_KINDS_H
#define SOM_SPRITE_EFFECT_KINDS_H

#include "data/tables.h"
#include "sprite/effect_sprites.h"
#include "system/types.h"

typedef struct Effect Effect;           /* a running effect and its part at one target: sprite/effects.h */
typedef struct EffectPart EffectPart;

typedef struct EffectPlace { s16 x, y; } EffectPlace;   /* on the screen, in dots */

/* ---- the stars that flash up round a target: effects number 1 and 5, and the second showing of number 3 ---- */
enum { EFFECT_STAR_PIECES = 10 };

typedef struct EffectStar {
    EffectSprite *sprites[EFFECT_STAR_PIECES];
    s16 x, y;
    s8 frame;                   /* 0 to 9 shown; below 0 it waits, 10 and more it wants a new place */
} EffectStar;

typedef struct EffectStars {
    EffectStar stars[2];
    EffectPlace target;
    bool second;                /* which of the two was moved last; they take turns */
    u8 flashes_left;            /* 0: over */
} EffectStars;

/* ---- the pairs of bubbles that go round the first target: effect number 4 ---- */
enum { EFFECT_WHEEL_PAIRS = 8, EFFECT_FIGURE_SPRITES = 4 };

typedef struct EffectFigure {
    EffectSprite *sprites[EFFECT_FIGURE_SPRITES];
    s16 x, y;
} EffectFigure;

typedef struct EffectWheelPair {
    EffectFigure figures[2];    /* at opposite points of the circle */
    u8 wait;                    /* frames to the next picture; 0: not set yet */
    u8 picture;
} EffectWheelPair;

typedef struct EffectWheel {
    EffectWheelPair pairs[EFFECT_WHEEL_PAIRS];
    EffectPlace target;
    u8 angle;                   /* where the next pair is set, 256 to the turn */
    s8 angle_step;              /* below 0 when it turns back */
    u8 pair_wait;               /* frames to the next pair */
    u8 pair_next;
    u8 rounds;                  /* rounds of eight pairs it has gone this way */
} EffectWheel;

/* ---- the spark that runs in right angles to its target: effect number 6 ---- */
enum { EFFECT_TRAIL_PIECES = 20 };

typedef struct EffectTrailPiece {
    EffectSprite *sprite;
    s16 x, y;
    const PieceShape *shape;    /* its next picture */
    u8 wait;                    /* frames until then; 0: it stays as it is */
    u8 pictures_left;
} EffectTrailPiece;

typedef enum SparkWay { SPARK_RIGHT, SPARK_DOWN, SPARK_LEFT, SPARK_UP } SparkWay;
typedef enum SparkState { SPARK_RUNS, SPARK_FLASHES, SPARK_FLASHES_BACK, SPARK_ENDS, SPARK_OVER } SparkState;

typedef struct EffectSpark {
    EffectTrailPiece trail[EFFECT_TRAIL_PIECES];        /* used in turn */
    EffectPlace target;
    s16 x, y;
    s16 speed_x, speed_y;       /* dots a step */
    SparkWay way;
    SparkState state;
    u8 steps_left;              /* until the next turn */
    u8 piece_last;              /* the piece laid last */
    u8 wait;                    /* frames until the next step */
} EffectSpark;

/* ---- the pieces that fly past the target from the right: shown in place of effect number 2, one time in 64 ---- */
enum { EFFECT_GUST_PIECES = 20 };

typedef struct EffectGustPiece {
    EffectSprite *sprite;
    s32 x;                      /* in 256ths of a dot */
    s16 y;
    s16 speed_x;                /* 256ths of a dot a frame */
    bool under_way;
    u8 picture;                 /* 0 to 3 */
    u8 picture_wait;            /* frames until the next picture */
} EffectGustPiece;

typedef struct EffectGust {
    EffectGustPiece pieces[EFFECT_GUST_PIECES];         /* used in turn */
    EffectPlace target;
    u8 piece_last;              /* the piece sent last */
    u8 pieces_left;             /* still to be sent */
    u8 wait;                    /* frames until the next is sent; 0: none is left */
} EffectGust;

/* Starts an effect: loads its pictures and sets a part, with the routines that move and end it, at every target. */
void EffectStarOpen(Effect *effect);
void EffectWheelOpen(Effect *effect);   /* at the first target alone; lasts 235 frames */
void EffectKind6Open(Effect *effect);   /* the spark */
void EffectGustOpen(Effect *effect);

#endif
