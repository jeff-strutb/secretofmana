/* plus_data.c: see plus_data.h. */
#include "plus/plus_data.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "data/data.h"
#include "input/told.h"
#include "menu/text_lines.h"
#include "pause/letters.h"
#include "plus/art.h"
#include "plus/data_work.h"

static u32 applied[PLUS_WORDS];                 /* the features the copies were made for; none at first, as they are */

/* ---- room in the sets ---- */

static u32 used[2][DATA_SETS];                  /* of what is behind each set, by language */

u8 *plus_take_room(bool in_japanese, DataSet set, u32 bytes, u32 *offset)
{
    u32 size;
    u8 *start = data_copy(in_japanese, DATA_TABLES + set, &size);

    *offset = size + used[in_japanese][set];
    used[in_japanese][set] += bytes;
    if (*offset + bytes > size + DATA_SET_ROOM) {
        fprintf(stderr, "\"New Game +\" adds too much to set %d\n", set);
        exit(1);
    }
    return start + *offset;
}

static bool there_is(int language)
{
    u32 size;

    return data_copy(language, 0, &size) != NULL;
}

/* ---- animations ---- */

typedef struct ScriptRow { const u8 *steps; u32 bytes; } ScriptRow;
static const ScriptRow script_rows[PLUS_SCRIPTS] = {
#define SCRIPT(name, ...) { (const u8[]){ __VA_ARGS__ }, sizeof((const u8[]){ __VA_ARGS__ }) },
#include "plus/scripts.inc"
#undef SCRIPT
};
static u16 script_places[PLUS_SCRIPTS];         /* in SET_OBJECT_ANIMATIONS, the same whatever holds */

static void put_scripts(void)
{
    for (int i = 0; i < PLUS_SCRIPTS; i++) {
        u32 offset;

        memcpy(plus_take_room(false, SET_OBJECT_ANIMATIONS, script_rows[i].bytes, &offset), script_rows[i].steps, script_rows[i].bytes);
        script_places[i] = (u16)offset;
    }
}

const u8 *plus_script(PlusScript script) { return data_at(SET_OBJECT_ANIMATIONS, script_places[script]); }

/* Animations of the heroes that are done by others now. */
static void put_blocking(void)
{
    enum { BLOCKS = 0x11, TURNS_AWAY = 0x12, LEAPS = 0x13, WAYS = 3, UP = 0, DOWN = 1, SIDE = 2, BOY_KIND = 0x80 };
    static const struct { u8 animation, way, script; } now[] = {
        { BLOCKS, UP, SCRIPT_BLOCK_UP }, { BLOCKS, DOWN, SCRIPT_BLOCK_DOWN }, { BLOCKS, SIDE, SCRIPT_BLOCK_SIDE },
        { TURNS_AWAY, UP, SCRIPT_PARRY_UP }, { TURNS_AWAY, DOWN, SCRIPT_PARRY_DOWN },
        { LEAPS, UP, SCRIPT_LEAP_AWAY_UP }, { LEAPS, DOWN, SCRIPT_LEAP_AWAY_DOWN }, { LEAPS, SIDE, SCRIPT_LEAP_AWAY_SIDE }
    };
    u32 size;
    const ObjectKind *kinds = (const ObjectKind *)(const void *)data_copy(false, DATA_TABLE_PART(object_kinds), &size);
    u8 *set = data_copy(false, DATA_SET_PART(OBJECT_ANIMATIONS), &size);

    for (int hero = 0; hero < 3 && plus(PLUS_MANUAL_BLOCK); hero++) {
        u16le *links = (u16le *)(void *)(set + kinds[BOY_KIND + hero].animation_list);

        for (int i = 0; i < COUNT(now); i++)
            links[now[i].animation * WAYS + now[i].way] = script_places[now[i].script];
    }
}

/* ---- numbers: of the American copy, and of two tables that each language has ---- */

typedef struct NumberRow {
    PlusFeature feature;
    u16 part, bytes, step, times;
    u32 at;
    const u8 *now;
} NumberRow;
#define TABLE(name) DATA_TABLE_PART(name)
#define SET(name) DATA_SET_PART(name)
static const NumberRow number_rows[] = {
#define NUMBERS_EACH(name, part, at, step, times, ...) \
    { PLUS_##name, part, sizeof((const u8[]){ __VA_ARGS__ }), step, times, at, (const u8[]){ __VA_ARGS__ } },
#define NUMBERS(name, part, at, ...) NUMBERS_EACH(name, part, at, 0, 1, __VA_ARGS__)
#include "plus/repairs.inc"
#include "plus/data_rows.inc"
#undef NUMBERS
#undef NUMBERS_EACH
};
#undef TABLE
#undef SET

/* Those that put mistakes right, or all others. */
static void put_numbers(bool repairs)
{
    for (int i = 0; i < COUNT(number_rows); i++) {
        const NumberRow *row = &number_rows[i];
        u32 size;

        if ((row->feature == PLUS_REPAIRS) != repairs)
            continue;
        for (int n = 0; n < row->times && plus(row->feature); n++) {
            memcpy(data_copy(false, row->part, &size) + row->at + n * row->step, row->now, row->bytes);
            if ((row->part == DATA_TABLE_PART(ring_icon_colors) || row->part == DATA_TABLE_PART(menu_colors)) && there_is(1))
                memcpy(data_copy(true, row->part, &size) + row->at + n * row->step, row->now, row->bytes);
        }
    }
}

/* ---- words ---- */

typedef struct WordRow {
    PlusFeature feature;
    u16 table, number;                          /* a table of places in SET_NAMES, SET_PLACE_NAMES or SET_BATTLE_TEXTS */
    const char *words[2];
} WordRow;
static const WordRow word_rows[] = {
#define WORDS(name, table, number, english, in_japanese) { PLUS_##name, DATA_TABLE_PART(table), number, { english, in_japanese } },
#include "plus/words.inc"
#undef WORDS
};

/* Hexadecimal bytes between braces, with blanks as they please, are the game's own codes and orders. */
static int put_codes(const char **s, u8 *to)
{
    int bytes = 0;

    for ((*s)++; **s != '}';) {
        char *end;
        long byte = strtol(*s, &end, 16);

        if (end == *s) {
            fprintf(stderr, "a text of \"New Game +\" has no number at %s\n", *s);
            exit(1);
        }
        to[bytes++] = (u8)byte;
        *s = end + strspn(end, " ");
    }
    (*s)++;
    return bytes;
}

/* A text in the game's codes, with a 0 behind it; returns how many bytes. */
static int encode(bool in_japanese, const char *s, u8 *to)
{
    int bytes = 0;

    while (*s != 0) {
        if (*s == '{') {
            bytes += put_codes(&s, to + bytes);
        } else if (*s == '\n') {
            to[bytes++] = MENU_CODE_LINE_END;
            s++;
        } else {
            bytes += letter_codes_in(in_japanese, &s, to + bytes);
        }
    }
    to[bytes++] = 0;
    return bytes;
}

enum { TEXT_MOST = 1024 };

/* Puts a text behind a set; returns its place there. */
static u32 add_text(bool in_japanese, DataSet set, const char *words)
{
    u8 codes[TEXT_MOST];
    int bytes = strlen(words) < TEXT_MOST ? encode(in_japanese, words, codes) : 0;
    u32 offset;

    memcpy(plus_take_room(in_japanese, set, (u32)bytes, &offset), codes, (size_t)bytes);
    return offset;
}

static void put_words(int language)
{
    for (int i = 0; i < COUNT(word_rows); i++) {
        const WordRow *row = &word_rows[i];
        u32 size;

        if (plus(row->feature)) {
            DataSet set = row->table == DATA_TABLE_PART(place_name_pointers) ? SET_PLACE_NAMES
                        : row->table == DATA_TABLE_PART(enemy_attack_texts) ? SET_BATTLE_TEXTS : SET_NAMES;

            ((u16le *)(void *)data_copy(language, row->table, &size))[row->number] = (u16)add_text(language, set, row->words[language]);
        }
    }
}

/* ---- events ---- */

typedef struct EventRow {
    PlusFeature feature;
    u16 number;
    bool by_touch;                      /* only when the first player has no buttons */
    const char *told[2];
} EventRow;
static const EventRow event_rows[] = {
#define EVENT(name, number, ...) { PLUS_##name, number, false, { __VA_ARGS__ } },
#define EVENT_BY_TOUCH(name, number, ...) { PLUS_##name, number, true, { __VA_ARGS__ } },
#include "plus/events.inc"
#undef EVENT
#undef EVENT_BY_TOUCH
};
static u16 event_places[2][COUNT(event_rows)];          /* in SET_EVENTS_SECOND, 0: as it was */

static void put_events(int language)
{
    for (int i = 0; i < COUNT(event_rows); i++)
        event_places[language][i] = plus(event_rows[i].feature)
            ? (u16)add_text(language, SET_EVENTS_SECOND, event_rows[i].told[language]) : 0;
}

/* The last one counts, as with numbers and words: one feature may change what another has. */
const u8 *plus_event(bool in_japanese, int number)
{
    const bool language = in_japanese && there_is(1);

    for (int i = COUNT(event_rows) - 1; i >= 0; i--)
        if (event_rows[i].number == number && event_places[language][i] != 0 && (!event_rows[i].by_touch || told_flag(0, TOLD_BY_TOUCH)))
            return data_of_version(language, SET_EVENTS_SECOND, event_places[language][i]);
    return NULL;
}

/* ---- all of it ---- */

void plus_data_update(void)
{
    if (memcmp(applied, plus_held(), sizeof applied) == 0)
        return;
    memcpy(applied, plus_held(), sizeof applied);
    data_copy_anew();
    memset(used, 0, sizeof used);
    put_numbers(true);
    plus_put_art();
    put_scripts();
    plus_leave_spells();
    put_numbers(false);
    plus_put_spells();
    plus_put_items();
    plus_put_objects();
    put_blocking();
    for (int language = 0; language < 2 && there_is(language); language++) {
        plus_leave_spell_names(language);
        put_words(language);
        plus_put_spell_names(language);
        put_events(language);
    }
    data_use_copies(true);
}
