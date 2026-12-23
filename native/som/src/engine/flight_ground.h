/* flight_ground.h: how the ground of a flight lies on the screen, and the haze over it. */
#ifndef SOM_ENGINE_FLIGHT_GROUND_H
#define SOM_ENGINE_FLIGHT_GROUND_H

#include "system/types.h"

/* Forgets what a flight before left: that it went by itself and how far, the sines, the rows and columns still wanted.
   For the start of FlightSetUp, before FlightBeginShow. FlightPlaceHorizon does the same for the horizon. */
void FlightGroundForget(void);

/* Lays the ground out for this frame by g.flight_heading, g.flight_height and the place in the world. Seen from above
   that is g.flight_matrix_cosine and g.flight_matrix_sine for the whole screen, else a matrix and a row for each line.
   It leaves the heading's g.flight_sine and g.flight_cosine for the speed of the next frame. */
void FlightMakeGround(void);
/* Lays the lines made last out again, for a view of another shape. Only for the slanted view. */
void FlightGroundLayAgain(void);

/* Hands the lines made last to the picture: the ground's four numbers and its scroll down, from line `horizon` to the
   last one. Only for the slanted view.
   A mistake of the original that shows: in the first, third, fifth frame and so on of the slanted view
   after a start or a view from above, the lines from the 128th of the ground on take the third number of
   the matrix (the sine with the other sign) from an older frame, the last one that was not such a frame.
   Another one: line `horizon` still has the hills, but the scroll down of the ground's first row. That goes into
   LINE_SCROLL_Y_1, which the caller clears before each call. */
void FlightGroundShowLines(int horizon);

/* The sine and cosine of a heading, 0 to $3FF for the full circle, into g.flight_sine and g.flight_cosine. */
void FlightHeadingSines(u16 heading);
/* The matrix that turns by those and scales, 128 for a dot of the ground to each of the screen: into g.flight_matrix_cosine and g.flight_matrix_sine. */
void FlightScaleMatrix(int scale);

/* How strong the haze is at 1 to 64 lines from its far end: 0 to 28. */
u8 FlightHazeStrength(int distance);

#endif
