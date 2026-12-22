/*
 * actor_math.h: angles, directions, ways and random numbers of the big enemies.
 *
 * The reference's multiply.c and divide.c have no functions here. What stands for each call:
 *
 *   ActorMultiplyBytes, ActorMultiplyWords     (u32)a * b, both unsigned. The original's product of two words comes out
 *                                              0x1000000 short when a carry gets lost; that takes two very large numbers
 *   ActorMultiplySignedWords                   (s32)a * b, both s16
 *   ActorMultiplySignedLongs                   fixed_times(a, b), of which callers use the middle 32 of 64 bits
 *   ActorMultiplyLongs                         (uint64_t)a * b
 *   ActorDivideWords, ActorDivideLongs         a / b and a % b, both unsigned
 *   ActorDivideSignedWords, ...SignedLongs     a / b and a % b of signed numbers: C's rounding towards 0, and the rest with
 *                                              the sign of a, are the original's
 *   ActorSquareRoot                            static in aim_vector.c
 *
 * ActorDivideWords goes wrong for a divisor of 0x8000 or more; a caller who can have one says so.
 * These divisions are by program, not by the console's divider: a division by 0 does nothing, so quotient and rest are
 * those of the calculation before. Where a divisor can be 0 the caller says what that was, by reading.
 */
#ifndef SOM_ACTOR_MATH_H
#define SOM_ACTOR_MATH_H

#include "system/types.h"

/* The product of two 16.16 numbers, rounded down. */
static inline s32 fixed_times(s32 a, s32 b) { return (s32)(((int64_t)a * b) >> 16); }

/* ---- sine.c ---- */
/* The angle has 1024 steps a turn and any number of turns; the result is 256 for one. */
int ActorSine(int angle);
int ActorCosine(int angle);

/* ---- direction.c ---- */
/* The direction from one place to another. 0 is to the right, then on by way of down, left and up. */
int ActorDirectionOf4(int from_x, int from_y, int to_x, int to_y);
int ActorDirectionOf8(int from_x, int from_y, int to_x, int to_y);
int ActorDirectionOf256(int from_x, int from_y, int to_x, int to_y);    /* fine near the four ways, coarse between */

/* ---- aim_vector.c ---- */
/* The way from one place to another: its length in dots, and one dot along it in 16.16. For two equal places the length is
   0 and the step one dot down. */
typedef struct AimVector {
    int length;
    s32 step_x, step_y;
} AimVector;
AimVector ActorAimVector(int from_x, int from_y, int to_x, int to_y);

/* ---- actor_random.c ---- */
/* 0 to `highest`; 0 stands for 255. Each call draws one byte. The game draws one more in each frame (video, in the place
   of ActorBlankTransfers), so the numbers go on with the time. */
int ActorRandom(int highest);
void ActorRandomStart(u8 seed);

#endif
