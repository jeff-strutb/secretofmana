/* sound.c: the sound: SET_SONGS, SET_EFFECTS, SET_SAMPLES and the tables of the songs, the effects and the instruments.
 *
 * A song lies in the cartridge as it is sent to the sound processor: eight addresses of tracks and one that stands for no track,
 * all counted from the address it was written for, then the sequences. Its instruments are numbers from 32 up, places in a
 * list of its own; here they become numbers in the table of all instruments, and the addresses offsets in the song. Six songs
 * have the same sequences with other lists, so each song gets a block of its own, under an address made up for it. */
#include "convert.h"

#include <string.h>

enum { SONGS = 64, SONG_SAMPLES = 16, TRACKS = 8, FIXED = 11, SAMPLES = 33, FIRST_SONG_INSTRUMENT = 32, LOOPS = 4, SONG_HEAD = 20 };

/* The cartridge, the same in both versions. */
#define SONG_SOURCES ((Place)0xC33D39)          /* three bytes for each song: a length word, then the block */
#define SONG_LISTS ((Place)0xC33F22)            /* sixteen words for each: samples, counted from 1; 0 ends */
#define SAMPLE_SOURCES ((Place)0xC33DF9)        /* three bytes for each sample: a length word, then its blocks of nine bytes */
#define SAMPLE_LOOPS ((Place)0xC33E5C)          /* a word for each, from its start */
#define SAMPLE_TUNINGS ((Place)0xC33E9E)        /* two bytes for each, the upper first */
#define SAMPLE_ENVELOPES ((Place)0xC33EE0)      /* two bytes for each */
#define FIXED_DATA ((Place)0xC31AE4)            /* the samples that are always there, which begin at $4800 for the sound processor */
#define FIXED_END ((Place)0xC320D5)
#define FIXED_DIRECTORY ((Place)0xC320D7)       /* start and loop for each, as the sound processor's addresses */
#define FIXED_ENVELOPES ((Place)0xC32105)
#define FIXED_TUNINGS ((Place)0xC3211F)
#define EFFECTS_BLOCK ((Place)0xC32139)         /* begins at $2C00 for the sound processor: two addresses for each effect, the sequences */
#define EFFECT_SEQUENCES ((Place)0xC32539)
#define EFFECTS_END ((Place)0xC33D39)
#define SYSTEM_SOUNDS_END ((Place)0xC31AD6)
enum { FIXED_AT = 0x4800, EFFECTS_AT = 0x2C00 };
static const Place system_sounds[] = { 0xC31AA5, 0xC31AB4, 0xC31AC4 };

enum {
    COMMAND = 0xD2,                             /* the first command; below it notes, ties and rests */
    TIE = 0xB4, INSTRUMENT = 0xEA, START_LOOP = 0xF0, END_LOOP = 0xF1, END = 0xF2, FIRST_OF_SONGS = 0xF3,
    JUMP_ON_PASS = 0xF9, JUMP = 0xFA, JUMP_IF_ARMED = 0xFB, CLEAR_PASSES = 0xFC, FULL_VOLUME = 0xFD, LAST_ENDS = 0xFE
};
static bool ends(unsigned code) { return code == END || code >= LAST_ENDS; }

/* The bytes behind each command. */
static const uint8_t lengths[] = { 1, 2, 1, 2, 2, 3, 0, 3, 0, 2, 0, 1, 0, 0, 0, 0, 0, 0, 1, 0, 0, 1, 1,
                                   1, 1, 1, 1, 1, 1, 0, 1, 0, 0, 1, 2, 1, 2, 2, 1, 3, 2, 2, 0, 1, 0, 0 };

/* ---- songs ---- */

typedef struct Song {
    int number;
    uint8_t *data, *changed;                    /* the block in the native form; which of its bytes are done */
    const uint8_t *block;                       /* as it was */
    size_t size;
    unsigned base;
    int samples[SONG_SAMPLES], sample_count;    /* its instruments, as numbers in the table of all */
} Song;

/* Where in a track one is, and all that what comes next depends on. */
typedef struct State {
    int at, depth, passes, ready;               /* passes -1: not counted yet */
    struct { int begin, left; } loops[LOOPS];   /* begin -1: none */
} State;

static unsigned pair(const uint8_t *data, size_t at) { return data[at] | (unsigned)data[at + 1] << 8; }
static size_t song_place(const Song *song, unsigned address) { return SONG_HEAD + ((address - song->base) & 0xFFFF); }

static void change(Song *song, size_t at, unsigned value)
{
    if (song->changed[at] && song->data[at] != value)
        stop("song %d: a byte read in two ways at %04zX", song->number, at);
    song->changed[at] = 1;
    song->data[at] = (uint8_t)value;
}

static unsigned instrument(const Song *song, unsigned number, bool alone, int at)
{
    const int place = (int)number - FIRST_SONG_INSTRUMENT;
    int same = 0;

    if (place < 0 || place >= song->sample_count)
        stop("song %d: an instrument the song does not have at %04X", song->number, (unsigned)at);
    /* Two entries of a list can be the same sample; the one kept at full volume may not be, as both would be meant then. */
    for (int i = 0; i < song->sample_count; i++)
        same += song->samples[i] == song->samples[place];
    if (alone && same != 1)
        stop("song %d: an instrument at full volume that is there twice at %04X", song->number, (unsigned)at);
    return (unsigned)song->samples[place];
}

enum { MOST_STATES = 1 << 16, MOST_BRANCHES = 1024 };
typedef struct Playing {
    State seen[MOST_STATES], todo[MOST_BRANCHES];
    int seen_count, todo_count;
    int by_place[0x10000], before[MOST_STATES]; /* the states seen at each place, as chains */
} Playing;

static bool seen_before(const Song *song, Playing *playing, const State *now)
{
    for (int i = playing->by_place[now->at]; i != 0; i = playing->before[i - 1])
        if (memcmp(&playing->seen[i - 1], now, sizeof *now) == 0)
            return true;
    if (playing->seen_count == MOST_STATES)
        stop("song %d: a track without an end", song->number);
    playing->seen[playing->seen_count] = *now;
    playing->before[playing->seen_count] = playing->by_place[now->at];
    playing->by_place[now->at] = ++playing->seen_count;
    return false;
}

/* Goes on from a place in a track as the driver does, until the track ends or comes round to where it was with the same loops. */
static void play_on(Song *song, Playing *playing, State now)
{
    for (;;) {
        if ((size_t)now.at >= song->size)
            stop("song %d: a track runs out of the song", song->number);

        const unsigned code = song->block[now.at];
        if (code < COMMAND) {
            if (code < TIE && !now.ready)
                stop("song %d: a note before an instrument at %04X", song->number, (unsigned)now.at);
            now.at++;
            continue;
        }
        if (ends(code))
            return;

        const int first = now.at + 1;
        int after = first + lengths[code - COMMAND];
        if ((size_t)after > song->size)
            stop("song %d: a command runs out of the song at %04X", song->number, (unsigned)now.at);
        if ((code == END_LOOP || (code >= JUMP_ON_PASS && code <= JUMP_IF_ARMED)) && seen_before(song, playing, &now))
            return;

        if (code == INSTRUMENT || code == FULL_VOLUME) {
            change(song, (size_t)first, instrument(song, song->block[first], code == FULL_VOLUME, now.at));
            now.ready |= code == INSTRUMENT;
        } else if (code == START_LOOP) {
            now.depth = (now.depth + 1) % LOOPS;
            now.loops[now.depth].begin = after;
            now.loops[now.depth].left = song->block[first] ? (song->block[first] + 1) & 0xFF : 0;
        } else if (code == END_LOOP) {
            const int begin = now.loops[now.depth].begin, left = now.loops[now.depth].left;

            if (begin < 0)
                stop("song %d: a loop ends that was not begun at %04X", song->number, (unsigned)now.at);
            if (left == 1) {
                now.depth = (now.depth + LOOPS - 1) % LOOPS;
            } else {
                now.loops[now.depth].left = left ? left - 1 : 0;
                after = begin;
            }
        } else if (code == CLEAR_PASSES) {
            now.passes = 0;
        } else if (code >= JUMP_ON_PASS && code <= JUMP_IF_ARMED) {
            const size_t link = (size_t)after - 2, to = song_place(song, pair(song->block, link));

            if (to >= song->size)
                stop("song %d: a jump out of the song at %04X", song->number, (unsigned)now.at);
            change(song, link, to & 0xFF);
            change(song, link + 1, (unsigned)(to >> 8));
            if (code == JUMP) {
                after = (int)to;
            } else if (code == JUMP_IF_ARMED) {
                if (playing->todo_count == MOST_BRANCHES)
                    stop("song %d: a track with too many ways", song->number);
                playing->todo[playing->todo_count] = now;
                playing->todo[playing->todo_count++].at = (int)to;
            } else {
                if (now.passes < 0)
                    stop("song %d: a jump on a pass before they are counted at %04X", song->number, (unsigned)now.at);
                now.passes = (now.passes + 1) & 0xFF;
                if (now.passes == song->block[first])
                    after = (int)to;
            }
        }
        now.at = after;
    }
}

static void play(Song *song, Playing *playing, size_t start)
{
    State begin = { .at = (int)start, .passes = -1 };

    for (int i = 0; i < LOOPS; i++)
        begin.loops[i].begin = -1;
    memset(playing->by_place, 0, sizeof playing->by_place);
    playing->seen_count = 0;
    playing->todo[0] = begin;
    playing->todo_count = 1;
    while (playing->todo_count > 0)
        play_on(song, playing, playing->todo[--playing->todo_count]);
}

static void songs(const Source *rom)
{
    Part *blocks = out_set("SONGS", NULL), *table = out_table("songs", 2 * TRACKS), *places = out_table("song_places", 4);
    Playing *playing = keep(sizeof *playing);

    for (int number = 0; number < SONGS; number++) {
        const Place source = u24_at(rom, SONG_SOURCES + 3 * number), at = 0x1000000 | (Place)number << 16;
        Song song = { .number = number, .size = u16_at(rom, source) };
        Bytes tracks = { 0 };

        if (song.size < SONG_HEAD)
            stop("song %d is no song", number);
        for (; song.sample_count < SONG_SAMPLES; song.sample_count++) {
            unsigned entry = u16_at(rom, SONG_LISTS + 2 * (number * SONG_SAMPLES + song.sample_count));

            if (entry == 0)
                break;
            if (entry > SAMPLES)
                stop("song %d lists a sample that is not there", number);
            song.samples[song.sample_count] = FIXED + (int)entry - 1;
        }
        song.block = bytes_at(rom, source + 2, (int64_t)song.size);
        song.data = keep(song.size);
        song.changed = keep(song.size);
        memcpy(song.data, song.block, song.size);
        song.base = pair(song.block, 0);
        for (int track = 0; track < TRACKS; track++) {
            unsigned address = pair(song.block, (size_t)(2 + 2 * track));

            if (address == pair(song.block, 2 + 2 * TRACKS)) {
                put16(&tracks, 0xFFFF);
                continue;
            }
            put16(&tracks, (unsigned)song_place(&song, address));
            play(&song, playing, song_place(&song, address));
        }
        set_add(blocks, song.data, song.size, at);
        table_add(table, tracks.data, tracks.count);
        add_wide_link(places, at, "SONGS");
    }
}

/* ---- effects ---- */

/* One sequence, to its end. An effect has loops, but no jumps and nothing that is a song's. */
static void effect(const Source *rom, Part *s, Place at)
{
    int loops = 0;

    for (;;) {
        const unsigned code = u8_at(rom, at);

        if (code < COMMAND) {
            plain(s, at++, 1);
            continue;
        }
        plain(s, at, 1 + lengths[code - COMMAND]);
        if (ends(code))
            return;
        if (code >= FIRST_OF_SONGS)
            stop("a song's command in an effect at %06llX", (unsigned long long)at);
        if (code == INSTRUMENT && u8_at(rom, at + 1) >= FIXED)
            stop("an effect with an instrument of the songs at %06llX", (unsigned long long)at);
        loops += (code == START_LOOP) - (code == END_LOOP);
        if (loops < 0 || loops > LOOPS)
            stop("loops that do not fit at %06llX", (unsigned long long)at);
        at += 1 + lengths[code - COMMAND];
    }
}

static void effects(const Source *rom)
{
    Part *sequences = out_set("EFFECTS", effect), *table = out_table("sound_effects", 4), *own = out_table("system_sounds", 2);

    set_stretch(sequences, EFFECT_SEQUENCES, EFFECTS_END);
    set_stretch(sequences, system_sounds[0], SYSTEM_SOUNDS_END);
    for (int i = 0; i < 2 * table_count(table); i++) {
        unsigned address = u16_at(rom, EFFECTS_BLOCK + 2 * i);

        /* the driver looks at the upper byte alone */
        add_link(table, address >> 8 ? EFFECTS_BLOCK + address - EFFECTS_AT : NOWHERE, "EFFECTS");
    }
    for (int i = 0; i < COUNT(system_sounds); i++)
        add_link(own, system_sounds[i], "EFFECTS");
}

/* ---- instruments ---- */

static void add_instrument(const Source *rom, Part *table, int size, int loop, Place tuning, Place envelope)
{
    const unsigned first = u8_at(rom, envelope), second = u8_at(rom, envelope + 1);
    Bytes made = { 0 };

    if (size <= 0 || size % 9 || loop < 0 || loop % 9)
        stop("a sample of %d bytes with its loop at %d", size, loop);
    if (!(first & 0x80))
        stop("an envelope that is off at %06llX", (unsigned long long)envelope);
    put16(&made, (unsigned)size);
    put16(&made, (unsigned)loop);
    put_bytes(&made, (uint8_t[]){ (uint8_t)u8_at(rom, tuning + 1), (uint8_t)u8_at(rom, tuning), first & 15, first >> 4 & 7,
                                  (uint8_t)(second >> 5), second & 31 }, 6);
    table_add(table, made.data, made.count);
}

static void instruments(const Source *rom)
{
    Part *samples = out_set("SAMPLES", NULL), *table = out_table("instruments", 10), *places = out_table("sample_places", 4);

    set_stretch(samples, FIXED_DATA, FIXED_END);
    for (int i = 0; i < FIXED; i++) {
        const int start = (int)u16_at(rom, FIXED_DIRECTORY + 4 * i), loop = (int)u16_at(rom, FIXED_DIRECTORY + 4 * i + 2);
        const int end = i + 1 < FIXED ? (int)u16_at(rom, FIXED_DIRECTORY + 4 * i + 4) : FIXED_AT + (int)(FIXED_END - FIXED_DATA);

        add_instrument(rom, table, end - start, loop - start, FIXED_TUNINGS + 2 * i, FIXED_ENVELOPES + 2 * i);
        add_wide_link(places, FIXED_DATA + start - FIXED_AT, "SAMPLES");
    }
    for (int i = 0; i < SAMPLES; i++) {
        const Place source = u24_at(rom, SAMPLE_SOURCES + 3 * i);
        const int size = (int)u16_at(rom, source);

        set_stretch(samples, source + 2, source + 2 + size);
        add_instrument(rom, table, size, (int)u16_at(rom, SAMPLE_LOOPS + 2 * i), SAMPLE_TUNINGS + 2 * i, SAMPLE_ENVELOPES + 2 * i);
        add_wide_link(places, source + 2, "SAMPLES");
    }
}

void walk_sound(const Source *rom)
{
    songs(rom);
    effects(rom);
    instruments(rom);
}
