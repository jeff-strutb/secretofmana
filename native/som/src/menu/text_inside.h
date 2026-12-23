/*
 * text_inside.h: what the files of the text machine share among themselves: its state, the letters and the drawn line, and
 * the orders. Others use text.h, menu_text.h and window.h.
 */
#ifndef SOM_TEXT_INSIDE_H
#define SOM_TEXT_INSIDE_H

#include "data/data.h"
#include "menu/text.h"
#include "menu/window_background.h"
#include "system/state.h"
#include "system/language.h"

typedef enum WindowKind { WINDOW_TALK, WINDOW_MESSAGE, WINDOW_MONEY } WindowKind;   /* as in the tables data.window_... */
typedef enum TextCaller { CALLER_RING, CALLER_FIGHT, CALLER_TALK } TextCaller;

#define LINE_LETTERS (japanese ? 16 : 32)       /* letters drawn at a time; a line of a window is no longer */
enum { LINE_LETTERS_MOST = 32 };
enum { FONT_ROWS = 12 };

/* The tiles of the window in TILES_TEXT, 8 of each: the frame's, then the background's; then a corner; then the letters. */
enum {
    TILE_FRAME = 0x110, TILE_INSIDE = 0x118, TILE_CORNER = 0x120, TILE_LETTERS = 0x122, TILE_MONEY_LETTERS = 0x1E0,
    TILE_FLIP_X = 0x4000, TILE_FLIP_Y = 0x8000
};

/* The steps of printing a line. A line is drawn in one go here; the frames the original took for it stay, since they are the
   pace of the text. */
typedef enum PrintStep {
    PRINT_READ, PRINT_DRAW,
    PRINT_DRAWS_ON,                             /* three frames in which the original worked on the letters' dots */
    PRINT_JOINS = PRINT_DRAWS_ON + 3,           /* Japanese: and four in which it laid them side by side */
    PRINT_FILL = PRINT_JOINS + 4,
    PRINT_SHOW,                                 /* the talk's window: a letter a frame; else the line at once */
    PRINT_LINE_SHOWN,
    PRINT_PAGE_DONE
} PrintStep;

/* What the text has met, or left for later. */
typedef struct TextState {
    bool line_full;                             /* the line shown last was full, or was the last of its text */
    bool inserted;                              /* a name put into the text is being read */
    bool no_order_there;                        /* the page is to be cleared without an order in the text that says so */
    bool opens_unasked;                         /* the same for the window that is opened */
    bool edge_kept;                             /* Japanese: text.edge has the tile a piece of text ended on */
    bool clear_asked;                           /* the next letters begin a new page */
    bool stopped;                               /* the answers are complete, or the window is closed: no more is read */
} TextState;

typedef struct TextMachine {
    /* the script */
    u8 order;                                   /* the order under way, 0 for none: the next byte is looked at */
    TextCaller caller;                          /* in this frame */
    TextState state;
    bool message_holds;                         /* the last text told was a message, and its window is still there */
    WindowKind kind;                            /* the window whose turn it is */
    WindowKind kind_kept;                       /* the text's own, while the money's has its turn */
    const u8 *after_order;                      /* where the text goes on then */
    bool money_open;
    bool talk_open;                             /* the talk's window, or a message's */

    /* the window */
    int open_step, close_step, clear_step;
    bool opens_again;                           /* the language has turned: before the next text, whatever its order is */
    bool clears_inside;                         /* flight: the steps of opening only empty the window */
    bool closing;                               /* the closing has worked out its places */
    int rows, columns;                          /* its size without the frame; while it closes, with it */
    int rows_left, columns_left;                /* still to be drawn */
    int top, left, bottom, right;               /* the frame as far as it is drawn */
    int map_rows;                               /* rows of g.window_map that are shown, 0 before the first window */
    int side_tile;                              /* of the frame's side: the next one, from the ornament outwards */
    u8 pattern_kept;                            /* the skin's own background while a window without a frame is open */
    bool plain;                                 /* "New Game +": opened without a frame because the player wants none */
    bool sign_shown;                            /* "New Game +": the text waits, and the foot of the window says so */
    u16 under_sign[2];                          /* the tiles of the frame that are there at other times */
    bool map_empty;                             /* the frame's end shows an empty map, whatever g.window_map has */

    /* the page */
    PrintStep print_step;
    int top_row, left_column;                   /* in g.window_map, where its text begins */
    int row, column;                            /* where it goes on */
    int line;                                   /* 0 for the first */
    int line_letters;                           /* so many go into a line */
    int line_shown;                             /* so many are shown; a text of sprites counts its blocks here */
    int next_tile;                              /* the next letter goes to this one of TILES_TEXT */

    /* the piece of text that is being read, drawn and shown: a line, or a part of one */
    u16 letters[LINE_LETTERS_MOST + 1];              /* codes; Japanese ones with the font's page in the upper half */
    int count;
    bool line_ends;                             /* nothing more comes into this line */
    int places_left;                            /* letters that still go into the line */
    int shown_count;                            /* how many of the piece are shown */
    u8 font_page;                               /* Japanese: of the letters that are read now */
    int page_run;                               /* and for how many more of them */
    const u8 *after_name;                       /* where the text goes on behind a name put into it */
    LineTiles drawn;
    int reading_column;                         /* the column of `drawn` that is shown next */
    u8 edge[2][16];                             /* Japanese: see state.edge_kept */

    /* the answers */
    int answers;
    int answer;                                 /* the marked one */
    int choice_step;
    int chooser;                                /* whose pad counts */
    bool pad_held;                              /* wait until it is let go */

    Actor *owner;                               /* flight: the actor that stands for the text */
} TextMachine;
extern TextMachine text;

/* Ends the run: the text, or what goes with it, asks for something that there is not. */
_Noreturn void TextFail(const char *what, int value);

/* ---- text_script.c ---- */
RowColumn WindowLoadPlace(void);        /* the size and places of the window in turn into `text`; returns where its frame begins */
void TextGoBackToPlace(void);           /* the money's window has had its turn */
/* The window or its letters have changed: what of it is to be shown. A message's window is not shown before the fight says so,
   but the flight and an open money window show everything. */
void TextAskScreenUpdate(TextStatus changed);
bool TextIsShownNow(void);

/* ---- text_reader.c ---- */
void TextReadLine(void);                /* from g.text_pointer on into text.letters, text.count */

/* ---- text_font.c ---- */
typedef u16 LetterRows[FONT_ROWS];      /* 8 dots; Japanese: 12, the leftmost in bit 14 */
void TextLoadLetters(LetterRows letters[LINE_LETTERS_MOST]);    /* the dots of text.letters */
void TextDrawLine(void);                /* text.letters with a border into text.drawn, without a background */

/* ---- text_print.c ---- */
void TextOrderLetters(void);
void TextAskWindowSend(void);
void TextStartPage(void);
void TextStartLine(void);

/* ---- text_typing.c ---- */
bool TextShowNextLetter(void);          /* true when all that was read is shown */
void TextShowWholeLine(void);
void TextNextLine(void);

/* ---- text_sprite_page.c ---- */
void TextSpritesNextBlock(void);
void TextSpritesReport(void);

/* ---- text_choice.c, text_money.c ---- */
void ChoiceRunStep(void);
const u8 *TextMakeMoney(void);          /* the party's money as a text */

/* ---- window_open.c, window_close.c, window_flight.c ---- */
bool WindowHasNoFrame(void);            /* the one that is open, or the next */
void TextOrderOpenWindow(void);
void TextOrderCloseWindow(void);
void TextPageTurn(void);
u16 WindowPutTile(int row, int column, u16 tile);       /* rows count from 1; returns what stood there */
/* Three colours of the skin in use; its main colour goes over the second one of the window's frame and of its letters. */
void WindowLoadPalette(u16 colours[3], bool background);
void WindowOpenEnd(void);
void WindowClearEnd(void);
void WindowCloseEnd(void);
void WindowFlightOpenStep(void);
void WindowFlightClearStep(void);
void WindowFlightCloseStep(void);

/* ---- window_draw.c ---- */
void WindowDrawList(const u8 *entry);   /* the windows and pictures of a menu screen into g.menu_tilemap */

#endif
