/*
 * sound_data.h: the shapes of the sound's data: songs, effects, instruments, echoes.
 *
 * Sequences are bytes, read by audio/driver/tracks.c: notes, ties, rests and commands. Those of the songs lie in
 * SET_SONGS, each song a block of its own whose links count from the block's start; those of the effects in SET_EFFECTS,
 * whose links count from the start of the set. The instrument a sequence names is its number in data.instruments.
 */
#ifndef SOM_SOUND_DATA_H
#define SOM_SOUND_DATA_H

#include "system/types.h"

enum {
    SONGS = 64, SOUND_EFFECTS = 256, SYSTEM_SOUNDS = 3,
    INSTRUMENTS = 44,                   /* 0 to 10 the effects', then the songs' 33 */
    ECHO_SETTINGS = 16, ECHO_FILTERS = 4, ECHO_FILTER_TAPS = 8,
    READY_SOUND_ORDERS = 16,
    OCTAVE_NOTES = 12, NOTE_LENGTHS = 15,
    SOUND_VOICES = 8
};

/* An envelope as the engine takes it: 0 to 15, 0 to 7, 0 to 7, 0 to 31. */
typedef struct SoundEnvelope { u8 attack, decay, sustain_level, sustain_rate; } SoundEnvelope;

/* An instrument plays one sample, in the packed form the engine takes: data.sample_places, by the same number. */
typedef struct Instrument {
    u16le sample_bytes, sample_loop;    /* its length; where it goes back to, from its own start: at its end or past it for one
                                           that is played once */
    u16le tuning;                       /* a fraction the semitone's pitch is multiplied by; one below a half
                                           counts as one more */
    SoundEnvelope envelope;
} Instrument;

/* A song's block is data.song_places, by its number. */
typedef struct Song {
    u16le tracks[SOUND_VOICES];         /* where each track begins in the block; NO_LINK: the song has no such track */
} Song;

/* An effect plays on one voice, or on two side by side. NO_LINK: no such sequence; both: no such effect. */
typedef struct SoundEffect { u16le lower, upper; } SoundEffect;

typedef struct EchoSetting {
    u8 delay;                           /* in steps of 16 ms */
    s8 volume, feedback;
    u8 filter;
} EchoSetting;

typedef struct EchoFilter { s8 taps[ECHO_FILTER_TAPS]; } EchoFilter;

/* An order to the sound as the game's scripts have it (audio/sound.h). */
typedef struct SoundOrder { u8 order, first, second, third; } SoundOrder;

#endif
