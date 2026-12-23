/* blows.h: "New Game +": what kinds of being and elements do to a blow, and magic on a weapon that outlasts a change of weapons. */
#ifndef SOM_PLUS_BLOWS_H
#define SOM_PLUS_BLOWS_H

#include "menu/strike_damage.h"

/* How strong a blow is before luck, out of the attack with its charge, `plain`. */
int plus_blow_strength(const Blow *blow, int plain);
/* The ailments of the magic on the weapon, by its element; 0 for none. */
u16 plus_weapon_magic_ailments(const Actor *who);

#endif
