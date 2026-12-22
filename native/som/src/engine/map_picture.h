/* map_picture.h: the map put together from its pieces, and its picture drawn whole. */
#ifndef SOM_ENGINE_MAP_PICTURE_H
#define SOM_ENGINE_MAP_PICTURE_H

#include "system/flow.h"

/* Draws the whole picture at once, from where the layers stand; for a dark screen. */
void MapPictureDraw(void);

/* Draws it anew while it is seen, a row of fields a frame from the upper edge down, 16 frames. These frames are not
   counted in g.frame_counter, here and in the two below. */
Progress MapPictureRedraw(void);

/* Puts the whole map together again, after event flags have changed, and draws it anew as above. */
Progress MapPiecesRefresh(void);

/* Lays one piece, by its number in data.map_piece_places, into a layer at a field, whatever the flags say, and draws
   the picture anew as above. */
Progress MapPieceRefresh(int piece, bool second_layer, int column, int row);

#endif
