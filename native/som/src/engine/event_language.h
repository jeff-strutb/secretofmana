/*
 * event_language.h: what is said in the events, in the language of now. The orders are the American version's in both languages; at the
 * start of a passage, texts and the waits for a button between them, the event goes over to the Japanese one for it, and behind that back.
 * Where the Japanese version speaks at places where the American one does not stop, the event is read from it whole, and so is one that
 * "New Game +" tells anew (plus/events.inc).
 */
#ifndef SOM_ENGINE_EVENT_LANGUAGE_H
#define SOM_ENGINE_EVENT_LANGUAGE_H

#include "system/state.h"

const u8 *EventBegin(int number, bool called);  /* the first order of an event; `called` by another one, which goes on behind it */
const u8 *EventInLanguage(const u8 *at);        /* before an order is done: where it is to be read */
void EventLanguageForget(void);                 /* no event runs */

/* ---- the language turns, while the event's next order stands at `at` ---- */
bool EventLanguageCanTurn(const u8 *at);        /* nothing is half told, or it is a page that waits for a button */
const u8 *EventPageInOther(const u8 *at);       /* the place of that same page in the other language; NULL: none is waiting */

#endif
