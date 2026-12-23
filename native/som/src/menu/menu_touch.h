/* menu_touch.h: a finger on the menus that take the whole screen. */
#ifndef SOM_MENU_MENU_TOUCH_H
#define SOM_MENU_MENU_TOUCH_H

/* In every frame of an open screen, once the pads are read: what is touched is chosen, and where a button would then take it that is held in
   g.pads_held for this frame. */
void MenuObeyTouch(void);

#endif
