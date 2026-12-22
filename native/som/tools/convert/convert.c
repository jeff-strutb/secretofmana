/* convert.c: from what the walkers report to game.dat. README.md describes the calls, convert.h declares them.
 *
 * A set or a table is a list of pieces, stretches of bytes with or without addresses. The walkers say what the bytes are: plain, or an
 * item, something that is written in another form. When nothing is left to be read every piece gets its places, and only then the links
 * are written, for only then it is known where everything lies.
 *
 * The file (src/data/data.c reads it), numbers with the low byte first: "SOMGDATA", then u32: format, version (0 us, 1 jp), size
 * of the file, how many tables, sets and routines; place and size of each table in the order of DataTables and of each set in the
 * order of sets.inc; the place of each routine's name; the names, each with a 0; the contents. Places count from the file's start. */
#include "convert.h"

#include <setjmp.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "lists.h"

enum { PROGRAM_SPAN = 0x210000 /* the cartridge, and the title program behind it */ };
enum { FORMAT = 1, NO_LINK = 0xFFFF, NO_WIDE_OFFSET = 0xFFFFFF, NO_SET = 0xFF, SIXTEEN_BITS = 0x10000 };
#define PROGRAM_PACKED ((Place)0xC77C00)
#define PROGRAM ((Place)0xE08000)

enum { UNREAD, PLAIN, ITEM, ITEM_REST };        /* what is known of each byte of a piece */
enum { MADE, ROUTINE, LINK, ANY_LINK, WIDE_LINK };

/* Something rewritten: its native size is known at once, its bytes when all is laid out. */
typedef struct Item {
    int was, size, kind;
    Place to;
    int set;                                    /* -1: the link does not say */
    const uint8_t *data;
} Item;

typedef struct Run {
    size_t first, count, place;                 /* in the piece; its native place */
    int kind;
} Run;

typedef struct Piece {
    Source source;                              /* its own bytes, for what is read from here */
    const Source *reads;                        /* what a Follow reads: the cartridge, a block, or the bytes added */
    bool whole, cartridge;                      /* whole: bytes nobody has reported stay */
    uint8_t *marks, *followed;
    uint32_t *items;                            /* for each byte the number of its item */
    Run *runs;
    int run_count, run_room;
    size_t place;                               /* where it begins */
} Piece;

typedef struct Numbered { int number, piece; } Numbered;

struct Part {
    const char *name;
    const char *walker;
    Follow follow;
    bool is_table, walked;
    int size, count, entry;                     /* a table's: bytes of an entry in the cartridge, 0: made */
    Place first;
    const Source *source;
    Piece **pieces, **placed;                   /* all; and those with addresses, by these */
    int piece_count, placed_count, piece_room;
    Numbered *numbers;
    int number_count, number_room;
    size_t native_size;
};

bool converting_jp;

static struct {
    jmp_buf out;
    char *why;
    size_t room;
    void (*note)(const char *);
    const char *walker;
    const Lists *lists;
    Source rom, program;
    Part *sets, *tables;                        /* by their place in lists->sets and lists->fields */
    Item *items;
    size_t item_count, item_room;
    struct Sought { Place to; int set; const char *walker, *from; } *sought;        /* places that something leads to */
    size_t sought_count, sought_room;
    void **kept;
    size_t kept_count, kept_room;
} now;

/* ---- mistakes and memory ---- */

void stop(const char *format, ...)
{
    va_list values;
    int length = snprintf(now.why, now.room, "%s: ", now.walker);

    if (length >= 0 && (size_t)length < now.room) {
        va_start(values, format);
        vsnprintf(now.why + length, now.room - (size_t)length, format, values);
        va_end(values);
    }
    longjmp(now.out, 1);
}

void *keep(size_t bytes)
{
    void *made;

    if (now.kept_count == now.kept_room) {
        size_t room = now.kept_room ? now.kept_room * 2 : 1024;
        void **more = realloc(now.kept, room * sizeof *more);

        if (more == NULL)
            stop("out of memory");
        now.kept = more;
        now.kept_room = room;
    }
    made = calloc(1, bytes ? bytes : 1);
    if (made == NULL)
        stop("out of memory");
    now.kept[now.kept_count++] = made;
    return made;
}

/* A list with room for one more. */
static void *grown(void *list, size_t count, size_t *room, size_t size)
{
    void *more;

    if (count < *room)
        return list;
    *room = *room ? *room * 2 : 16;
    more = keep(*room * size);
    if (count)
        memcpy(more, list, count * size);
    return more;
}

static void *grown_int(void *list, int count, int *room, size_t size)
{
    size_t wide = (size_t)*room;

    list = grown(list, (size_t)count, &wide, size);
    *room = (int)wide;
    return list;
}

void put_bytes(Bytes *to, const void *data, size_t count)
{
    if (to->count + count > to->room) {
        size_t room = (to->count + count) * 2 + 64;
        uint8_t *more = keep(room);

        if (to->count)
            memcpy(more, to->data, to->count);
        to->data = more;
        to->room = room;
    }
    if (count)
        memcpy(to->data + to->count, data, count);
    to->count += count;
}

void put8(Bytes *to, unsigned value)
{
    uint8_t byte = (uint8_t)value;

    put_bytes(to, &byte, 1);
}

void put16(Bytes *to, unsigned value)
{
    put8(to, value);
    put8(to, value >> 8);
}

static void put32(Bytes *to, uint32_t value)
{
    put16(to, value);
    put16(to, value >> 16);
}

void put_zeros(Bytes *to, size_t count)
{
    put_bytes(to, keep(count), count);
}

/* ---- reading ---- */

const uint8_t *bytes_at(const Source *rom, Place at, int64_t count)
{
    if (rom->program != NULL && at >= PROGRAM)
        rom = rom->program;
    if (count < 0 || at < rom->base || at - rom->base + count > (int64_t)rom->count)
        stop("%06llX: outside of what is read there", (unsigned long long)at);
    return rom->data + (at - rom->base);
}

unsigned u8_at(const Source *rom, Place at) { return *bytes_at(rom, at, 1); }

unsigned u16_at(const Source *rom, Place at)
{
    const uint8_t *b = bytes_at(rom, at, 2);

    return b[0] | (unsigned)b[1] << 8;
}

unsigned u24_at(const Source *rom, Place at)
{
    const uint8_t *b = bytes_at(rom, at, 3);

    return b[0] | (unsigned)b[1] << 8 | (unsigned)b[2] << 16;
}

int s16_at(const Source *rom, Place at)
{
    int value = (int)u16_at(rom, at);

    return value < 0x8000 ? value : value - 0x10000;
}

int in_cartridge(Place at)
{
    if (at < CARTRIDGE || at >= CARTRIDGE + CARTRIDGE_BYTES)
        stop("%06llX: not in the cartridge", (unsigned long long)at);
    return (int)(at - CARTRIDGE);
}

/* The game's packing. A control byte, a 0, the unpacked size with its high byte first; then runs: a byte below 80 is
   followed by that many plus one bytes as they are; one from 80 on is a copy, with its length less 3 above the bits of the
   control byte's mask and the distance less 1 in these and the next byte. */
Bytes unpack(Place at)
{
    static const uint8_t masks[] = { 0x1F, 0x0F, 0x07, 0x03, 0x01, 0x00 };
    const Source *rom = &now.rom;
    const Place start = at;
    unsigned control = u8_at(rom, at);
    Bytes made = { 0 };

    if (control >= COUNT(masks) || u8_at(rom, at + 1) != 0)
        stop("%06llX: no packed block", (unsigned long long)start);

    const unsigned mask = masks[control], mask_bits = 5 - control;
    const size_t size = u8_at(rom, at + 2) << 8 | u8_at(rom, at + 3);

    at += 4;
    while (made.count < size) {
        unsigned code = u8_at(rom, at++);

        if (code < 0x80) {
            put_bytes(&made, bytes_at(rom, at, code + 1), code + 1);
            at += code + 1;
            continue;
        }
        size_t distance = ((code & mask) << 8 | u8_at(rom, at++)) + 1;
        if (distance > made.count)
            stop("%06llX: a copy from before the start of the block at %06llX", (unsigned long long)at - 2, (unsigned long long)start);
        for (unsigned left = ((code & 0x7F) >> mask_bits) + 3; left > 0; left--)
            put8(&made, made.data[made.count - distance]);
    }
    if (made.count != size)
        stop("%06llX: the block unpacks to %zX bytes and not %zX", (unsigned long long)start, made.count, size);
    return made;
}

/* ---- names ---- */

static int place_among(const char *const *names, int count, const char *name)
{
    for (int i = 0; i < count; i++)
        if (strcmp(names[i], name) == 0)
            return i;
    return -1;
}

static int set_number(const char *name)
{
    int number = place_among(now.lists->sets, now.lists->set_count, name);

    if (number < 0)
        stop("sets.inc has no set %s", name);
    return number;
}

static Part *table_named(const char *name)
{
    for (int i = 0; i < now.lists->field_count; i++)
        if (strcmp(now.lists->fields[i].name, name) == 0)
            return &now.tables[i];
    stop("tables.h has no table %s", name);
}

/* ---- pieces ---- */

static Place piece_end(const Piece *piece) { return piece->source.base + (Place)piece->source.count; }

/* How many of the placed pieces begin at `at` or before. */
static int placed_before(const Part *p, Place at)
{
    int low = 0, high = p->placed_count;

    while (low < high) {
        int middle = (low + high) / 2;

        if (p->placed[middle]->source.base <= at)
            low = middle + 1;
        else
            high = middle;
    }
    return low;
}

static Piece *piece_at(const Part *p, Place at)
{
    int number = placed_before(p, at);

    return number > 0 && at < piece_end(p->placed[number - 1]) ? p->placed[number - 1] : NULL;
}

static Piece *put_piece(Part *p, const Source *reads, const uint8_t *data, size_t count, Place at, bool whole, bool cartridge)
{
    Piece *piece = keep(sizeof *piece);
    int room = p->piece_room;

    piece->source = (Source){ .data = data, .count = count, .base = at };
    piece->reads = reads != NULL ? reads : &piece->source;
    piece->whole = whole;
    piece->cartridge = cartridge;
    piece->marks = keep(count);
    p->pieces = grown_int(p->pieces, p->piece_count, &p->piece_room, sizeof *p->pieces);
    p->placed = grown_int(p->placed, p->placed_count, &room, sizeof *p->placed);
    p->pieces[p->piece_count++] = piece;
    if (at == NOWHERE || count == 0)
        return piece;

    int number = placed_before(p, at);
    if ((number > 0 && piece_end(p->placed[number - 1]) > at) || (number < p->placed_count && piece_end(piece) > p->placed[number]->source.base))
        stop("%s: the bytes from %06llX on are put in twice", p->name, (unsigned long long)at);
    memmove(p->placed + number + 1, p->placed + number, (size_t)(p->placed_count - number) * sizeof *p->placed);
    p->placed[number] = piece;
    p->placed_count++;
    return piece;
}

/* ---- items ---- */

static void seek(const Part *from, Place to, int set)
{
    if (to == NOWHERE)
        return;
    now.sought = grown(now.sought, now.sought_count, &now.sought_room, sizeof *now.sought);
    now.sought[now.sought_count++] = (struct Sought){ to, set, now.walker, from->name };
}

static Item link_item(const Part *from, int kind, int size, Place to, const char *set, int was)
{
    Item item = { .was = was, .size = size, .kind = kind, .to = to, .set = set == NULL ? -1 : set_number(set) };

    seek(from, to, item.set);
    return item;
}

static Item made_item(const void *data, size_t count, int was)
{
    uint8_t *own = keep(count);

    if (count)
        memcpy(own, data, count);
    return (Item){ .was = was, .size = (int)count, .kind = MADE, .data = own };
}

static Item routine_item(Place to, int was) { return (Item){ .was = was, .size = 2, .kind = ROUTINE, .to = to }; }

static bool same_item(const Item *a, const Item *b)
{
    if (a->was != b->was || a->kind != b->kind || a->size != b->size)
        return false;
    if (a->kind == MADE)
        return memcmp(a->data, b->data, (size_t)a->size) == 0;
    return a->to == b->to && a->set == b->set;
}

static void set_item_of(Piece *piece, size_t first, Item item)
{
    if (piece->items == NULL)
        piece->items = keep(piece->source.count * sizeof *piece->items);
    now.items = grown(now.items, now.item_count, &now.item_room, sizeof *now.items);
    now.items[now.item_count] = item;
    piece->items[first] = (uint32_t)now.item_count++;
    memset(piece->marks + first, ITEM_REST, (size_t)item.was);
    piece->marks[first] = ITEM;
}

static void report(Part *p, Place at, Item item)
{
    Piece *piece = piece_at(p, at);

    if (piece == NULL || item.was < 1 || at + item.was > piece_end(piece))
        stop("%06llX: not %d bytes of %s", (unsigned long long)at, item.was, p->name);

    size_t first = (size_t)(at - piece->source.base);
    if (piece->marks[first] == ITEM && same_item(&now.items[piece->items[first]], &item))
        return;
    for (int i = 0; i < item.was; i++)
        if (piece->marks[first + (size_t)i] != UNREAD)
            stop("%06llX: these bytes are read in two ways", (unsigned long long)at);
    set_item_of(piece, first, item);
}

static void add_item(Part *p, Item item)
{
    static const uint8_t nothing;

    if (p->is_table && p->size != 0)
        stop("%s lies in the cartridge, and nothing can be added to it", p->name);
    item.was = 1;
    set_item_of(put_piece(p, NULL, &nothing, 1, NOWHERE, true, false), 0, item);
}

/* ---- what the walkers call ---- */

Part *out_set(const char *name, Follow follow)
{
    Part *s = &now.sets[set_number(name)];

    if (s->walked)
        stop("the set %s was already made by %s", name, s->walker);
    s->walked = true;
    s->walker = now.walker;
    s->follow = follow;
    return s;
}

Part *out_table(const char *name, int entry)
{
    Part *t = table_named(name);

    if (t->walked)
        stop("the table %s was already taken by %s", name, t->walker);
    t->walked = true;
    t->walker = now.walker;
    t->entry = entry;
    return t;
}

void set_stretch(Part *s, Place first, Place end)
{
    if (end <= first)
        stop("%s: the stretch from %06llX to %06llX", s->name, (unsigned long long)first, (unsigned long long)end);
    put_piece(s, &now.rom, bytes_at(&now.rom, first, end - first), (size_t)(end - first), first, s->follow == NULL, true);
}

void set_add(Part *s, const void *data, size_t count, Place at)
{
    uint8_t *own = keep(count);

    if (count)
        memcpy(own, data, count);
    put_piece(s, NULL, own, count, at, s->follow == NULL || at == NOWHERE, false);
}

void set_item(Part *s, int number)
{
    s->numbers = grown_int(s->numbers, s->number_count, &s->number_room, sizeof *s->numbers);
    s->numbers[s->number_count++] = (Numbered){ number, s->piece_count };
}

void set_start(Part *s, Place at) { seek(s, at, set_number(s->name)); }

bool set_known(const Part *s, Place at) { return piece_at(s, at) != NULL; }

int table_count(const Part *t) { return t->count; }

Place table_at(const Part *t, int i)
{
    if (t->size == 0)
        stop("%s is made and has no addresses", t->name);
    return t->first + (Place)i * t->size;
}

Place table_end(const Part *t) { return table_at(t, t->count); }

const Source *table_source(const Part *t) { return t->source; }

void table_add(Part *t, const void *data, size_t count)
{
    uint8_t *own = keep(count);

    if (t->size != 0)
        stop("%s lies in the cartridge, and nothing can be added to it", t->name);
    if (count)
        memcpy(own, data, count);
    put_piece(t, NULL, own, count, NOWHERE, true, false);
}

void plain(Part *p, Place at, int64_t count)
{
    const Place end = at + count;

    while (at < end) {
        Piece *piece = piece_at(p, at);

        if (piece == NULL)
            stop("%06llX: not in %s", (unsigned long long)at, p->name);
        Place last = end < piece_end(piece) ? end : piece_end(piece);
        for (; at < last; at++) {
            uint8_t *mark = &piece->marks[at - piece->source.base];

            if (*mark > PLAIN)
                stop("%06llX: these bytes are read in two ways", (unsigned long long)at);
            *mark = PLAIN;
        }
    }
}

void link_to(Part *p, Place at, Place to, const char *set, int was) { report(p, at, link_item(p, LINK, 2, to, set, was)); }
void any_link(Part *p, Place at, Place to, int was) { report(p, at, link_item(p, ANY_LINK, 3, to, NULL, was)); }
void wide_link(Part *p, Place at, Place to, const char *set, int was) { report(p, at, link_item(p, WIDE_LINK, 4, to, set, was)); }
void routine_at(Part *p, Place at, Place to, int was) { report(p, at, routine_item(to, was)); }
void put(Part *p, Place at, const void *data, size_t count, int was) { report(p, at, made_item(data, count, was)); }

/* A ScreenPlace: 0 for a tile of a set of tiles, the set, the tile. */
void tile_place(Part *p, Place at, const char *tiles, int tile, int was)
{
    int number = place_among(now.lists->tile_sets, now.lists->tile_set_count, tiles);

    if (number < 0 || tile < 0 || tile >= SIXTEEN_BITS)
        stop("%s has no place %d", tiles, tile);
    put(p, at, (uint8_t[]){ 0, (uint8_t)number, (uint8_t)tile, (uint8_t)(tile >> 8) }, 4, was);
}

void drop(Part *p, Place at, int count)
{
    if (count)
        report(p, at, made_item(NULL, 0, count));
}

void add_link(Part *p, Place to, const char *set) { add_item(p, link_item(p, LINK, 2, to, set, 1)); }
void add_wide_link(Part *p, Place to, const char *set) { add_item(p, link_item(p, WIDE_LINK, 4, to, set, 1)); }
void add_routine(Part *p, Place to) { add_item(p, routine_item(to, 1)); }

void link_table(const char *table, Place bank, const char *set, int gaps)
{
    Part *t = out_table(table, 0);

    for (int i = 0; i < t->count; i++) {
        Place at = table_at(t, i);
        unsigned link = u16_at(t->source, at);

        if (link == 0 && !gaps)
            stop("%s: nothing in entry %d at %06llX", table, i, (unsigned long long)at);
        link_to(t, at, link == 0 && gaps ? NOWHERE : near_to(bank, link), set, 2);
    }
}

const Span *span_of(Place at, const Span *spans, int count)
{
    for (int i = 0; i < count; i++)
        if (spans[i].first <= at && at < spans[i].end)
            return &spans[i];
    return NULL;
}

/* ---- laying out ---- */

static void lay_out(Part *p)
{
    size_t place = 0;

    for (int n = 0; n < p->piece_count; n++) {
        Piece *piece = p->pieces[n];
        size_t count = piece->source.count;

        piece->place = place;
        for (size_t at = 0; at < count;) {
            int kind = piece->marks[at];
            size_t first = at++;

            while (at < count && piece->marks[at] == (kind == ITEM ? ITEM_REST : kind))
                at++;
            if (kind == UNREAD && piece->whole)
                kind = PLAIN;
            piece->runs = grown_int(piece->runs, piece->run_count, &piece->run_room, sizeof *piece->runs);
            piece->runs[piece->run_count++] = (Run){ first, at - first, place, kind };
            if (kind == PLAIN)
                place += at - first;
            else if (kind == ITEM)
                place += (size_t)now.items[piece->items[first]].size;
        }
    }
    p->native_size = place;
}

/* Where in its set the byte lies that had this address. */
static size_t native_place(const Part *p, Place at)
{
    const Piece *piece = piece_at(p, at);

    if (piece == NULL)
        stop("a link leads to %06llX, which is not in %s", (unsigned long long)at, p->name);

    size_t offset = (size_t)(at - piece->source.base);
    int low = 0, high = piece->run_count;
    while (high - low > 1) {
        int middle = (low + high) / 2;

        if (piece->runs[middle].first <= offset)
            low = middle;
        else
            high = middle;
    }
    const Run *run = &piece->runs[low];
    if (run->kind == PLAIN)
        return run->place + offset - run->first;
    if (run->kind == UNREAD)
        stop("a link leads to %06llX, which was not read", (unsigned long long)at);
    if (offset != run->first || now.items[piece->items[offset]].size == 0)
        stop("a link leads to %06llX, which was left out or lies in something rewritten", (unsigned long long)at);
    return run->place;
}

/* The set a link leads into; the only one that has the place when the link does not say. */
static int set_with(Place to, int set)
{
    int found = -1;

    if (set >= 0)
        return set;
    for (int i = 0; i < now.lists->set_count; i++) {
        if (!set_known(&now.sets[i], to))
            continue;
        if (found >= 0)
            stop("%06llX is in %s and in %s", (unsigned long long)to, now.sets[found].name, now.sets[i].name);
        found = i;
    }
    if (found < 0)
        stop("%06llX is in no set", (unsigned long long)to);
    return found;
}

static unsigned routine_number(Place to)
{
    const ListRoutine *routines = now.lists->routines;
    int low = 0, high = now.lists->routine_count;

    if (to == NOWHERE)
        return 0;
    while (low < high) {
        int middle = (low + high) / 2;

        if (routines[middle].at < to)
            low = middle + 1;
        else
            high = middle;
    }
    if (low == now.lists->routine_count || routines[low].at != to)
        stop("routines.csv has no routine at %06llX", (unsigned long long)to);
    if (routines[low].number < 0)
        stop("%s, the routine at %06llX, is in no src/actor/routines_*.inc", routines[low].name, (unsigned long long)to);
    return (unsigned)routines[low].number;
}

static void write_item(Bytes *to, const Item *item)
{
    if (item->kind == MADE) {
        put_bytes(to, item->data, (size_t)item->size);
        return;
    }
    if (item->kind == ROUTINE) {
        put16(to, routine_number(item->to));
        return;
    }

    size_t place = item->kind == WIDE_LINK ? NO_WIDE_OFFSET : NO_LINK;
    int set = NO_SET;
    if (item->to != NOWHERE) {
        set = set_with(item->to, item->set);
        place = native_place(&now.sets[set], item->to);
        if (item->kind != WIDE_LINK && (now.sets[set].native_size > SIXTEEN_BITS || place >= NO_LINK))
            stop("%s has %zX bytes, too many for a link of 16 bits", now.sets[set].name, now.sets[set].native_size);
    }
    put16(to, (unsigned)place);
    if (item->kind == WIDE_LINK)
        put8(to, (unsigned)(place >> 16));
    if (item->kind != LINK)
        put8(to, (unsigned)set);
}

static void write_contents(Bytes *to, const Part *p)
{
    now.walker = p->walker;
    for (int n = 0; n < p->piece_count; n++) {
        const Piece *piece = p->pieces[n];

        for (int i = 0; i < piece->run_count; i++) {
            const Run *run = &piece->runs[i];

            if (run->kind == PLAIN)
                put_bytes(to, piece->source.data + run->first, run->count);
            else if (run->kind == ITEM)
                write_item(to, &now.items[piece->items[run->first]]);
        }
    }
}

/* ---- the steps ---- */

static void begin_parts(void)
{
    const Lists *lists = now.lists;

    now.walker = "tables.csv";
    now.sets = keep((size_t)lists->set_count * sizeof *now.sets);
    now.tables = keep((size_t)lists->field_count * sizeof *now.tables);
    for (int i = 0; i < lists->set_count; i++)
        now.sets[i] = (Part){ .name = lists->sets[i], .walker = "sets.inc" };
    for (int i = 0; i < lists->field_count; i++)
        now.tables[i] = (Part){ .name = lists->fields[i].name, .walker = "tables.csv", .is_table = true };

    for (int i = 0; i < lists->table_count; i++) {
        const ListTable *row = &lists->tables[i];
        Part *t = table_named(row->name);

        t->size = row->size;
        t->count = row->count;
        t->source = &now.rom;
        if (row->size == 0)
            continue;
        t->first = row->at;
        if (row->block >= 0) {
            Bytes block = unpack(row->block);
            Source *source = keep(sizeof *source);

            *source = (Source){ .data = block.data, .count = block.count };
            t->source = source;
        }
        size_t bytes = (size_t)row->count * (size_t)row->size;
        put_piece(t, t->source, bytes_at(t->source, t->first, (int64_t)bytes), bytes, t->first, true, row->block < 0);
    }
}

static void begin_link_tables(void)
{
    const Lists *lists = now.lists;

    now.walker = "links.csv";
    for (int i = 0; i < lists->link_count; i++) {
        Part *t = table_named(lists->links[i].table);

        t->walker = now.walker;
        t->walked = true;
        t->entry = 2;
        t->count++;
        add_link(t, lists->links[i].to, lists->links[i].set);
    }
}

static void run_walkers(void)
{
    static const struct { const char *name; void (*walk)(const Source *rom); } walkers[] = {
        { "actor_core.c", walk_actor_core }, { "actor_scripts.c", walk_actor_scripts }, { "bosses.c", walk_bosses },
        { "flight.c", walk_flight }, { "map_load.c", walk_map_load }, { "menu_screens.c", walk_menu_screens },
        { "object_draw.c", walk_object_draw }, { "object_life.c", walk_object_life }, { "object_move.c", walk_object_move },
        { "ring_look.c", walk_ring_look }, { "rings.c", walk_rings }, { "rules.c", walk_rules },
        { "save_screens.c", walk_save_screens }, { "scripts.c", walk_scripts }, { "effects.c", walk_effects },
        { "sound.c", walk_sound }, { "spells.c", walk_spells }, { "text.c", walk_text }, { "title.c", walk_title },
        { "world.c", walk_world },
    };

    for (int i = 0; i < COUNT(walkers); i++) {
        now.walker = walkers[i].name;
        walkers[i].walk(&now.rom);
    }
}

/* Reads from every place something leads to, until there are no new ones. */
static void follow_all(void)
{
    while (now.sought_count > 0) {
        struct Sought next = now.sought[--now.sought_count];

        now.walker = next.walker;
        Part *s = &now.sets[set_with(next.to, next.set)];
        Piece *piece = piece_at(s, next.to);
        if (piece == NULL)
            stop("%06llX, where %s leads: this is not in the set %s", (unsigned long long)next.to, next.from, s->name);
        if (s->follow == NULL)
            continue;

        size_t offset = (size_t)(next.to - piece->source.base);
        if (piece->followed == NULL)
            piece->followed = keep(piece->source.count);
        if (piece->followed[offset])
            continue;
        piece->followed[offset] = 1;
        now.walker = s->walker;
        s->follow(piece->reads, s, next.to);
    }
}

/* Entry n of a set that is read by number begins at n times the size of an entry. */
static void check_numbers(const Part *s)
{
    size_t step = 0;

    now.walker = s->walker;
    for (int i = 0; i < s->number_count; i++) {
        size_t number = (size_t)s->numbers[i].number;
        size_t place = s->numbers[i].piece < s->piece_count ? s->pieces[s->numbers[i].piece]->place : s->native_size;

        if (number == 0 && place == 0)
            continue;
        if (number == 0 || place == 0 || place % number)
            stop("entry %zu of %s begins at byte %zX", number, s->name, place);
        if (step != 0 && place / number != step)
            stop("the entries of %s are not all of one size", s->name);
        step = place / number;
    }
}

static void check_tables(void)
{
    for (int i = 0; i < now.lists->field_count; i++) {
        const ListField *field = &now.lists->fields[i];
        const Part *t = &now.tables[i];
        size_t size = t->native_size;

        now.walker = t->walker;
        if (!t->walked && (t->size == 0 || field->needs_walker))
            stop("no walker makes the table %s", t->name);
        if (t->size == 0 && t->entry && size != (size_t)t->entry * (size_t)t->count)
            stop("%s has %zu bytes, not %d entries of %d", t->name, size, t->count, t->entry);
        if (size == 0 || size % (size_t)field->entry || (t->entry && size % (size_t)t->entry) || (t->size == 0 && size % (size_t)t->count))
            stop("%s has %zu bytes, no whole number of its entries", t->name, size);
    }
}

/* The runs of a part's own bytes from the cartridge that are written or stand behind something that is. */
typedef struct Kept { Place first, end; const Part *part; } Kept;
static Kept *kept_runs(const Part *parts, int count, size_t *found)
{
    Kept *kept = NULL;
    size_t room = 0;

    *found = 0;
    for (int n = 0; n < count; n++) {
        for (int k = 0; k < parts[n].piece_count; k++) {
            const Piece *piece = parts[n].pieces[k];

            for (int i = 0; piece->cartridge && i < piece->run_count; i++) {
                const Run *run = &piece->runs[i];

                if (run->kind != PLAIN && !(run->kind == ITEM && now.items[piece->items[run->first]].size))
                    continue;
                kept = grown(kept, *found, &room, sizeof *kept);
                Place first = piece->source.base + (Place)run->first;
                kept[(*found)++] = (Kept){ first, first + (Place)run->count, &parts[n] };
            }
        }
    }
    return kept;
}

/* No byte of the original program goes into the file. */
static void check_program(const Part *parts, int count)
{
    const ListRoutine *routines = now.lists->routines;
    size_t kept_count;
    const Kept *kept = kept_runs(parts, count, &kept_count);
    uint8_t *program = keep(PROGRAM_SPAN);

    for (int i = 0; i < now.lists->routine_count; i++) {
        if (routines[i].at < CARTRIDGE || routines[i].at + routines[i].bytes > CARTRIDGE + PROGRAM_SPAN)
            stop("the routine %s lies nowhere", routines[i].name);
        memset(program + (routines[i].at - CARTRIDGE), 1, routines[i].bytes);
    }
    for (size_t i = 0; i < kept_count; i++) {
        now.walker = kept[i].part->walker;
        for (Place at = kept[i].first; at < kept[i].end; at++)
            if (program[at - CARTRIDGE])
                stop("%s has bytes of a routine at %06llX", kept[i].part->name, (unsigned long long)at);
    }
}

static int by_first(const void *a, const void *b)
{
    const Kept *one = a, *other = b;

    return one->first < other->first ? -1 : one->first > other->first;
}

static void check_shared(void)
{
    size_t count;
    Kept *kept = kept_runs(now.sets, now.lists->set_count, &count);

    now.walker = "sets.inc";
    if (count)
        qsort(kept, count, sizeof *kept, by_first);
    for (size_t i = 1; i < count; i++)
        if (kept[i].first < kept[i - 1].end)
            stop("the sets %s and %s share the bytes at %06llX", kept[i - 1].part->name, kept[i].part->name, (unsigned long long)kept[i].first);
}

static void list_unread(void)
{
    char text[200];

    for (int n = 0; now.note != NULL && n < now.lists->set_count; n++) {
        const Part *s = &now.sets[n];

        for (int k = 0; k < s->piece_count; k++) {
            const Piece *piece = s->pieces[k];

            for (int i = 0; i < piece->run_count; i++) {
                if (piece->runs[i].kind != UNREAD)
                    continue;
                snprintf(text, sizeof text, "%s: %s: %zu bytes at %06llX are not read", s->walker, s->name, piece->runs[i].count,
                         (unsigned long long)(piece->source.base + (Place)piece->runs[i].first));
                now.note(text);
            }
        }
    }
}

static Bytes join(void)
{
    const Lists *lists = now.lists;
    const int parts = lists->field_count + lists->set_count;
    Bytes contents = { 0 }, names = { 0 }, file = { 0 };
    size_t *ends = keep((size_t)(parts + 1) * sizeof *ends);
    size_t names_at = 32 + 8 * (size_t)parts + 4 * (size_t)lists->routine_name_count;

    for (int i = 0; i < parts; i++) {
        write_contents(&contents, i < lists->field_count ? &now.tables[i] : &now.sets[i - lists->field_count]);
        ends[i + 1] = contents.count;
    }
    for (int i = 0; i < lists->routine_name_count; i++)
        put_bytes(&names, lists->routine_names[i], strlen(lists->routine_names[i]) + 1);

    const size_t contents_at = names_at + names.count;
    put_bytes(&file, "SOMGDATA", 8);
    put32(&file, FORMAT);
    put32(&file, converting_jp);
    put32(&file, (uint32_t)(contents_at + contents.count));
    put32(&file, (uint32_t)lists->field_count);
    put32(&file, (uint32_t)lists->set_count);
    put32(&file, (uint32_t)lists->routine_name_count);
    for (int i = 0; i < parts; i++) {
        put32(&file, (uint32_t)(contents_at + ends[i]));
        put32(&file, (uint32_t)(ends[i + 1] - ends[i]));
    }
    for (int i = 0; i < lists->routine_name_count; i++) {
        put32(&file, (uint32_t)names_at);
        names_at += strlen(lists->routine_names[i]) + 1;
    }
    put_bytes(&file, names.data, names.count);
    put_bytes(&file, contents.data, contents.count);
    return file;
}

static Bytes run(const uint8_t *data)
{
    now.rom = (Source){ .data = data, .count = SOM_ROM_BYTES, .base = CARTRIDGE };
    Bytes program = unpack(PROGRAM_PACKED);
    now.program = (Source){ .data = program.data, .count = program.count, .base = PROGRAM };
    now.rom.program = &now.program;

    begin_parts();
    run_walkers();
    begin_link_tables();
    now.walker = "sets.inc";
    for (int i = 0; i < now.lists->set_count; i++)
        if (!now.sets[i].walked)
            stop("no walker makes the set %s", now.sets[i].name);
    follow_all();
    for (int i = 0; i < now.lists->field_count; i++)
        lay_out(&now.tables[i]);
    for (int i = 0; i < now.lists->set_count; i++) {
        lay_out(&now.sets[i]);
        check_numbers(&now.sets[i]);
    }
    check_tables();
    check_program(now.tables, now.lists->field_count);
    check_program(now.sets, now.lists->set_count);
    check_shared();
    list_unread();
    return join();
}

uint8_t *som_convert(const uint8_t *rom, int jp, size_t *count, char *why, size_t room, void (*note)(const char *text))
{
    uint8_t *volatile made = NULL;

    memset(&now, 0, sizeof now);
    now.why = why;
    now.room = room;
    now.note = note;
    now.walker = "convert.c";
    now.lists = &som_lists[jp != 0];
    converting_jp = jp != 0;
    if (setjmp(now.out) == 0) {
        Bytes file = run(rom);

        made = malloc(file.count);
        if (made == NULL)
            stop("out of memory");
        memcpy(made, file.data, file.count);
        *count = file.count;
    }
    for (size_t i = 0; i < now.kept_count; i++)
        free(now.kept[i]);
    free(now.kept);
    memset(&now, 0, sizeof now);
    return made;
}
