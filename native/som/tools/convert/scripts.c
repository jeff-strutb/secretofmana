/* scripts.c: the scripts of enemies, people and unled heroes: SET_ACTOR_SCRIPTS, and common_scripts, which points into it. */
#include "convert.h"

#include <string.h>

#define SCRIPTS ((Place)0xD04F15)               /* both versions have the same scripts at the same places */
#define SCRIPTS_END ((Place)0xD0BA4C)
#define KINDS ((Place)0xD00000)                 /* the records of the kinds of objects; their links to the scripts are object_move.c's */
enum {
    BYTES = 0xBA4C - 0x4F15,
    KIND_COUNT = 256, KIND_SIZE = 16, KIND_SCRIPT = 9,
    FIRST_COMMAND = 3,                          /* a script that is started over begins behind these bytes */
    SPELLS = 42,
    RETURN = 0x00, JUMP = 0x01, CALL = 0xFF,
    SELF = 0x80, FIRST_TARGET = 0x81, SECOND_TARGET = 0x82, PARTY = 0xFF, HEROES = 3,
    FIGHTING_WAY = 0x73,                        /* the only value with PARTY */
    NO_ACTOR = 0x41                             /* INSIDE_A_COMMAND asks whether it is on the screen: script_if_off_screen in script_values.c */
};
#define INSIDE_A_COMMAND ((Place)0xD0B3A6)      /* here the script of kinds 0x54 and 0x83 goes on when it is started over */

/* The values a script speaks of, as enum ScriptField has them (src/sprite/script_commands.h). */
static const uint8_t byte_values[] = { 0x00, 0x01, 0x02, 0x03, 0x04, 0x06, 0x10, 0x11, 0x19, 0x1D, 0x2A, 0x2B, 0x2C, 0x2E, 0x31, 0x38,
                                       0x3B, 0x3D, 0x48, 0x64, 0x67, 0x6D };
static const uint8_t word_values[] = { 0x02, 0x10, 0x19, 0x2A, 0x3D }, changed_values[] = { 0x06, 0x11, 0x2A, 0x2B, 0x6D };

static bool among(unsigned value, unsigned first, unsigned last) { return value >= first && value <= last; }

/* ---- the commands, as the table in src/sprite/script_commands.c: which end in a jump, which start the script over, how many bytes
   of their own come before the jump ---- */

static bool is_test(unsigned n)
{
    return among(n, 0x01, 0x19) || among(n, 0x2D, 0x5C) || n == 0x5F || n == 0x60 || among(n, 0x62, 0x7C) || n == 0x9D || n == 0x9E
        || among(n, 0xBA, 0xBD) || n == 0xD6 || n == 0xF2 || n == 0xF5 || n == 0xF6;
}

static bool is_restart(unsigned n)
{
    return among(n, 0x7D, 0x9C) || n == 0xA2 || n == 0xA3 || n == 0xC2 || n == 0xC3 || n == 0xD9 || n == 0xDD || n == 0xDE || n == 0xF8;
}

/* Their own byte is an actor's number, which no script has. */
static bool names_actor(unsigned n) { return n == 0x36 || n == 0x3C || n == 0x42 || n == 0x48 || n == 0xF0 || n == 0xF1; }

static int own_bytes(unsigned n)
{
    if (among(n, 0x0A, 0x19) || among(n, 0x25, 0x2C) || n == 0x5F || n == 0x60 || n == 0xE2 || n == 0xED || n == 0xF2 || n == 0xF5
            || n == 0xF9 || n == 0xFA || names_actor(n))
        return 1;
    if (n == 0xBE || n == 0xBF || among(n, 0xE3, 0xE7) || among(n, 0xE9, 0xEB) || n == 0xEF || n == 0xF7 || among(n, 0xFD, 0xFF))
        return 2;
    if (among(n, 0x2D, 0x30) || among(n, 0xDA, 0xDC) || n == 0xE0)
        return 3;
    return among(n, 0xBA, 0xBD) ? 4 : 0;
}

/* The address behind the jump at `at`, and where it leads. */
static Place jump(const Source *rom, Place at, Place *to)
{
    int first = (int)u8_at(rom, at), distance;

    if (first & 0x80) {
        at += 1;
        distance = (first & 0x7F) - (first & 0x40 ? 0x80 : 0);
    } else {
        distance = (first << 8 | (int)u8_at(rom, at + 1)) - (first & 0x40 ? 0x8000 : 0);
        at += 2;
    }
    *to = at + distance;
    return at;
}

static Place call_place(const Source *rom, Place at) { return SCRIPTS + (Place)(u8_at(rom, at + 1) << 8 | u8_at(rom, at + 2)); }

/* ---- whatever the native commands do not know ---- */

static void check_value(Place at, unsigned who, unsigned value, bool known, const uint8_t *values, size_t count)
{
    if (!known || memchr(values, (int)value, count) == NULL)
        stop("%06llX: value %02X of actor %02X", (unsigned long long)at, value, who);
}

static void check(const Source *rom, Place at, unsigned number)
{
    const unsigned who = u8_at(rom, at + 1), value = u8_at(rom, at + 2);
    const bool nearby = among(who, SELF, SECOND_TARGET), known = who < HEROES || nearby;

    if (names_actor(number))
        stop("%06llX: a script names actor %02X", (unsigned long long)at, who);
    if ((number == 0xE9 || number == 0xEA) && value >= SPELLS)
        stop("%06llX: spell %02X", (unsigned long long)at, value);
    if (number == 0x5F || number == 0x60) {
        if (!nearby && !(at == INSIDE_A_COMMAND && who == NO_ACTOR))
            stop("%06llX: asks whether actor %02X is on the screen", (unsigned long long)at, who);
    } else if (among(number, 0x2D, 0x30)) {
        if (!(who == PARTY && value == FIGHTING_WAY))
            check_value(at, who, value, known, byte_values, sizeof byte_values);
    } else if (among(number, 0xBA, 0xBD)) {
        check_value(at, who, value, known, word_values, sizeof word_values);
    } else if (among(number, 0xDA, 0xDC)) {
        check_value(at, who, value, who == SELF, changed_values, sizeof changed_values);
    }
}

/* ---- reading them ---- */

typedef struct ToRead { Place left[4 * BYTES]; int count; } ToRead;

static void read_later(ToRead *to_read, Place at)
{
    if (to_read->count == COUNT(to_read->left))
        stop("too many commands");
    to_read->left[to_read->count++] = at;
}

/* All commands that can be reached: at each place of one its size with its jump. */
static uint8_t *read_all(const Source *rom, ToRead *to_read)
{
    uint8_t *sizes = keep(BYTES);

    while (to_read->count > 0) {
        Place at = to_read->left[--to_read->count], to;

        if (at < SCRIPTS || at >= SCRIPTS_END)
            stop("%06llX: a script leads out of the scripts", (unsigned long long)at);
        if (sizes[at - SCRIPTS])
            continue;

        unsigned number = u8_at(rom, at);
        Place end = at + 1 + own_bytes(number);
        check(rom, at, number);
        if (is_test(number)) {
            end = jump(rom, end, &to);
            read_later(to_read, to);
        } else if (number == CALL) {
            read_later(to_read, call_place(rom, at));
        }
        if (number != RETURN && number != JUMP && !is_restart(number))
            read_later(to_read, end);
        if (end > SCRIPTS_END)
            stop("%06llX: the command does not end within the scripts", (unsigned long long)at);
        sizes[at - SCRIPTS] = (uint8_t)(end - at);
    }
    return sizes;
}

void walk_scripts(const Source *rom)
{
    Part *scripts = out_set("ACTOR_SCRIPTS", NULL), *common = out_table("common_scripts", 0);
    ToRead *to_read = keep(sizeof *to_read);

    set_stretch(scripts, SCRIPTS, SCRIPTS_END);
    for (int kind = 0; kind < KIND_COUNT; kind++) {
        Place script = SCRIPTS + u16_at(rom, KINDS + kind * KIND_SIZE + KIND_SCRIPT);

        read_later(to_read, script);
        read_later(to_read, script + FIRST_COMMAND);
    }
    for (int i = 0; i < table_count(common); i++) {
        unsigned link = u16_at(table_source(common), table_at(common, i));

        link_to(common, table_at(common, i), link == 0xFFFF ? NOWHERE : SCRIPTS + link, "ACTOR_SCRIPTS", 2);
        if (link != 0xFFFF)
            read_later(to_read, SCRIPTS + link);
    }

    /* The bytes of a call change, so no other command may lie over them. */
    const uint8_t *sizes = read_all(rom, to_read);
    int *call_of = keep(BYTES * sizeof *call_of);       /* for each byte that changes the place of its call and one */
    for (int i = 0; i < BYTES; i++) {
        if (sizes[i] == 0 || u8_at(rom, SCRIPTS + i) != CALL)
            continue;
        link_to(scripts, SCRIPTS + i + 1, call_place(rom, SCRIPTS + i), "ACTOR_SCRIPTS", 2);
        call_of[i + 1] = call_of[i + 2] = i + 1;
    }
    for (int i = 0; i < BYTES; i++)
        for (int byte = i; byte < i + sizes[i]; byte++)
            if (call_of[byte] && call_of[byte] != i + 1)
                stop("%06llX: the command lies over the call at %06llX", (unsigned long long)SCRIPTS + i,
                     (unsigned long long)SCRIPTS + call_of[byte] - 1);
}
