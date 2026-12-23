/*
 * driver.h: the sound driver, the music code the engine runs on the audio thread. Only audio/ includes this.
 *
 * It is steered by the orders of audio/sound.h and plays the eight tracks of a song and any number of effects, each track on a voice of its own.
 * The console had eight voices in all: an effect took one from the song, whose track went on unheard until the effect was over, and one that
 * found no voice was not heard. Here nothing an effect does reaches the song, and every effect is heard. A step comes every 4.5 ms; the song's clock and the effects' say
 * at which steps their tracks go on by a tick. Nothing here waits, locks or allocates, and only the audio thread
 * touches `driver`; the game reaches it by SoundMessage alone.
 */
#ifndef SOM_SOUND_DRIVER_H
#define SOM_SOUND_DRIVER_H

#include <stdatomic.h>

#include "nshvc/nshvc.h"
#include "audio/sound_data.h"
#include "data/data.h"

/* ---- messages from the game ---- */
typedef enum SoundMessageKind { MESSAGE_START, MESSAGE_ORDER, MESSAGE_TAKE_UP } SoundMessageKind;
typedef struct SoundMessage {
    SoundMessageKind kind;
    SoundOrder order;                   /* MESSAGE_ORDER: as sound_send() has it */
} SoundMessage;

/* the engine's samples, one for each of data.instruments; written by sound_init() before MESSAGE_START and never again */
extern nshvc_sample instrument_samples[INSTRUMENTS];

/* The one thing the game asks back: whether a song is heard that would have to fade out before another. */
extern atomic_bool song_can_fade;

/* ---- the driver's state ---- */

/* An effect has a slot: two tracks, of which most effects use one. No effect plays twice at a time, so with a slot for each and one for the
   driver's own sounds there always is a free one. */
enum { EFFECT_SLOTS = SOUND_EFFECTS + 1, SLOT_TRACKS = 2, EFFECT_TRACKS = EFFECT_SLOTS * SLOT_TRACKS };

/* The engine's voices: the song's eight, then three for each slot: one that is never used, and those of its two tracks. A voice's pitch can be
   bent by the sound of the one before it, and the one between keeps an effect from being bent by what is not its own. */
enum { SLOT_VOICES = SLOT_TRACKS + 1, VOICES = SOUND_VOICES + EFFECT_SLOTS * SLOT_VOICES };

enum {
    SOUND_TICKS_A_STEP = 9,             /* 4.5 ms at SOUND_TICKS_A_SECOND */
    FAST_TICKS_A_STEP = 4,              /* 2 ms: the original goes as fast as it can work a step out, about 2000 cycles
                                           of its 1.024 MHz for eight tracks */
    KEY_OFF_TICKS = 16,                 /* 8 ms before a song, for the voices to fall silent */
    TICKS_A_DELAY = 32,                 /* 16 ms, a step of the echo's delay */
    STEPS_A_FADE_STEP = 7,              /* the game's fades: 31.5 ms */
    LOOPS = 4,                          /* open in a track at a time, used in a ring */
    MIDDLE = 0x80,                      /* of a pan, and of the speed and pitch ratios */
    SYSTEM_SOUND = SOUND_EFFECTS,       /* in the place of an effect's number: one of the driver's own */
    NO_INSTRUMENT = 0xFF
};

/* The bytes of a track. Up to TRACK_COMMAND each is an event, whose length is its remainder by 15: a note, one of the
   octave's twelve; a tie, which goes on with the note; a rest. */
enum {
    NOTE_TIE = 0xB4, NOTE_REST = 0xC3, TRACK_COMMAND = 0xD2,
    /* those the look-ahead has to follow */
    COMMAND_END_LOOP = 0xF1, COMMAND_END = 0xF2, COMMAND_JUMP_ON_PASS = 0xF9, COMMAND_JUMP = 0xFA,
    COMMAND_JUMP_IF_ARMED = 0xFB, COMMAND_END_2 = 0xFE, COMMAND_END_3 = 0xFF
};

/* A level in 1/256 on its way to another. */
typedef struct Fade {
    u16 level;
    int step;                           /* added at every tick there is left */
    u8 left;
} Fade;

/* Where a vibrato or tremolo stands beside the note. Side and size are apart because a size of 0 has a side too: a
   swing to both sides turns over from it. */
typedef struct Swing {
    bool below;                         /* lower, or quieter */
    u8 size;                            /* 0 to 127 */
} Swing;

typedef enum SwingShape { SWING_BELOW, SWING_ABOVE, SWING_BOTH } SwingShape;

typedef struct Lfo {
    u8 depth;                           /* 0 to 63 */
    bool on;                            /* a depth of 0 with a shape swings by the least there is */
    SwingShape shape;
    u8 delay, delay_left;               /* ticks from the note to its first swing */
    u8 rate, timer;                     /* steps from one turn to the next; 0 is 256 */
    u8 growing;                         /* ways out still smaller than the depth: 3, a quarter; 2, a half; 1, three quarters */
    Swing swing;
} Lfo;

typedef struct PanLoop {
    bool on;
    u8 rate, timer;                     /* ticks one way takes; 0 is 256 */
    s16 step, level;                    /* 1/256 */
} PanLoop;

typedef struct Loop {
    const u8 *start;
    u8 left;                            /* times still to play it, 0 for ever */
} Loop;

typedef struct Track {
    bool effect;                        /* one of the effects' */
    u16 voice;                          /* the engine's, and its place in Driver.voices */
    bool playing;
    bool held;                          /* playing before the sounds were held */
    bool jump_armed;                    /* it takes the next jump that waits for the game */

    const u8 *next;                     /* its next byte */
    u8 wait;                            /* ticks to its next event */
    bool tied;                          /* the next event goes on with this note */
    Loop loops[LOOPS];
    u8 loop;                            /* the one in use */
    u8 passes;                          /* counted for the jumps of one pass; a new song does not set them back */

    u8 octave;
    s8 transpose;
    u8 detune;                          /* added to the upper byte of the instrument's tuning, where it wraps */
    u8 instrument;
    u16 tuning;
    SoundEnvelope envelope;

    u8 note;                            /* in semitones */
    u16 pitch;                          /* as the engine takes it, without vibrato */
    s8 slide_way;                       /* semitones the next note slides by */
    u16 slide_ticks;                    /* 1 to 256; 0 when one is over */
    int slide_step;                     /* 0: no slide */

    Fade volume, pan;                   /* a whole is the upper byte: 0 to 255; a pan from left to right */
    PanLoop pan_loop;
    Lfo vibrato, tremolo;
    s16 vibrato_pitch;                  /* what the vibrato adds to the pitch */
    Swing tremolo_level;                /* what the tremolo does to the volume */

    bool echo, noise, pitch_mod;        /* what it asks for */
} Track;

/* A voice. */
typedef struct Voice {
    bool key_on, key_off;               /* due at the next step */
    bool volume_changed, pitch_changed; /* to be worked out again */
    bool muted;
    bool echo, noise, pitch_mod;        /* as its track last asked for them */
    u8 instrument;                      /* what the engine was given last */
    SoundEnvelope envelope;
} Voice;

/* What stands between a song's order and its first note. Until that is over no other order is taken. */
typedef enum SongStart {
    SONG_GOES_ON,                       /* nothing: it plays, or there is none */
    SONG_FADES_OUT,                     /* the old song has to fade out first */
    SONG_KEYS_OFF,                      /* the voices have been let go and fall silent; all stands still */
    SONG_ECHO_CLEARS                    /* the old echo runs out of its buffer; the same */
} SongStart;

typedef struct Driver {
    bool ready;
    u8 ticks;                           /* of the engine, to the next step */

    Track song[SOUND_VOICES], effects[EFFECT_TRACKS];
    int slot_effects[EFFECT_SLOTS];     /* the effect each slot plays or played last, or SYSTEM_SOUND */
    int slots;                          /* those used so far: the lowest free one is taken, so they are few */
    Voice voices[VOICES];

    const u8 *song_at;                  /* where the song's links count from */
    SongStart start;
    SoundOrder due;                     /* the song that comes */
    int start_ticks;                    /* SONG_KEYS_OFF, SONG_ECHO_CLEARS: how long yet, in the engine's ticks */
    EchoSetting echo;

    Fade tempo;                         /* the song's; the upper byte is what its clock gains at a step */
    u8 song_clock, effect_clock;        /* one that passes 255 is a tick */
    u8 song_volume;                     /* the song's own */
    u8 full_volume_instrument;          /* the one that leaves out */
    u8 song_noise_rate, effect_noise_rate;
    bool effect_noise;                  /* an effect plays noise: the one rate there is, is the effects' */
    u8 noise_rate;                      /* that one */

    u8 fade_steps;                      /* to the next step of the game's fades */
    Fade music_volume, speed_ratio, pitch_ratio;    /* the game's, over all music */
    bool mono, sides_changed, fast;
} Driver;
extern Driver driver;

/* For the quick save. Whenever the sounds are held, the driver leaves a copy of itself as it stands then and says so. MESSAGE_TAKE_UP makes it
   go on from another one, which was held too: it sounds with the order to go on. The game writes that one before the message. */
extern Driver driver_held, driver_to_take_up;
extern atomic_bool driver_held_known;

/* ---- the parts ---- */

/* driver.c: the step, the clocks and the orders */
bool song_plays(void);                              /* any track of it */

/* songs.c: starting a song, with its echo, and the game's fades over it */
void PlaySong(SoundOrder order);                    /* at once, or when the old one has faded out */
void song_begin(void);                              /* driver.due: the old one is out */
void song_start_next(void);                         /* start_ticks have passed */
void ResetTrack(Track *t, const u8 *start);
void SetMusicVolume(u8 time_and_volume);
void SetTempoScale(u8 time_and_ratio);
void SetPitchScale(u8 time_and_ratio);
void StepSoundFades(void);

/* effects.c */
void PlayEffect(u8 effect, u8 time_and_again, u8 sides);
void PlaySystemSound(u8 number);

/* tracks.c: reading a track */
void StepTrack(Track *t);                           /* its next event */

/* track_commands.c: the commands in a track, TRACK_COMMAND to 0xFF */
bool RunTrackCommand(Track *t, u8 command);         /* t->next stands behind it; true when it ended the track */
int track_command_length(u8 command);               /* the bytes behind it */
const u8 *track_link(const u8 *at);                 /* where the link at `at`, in the song, leads to */
void SetInstrument(Track *t, u8 instrument);

/* voices.c: what a voice sounds like */
u16 WorkOutPitch(const Track *t, u8 note);          /* a note's, as the instrument is tuned */
void WriteInstrument(const Track *t);
void WriteEnvelope(const Track *t);
void StepTrackFades(Track *t);
void UpdateVoice(Track *t);

/* How many of the effects' tracks, and of all voices, have been used so far. */
static inline int effect_tracks(void) { return driver.slots * SLOT_TRACKS; }
static inline int voices_used(void) { return SOUND_VOICES + driver.slots * SLOT_VOICES; }

/* The step that goes from one level to another in so many ticks, 1 or more; rounded towards 0. */
static inline int fade_step(int from, int to, int ticks) { return (to - from) * 256 / ticks; }

static inline u8 fade_whole(const Fade *f) { return (u8)(f->level >> 8); }

/* A new whole; the 256ths stay, as in the original. */
static inline void fade_set_whole(Fade *f, u8 whole) { f->level = (u16)(whole << 8 | (f->level & 0xFF)); }

/* One tick of it, if any is left; true when the whole changed. */
static inline bool fade_tick(Fade *f)
{
    u8 before = fade_whole(f);

    if (f->left == 0)
        return false;
    f->left--;
    f->level = (u16)(f->level + f->step);
    return fade_whole(f) != before;
}

#endif
