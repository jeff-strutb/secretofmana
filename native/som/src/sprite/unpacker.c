/* The two ways into the title program. */
#include "sprite/unpacker.h"

#include "system/flow.h"
#include "title/title.h"

/*
 * @routine C1:4CE5 BootTitleFirst
 * @routine C0:8004 BootRestartFar
 * WHAT IT DOES: The game from its beginning: the intro, behind which the choice of a saved game follows.
 */
void BootTitleFirst(void) { flow_leave_for(TitleProgramIntro); }

/*
 * @routine C1:4CFA BootTitleSecond
 * WHAT IT DOES: The sky at the end of the story.
 */
void BootTitleSecond(void) { flow_leave_for(TitleProgramSky); }
