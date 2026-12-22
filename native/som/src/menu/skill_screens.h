/*
 * skill_screens.h: the magic skill and weapon skill screens and their icons.
 */
#ifndef SOM_SKILL_SCREENS_H
#define SOM_SKILL_SCREENS_H

#include "system/types.h"

void MenuSetupMagicSkills(void);        /* opens the screen for g.menu_character */
void MenuSetupWeaponSkills(void);
void MenuShowSkillData(void);           /* the lines about the skill chosen, g.menu_choice */
u8 MenuGetSpellsKnown(int element);     /* the spells g.menu_character has of it, bits 0 to 5 */
bool MenuWeaponIsOwned(int kind);       /* by the party */
int MenuGetWeaponLevel(int kind);       /* the level g.menu_character has with a kind of weapon */

/* ---- skill_icons.c ---- */
void MenuLoadMagicIcons(void);          /* the elements the character can use */
void MenuLoadWeaponIcons(void);         /* the weapons the party has */

#endif
