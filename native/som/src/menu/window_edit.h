/* window_edit.h: the screen where the windows' frame, background and main colour are chosen. */
#ifndef SOM_WINDOW_EDIT_H
#define SOM_WINDOW_EDIT_H

void MenuSetupWindowEdit(void);                 /* opens screen 5 */

void MenuDrawWindowSample(void);                /* the sample window into g.menu_tilemap; from MenuDrawMap, which sends it */
/* The sample anew after another skin, background or old colours: map, tiles, colours and knobs, and the cursor's sound.
   The sample's tiles and colours are sent from here; the menu's loop has nothing special to do for this screen. */
void MenuRedrawWindowSample(void);
void MenuRestoreWindowSettings(void);           /* the settings as they were when the screen opened */

/* One part of the main colour, 0 red, 1 green, 2 blue, a step stronger or weaker; at the end of its range nothing. */
void MenuColorPartUp(int part);
void MenuColorPartDown(int part);
void MenuColorPartSet(int part, int value);     /* 0 to 31 */

#endif
