/* object_life.c: the events, orders with texts among them, and the lists of the objects on the maps. */
#include "convert.h"

#include <string.h>

/* ---- the events ---- */

enum {
    FIRST_TEXT = 0x50,                          /* from here on a byte of an event begins a text */
    END = 0x00, RETURN = 0x02, FIRST_JUMP = 0x10, LAST_JUMP = 0x17, PLACE_AND_END = 0x1C, SPECIAL = 0x1F,
    JOIN = 0x2B, LEAVE = 0x2C, EFFECT = 0x2D, FOR_ACTOR_ALONE = 0x3A, TWO_FLAGS = 0x48,
    ACTORS = 12, HEROES = 3, THE_EVENTS_OWN = 0x80
};

/* The bytes of each order with its own; 0: not passed, an event stands still there for ever. */
static const uint8_t lengths[FIRST_TEXT] = {
    1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2,
    2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 3, 3, 3, 3, 3, 1, 3, 3, 2, 4, 4, 2, 2, 0, 0, 0,
    5, 5, 3, 3, 0, 0, 0, 0, 4, 4, 4, 4, 4, 4, 4, 0,
};

static bool one_of(unsigned value, const uint8_t *list, size_t count) { return memchr(list, (int)value, count) != NULL; }
#define ONE_OF(value, ...) one_of(value, (const uint8_t[]){ __VA_ARGS__ }, sizeof (const uint8_t[]){ __VA_ARGS__ })

/* Without the test's end: when it does not hold two bytes more are passed. */
static bool is_test(unsigned order) { return ONE_OF(order, 0x38, 0x3B, 0x3C, 0x42) || (order >= 0x49 && order < 0x4F); }
/* Who, which value, and a number. */
static bool has_value(unsigned order) { return order == 0x39 || (order >= 0x49 && order < 0x4F); }
static bool has_actor(unsigned order) { return ONE_OF(order, 0x31, 0x32, 0x34, FOR_ACTOR_ALONE) || has_value(order); }
static bool effect_has_colour(unsigned effect) { return effect == 5 || effect == 6 || (effect >= 0x80 && effect < 0x90); }
static bool special_goes_on(unsigned special) { return ONE_OF(special, 0, 1, 2, 5, 6, 8, 9, 0x0A, 0x0B, 0x0C, 0x10); }

/* The places in the second half of an actor's record that the events speak of, in the order of enum EventValue
   (src/engine/event_orders.h); the last eight are the spells, one byte a spirit. */
static const uint8_t record_values[] = { 0x80, 0x81, 0x82, 0x83, 0x90, 0x91, 0x9B, 0xAC, 0xE3, 0xE4,
                                         0xC8, 0xC9, 0xCA, 0xCB, 0xCC, 0xCD, 0xCE, 0xCF };

/* ---- the texts in them ---- */

enum {
    ANSWERS = 0x58, ANSWER = 0x5A, ANSWERS_END = 0x5B, STAFF_ROLL = 0x7D, ROLL_END = 0x7E,
    FIRST_RUN = 0x5F, FIRST_LATER_PAGE = 0x68, LAST_RUN = 0x7E          /* Japanese: letters of other pages of the font follow */
};
static bool has_number(unsigned code) { return (code >= 0x54 && code <= 0x57) || code == 0x59 || code == ANSWER || code == 0x5C; }

static unsigned value_number(const Source *rom, Place at)
{
    const uint8_t *found = memchr(record_values, (int)u8_at(rom, at), sizeof record_values);

    if (found == NULL)
        stop("%06llX: the events have no name for the value at 1%02X of a record", (unsigned long long)at, u8_at(rom, at));
    return (unsigned)(found - record_values);
}

/* One order; gives the place of the next one, NOWHERE when none follows. */
static Place order(const Source *rom, Part *s, Place at)
{
    unsigned number = u8_at(rom, at);
    int length = lengths[number];

    if (length == 0) {
        plain(s, at, 1);
        return NOWHERE;
    }
    unsigned what = u8_at(rom, at + 1);
    if (number == EFFECT && effect_has_colour(what))
        length = 4;
    if (has_actor(number) && what > ACTORS && (what < THE_EVENTS_OWN || number == FOR_ACTOR_ALONE))
        stop("%06llX: the order speaks of actor %u", (unsigned long long)at, what);
    if ((number == JOIN || number == LEAVE) && (what & 0x0F) >= HEROES)
        stop("%06llX: there is no hero %u", (unsigned long long)at, what & 0x0F);

    if (has_value(number)) {
        plain(s, at, 2);
        put(s, at + 2, (uint8_t[]){ (uint8_t)value_number(rom, at + 2) }, 1, 1);
        plain(s, at + 3, 1);
    } else {
        plain(s, at, length);
    }

    Place behind = at + length;
    if (number == END || number == RETURN || number == PLACE_AND_END || (number >= FIRST_JUMP && number <= LAST_JUMP))
        return NOWHERE;
    if (number == SPECIAL && !special_goes_on(what))
        return NOWHERE;
    if (is_test(number))
        set_start(s, behind + 2);
    if (number == TWO_FLAGS)
        set_start(s, at + 1);                   /* there it goes on when the result is 0 */
    return behind;
}

/* Two bytes for going back without an answer, 0 when that is not allowed, and two for each answer: an order, at which the
   event goes on. */
static void answer_orders(const Source *rom, Part *s, Place at, int answers)
{
    plain(s, at, 2);
    if (u16_at(rom, at) != 0)
        set_start(s, at);
    for (int i = 1; i <= answers; i++)
        set_start(s, at + 2 * i);
}

/* A text; gives the place of the order that ends it, NOWHERE when it ends with answers. */
static Place text(const Source *rom, Part *s, Place at)
{
    int answers = 0;

    for (;;) {
        unsigned code = u8_at(rom, at);
        int length = 1;

        if (code < FIRST_TEXT)
            return at;
        if (code == ANSWERS_END) {
            answer_orders(rom, s, at + 1, answers);
            plain(s, at, 1);
            return NOWHERE;
        }
        if (code == ANSWERS) {
            answers = 0;
        } else if (has_number(code)) {
            answers += code == ANSWER;
            length = 2;
        } else if (code == STAFF_ROLL) {
            while (u8_at(rom, at + length - 1) != ROLL_END)
                length++;
        } else if (converting_jp && code >= FIRST_RUN && code <= LAST_RUN) {
            length = 2 + (int)(code & (code < FIRST_LATER_PAGE ? 7 : 3));
        }
        plain(s, at, length);
        at += length;
    }
}

/* Reads an event from `at` to where it ends or goes over to another one. */
static void event(const Source *rom, Part *s, Place at)
{
    while (at != NOWHERE)
        at = u8_at(rom, at) >= FIRST_TEXT ? text(rom, s, at) : order(rom, s, at);
}

/* ---- the maps ---- */

#define MAP_HEADERS ((Place)0xC87000)   /* for each map the place of its header, in the same bank, and one more for the end of the last */
enum {
    MAPS = 512, HEADER = 8, OBJECT = 8, MOST_OBJECTS = 48,
    NO_SUCH_MAP = 0xFF,                         /* begins the header of the last number, which is none */
    LAST_WAY_TO_START = 6                       /* of enum EventBy (src/system/state.h) */
};
static const uint8_t facings[] = { 0x00, 0x01, 0x82, 0x02 };    /* up, down, left, right as src/engine/objects.h has them */

/* An object as a struct MapObject. The original's: +0 flag   +1 its least and most value, a digit each   +2 across, and in
   bit 7 whether it stays   +3 down, and in bit 7 whether its script is left out   +4 its cover in three bits, the second plane,
   the palette in two, the way it faces in two   +5 kind   +6 the event in twelve bits, in three what starts it, and whether it
   can be pushed */
static void map_object(const Source *rom, Bytes *to, Place at)
{
    const uint8_t *o = bytes_at(rom, at, OBJECT);
    unsigned event_word = u16_at(rom, at + 6), event_by = event_word >> 12 & 7, looks = o[4];

    if (event_by > LAST_WAY_TO_START)
        stop("%06llX: an event that is started in the unknown way %u", (unsigned long long)at + 6, event_by);
    put_bytes(to, (uint8_t[]){ o[0], o[1] >> 4, o[1] & 15, o[2] & 0x7F, o[3] & 0x7F, looks >> 3 & 1, facings[looks >> 6], looks >> 4 & 3,
                               looks & 7, o[5], (uint8_t)event_by, (uint8_t)(event_word >> 15), o[3] >> 7, o[2] >> 7 }, 14);
    put16(to, event_word & 0x0FFF);
}

/* 512 MapObjects, first and count, then all the MapObject records (src/engine/object_appear.h). */
static void map_objects(const Source *rom, Part *s)
{
    Bytes maps = { 0 }, objects = { 0 };
    unsigned count = 0;

    for (int number = 0; number < MAPS; number++) {
        Place header = near_to(MAP_HEADERS, u16_at(rom, MAP_HEADERS + 2 * number));
        Place next_header = near_to(MAP_HEADERS, u16_at(rom, MAP_HEADERS + 2 * (number + 1)));
        Place first = header + HEADER, length = next_header - first;

        if (next_header == header || u8_at(rom, header) == NO_SUCH_MAP)
            length = 0;                         /* no map has this number, and no door leads there */
        if (length < 0 || length % OBJECT || length / OBJECT > MOST_OBJECTS)
            stop("%06llX: the list of the objects of map %d has %lld bytes", (unsigned long long)first, number, (long long)length);
        put16(&maps, count);
        put16(&maps, (unsigned)(length / OBJECT));
        for (Place at = first; at < first + length; at += OBJECT)
            map_object(rom, &objects, at);
        count += (unsigned)(length / OBJECT);
    }
    set_add(s, maps.data, maps.count, NOWHERE);
    set_add(s, objects.data, objects.count, NOWHERE);
}

void walk_object_life(const Source *rom)
{
    static const char *const starts[][2] = { { "event_starts_low", "EVENTS_FIRST" }, { "event_starts_high", "EVENTS_SECOND" } };

    set_stretch(out_set("EVENTS_FIRST", event), 0xC90800, VER(0xC9F2D6, 0xC9FD7B));
    set_stretch(out_set("EVENTS_SECOND", event), 0xCA0C02, VER(0xCA98E0, 0xCA57AB));
    for (int n = 0; n < COUNT(starts); n++) {
        Part *table = out_table(starts[n][0], 0);

        for (int i = 0; i < table_count(table); i++)
            link_to(table, table_at(table, i), near_to(table_at(table, i), u16_at(table_source(table), table_at(table, i))), starts[n][1], 2);
    }
    map_objects(rom, out_set("MAP_OBJECTS", NULL));
}
