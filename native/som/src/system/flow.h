/*
 * flow.h: routines that go on over several frames.
 *
 * Such a routine returns Progress. WAITING: it is not over, call it again in the next frame. DONE: over, and its
 * next call starts it anew. It keeps where it is in a Step, with a name for each place:
 *
 *     Progress ScreenDarken(void)
 *     {
 *         enum { BEGIN, DARKER };
 *         static Step step;
 *         static int left;
 *
 *         switch (step_at(&step)) {
 *         case BEGIN:
 *             left = 15;
 *             step_to(&step, DARKER);
 *             break;
 *         case DARKER:
 *             if (left == 0)
 *                 return step_end(&step);
 *             picture.brightness = (u8)--left;
 *             break;
 *         }
 *         return WAITING;
 *     }
 *
 * What must outlast a wait, its arguments among it, is kept beside the step on the first call. One that calls
 * another: `if (ScreenDarken() == WAITING) return WAITING;`.
 *
 * Where the original threw all its calls away and began something else (a map, a flight, the title), the routine
 * says flow_leave_for(MapRun) and returns, see below. Where it threw away only some of them (a menu left from deep
 * inside), each routine on the way out ends with step_end() and hands on a result that says so.
 */
#ifndef SOM_FLOW_H
#define SOM_FLOW_H

#include "system/types.h"

typedef enum Progress { WAITING = 0, DONE = 1 } Progress;

typedef struct Step {
    int at;
    u32 round;                  /* the flow_round it belongs to */
} Step;

extern u32 flow_round, flow_rounds;     /* the present one, and the highest there was in this run */

static inline int step_at(Step *s)
{
    if (s->round != flow_round)
        *s = (Step){ 0, flow_round };
    return s->at;
}
static inline void step_to(Step *s, int at) { s->at = at; s->round = flow_round; }
static inline Progress step_end(Step *s) { s->at = 0; return DONE; }

/* Puts every routine back at its start. For system/main.c alone, between two parts. */
static inline void flow_restart(void) { flow_round = ++flow_rounds; }

/* A game was loaded with the round it was saved in. What this run began before stays behind: no later round has the number of an earlier one. */
static inline void flow_loaded(void) { flow_rounds = flow_rounds > flow_round ? flow_rounds : flow_round; }

/* What the game does, a part at a time: the opening, a map, a flight. A part returns DONE when it is over, having
   said with flow_next() which one follows, whose first call comes in the same frame. */
typedef Progress (*FlowPart)(void);
void flow_next(FlowPart part);
bool flow_runs(FlowPart part);          /* it is the running one */

/* From anywhere, however deep: the running part ends here, all that is under way in it is thrown away, and `part` begins,
   with its first call in the same frame. For the places where the original set its stack back and jumped: MapRun,
   FlightRun, the title. Whoever calls it returns at once, with WAITING if it returns a Progress, and so does everyone
   above. The first call holds: whatever the rest of the way out says is not heard any more. After a call to a routine
   that has no Progress to return, and may do this, ask flow_leaving(). */
void flow_leave_for(FlowPart part);
bool flow_leaving(void);

/* The current part does not run for that many updates more, as when the original stood still in the middle of a frame until
   the sound program answered. The picture stays, and each frame still ends as system/frame.h says. Calls add up; the
   caller goes on at once and does not wait. */
void flow_hold(int frames);

#endif
