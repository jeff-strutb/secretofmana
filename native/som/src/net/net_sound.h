/*
 * net_sound.h: the sounds of a network game. A step can be run more than once (steps.h), and its sounds are to be heard once.
 *
 * An effect is heard at once. When its step is run again and has it still, perhaps a little sooner or later, it is not heard a second time. The music
 * waits until the step is certain: a song that began by mistake could not be taken back.
 */
#ifndef SOM_NET_SOUND_H
#define SOM_NET_SOUND_H

#include "system/types.h"

typedef struct SoundBytes { u8 order, first, second, third; } SoundBytes;

void net_sound_begin(s32 first);
void net_sound_end(void);

void net_sound_step(s32 step);          /* this one is about to be run: what it had before is forgotten */
bool net_sound_take(SoundBytes sound);  /* from audio/sound.c; false: no network game runs, and the driver is to have it */
void net_sound_tell(s32 present, s32 certain);  /* after the steps of an update */

#endif
