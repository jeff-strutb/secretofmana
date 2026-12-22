/* notice.h: for a moment after a controller has come or gone, the players and what each one plays with, at the top left. */
#ifndef SOM_PAUSE_NOTICE_H
#define SOM_PAUSE_NOTICE_H

#include "system/types.h"

void notice_update(void);               /* in every update, after controls_read() */
void notice_draw(bool hidden);

#endif
