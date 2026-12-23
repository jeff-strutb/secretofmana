/*
 * sound.h: the sound as a whole. What the game asks for by name is in audio/orders.h.
 *
 * An order is carried out at once and the game goes on, but for a song that has to wait until the one before has
 * faded out: that holds the game as long (flow_hold), as the original stood still for it.
 */
#ifndef SOM_SOUND_H
#define SOM_SOUND_H

#include "net/net_sound.h"
#include "system/types.h"

/* What system/main.c gives the engine as nshvc_game.music: { SOUND_TICKS_A_SECOND, sound_tick, SOUND_QUEUE_BYTES, NULL }. The queue holds more
   than five thousand orders: one that does not fit is lost, a song's too, and a phone call can keep the sound from taking any for minutes. */
enum { SOUND_TICKS_A_SECOND = 2000, SOUND_QUEUE_BYTES = 65536 };
void sound_tick(void);                              /* on the audio thread, called by the engine alone */

void sound_init(void);                              /* the samples to the engine; once, after data_load() */
void sound_begin(void);                 /* starts the driver; in the first update */

/*
 * An order in the form of the game's scripts, for those that take one out of the data:
 *   $01        a song: its number; the old one's fade-out and the new one's fade-in in the upper half, the echo setting
 *              in the lower; the volume it starts at in the upper half, the one it goes to in the lower
 *   $02        an effect: its number; the time of its move across in the upper half, in the lower 0 to leave it alone
 *              if it plays already; the side it starts at in the upper half, the one it goes to in the lower
 *   $10 to $12 one of the driver's own three sounds
 *   $70 to $7F one of sixteen ready orders (data.sound_ready_orders)
 *   $80, $83   the music's volume: the time in the upper half, the volume in the lower;  $86 its speed, $89 its pitch
 *   $F0 to $F2 stop all, the music, the effects;  $F3 stereo, $F4 mono;  $F5 silence voices;  $F6 hold all, $F7 go on
 *   $F8, $F9   as fast as it goes, $FA at its own speed;  $FC the effects' sides changed over, or with 0 as they are
 *   $FB        the song's tracks take the next jump that waits for this
 * 0 and every other number do nothing.
 */
void sound_send(u8 order, u8 first, u8 second, u8 third);

/* The same for an order with three bytes only: the original leaves the last of the order before in place, so an
   effect is heard from the side of the sound before it. */
void sound_send_short(u8 order, u8 first, u8 second);

/* Everything stands still, and goes on where it was: for the pause menu, in which the game gives no orders. */
void sound_hold(bool hold);

/* To the driver at once: what a network game has held back (net/net_sound.h). */
void sound_tell(SoundBytes s);
bool sound_is_effect(u8 order);

/* For the quick save, while everything is held: the sound as it stands, and going on from one that was saved, once the hold ends. When a song
   was only about to begin, there is no such state, and with NULL the song the game counts as playing begins anew. */
size_t sound_state_size(void);
bool sound_state_save(void *to);                /* false: there is none */
bool sound_state_good(void *state);             /* makes a saved one ready for sound_go_on_from(); false: it cannot be one */
void sound_go_on_from(const void *state);

#endif
