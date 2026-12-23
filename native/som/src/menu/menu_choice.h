/* menu_choice.h: the choice of a menu screen that is lit up (g.menu_choice, a box of g.choice_windows). */
#ifndef SOM_MENU_CHOICE_H
#define SOM_MENU_CHOICE_H

/* Light the choice up, or give it its plain colours back, and send the map. Both make the cursor's sound, except on the
   controller screen. */
void MenuMarkChoice(void);
void MenuUnmarkChoice(void);
void MenuGoToChoice(int choice);                /* the light goes over to another */
void MenuMarkChoiceQuietly(void);               /* for a screen that has just been drawn */

void MenuSetLitColors(void);                    /* sends the three colours of a choice that is lit up */

#endif
