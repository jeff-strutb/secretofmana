/*
 * window.h: the windows: those of the menu screens, drawn from the lists of SET_MENU_LAYOUTS, and the colours of the text's.
 *
 * A place in the lists is a cell of g.menu_tilemap, row * 32 + column, 16 bits.
 *
 * Windows (MenuScreen.windows): entries up to a 0. The entry's byte: bits 0 to 4 a WindowEntry, bit 6 the cursor can stand
 * on it, bit 7 its inside is left alone. Behind it the cell; for a window then its rows and columns without the frame,
 * for the tinted picture then the attributes put over its own.
 * Labels (MenuScreen.labels): single letters, the tile and the cell, up to a 0; then runs, the number of letters, the first
 * tile and the cell, up to a 0.
 * A fixed picture: columns, rows, then a tile word a cell.
 */
#ifndef SOM_WINDOW_H
#define SOM_WINDOW_H

#include "system/types.h"

typedef enum WindowEntry {
    WINDOW_ENTRY_WINDOW = 1, WINDOW_ENTRY_TINTED, WINDOW_ENTRY_PAD, WINDOW_ENTRY_FOUR, WINDOW_ENTRY_FIVE, WINDOW_ENTRY_SIX,
    WINDOW_ENTRY_SEVEN, WINDOW_ENTRY_GAUGE, WINDOW_ENTRY_BOARD
} WindowEntry;

/* data.menu_pieces: the fixed pictures; the last is the cell of the shoulder buttons' picture, which is PIECE_SEVEN. */
typedef enum MenuPiece {
    PIECE_TINTED, PIECE_PAD, PIECE_PAD_TURNED, PIECE_FOUR, PIECE_FIVE, PIECE_SIX, PIECE_SEVEN, PIECE_GAUGE,
    PIECE_SHOULDERS_PLACE, MENU_PIECES
} MenuPiece;

/* Draws a picture at a cell of g.menu_tilemap; `attributes` are put over its own. */
void WindowDrawPiece(int cell, MenuPiece piece, u8 attributes);
/* The shoulder buttons of the controller screen, drawn anew at their place. */
void WindowPieceSeven(void);

/* The colours of the text's window: the pattern, the frame and the letters of the skin in use. */
void WindowLoadColours(void);
u16 WindowPaletteColour(int skin, bool background, int colour); /* 0 to 2, of the background's palette or the frame's */

#endif
