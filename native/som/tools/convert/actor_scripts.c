/* actor_scripts.c: the great enemies: what each kind is made from, their scripts with the steps, what is set up for their fights, and
   their colours: ENEMY_KINDS, ENEMY_SCRIPTS, SETUP_SCRIPTS, ENEMY_COLOUR_SETS and COLOUR_LISTS, and the tables that lead there. */
#include "convert.h"

#include <stdlib.h>

#define PROGRAM_BANK ((Place)0xC20000)          /* scripts, steps, colours and the routines the data names */
#define SETUP_BANK ((Place)0xC10000)            /* setup scripts and sets of colours */
enum { END = 0xFF, WORD = 2 };

/* ---- a kind: 13 words in the cartridge, a struct EnemyKind (src/actor/enemy_script.h) in the game ---- */
enum { KIND_WORDS = 13, FIRST_SCRIPT = 6, STRUCK_SCRIPT = 7, STEP_TABLE = 8, ENDS = 12, END_ROUTINES = 6, MOST_KINDS = 256 };
static const uint8_t kind_routines[] = { 2, 3, 4, 5, 10 };

/* The kinds with routines of their own for the end, and how many; right behind the 13 words. */
static int end_list(int kind) { return kind == 5 || kind == 7 ? 4 : kind == 10 ? 6 : 0; }

/* ---- a step: enum EnemyCommand ---- */
static const uint8_t step_operands[] = { 2, 12, 2, 2, 2, 2, 0, 0, 0, 0, 0, 0, 2, 2, 2, 3, 2, 4, 2, 2, 2, 2 };
enum { STEP_SPELL = 14, STEP_SET_FIELD = 17, STEP_GO_ON_AT = 21, SPELL_WHOM = 4 };
static bool step_names_routine(unsigned command) { return (command >= 2 && command <= 4) || command == 16; }

/* Where in a boss's record the values of enum BossField lie, in its order (src/actor/boss_fields.inc). */
static const uint16_t fields[] = { 0x000, 0x02B, 0x032, 0x03C, 0x066, 0x070, 0x07A, 0x07C,
                                   0x07E, 0x082, 0x09E, 0x0A5, 0x0A7, 0x0A9, 0x0B4, 0x192 };

/* ---- a setup script: enum SetupCommand ---- */
static const uint8_t setup_words[] = { 2, 2, 0, 0, 2, 0, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 2, 1, 1, 2, 0, 0, 1, 1, 0, 1, 1, 1 };
enum { SETUP_ACTOR = 4, SETUP_VALUE = 19, SETUP_ACTOR_TOO = 22, SETUP_FIGHT_PICTURE = 28, VALUE_TILE_SLOTS = 1 };
static const uint16_t setup_values[] = { 0x0304, 0x02CB, 0x0FC0, 0x0FC2 };      /* the variables of enum SetupValue, in its order */

enum { COLOUR_BYTES = 32, COLOUR_SETS = 16, COLOUR_LISTS = 114 };

static int place_of(unsigned value, const uint16_t *list, int count)
{
    for (int i = 0; i < count; i++)
        if (list[i] == value)
            return i;
    return -1;
}

static Place routine(unsigned word) { return word ? near_to(PROGRAM_BANK, word) : NOWHERE; }

/* ---- scripts and steps ---- */

static unsigned step_command(const Source *rom, Place at)
{
    unsigned command = u8_at(rom, at);

    if (command >= (unsigned)COUNT(step_operands))
        stop("%06llX: command %02X of a step", (unsigned long long)at, command);
    return command;
}

/* Behind a row of commands. */
static Place row_end(const Source *rom, Place at)
{
    while (u8_at(rom, at) != END) {
        unsigned command = step_command(rom, at);

        at += 1 + step_operands[command];
        if (command == STEP_GO_ON_AT)
            return at;
    }
    return at + 1;
}

/* Where the parts of a kind lie: its 13 words, its end routines if it has some, its scripts, the table of its steps and the
   rows of the steps, all one behind the other. The first row ends the table. */
typedef struct Kind {
    Place at, scripts, steps, rows, end;
    unsigned words[KIND_WORDS], ends[END_ROUTINES];
    int end_count;
    unsigned count;                             /* of its steps */
} Kind;
static Kind *kinds;
static int kind_count;

static void read_kind(const Source *rom, Kind *kind, int number, Place at)
{
    Place behind = at + WORD * KIND_WORDS;

    kind->at = at;
    for (int i = 0; i < KIND_WORDS; i++)
        kind->words[i] = u16_at(rom, at + WORD * i);
    kind->end_count = end_list(number);
    if (kind->words[ENDS] != (kind->end_count ? (behind & 0xFFFF) : 0))
        stop("%06llX: kind %d has other end routines than expected", (unsigned long long)at, number);
    for (int i = 0; i < kind->end_count; i++)
        kind->ends[i] = u16_at(rom, behind + WORD * i);
    kind->scripts = behind + WORD * kind->end_count;
    kind->steps = near_to(PROGRAM_BANK, kind->words[STEP_TABLE]);
    kind->rows = 0x1000000;
    while (kind->steps + WORD * (Place)kind->count < kind->rows) {
        Place row = near_to(PROGRAM_BANK, u16_at(rom, kind->steps + WORD * (Place)kind->count));

        if (row <= kind->steps)
            stop("%06llX: step %u lies before its table", (unsigned long long)kind->steps, kind->count);
        if (row < kind->rows)
            kind->rows = row;
        if (row_end(rom, row) > kind->end)
            kind->end = row_end(rom, row);
        kind->count++;
    }
    if (kind->steps + WORD * (Place)kind->count != kind->rows || kind->steps <= kind->scripts)
        stop("%06llX: the table of steps does not end where the first step begins", (unsigned long long)kind->steps);
}

static void write_kinds(Part *s)
{
    static const uint8_t scripts[] = { FIRST_SCRIPT, STRUCK_SCRIPT, STEP_TABLE };

    for (const Kind *kind = kinds; kind < kinds + kind_count; kind++) {
        set_stretch(s, kind->at, kind->at + WORD * KIND_WORDS);
        for (int i = 0; i < COUNT(kind_routines); i++)
            routine_at(s, kind->at + WORD * kind_routines[i], routine(kind->words[kind_routines[i]]), 2);
        for (int i = 0; i < COUNT(scripts); i++) {
            unsigned link = kind->words[scripts[i]];

            if (link == 0 && scripts[i] != STRUCK_SCRIPT)
                stop("%06llX: a kind without a script or steps", (unsigned long long)kind->at);
            link_to(s, kind->at + WORD * scripts[i], link ? near_to(PROGRAM_BANK, link) : NOWHERE, "ENEMY_SCRIPTS", 2);
        }
        drop(s, kind->at + WORD * ENDS, WORD);
        for (int i = 0; i < END_ROUTINES; i++)
            add_routine(s, i < kind->end_count ? routine(kind->ends[i]) : NOWHERE);
    }
}

/* The numbers of steps up to the end. */
static void script(const Source *rom, Part *s, Place at, const Kind *kind)
{
    const Place first = at;

    while (u8_at(rom, at) != END) {
        if (u8_at(rom, at) >= kind->count)
            stop("%06llX: step %u of %u", (unsigned long long)at, u8_at(rom, at), kind->count);
        if (++at >= kind->steps)
            stop("%06llX: a script without an end", (unsigned long long)first);
    }
    plain(s, first, at + 1 - first);
}

/* A row of commands, up to its end or to where it goes on elsewhere. */
static void step(const Source *rom, Part *s, Place at)
{
    while (u8_at(rom, at) != END) {
        unsigned command = step_command(rom, at);
        Place operand = at + 1;

        plain(s, at, 1);
        if (command == STEP_GO_ON_AT) {
            link_to(s, operand, near_to(PROGRAM_BANK, u16_at(rom, operand)), "ENEMY_SCRIPTS", 2);
            return;
        }
        if (step_names_routine(command)) {
            routine_at(s, operand, routine(u16_at(rom, operand)), 2);
        } else if (command == STEP_SET_FIELD) {
            int field = place_of(u16_at(rom, operand), fields, COUNT(fields));

            if (field < 0)
                stop("%06llX: a step sets the unknown place %03X of the record", (unsigned long long)operand, u16_at(rom, operand));
            put(s, operand, (uint8_t[]){ (uint8_t)field, 0 }, 2, 2);
            plain(s, operand + 2, 2);
        } else {
            if (command == STEP_SPELL && u8_at(rom, operand + 1) >= SPELL_WHOM)
                stop("%06llX: a spell for nobody known, %02X", (unsigned long long)at, u8_at(rom, operand + 1));
            plain(s, operand, step_operands[command]);
        }
        at = operand + step_operands[command];
    }
    plain(s, at, 1);
}

static void script_or_step(const Source *rom, Part *s, Place at)
{
    for (const Kind *kind = kinds; kind < kinds + kind_count; kind++) {
        if (kind->scripts <= at && at < kind->steps) {
            script(rom, s, at, kind);
            return;
        }
        if (at == kind->steps) {
            for (unsigned i = 0; i < kind->count; i++)
                link_to(s, at + WORD * i, near_to(PROGRAM_BANK, u16_at(rom, at + WORD * i)), "ENEMY_SCRIPTS", 2);
            return;
        }
        if (kind->rows <= at && at < kind->end) {
            step(rom, s, at);
            return;
        }
    }
    stop("%06llX: neither a script nor a step", (unsigned long long)at);
}

static void enemy_scripts(void)
{
    static const char *const tables[] = {
        "recolour_moves_near", "recolour_moves_near_rare", "recolour_moves_far", "recolour_mode_scripts",
        "recolour_attacks_close", "recolour_attacks_near_a", "recolour_attacks_near_b",
    };
    Part *s = out_set("ENEMY_SCRIPTS", script_or_step);

    for (const Kind *kind = kinds; kind < kinds + kind_count; kind++)
        set_stretch(s, kind->scripts, kind->end);
    for (int i = 0; i < COUNT(tables); i++)
        link_table(tables[i], PROGRAM_BANK, "ENEMY_SCRIPTS", NO_GAPS);
    link_table("recolour_attacks_in_line", PROGRAM_BANK, "ENEMY_SCRIPTS", GAPS);        /* a 0: no attack from this direction */
}

/* ---- what is set up for a fight ---- */

typedef struct Spans { Span *list; int count; } Spans;

static int by_first(const void *a, const void *b)
{
    const Span *one = a, *other = b;

    if (one->first != other->first)
        return one->first < other->first ? -1 : 1;
    return one->end < other->end ? -1 : one->end > other->end;
}

/* Puts in what the spans cover, each byte once. */
static void put_spans(Part *s, Spans spans)
{
    qsort(spans.list, (size_t)spans.count, sizeof *spans.list, by_first);
    for (int i = 0; i < spans.count;) {
        Span joined = spans.list[i++];

        for (; i < spans.count && spans.list[i].first <= joined.end; i++)
            if (spans.list[i].end > joined.end)
                joined.end = spans.list[i].end;
        set_stretch(s, joined.first, joined.end);
    }
}

static unsigned setup_command(const Source *rom, Place at)
{
    unsigned command = u8_at(rom, at);

    if (command >= (unsigned)COUNT(setup_words))
        stop("%06llX: command %02X of a setup script", (unsigned long long)at, command);
    return command;
}

static Place setup_end(const Source *rom, Place at)
{
    while (u8_at(rom, at) != END)
        at += 1 + WORD * setup_words[setup_command(rom, at)];
    return at + 1;
}

static void setup_value(const Source *rom, Part *s, Place at)
{
    int which = place_of(u16_at(rom, at), setup_values, COUNT(setup_values));

    if (which < 0)
        stop("%06llX: a setup script sets the unknown variable %04X", (unsigned long long)at, u16_at(rom, at));
    put(s, at, (uint8_t[]){ (uint8_t)which, 0 }, 2, WORD);
    if (which == VALUE_TILE_SLOTS)
        link_to(s, at + WORD, near_to(SETUP_BANK, u16_at(rom, at + WORD)), "TILE_SLOT_STARTS", 2);
    else
        plain(s, at + WORD, WORD);
}

static void setup_script(const Source *rom, Part *s, Place at)
{
    while (u8_at(rom, at) != END) {
        unsigned command = setup_command(rom, at);
        Place operand = at + 1;

        plain(s, at, 1);
        if (command == SETUP_ACTOR || command == SETUP_ACTOR_TOO) {     /* how it is drawn, its routine */
            plain(s, operand, WORD);
            routine_at(s, operand + WORD, routine(u16_at(rom, operand + WORD)), 2);
        } else if (command == SETUP_VALUE) {
            setup_value(rom, s, operand);
        } else if (command == SETUP_FIGHT_PICTURE) {
            Place picture = VER(0xC28F20, 0xC28F16);                    /* ActorSetupFightPicture, the only one there is */

            if (near_to(PROGRAM_BANK, u16_at(rom, operand)) != picture)
                stop("%06llX: another routine than that for the flying boss's picture", (unsigned long long)at);
            drop(s, operand, WORD);
        } else {
            plain(s, operand, WORD * setup_words[command]);
        }
        at = operand + WORD * setup_words[command];
    }
    plain(s, at, 1);
}

static void setup_scripts(const Source *rom)
{
    static const char *const tables[] = { "big_enemy_setup_scripts", "big_enemy_reload_scripts" };
    const Place first = VER(0xC161BA, 0xC1643A);        /* what every map begins with, named by links.csv */
    Part *s = out_set("SETUP_SCRIPTS", setup_script);
    Spans spans = { keep(0x1000 * sizeof(Span)), 0 };

    spans.list[spans.count++] = (Span){ first, setup_end(rom, first) };
    for (int n = 0; n < COUNT(tables); n++) {
        Part *table = out_table(tables[n], 0);

        for (int i = 0; i < table_count(table) && spans.count < 0x1000; i++) {
            Place to = near_to(SETUP_BANK, u16_at(rom, table_at(table, i)));

            link_to(table, table_at(table, i), to, "SETUP_SCRIPTS", 2);
            spans.list[spans.count++] = (Span){ to, setup_end(rom, to) };
        }
    }
    put_spans(s, spans);
}

/* ---- colours ---- */

/* For each big enemy pairs of bytes, a set and the number of its colours, up to 0xFF. An empty one shares its only byte
   with an empty setup script in the cartridge, so it is made anew. */
static void colour_sets(const Source *rom)
{
    static const uint8_t end_alone = END;
    Part *s = out_set("ENEMY_COLOUR_SETS", NULL);
    Part *table = out_table("enemy_color_lists", 0), *colours = out_table("color_lists", 0);
    const size_t count = (size_t)table_count(table);
    Spans spans = { keep(count * sizeof(Span)), 0 }, empty = { keep(count * sizeof(Span)), 0 };

    for (int i = 0; i < table_count(table); i++) {
        Place at = table_at(table, i), first = near_to(SETUP_BANK, u16_at(rom, at)), end = first;

        link_to(table, at, first, "ENEMY_COLOUR_SETS", 2);
        for (; u8_at(rom, end) != END; end += 2)
            if (u8_at(rom, end) >= COLOUR_SETS || (int)u8_at(rom, end + 1) >= table_count(colours))
                stop("%06llX: set %u with the colours %u", (unsigned long long)end, u8_at(rom, end), u8_at(rom, end + 1));
        Spans *to = end == first ? &empty : &spans;
        to->list[to->count++] = (Span){ first, end + 1 };
    }
    put_spans(s, spans);
    qsort(empty.list, (size_t)empty.count, sizeof *empty.list, by_first);
    for (int i = 0; i < empty.count; i++)
        if (i == 0 || empty.list[i].first != empty.list[i - 1].first)
            set_add(s, &end_alone, 1, empty.list[i].first);
    for (int i = 0; i < table_count(colours); i++)
        link_to(colours, table_at(colours, i), near_to(PROGRAM_BANK, u16_at(rom, table_at(colours, i))), "COLOUR_LISTS", 2);
}

void walk_actor_scripts(const Source *rom)
{
    Part *descriptions = out_table("enemy_descriptions", 0);

    kind_count = table_count(descriptions);
    kinds = keep((size_t)kind_count * sizeof *kinds);
    for (int i = 0; i < kind_count; i++) {
        read_kind(rom, &kinds[i], i, near_to(PROGRAM_BANK, u16_at(rom, table_at(descriptions, i))));
        link_to(descriptions, table_at(descriptions, i), kinds[i].at, "ENEMY_KINDS", 2);
    }
    write_kinds(out_set("ENEMY_KINDS", NULL));
    enemy_scripts();
    setup_scripts(rom);
    colour_sets(rom);
    set_stretch(out_set("COLOUR_LISTS", NULL), VER(0xC2F19C, 0xC2F1C0), VER(0xC2F19C, 0xC2F1C0) + COLOUR_LISTS * COLOUR_BYTES);

    Part *routines = out_table("spell_actor_routines", 0);
    for (int i = 0; i < table_count(routines); i++)
        routine_at(routines, table_at(routines, i), near_to(PROGRAM_BANK, u16_at(rom, table_at(routines, i))), 2);
}
