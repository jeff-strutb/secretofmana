/* controller_edit.h: the screen where the buttons are assigned, and the three players' setups. */
#ifndef SOM_CONTROLLER_EDIT_H
#define SOM_CONTROLLER_EDIT_H

void MenuSetupController(void);                 /* opens screen 6 */

/* What the buttons do on the screen, for the table of the buttons. */
void MenuControllerHoldA(void);
void MenuControllerHoldB(void);
void MenuControllerHoldX(void);
void MenuControllerHoldY(void);
void MenuControllerShoulder(void);              /* L and R */
void MenuControllerSet(void);                   /* Start */
void MenuControllerCancel(void);                /* Select */
void MenuControllerRelease(void);               /* no button held */

/* The same for a finger: a round button, by the place of its window, does the next thing; the shoulders are exchanged; nothing was changed. */
void MenuControllerTurn(int button);
void MenuControllerCross(void);
void MenuControllerLeaveAsBefore(void);

/* The screens for the windows and the controller read the pads with the plain buttons. They take the setups out of use
   when they open and put them back, changed or not, when they are left. */
void MenuTakeSetups(void);
void MenuKeepSetups(void);

#endif
