/*
 * text.h: the text machine: reads a text (a talk, a message, a ring's caption), opens and closes its windows, shows the
 * letters and lets the player choose an answer. It does one step of its work a frame.
 *
 * To show a text: g.text_pointer = the text, then once a frame TextTalkFrame() or TextMessageFrame() until
 * g.text_status.runs is false again; at the end g.text_pointer stands at the byte that ended it: behind a choice that is
 * the word of the answer chosen, an order of two bytes with which the event goes on. TextFrameEnd() closes each frame.
 */
#ifndef SOM_TEXT_H
#define SOM_TEXT_H

#include "system/state.h"

/* g.text_mode: the kind of layers the picture has (0 to 3, as the map's header says), or one of these */
typedef enum TextMode {
    TEXT_ON_MAP = 1,
    TEXT_IN_MENU = 5,                   /* a menu that takes the whole screen */
    TEXT_OF_SPRITES = 7                 /* the flight: letters and frame are sprites */
} TextMode;

/*
 * The codes of a text. Below 0x50 a byte ends it. SoM: 0x80 to 0xD2 are letters, 0x5F to 0x7E and 0xD3 to 0xFF two
 * letters each (data.letter_pairs). SD2: 0x80 to 0xFF are letters, 0x5F to 0x67 say that the next 1 to 8 bytes are of
 * page 1 of the font, 0x68 to 0x7E that the next 1 to 4 are of a page from 2 to 7.
 */
enum {
    /* orders, where the machine looks for one */
    TEXT_OPEN_WINDOW = 0x50, TEXT_CLOSE_WINDOW, TEXT_NEW_PAGE, TEXT_LETTERS,
    TEXT_CHOOSE = 0x5A,                 /* the player chooses: what follows when the answers are shown */
    TEXT_OPEN_MONEY = 0x5D, TEXT_CLOSE_MONEY, TEXT_PRINT_MONEY,
    TEXT_STAFF_ROLL = 0x7D,

    /* codes inside a line */
    TEXT_NOTHING = 0x53,
    TEXT_ENEMY_NAME, TEXT_THING_NAME, TEXT_SPELL_NAME, TEXT_PERSON_NAME,        /* the number follows */
    TEXT_ANSWERS = 0x58,                /* there are none yet */
    TEXT_COLUMN_WIDE,                   /* goes on at the column that follows */
    TEXT_ANSWER,                        /* an answer begins, at the column that follows */
    TEXT_ANSWERS_END,                   /* behind it an event's order of two bytes for going back without an answer, or two
                                           bytes of 0; then one such order for each answer */
    TEXT_COLUMN,                        /* as TEXT_COLUMN_WIDE */
    TEXT_LINE_END = 0x7F
};

/* Once, before the game: everything of the text and its windows at its first values, the window skins with their own
   colours and patterns, the staff roll at its start. */
void TextInit(void);

/* One frame of the text in the talk window; a message that still holds the screen is dropped. */
void TextTalkFrame(void);
/* One frame in the window for messages, two lines at the top. `in_fight`: for the queue of messages; the texts of a ring
   menu are shown in the same window. A finished text of sprites is placed only when it is not; else the actor that holds
   its place is told that it is ready. */
void TextMessageFrame(bool in_fight);
/* After the work of every frame that is shown: what the text has changed comes on the screen. Nothing happens unless
   g.text_status.update is set. */
void TextFrameEnd(void);

/* No window half open, no order half done; a text that runs is broken off, its window stays. */
void TextResetSteps(void);
/* Closes all windows at once. */
void TextClearAll(void);

/* The language turns (system/language.c), if it can: no text is under way and no menu open. A talk's window that is on the screen has the
   size of the old one and is drawn anew with the next text. */
bool TextCanTurnLanguage(void);
void TextTurnLanguage(void);

/* "New Game +": the foot of the window says that the text waits to be read on, or no longer. */
void WindowWaitSign(bool shown);

/* A menu that takes the whole screen begins, and is over: the text gives up what it had going on. */
void TextEnterMenu(void);
void TextLeaveMenu(void);

/* The actor that holds the place of a text of sprites in the flight; its state says whether the text is ready, its
   pieces are the text's eight sprites. */
void FlightTextActorSetUp(Actor *a);

#endif
