/*
 * effects.h: the running of the spell effects that are drawn with sprites while the game stands still: spells $0C, $0D,
 * $10, $1F, $24, $25 and $28. There is one at a time. It has a part at each of up to three targets, and colours: its own
 * five in a palette of the sprites, the targets' palettes, and a grey or a colour blended into the picture.
 *
 * A kind of effect has a routine that opens it: it calls EffectPicturesOpen(), makes its parts and says how long it lasts.
 * EffectRun() does the rest.
 */
#ifndef SOM_SPRITE_EFFECTS_H
#define SOM_SPRITE_EFFECTS_H

#include "data/tables.h"
#include "menu/effect_two_pictures.h"
#include "sprite/effect_kinds.h"
#include "sprite/effect_sprites.h"
#include "system/flow.h"
#include "system/state.h"

/* ---- the balls with a tail that hunt their target: effect number 0 ---- */
enum { EFFECT_CHASER_PIECES = 10, EFFECT_CHASER_TRAIL = 120 };

typedef struct EffectChaserPiece {
    EffectSprite *sprite;
    u8 size;                    /* 0 to 2 */
    s8 trail_at;                /* which place of the trail it is at; below 0 it waits */
} EffectChaserPiece;

typedef struct EffectChaser {
    EffectChaserPiece pieces[EFFECT_CHASER_PIECES];     /* seven of the tail, then three of the head */
    EffectPlace trail[EFFECT_CHASER_TRAIL];             /* where it was last, a ring */
    EffectPlace target;
    s32 x, y;                   /* in 256ths of a dot */
    u8 heading;                 /* 256 to the full turn: 0 right, 64 down */
    u8 trail_last;              /* the place of the trail written last */
    u16 swing_distance;         /* what takes the target_distance's place while it only swings: see EffectChaserStep */
    s8 swing_left;              /* what is left of a swing, to either side */
    u8 pause_count;             /* counts six frames down; it stands still at 2 and at 0 */
    u16 target_distance;        /* how far off the target was along the heading when last looked at */
} EffectChaser;

/* ---- the lights that close in on a target: effect number 3, first showing ---- */
enum { EFFECT_LIGHTS = 5 };

typedef struct EffectLight {
    EffectSprite *sprite;
    s32 x, y;                   /* in 256ths of a dot */
    s32 speed_x, speed_y;       /* 256ths of a dot a step; in frame n of a flight, from 1 on, it goes n steps */
    s16 frame;                  /* of the flight; below 0 it waits */
} EffectLight;

typedef struct EffectGather {
    EffectLight lights[EFFECT_LIGHTS];
    EffectPlace target;
    u8 flights_left;            /* still to begin, by any of the five */
} EffectGather;

/* ---- the colours ---- */
typedef enum EffectOwnWay { OWN_STAY, OWN_NEXT_OF_FIVE, OWN_TURN, OWN_NEXT_OF_THREE } EffectOwnWay;
typedef enum EffectBlendWay {   /* the rise to half is in no effect's look */
    BLEND_STAY, BLEND_FLICKER, BLEND_RISE, BLEND_FALL, BLEND_RISE_HALF, BLEND_RISE_THEN_FALL, BLEND_RISE_BLUE_GREEN,
    BLEND_FULL_BLUE_GREEN
} EffectBlendWay;

typedef struct EffectPalette {
    u8 number;                  /* 0 to 7 the layers', 8 to 15 the sprites' */
    u16 now[16];
    u16 kept[16];               /* what the screen showed before the effect, copied from g's palettes */
} EffectPalette;

enum { EFFECT_PALETTES = 5 };   /* the effect's own and up to four of its targets' */

typedef struct EffectColours {
    const EffectLookRow *look;
    EffectPalette palettes[EFFECT_PALETTES];    /* the first is the effect's own, number 8 */
    u8 palette_count;
    u8 first;                   /* where in its own palette the five colours lie: it goes by who casts, as the tiles do */
    u8 sprite_palette;          /* which of the sprites' eight the effect's sprites use */
    u8 own_set;                 /* which of the three or five sets of colours is shown */
    u8 own_wait;                /* frames to the next step of its own colours */
    EffectBlendWay blend_way;
    u8 blend_wait;              /* frames to the next step of the blending */
    u8 strength;                /* of what is blended in now, 0 to 31 */
    u8 flicker_step;            /* 0 to 9 */
    u8 targets_wait;            /* frames until the targets' colours turn again; 0: they do not */
} EffectColours;

/* ---- a running effect ---- */
struct EffectPart {
    Actor *target;
    bool (*step)(EffectPart *part);     /* a frame of it; true while there is more to show. NULL: nothing is here */
    void (*end)(EffectPart *part);      /* gives its sprites back */
    union {                             /* what its kind keeps; all zero when the kind's opening is called */
        EffectChaser chaser;
        EffectStars stars;
        EffectTwoPictures two_pictures;
        EffectGather gather;
        EffectWheel wheel;
        EffectSpark spark;
        EffectGust gust;
    } own;
};

enum { EFFECT_PARTS = 3 };

struct Effect {
    EffectPart parts[EFFECT_PARTS];     /* one for each target; those behind the last target name the boy */
    u8 targets;                 /* 1 to 3 */
    u8 number;                  /* which of the seven effects, 0 to 6 */
    Actor *caster;
    s16 x, y;                   /* where it starts: 20 dots in front of the caster */
    u8 heading;                 /* the way the caster looks: 0 right, 64 down, 128 left, 192 up */
    int frames_most;            /* how many frames it may last; 0: until its parts are over */
    bool once_more;             /* it is to be shown a second time: set and cleared by the kind's opening, after
                                   EffectPicturesOpen(), which still needs to know which showing it is */
    EffectColours colours;
};

/*
 * Shows the whole effect of the spell `caster` casts (caster->spell, spell_targets), a frame a call; DONE at once for a
 * spell without one. While it is WAITING the rest of the game stands still, the frame counter too.
 */
Progress EffectRun(Actor *caster);

/* ---- for the kinds of effect ---- */

typedef enum EffectLook {       /* rows of data.effect_looks; the converter writes them in this order */
    LOOK_GATHER, LOOK_CHASER, LOOK_TWO_PICTURES, LOOK_STAR_PLAIN, LOOK_STAR_LIGHTS, LOOK_STAR_CASTER, LOOK_STAR_AGAIN,
    LOOK_WHEEL, LOOK_SPARK, LOOK_GUST, EFFECT_LOOKS
} EffectLook;

/* Frees all the effects' sprites, brings in the pictures (TILES_EFFECT) and the colours and plays the sound, all at once.
   Gives the palette of the effect's sprites, 0 to 7. How it blends is in `picture` (subtract, half, sum_layers), which a kind may
   change while it runs; the end of the effect puts the map's own setting back. */
int EffectPicturesOpen(EffectLook look, Effect *effect);

/* Where an actor is seen on the screen, 8 dots above its feet. */
EffectPlace EffectActorPlace(const Actor *actor);

/* A sound heard from a place across the screen, 0 to 255; sound 0 is none. */
void EffectSoundPlay(u8 sound, u8 across);

/* A random number below `limit`, 1 to 256. It draws until one is below; for 1 nothing is drawn. */
int EffectRandomBelow(int limit);

/* The openings that are not in effect_kinds.h or menu/effect_two_pictures.h. */
void EffectChaserOpen(Effect *effect);  /* number 0 */
void EffectGatherOpen(Effect *effect);  /* number 3: the lights, and the second time EffectStarOpen() */

#endif
