/* convert.h: what the format walkers (the other files here) read the cartridge and describe the game's data with. README.md says how
   they and convert.c work together. */
#ifndef SOM_CONVERT_H
#define SOM_CONVERT_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#include "som_convert.h"

#define COUNT(list) ((int)(sizeof(list) / sizeof *(list)))

/* An address in the reference's form, 0xC84000, or one made up for what has none; NOWHERE: a link that leads nowhere. */
typedef int64_t Place;
#define NOWHERE ((Place)-1)

extern bool converting_jp;                      /* the version being converted */
#define VER(us, jp) (converting_jp ? (jp) : (us))

/* ---- mistakes: the conversion ends here ---- */
_Noreturn void stop(const char *format, ...)
#ifdef __MINGW_PRINTF_FORMAT                    /* (what mingw-w64's printf takes, %zX among it, hangs on its settings) */
    __attribute__((format(__MINGW_PRINTF_FORMAT, 1, 2)))
#elif defined __GNUC__
    __attribute__((format(printf, 1, 2)))
#endif
    ;

/* ---- memory, let go when the conversion ends ---- */
void *keep(size_t bytes);                       /* zeros */

typedef struct Bytes {                          /* bytes that are being made; begins as { 0 } */
    uint8_t *data;
    size_t count, room;
} Bytes;
void put_bytes(Bytes *to, const void *data, size_t count);
void put8(Bytes *to, unsigned value);
void put16(Bytes *to, unsigned value);          /* the low byte first, as everywhere */
void put_zeros(Bytes *to, size_t count);

/* ---- reading ---- */
typedef struct Source {                         /* bytes with addresses */
    const uint8_t *data;
    size_t count;
    Place base;
    const struct Source *program;               /* the cartridge's: behind it the title program, unpacked, at E08000 */
} Source;

const uint8_t *bytes_at(const Source *rom, Place at, int64_t count);
unsigned u8_at(const Source *rom, Place at);
unsigned u16_at(const Source *rom, Place at);
unsigned u24_at(const Source *rom, Place at);
int s16_at(const Source *rom, Place at);
static inline Place near_to(Place at, unsigned link) { return (at & ~(Place)0xFFFF) | link; }   /* what a 16-bit link at `at` means */
Bytes unpack(Place at);                         /* what the block packed there unpacks to */

/* The cartridge's 2 MB as numbers, for tables with an entry for each address. */
enum { CARTRIDGE = 0xC00000, CARTRIDGE_BYTES = 0x200000 };
int in_cartridge(Place at);

/* ---- a set or a table ---- */
typedef struct Part Part;
typedef void (*Follow)(const Source *rom, Part *s, Place at);

Part *out_set(const char *name, Follow follow);         /* follow NULL: all that is put in is kept */
Part *out_table(const char *name, int entry);           /* entry: the bytes of a native entry, 0 when that need not be checked */

void set_stretch(Part *s, Place first, Place end);
void set_add(Part *s, const void *data, size_t count, Place at);        /* at NOWHERE: without addresses */
void set_item(Part *s, int number);
void set_start(Part *s, Place at);
bool set_known(const Part *s, Place at);

int table_count(const Part *t);
Place table_at(const Part *t, int i);
Place table_end(const Part *t);
const Source *table_source(const Part *t);              /* the table's own bytes, packed or not */
void table_add(Part *t, const void *data, size_t count);

/* What the bytes at `at` are; `was`: how many they are in the cartridge. */
void plain(Part *p, Place at, int64_t count);
void link_to(Part *p, Place at, Place to, const char *set, int was);
void any_link(Part *p, Place at, Place to, int was);
void wide_link(Part *p, Place at, Place to, const char *set, int was);
void routine_at(Part *p, Place at, Place to, int was);
void tile_place(Part *p, Place at, const char *tiles, int tile, int was);
void put(Part *p, Place at, const void *data, size_t count, int was);
void drop(Part *p, Place at, int count);

/* The same without a place in the cartridge, for what is made. */
void add_link(Part *p, Place to, const char *set);
void add_wide_link(Part *p, Place to, const char *set);
void add_routine(Part *p, Place to);

/* ---- help for several walkers ---- */
void link_table(const char *table, Place bank, const char *set, int gaps);      /* a table of 16-bit links into `bank`; gaps: a 0 is none */
enum { NO_GAPS, GAPS };
typedef struct Span { Place first, end; } Span;
const Span *span_of(Place at, const Span *spans, int count);                    /* the one a place lies in, or NULL */

/* ---- the walkers, in the order they run ---- */
void walk_actor_core(const Source *rom);
void walk_actor_scripts(const Source *rom);
void walk_bosses(const Source *rom);
void walk_flight(const Source *rom);
void walk_map_load(const Source *rom);
void walk_menu_screens(const Source *rom);
void walk_object_draw(const Source *rom);
void walk_object_life(const Source *rom);
void walk_object_move(const Source *rom);
void walk_ring_look(const Source *rom);
void walk_rings(const Source *rom);
void walk_rules(const Source *rom);
void walk_save_screens(const Source *rom);
void walk_scripts(const Source *rom);
void walk_effects(const Source *rom);
void walk_sound(const Source *rom);
void walk_spells(const Source *rom);
void walk_text(const Source *rom);
void walk_title(const Source *rom);
void walk_world(const Source *rom);

#endif
