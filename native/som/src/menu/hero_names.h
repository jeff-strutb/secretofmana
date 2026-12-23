/*
 * hero_names.h: the heroes' names in the other language. A name is typed in the letters of one; the other has another font and other codes.
 * The one that was typed is kept beside the one that was made from it, so that turning back gives it again.
 */
#ifndef SOM_HERO_NAMES_H
#define SOM_HERO_NAMES_H

#include "system/language.h"
#include "system/state.h"

enum { NAME_CODES = 12 };

void HeroNamesTurn(bool to_japanese);                   /* g.names, once the language has turned */
/* One name: kana by their sound in capitals, six at most; capitals stay what they are. */
void HeroNameTurn(const u8 from[NAME_CODES], u8 to[NAME_CODES], bool to_japanese);

/* ---- for the saved games ---- */
const u8 *HeroNameTwin(int hero);                       /* g.names[hero] in the other language */
void HeroNameTwinSet(int hero, const u8 twin[NAME_CODES]);      /* after g.names has been loaded */

#endif
