/* sound.c: the game's side of the sound: its orders to the driver, and what it remembers of them. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "audio/driver/driver.h"
#include "audio/orders.h"
#include "audio/sound.h"
#include "net/steps.h"
#include "system/flow.h"

enum {
    ORDER_SONG = 0x01, ORDER_EFFECT = 0x02, ORDER_READY = 0x70, ORDER_VOLUME = 0x80,
    ORDER_STOP_ALL = 0xF0, ORDER_STOP_MUSIC = 0xF1, ORDER_HOLD = 0xF6, ORDER_GO_ON = 0xF7,

    START_AGAIN = 0x0F,                 /* of an effect's second byte */
    NO_SONG = -1
};

/* The numbers of the ring menu's sounds. */
enum {
    SOUND_TARGET = 0x0C, SOUND_REFUSE = 0x0D, SOUND_ACCEPT = 0x0E, SOUND_END_OUT = 0x28, SOUND_TURN = 0x29,
    SOUND_OPEN = 0x2A, SOUND_COME_IN = 0x2B, SOUND_TRADE = 0x2C, SOUND_END_IN = 0x4B, SOUND_MARK_ENEMY = 0xA3
};

static KEEP int song_now = NO_SONG;
static KEEP u8 song_now_echo;
static KEEP u8 last_third;              /* the third byte of the last order that had one, for sound_send_short() */

bool sound_is_effect(u8 order) { return order == ORDER_EFFECT; }

void sound_tell(SoundBytes s)
{
    SoundMessage m = { MESSAGE_ORDER, { s.order, s.first, s.second, s.third } };

    nshvc_music_send(&m, sizeof m);
}

static void send(u8 order, u8 first, u8 second, u8 third)
{
    const SoundBytes s = { order, first, second, third };

    if (!net_sound_take(s))
        sound_tell(s);
}

/*
 * @routine C3:007E SoundUpload
 * WHAT IT DOES: Gives the engine the samples of all instruments. sound_begin() starts the driver.
 */
void sound_init(void)
{
    for (int i = 0; i < INSTRUMENTS; i++) {
        const Instrument *in = &data.instruments[i];

        instrument_samples[i] = nshvc_sample_load(data_wide(data.sample_places[i]), in->sample_bytes, NSHVC_SAMPLE_BRR,
                                                  in->sample_loop);
    }
}

void sound_begin(void)
{
    SoundMessage m = { MESSAGE_START, { 0, 0, 0, 0 } };

    nshvc_music_send(&m, sizeof m);
}

/*
 * @routine C3:0000 SoundStartDoor
 * @routine C3:002C SoundStart
 * @routine C3:005D SoundStopLeftOver
 * WHAT IT DOES: Quiets what sounds from before, and forgets the song.
 */
void SoundStart(void)
{
    song_now = NO_SONG;
    song_now_echo = 0;
    last_third = 0;
    send(ORDER_STOP_ALL, 0, 0, 0);
}

/* How long the game stands still for a fade: `time` times 16 steps of 7 times 4.5 ms, in frames of a sixtieth, rounded up. */
static int fade_frames(u8 time)
{
    return (time * 504 * 60 + 999) / 1000;
}

/*
 * @routine C3:0198 SoundPlaySong
 * @routine C2:30C2 SoundActorOrderOne
 * WHAT IT DOES: Starts a song, unless it plays already with the same echo. Where the old song has to fade out first the
 * game stands still so long.
 * HOW: Volumes of the order do not count when the song plays already. The game asks the driver one thing, whether there is
 * something to fade; the driver looks once more itself when the order comes to it. In a network game the answer is always yes, for it has to be
 * the same on every machine.
 */
void SoundPlaySong(u8 song, u8 fade, u8 echo, u8 from, u8 to)
{
    u8 second = (u8)(fade << 4 | echo), third = (u8)(from << 4 | to);

    if (song >= SONGS) {
        fprintf(stderr, "sound: an order asks for song %d; there are %d\n", song, SONGS);
        exit(EXIT_FAILURE);
    }
    last_third = third;
    if (song == song_now && echo == song_now_echo)
        return;
    if (fade != 0 && song_now != NO_SONG && (steps_run() || atomic_load(&song_can_fade)))
        flow_hold(fade_frames(fade));
    song_now = song;
    song_now_echo = echo;
    send(ORDER_SONG, song, second, third);
}

/*
 * @routine C2:30E3 SoundActorEffect
 */
void SoundPlayEffect(u8 effect, bool again, u8 side)
{
    last_third = (u8)(side << 4 | side);
    send(ORDER_EFFECT, effect, again ? START_AGAIN : 0, last_third);
}

/*
 * @routine C2:310A SoundActorOrderEighty
 */
void SoundFadeMusic(u8 time, u8 volume)
{
    send(ORDER_VOLUME, (u8)(time << 4 | volume), 0, 0);
}

/*
 * @routine C3:0004 SoundOrderDoor
 * @routine C3:0160 SoundOrder
 * @routine C3:0175 SoundTakeOrder
 * @routine C3:059F SoundSendCommand
 * @routine C3:05F3 SoundReadyOrder
 * WHAT IT DOES: Sends an order of the game's scripts the way its number asks for: 0 is none, a song is started by
 * SoundPlaySong, sixteen are short for whole orders of a table, and the rest go to the driver as they stand. No song
 * counts as playing once all sound or the music has been stopped.
 */
void sound_send(u8 order, u8 first, u8 second, u8 third)
{
    last_third = third;
    if (order == 0)
        return;
    if (order == ORDER_SONG) {
        SoundPlaySong(first, second >> 4, second & 0x0F, third >> 4, third & 0x0F);
    } else if (order >= ORDER_READY && order < ORDER_READY + READY_SOUND_ORDERS) {
        const SoundOrder *ready = &data.sound_ready_orders[order - ORDER_READY];

        sound_send(ready->order, ready->first, ready->second, ready->third);
    } else {
        send(order, first, second, third);
        if (order == ORDER_STOP_ALL || order == ORDER_STOP_MUSIC)
            song_now = NO_SONG;
    }
}

void sound_send_short(u8 order, u8 first, u8 second)
{
    sound_send(order, first, second, last_third);
}

/* A sound of the ring menu, from the middle, and anew if it plays already.
 * @routine D0:CEDF RingSoundPlay
 */
static void ring_sound(u8 sound)
{
    SoundPlayEffect(sound, true, 0);
}

/*
 * @routine D0:CEF8 RingSoundTarget
 * @routine D0:CF00 RingSoundRefuse
 * @routine D0:CF08 RingSoundAccept
 * @routine D0:CF10 RingSoundTurn
 * @routine D0:CF18 RingSoundOpen
 * @routine D0:CF20 RingSoundComeIn
 * @routine D0:CF28 ShopRingSoundTrade
 * @routine D0:CF30 RingSoundEndIn
 * @routine D0:CF38 RingSoundEndOut
 * @routine D0:CF40 RingSoundEnemyMarked
 */
void RingSoundTarget(void) { ring_sound(SOUND_TARGET); }
void RingSoundRefuse(void) { ring_sound(SOUND_REFUSE); }
void RingSoundAccept(void) { ring_sound(SOUND_ACCEPT); }
void RingSoundTurn(void) { ring_sound(SOUND_TURN); }
void RingSoundOpen(void) { ring_sound(SOUND_OPEN); }
void RingSoundComeIn(void) { ring_sound(SOUND_COME_IN); }
void ShopRingSoundTrade(void) { ring_sound(SOUND_TRADE); }
void RingSoundEndIn(void) { ring_sound(SOUND_END_IN); }
void RingSoundEndOut(void) { ring_sound(SOUND_END_OUT); }
void RingSoundEnemyMarked(void) { ring_sound(SOUND_MARK_ENEMY); }

static bool held;                       /* not in a network game, which goes on while the pause menu is open */

void sound_hold(bool hold)
{
    held = hold;
    if (hold)
        atomic_store(&driver_held_known, false);
    send(hold ? ORDER_HOLD : ORDER_GO_ON, 0, 0, 0);
}

/* ---- the quick save ---- */

size_t sound_state_size(void) { return sizeof(Driver); }

static bool turn_track(Track *t, bool (*turn)(LinkWord *word))
{
    bool good = turn((LinkWord *)&t->next);

    for (int loop = 0; loop < LOOPS; loop++)
        good &= turn((LinkWord *)&t->loops[loop].start);
    return good;
}

/* All pointers of a driver, which lead into the game's data. */
static bool turn_links(Driver *d, bool (*turn)(LinkWord *word))
{
    bool good = turn((LinkWord *)&d->song_at);

    for (int v = 0; v < SOUND_VOICES; v++)
        good &= turn_track(&d->song[v], turn);
    for (int i = 0; i < EFFECT_TRACKS; i++)
        good &= turn_track(&d->effects[i], turn);
    return good;
}

/* In a file it can lie at any byte. */
static bool turn_links_in(void *state, bool (*turn)(LinkWord *word))
{
    static Driver d;
    bool good;

    memcpy(&d, state, sizeof d);
    good = turn_links(&d, turn);
    memcpy(state, &d, sizeof d);
    return good;
}

bool sound_state_save(void *to)
{
    if (!held || !atomic_load(&driver_held_known))
        return false;
    memcpy(to, &driver_held, sizeof driver_held);
    return turn_links_in(to, link_pack);
}

bool sound_state_good(void *state) { return turn_links_in(state, link_unpack); }

void sound_go_on_from(const void *state)
{
    enum { FULL = 0xFF };
    SoundMessage m = { MESSAGE_TAKE_UP, { 0, 0, 0, 0 } };

    if (state != NULL) {
        memcpy(&driver_to_take_up, state, sizeof driver_to_take_up);
        nshvc_music_send(&m, sizeof m);
        return;
    }
    send(ORDER_GO_ON, 0, 0, 0);         /* first: what is held would come back with it */
    send(ORDER_STOP_ALL, 0, 0, 0);
    if (song_now != NO_SONG)
        send(ORDER_SONG, (u8)song_now, song_now_echo, FULL);
}
