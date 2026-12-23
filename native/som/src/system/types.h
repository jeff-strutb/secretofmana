/* types.h: the plain types every file of the game uses. */
#ifndef SOM_TYPES_H
#define SOM_TYPES_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "system/kept.h"

typedef uint8_t u8;
typedef uint16_t u16;
typedef uint32_t u32;
typedef uint64_t u64;
typedef int8_t s8;
typedef int16_t s16;
typedef int32_t s32;
typedef int64_t s64;

/* Numbers as the game's data has them: low byte first, at any place. Every host is of that order. */
typedef u16 __attribute__((aligned(1), may_alias)) u16le;
typedef s16 __attribute__((aligned(1), may_alias)) s16le;
typedef u32 __attribute__((aligned(1), may_alias)) u32le;
typedef s32 __attribute__((aligned(1), may_alias)) s32le;
typedef struct { u8 byte[3]; } u24le;
static inline u32 u24_value(u24le n) { return n.byte[0] | (u32)n.byte[1] << 8 | (u32)n.byte[2] << 16; }

/* The two versions: JP is 1 for Seiken Densetsu 2, 0 for Secret of Mana. */
#ifndef JP
#define JP 0
#endif

#define COUNT(a) ((int)(sizeof(a) / sizeof((a)[0])))

#endif
