/*
 * music.c: whether the music stays whole whatever else is heard. A program of its own: the sound driver with every song, once alone and once with
 * fifteen of the game's effects started every second, and a comparison of all the song's voices are told in every tick. Then all effects at once, of
 * which none may be missing. It has no engine and makes no sound.
 *
 *   cc -std=gnu11 -Wall -Wextra -g -fsanitize=address,undefined -DJP=0 -I native/som/src -I ../nativeshvc/include native/checks/music.c \
 *      native/som/src/audio/driver/[a-z]*.c native/som/src/data/data.c native/som/src/system/print.c -o build/music && build/music native/som/assets/game.dat
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "audio/driver/driver.h"
#include "audio/sound.h"

enum {
    ENGINE_VOICES = VOICES, SECONDS = 60, TICKS = SECONDS * SOUND_TICKS_A_SECOND, BETWEEN_EFFECTS = SOUND_TICKS_A_SECOND / 15,
    ORDER_SONG = 0x01, ORDER_EFFECT = 0x02, ORDER_STOP_ALL = 0xF0, FULL = 0xFF, FIRST_SONG_INSTRUMENT = 11
};

/* ---- in the engine's place ---- */

typedef struct Told {
    u32 sample, on, off;
    u16 pitch;
    s8 left, right;
    u8 envelope[4], options;
} Told;
static Told told[ENGINE_VOICES];
static int song_notes, noise_rate, echo[4];
static SoundMessage waiting[16];
static int waiting_count;
static FILE *asset;

nshvc_asset nshvc_asset_open(const char *name) { (void)name; return (nshvc_asset){ .id = 1 }; }
uint32_t nshvc_asset_read(nshvc_asset a, void *to, uint32_t size) { (void)a; return (uint32_t)fread(to, 1, size, asset); }
void nshvc_asset_close(nshvc_asset a) { (void)a; }
void nshvc_voice_key_on(uint32_t v, nshvc_sample s)
{
    told[v].on++;
    told[v].sample = s.id;
    song_notes += s.id > FIRST_SONG_INSTRUMENT;
}
void nshvc_voice_key_off(uint32_t v) { told[v].off++; }
void nshvc_voice_sample(uint32_t v, nshvc_sample s) { told[v].sample = s.id; }
void nshvc_voice_pitch(uint32_t v, uint16_t pitch) { told[v].pitch = pitch; }
void nshvc_voice_volume(uint32_t v, int8_t left, int8_t right) { told[v].left = left; told[v].right = right; }
void nshvc_voice_adsr(uint32_t v, uint8_t a, uint8_t d, uint8_t l, uint8_t r) { memcpy(told[v].envelope, (u8[]){ a, d, l, r }, 4); }
void nshvc_voice_gain(uint32_t v, nshvc_gain_mode mode, uint8_t value) { memcpy(told[v].envelope, (u8[]){ 0xFF, (u8)mode, value, 0 }, 4); }
void nshvc_voice_options(uint32_t v, uint8_t noise, uint8_t with_echo, uint8_t bent) { told[v].options = (u8)(noise | with_echo << 1 | bent << 2); }
void nshvc_sound_volume(int8_t left, int8_t right) { (void)left; (void)right; }
void nshvc_sound_noise_rate(uint8_t rate) { noise_rate = rate; }
void nshvc_echo_writes(int on) { (void)on; }
void nshvc_echo(uint8_t delay, int8_t feedback, int8_t left, int8_t right, const int8_t taps[8])
{
    echo[0] = delay; echo[1] = feedback; echo[2] = left; echo[3] = right;
    (void)taps;
}
uint32_t nshvc_music_receive(void *to, uint32_t most)
{
    if (waiting_count == 0)
        return 0;
    memcpy(to, &waiting[0], most);
    memmove(waiting, waiting + 1, (size_t)--waiting_count * sizeof waiting[0]);
    return most;
}

/* ---- the plays ---- */

static void order(u8 number, u8 first, u8 second, u8 third)
{
    if (waiting_count < COUNT(waiting))
        waiting[waiting_count++] = (SoundMessage){ MESSAGE_ORDER, { number, first, second, third } };
}

typedef struct Heard { Told voices[SOUND_VOICES]; int echo[4], noise; } Heard;

static void play(int song, bool effects, Heard *heard)
{
    memset(told, 0, sizeof told);
    song_notes = 0;
    waiting_count = 0;
    waiting[waiting_count++] = (SoundMessage){ .kind = MESSAGE_START };
    order(ORDER_SONG, (u8)song, 0, FULL);
    srand(1);
    for (int t = 0; t < TICKS; t++) {
        if (effects && t % BETWEEN_EFFECTS == BETWEEN_EFFECTS - 1)
            order(ORDER_EFFECT, (u8)rand(), rand() & 1 ? 0x0F : 0, (u8)rand());
        sound_tick();
        memset(&heard[t], 0, sizeof heard[t]);
        memcpy(heard[t].voices, told, sizeof heard[t].voices);
        memcpy(heard[t].echo, echo, sizeof echo);
        for (int v = 0; v < SOUND_VOICES; v++)
            if (told[v].options & 1)
                heard[t].noise = 1 + noise_rate;
    }
}

/* Every effect there is, started in the same tick: how many of them do not play. */
static int effects_missing(void)
{
    int missing = 0, there = 0;

    waiting_count = 0;
    waiting[waiting_count++] = (SoundMessage){ .kind = MESSAGE_START };
    sound_tick();
    for (int e = 0; e < SOUND_EFFECTS; e++)
        PlayEffect((u8)e, 0, 0);
    for (int e = 0; e < SOUND_EFFECTS; e++) {
        const SoundEffect *links = &data.sound_effects[e];
        int wanted = (links->lower != NO_LINK) + (links->upper != NO_LINK), plays = 0;

        for (int i = 0; i < effect_tracks(); i++)
            plays += driver.slot_effects[i / SLOT_TRACKS] == e && driver.effects[i].playing;
        there += wanted != 0;
        missing += plays != wanted;
    }
    printf("%d effects at once, %d of them missing\n", there, missing);
    return missing;
}

int main(int argc, char **argv)
{
    Heard *alone = malloc(TICKS * sizeof *alone), *among = malloc(TICKS * sizeof *among);
    int all = 0, all_lost = 0, wrong = 0;

    if (argc != 2 || alone == NULL || among == NULL || (asset = fopen(argv[1], "rb")) == NULL) {
        fprintf(stderr, "music GAME.DAT\n");
        return 2;
    }
    data_load();
    for (int i = 0; i < INSTRUMENTS; i++)
        instrument_samples[i].id = (u32)i + 1;
    for (int song = 0; song < SONGS; song++) {
        int notes, noise = 0, differ = 0, first = -1;

        play(song, false, alone);
        notes = song_notes;
        play(song, true, among);
        for (int t = 0; t < TICKS; t++) {
            noise += alone[t].noise != 0;
            if (memcmp(&alone[t], &among[t], sizeof alone[t]) != 0) {
                if (differ++ == 0)
                    first = t;
            }
        }
        all += notes;
        all_lost += notes - song_notes;
        wrong += differ != 0;
        printf("song %2d: %5d notes, %5d lost; %3d%% of the time not as alone, first at %.2f s%s\n", song, notes, notes - song_notes,
               differ * 100 / TICKS, first / (double)SOUND_TICKS_A_SECOND, noise ? "; it plays noise" : "");
    }
    printf("%d of %d notes lost; %d of %d songs changed by the effects\n", all_lost, all, wrong, SONGS);
    return effects_missing() != 0 || wrong != 0;
}
