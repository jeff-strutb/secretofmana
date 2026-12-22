/*
 * unpacker.h: the two ways into the title program. Its data comes unpacked out of game.dat, so BootTitleUnpack and
 * BootUnpack have nothing left to do, and nobody calls the latter.
 */
#ifndef SOM_SPRITE_UNPACKER_H
#define SOM_SPRITE_UNPACKER_H

/* Both are flow_leave_for(): everything under way is dropped; return at once. */
void BootTitleFirst(void);      /* the game from its beginning: TitleProgramIntro, and MenuTitleChoice behind it. BootRestartFar too */
void BootTitleSecond(void);     /* from the event at the end of the story: TitleProgramSky */

#endif
