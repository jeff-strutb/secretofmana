/* flight_parts.h: what the files of the flight share among themselves: its state, and the steps of a pass. */
#ifndef SOM_FLIGHT_PARTS_H
#define SOM_FLIGHT_PARTS_H

#include "engine/flight.h"
#include "input/controls.h"
#include "plus/plus.h"
#include "video/video.h"

typedef enum FlightTurn { TURN_NONE, TURN_LEFT, TURN_RIGHT } FlightTurn;
typedef enum FlightClimb { CLIMB_NONE, CLIMB_RISES, CLIMB_SINKS } FlightClimb;
/* The shadow's window: a new shape for the next picture, then shown for that one alone, so that it flickers. */
typedef enum FlightShadow { SHADOW_NONE, SHADOW_READY, SHADOW_SHOWN } FlightShadow;

/* The creature's parts, as its places, goals and swings are numbered. */
typedef enum CreaturePart { PART_FIRST, PART_SECOND, PART_THIRD, PART_FOURTH, PART_FIFTH, PART_LAST, CREATURE_PARTS } CreaturePart;
/* Which way it is seen, as the tables of its parts' pictures have it. */
typedef enum FlightView { VIEW_AHEAD, VIEW_TURNS_LEFT, VIEW_TURNS_RIGHT, VIEW_FROM_FRONT } FlightView;

enum { FLIGHT_STANDS = 0xFF };          /* as `slowness` */
enum { FLIGHT_START_HEIGHT = 0x44 };

/* The flight's state. FlightClear puts it at its start, all zero but for the slowness; what outlasts a flight is in g. */
typedef struct FlightState {
    /* moving */
    u8 slowness;                /* divides the speed: the larger, the slower */
    bool from_front;            /* it goes backwards, and the creature is seen from the front */
    u8 rest_x, rest_y;          /* what the division of the speed left over */
    u16 tile_x, tile_y;         /* the place in the world at the last step, in whole tiles of 8 dots */

    /* A turn and a climb run out after the button is let go: `count` rises by one a frame, and each time it reaches the bit
       `wait` the turn or the climb goes on by a step and `wait` moves up, until it falls out at 0. */
    FlightTurn turn;            /* the turn in this frame */
    FlightTurn turn_way;        /* the last one asked for */
    u8 turn_count, turn_wait;   /* wait: 1 to 16 */
    FlightClimb climb_way;
    u8 climb_count, climb_wait; /* wait: 1 to 32 */
    bool sunk_to_above;         /* sinking has brought the view from above: climbing takes it back */

    /* the creature */
    FlightTurn aimed_turn;      /* the turn its parts were last aimed for */
    u8 swings[CREATURE_PARTS];  /* 0 to 15 */
    u8 places[CREATURE_PARTS];  /* across, on the screen */
    u8 goals[CREATURE_PARTS];   /* where they move to */
    u8 hero_set;                /* without the creature: which of the four sets of the heroes' pictures is shown */

    /* the thing that hovers in the sky */
    bool hover_in_sight;        /* the view cannot be changed */
    u8 lift;                    /* how many dots higher the creature is drawn, near it */
    u8 entering;                /* not 0: the flight goes into it, and the creature is hidden; counts to 256 */
    u8 drift_time, drift_way;   /* frames it still drifts; bit 6 to larger numbers across, bit 7 to smaller ones down */

    /* the picture */
    FlightShadow shadow;
    u8 horizon;                 /* lines above the ground in the picture shown last */
    u8 haze_from;               /* how far down the haze the horizon lies */
    s16 ground_x, ground_x_before;      /* the ground's scroll across, and that of the step before */
    u8 moving_picture;          /* the pair of the ground's 64 moving tiles that is shown next */
    u8 mist_picture;            /* the tile of the 16 that come out of the mist that is sent next */
} FlightState;
extern FlightState flight;

/*
 * The files of `world` in it, and when they are called:
 * - set-up: FlightClear and FlightGroundForget first, then FlightBeginShow, FlightPlaceHorizon, FlightLoadPictures, FlightMapFillPicture;
 * - a pass: FlightShowStep in place of the steering when g.flight_by_itself (true: the flight is over, the pass is left at once),
 *   else FlightTurnHorizon with each turn; then FlightMapFetch and FlightMakeGround;
 * - FlightShowFrame: FlightHorizonShow, and FlightGroundShowLines(flight.horizon) when the view is slanted.
 * The shows that land dim the picture through g.screen_brightness in their last 64 frames: FlightShowFrame only reads it.
 */

/* ---- flight_begin.c ---- */
void FlightMusicStart(void);

/* ---- flight_run.c, flight_steer.c ---- */
void FlightClimbOrSink(void);
void FlightMove(void);
void FlightPressView(void);             /* counts as a press of the button for the other view */
/* What is asked for, with the buttons of the usual game or those of a "New Game +". */
u16 FlightTurnHeld(void);               /* BUTTON_LEFT, BUTTON_RIGHT or 0 */
u16 FlightGoHeld(void);                 /* BUTTON_UP, BUTTON_DOWN or 0 */

/* ---- flight_creature.c, with the view from above ---- */
void FlightCreatureSetUp(void);         /* hides all sprites; the parts at their places, a wave running through them */
void FlightDrawFlyer(void);             /* the creature, or the heroes without it */
void FlightDrawFromAbove(void);         /* flight_above.c */
FlightView FlightCreatureView(void);
bool FlightSeenFromFront(void);         /* it has pictures of its own for that; from above a "New Game +" turns the usual ones round */
const u8 *FlightPartPicture(u16 link);  /* a picture of a part, by its link in the tables */
const u8 *FlightPartPictureOf(u16 list, int number);    /* one of the two or three a list has */
int FlightWingPicture(void);            /* which of two pictures is shown: they change every eight frames */
void FlightPutSprites(const u8 *part_picture, u8 x, u8 y, int tilt);
void FlightHideRestOfSprites(void);     /* from g.sprite_next to the 64th */
void FlightPlaceParts(void);            /* the parts go to their goals at once */
void FlightAimParts(void);              /* new goals, for the turn it makes */

/* ---- flight_heroes.c ---- */
void FlightDrawHeroes(void);

/* ---- flight_compass.c, flight_hover.c ---- */
void FlightCompassLoad(void);
void FlightCompassDraw(void);           /* from sprite 64 on: the compass, the hovering thing, the rest hidden */
int FlightHoverUpdate(int sprite);      /* from this sprite on; gives the next free one. It may end the flight: flow_leaving() */
void FlightHoverPlace(bool one_more);     /* a new place in the world, some way from the flight */
void FlightHoverPushAway(void);         /* not too near when the flight begins again behind the globe */

/* ---- flight_landing.c ---- */
void FlightTryToLand(void);             /* begins to spin down when the ground is good for it */
void FlightEnterMap(void);              /* the landing is over: flow_leave_for(MapRun) */
void FlightEnterSquare(int square);     /* the map of a square of the world, 16 to a row */

/* ---- flight_shadow.c, flight_blank.c ---- */
void FlightShadowDraw(void);            /* the shadow's shape for the next picture */
void FlightShadowShow(void);            /* its window: on for one picture, then off */
void FlightScrollGround(void);          /* notes the ground's scroll across for the place in the world */
void FlightShowFrame(void);             /* the pass is over: its picture goes to the screen */

#endif
