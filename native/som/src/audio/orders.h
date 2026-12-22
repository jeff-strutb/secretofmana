/*
 * orders.h: the sounds the game asks for by name.
 *
 * Volumes are 0 to 15. Times are 0 (at once) to 15, each 16 steps of 31.5 ms. A side is 0 or 8 for the middle, 1 far left
 * to 15 far right.
 */
#ifndef SOM_SOUND_ORDERS_H
#define SOM_SOUND_ORDERS_H

#include "system/types.h"

/* Loading the sound anew, as the opening does (SoundStartDoor): everything stops, and no song counts as playing. */
void SoundStart(void);

/*
 * A song. The old one fades out over `fade` first, the new one goes from volume `from` to `to` in the same time; `echo` is
 * one of the sixteen settings. A song that already plays with the same echo is left alone.
 * Stands for SoundActorOrderOne(number) as SoundPlaySong(number, 0, 4, 0, 15).
 */
void SoundPlaySong(u8 song, u8 fade, u8 echo, u8 from, u8 to);

/*
 * An effect, heard from one side. With `again` false one that plays already is left alone, else it starts anew.
 * Stands for SoundActorEffect(sound, how): $000F is (sound, true, 0) and $0000 is (sound, false, 0). Where the original
 * hands on the place of its actor's record as `how` (the flying boss, the fade) the last byte is 0xE0 + 2 * actor_number(a),
 * far to the right: that, one that moves across, and one with bytes of the data go through sound_send(0x02, ...).
 */
void SoundPlayEffect(u8 effect, bool again, u8 side);

/* The music's volume, at once or as a fade. SoundActorOrderEighty(0xF0) is SoundFadeMusic(15, 0). */
void SoundFadeMusic(u8 time, u8 volume);

/* The ring menu's sounds. */
void RingSoundTarget(void);             /* on to another target */
void RingSoundRefuse(void);             /* a choice that is refused */
void RingSoundAccept(void);             /* one that is taken */
void RingSoundTurn(void);               /* on to another entry */
void RingSoundOpen(void);               /* the ring opens or closes */
void RingSoundComeIn(void);             /* it comes in from outside the screen */
void RingSoundEndIn(void);              /* the two numbers at the menu's end come up */
void RingSoundEndOut(void);             /* and go away again */
void RingSoundEnemyMarked(void);        /* an enemy marked for a character to go for */
void ShopRingSoundTrade(void);          /* a trade in a shop */

#endif
