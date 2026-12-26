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
    if (*offset + bytes > size + data_room(DATA_TABLES + set)) {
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
    const char *words[2];                       /* NULL: as they were */
} WordRow;
static const WordRow word_rows[] = {
#define RENAMED(table, number, english) { PLUS_UNCENSORED, DATA_TABLE_PART(table), number, { english, NULL } },
#define CUT(number, at, bytes, english)
#include "plus/uncensored.inc"
#undef RENAMED
#undef CUT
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

        if (plus(row->feature) && row->words[language] != NULL) {
            const bool of_battle = row->table == DATA_TABLE_PART(enemy_attack_texts) || row->table == DATA_TABLE_PART(trap_texts);
            DataSet set = row->table == DATA_TABLE_PART(place_name_pointers) ? SET_PLACE_NAMES : of_battle ? SET_BATTLE_TEXTS : SET_NAMES;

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

/* ---- what was censored in the American events ---- */

typedef struct CutRow { u16 number, at, bytes; const char *told; } CutRow;
static const CutRow cut_rows[] = {
#define RENAMED(table, number, english)
#define CUT(number, at, bytes, english) { number, at, bytes, english },
#include "plus/uncensored.inc"
#undef RENAMED
#undef CUT
};
static u16 cut_places[COUNT(cut_rows)];         /* of the whole event in SET_EVENTS_SECOND, with its first cut; 0: none, or where it was */

enum { HALF = 1024 };                           /* of the events, in each of their two sets */
static const DataSet event_sets[2] = { SET_EVENTS_FIRST, SET_EVENTS_SECOND };

/* An event as the American copy has it, and its bytes up to the next one's start. */
static u8 *event_bytes(int number, u32 *bytes)
{
    const int half = number / HALF;
    const u16le *starts = half ? PLUS_TABLE(u16le, false, event_starts_high) : PLUS_TABLE(u16le, false, event_starts_low);
    const u32 start = starts[number % HALF];
    u32 end;
    u8 *set = data_copy(false, DATA_TABLES + event_sets[half], &end);

    for (int i = 0; i < HALF; i++)
        if (starts[i] > start && starts[i] < end)
            end = starts[i];
    *bytes = end - start;
    return set + start;
}

/* The seeds stand in temples. The word is as long as that which was there, so it takes its place. */
static void name_temples(void)
{
    enum { LETTERS = 5, PLACE_BEFORE = 4 };
    u8 palace[LETTERS + 1], temple[LETTERS + 1], ice[PLACE_BEFORE + 1], capitals[2][2];

    encode(false, "alace", palace);
    encode(false, "emple", temple);
    encode(false, "Ice ", ice);
    encode(false, "P", capitals[0]);
    encode(false, "T", capitals[1]);
    const u8 small_p = (u8)(capitals[0][0] - 26), small_t = (u8)(capitals[1][0] - 26);     /* the small letters come right before */

    for (int half = 0; half < 2; half++) {
        u32 size;
        u8 *set = data_copy(false, DATA_TABLES + event_sets[half], &size);

        for (u32 at = PLACE_BEFORE + 1; at + LETTERS <= size; at++) {
            u8 *first = set + at - 1;

            if (memcmp(set + at, palace, LETTERS) != 0 || (*first != capitals[0][0] && *first != small_p)
                || memcmp(first - PLACE_BEFORE, ice, PLACE_BEFORE) == 0)
                continue;
            *first = *first == small_p ? small_t : capitals[1][0];
            memcpy(set + at, temple, LETTERS);
        }
    }
}

/* Whether what is said now is as long as each cut of an event. */
static bool cuts_fit(int first, int next)
{
    u8 said[TEXT_MOST];

    for (int i = first; i < next; i++)
        if (encode(false, cut_rows[i].told, said) - 1 != cut_rows[i].bytes)
            return false;
    return true;
}

/* Each event with a cut is put together anew: what stands between the cuts, and in their places what is said now. It goes behind all others,
   and the one that was stays: the Japanese passages are found by the places of the American ones (engine/event_language.c). Only where
   nothing moves is it changed where it is. */
static void put_cuts(void)
{
    enum { EVENT_MOST = 4096 };

    memset(cut_places, 0, sizeof cut_places);
    if (!plus(PLUS_UNCENSORED))
        return;
    name_temples();
    for (int first = 0, next; first < COUNT(cut_rows); first = next) {
        u8 whole[EVENT_MOST], said[TEXT_MOST];
        u32 bytes, from = 0, count = 0, offset;
        u8 *was = event_bytes(cut_rows[first].number, &bytes);

        for (next = first; next < COUNT(cut_rows) && cut_rows[next].number == cut_rows[first].number;)
            next++;
        const bool stays = cuts_fit(first, next);

        for (int i = first; i < next; i++) {
            const CutRow *cut = &cut_rows[i];
            const u32 letters = (u32)encode(false, cut->told, said) - 1;

            if (cut->at < from || cut->at + cut->bytes > bytes || count + bytes + letters > sizeof whole) {
                fprintf(stderr, "event %03X has no place %d for a cut\n", cut->number, cut->at);
                exit(1);
            }
            memcpy(whole + count, was + from, cut->at - from);
            count += cut->at - from;
            memcpy(whole + count, said, letters);
            count += letters;
            from = (u32)cut->at + cut->bytes;
        }
        memcpy(whole + count, was + from, bytes - from);
        count += bytes - from;
        if (stays) {
            memcpy(was, whole, count);
            continue;
        }
        memcpy(plus_take_room(false, SET_EVENTS_SECOND, count, &offset), whole, count);
        cut_places[first] = (u16)offset;
    }
}

/* The last one counts, as with numbers and words: one feature may change what another has. */
const u8 *plus_event(bool in_japanese, int number)
{
    const bool language = in_japanese && there_is(1);

    for (int i = COUNT(event_rows) - 1; i >= 0; i--)
        if (event_rows[i].number == number && event_places[language][i] != 0 && (!event_rows[i].by_touch || told_flag(0, TOLD_BY_TOUCH)))
            return data_of_version(language, SET_EVENTS_SECOND, event_places[language][i]);
    for (int i = 0; i < COUNT(cut_rows) && !language; i++)
        if (cut_rows[i].number == number && cut_places[i] != 0)
            return data_of_version(false, SET_EVENTS_SECOND, cut_places[i]);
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
    put_cuts();
    data_use_copies(true);
}
