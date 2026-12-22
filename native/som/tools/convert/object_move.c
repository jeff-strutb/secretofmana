/* object_move.c: the objects of the map: their kinds, their animations (SET_OBJECT_ANIMATIONS), the pictures of their bodies
   (SET_PERSON_FRAMES, SET_ENEMY_FRAMES) and of what they hold (SET_HELD_FRAMES), and the tiles of the bodies (SET_BODY_TILES). All of it
   lies at the same places in both versions. */
#include "convert.h"

enum { KIND_SIZE = 16, MOST_BODY_PIECES = 12, MOST_HELD_PIECES = 10, TILE_UNIT = 64, NO_ANIMATION_BYTES = 0x63F };
#define SCRIPTS ((Place)0xD04F15)               /* what the scripts of the kinds are counted from */
#define ANIMATIONS ((Place)0xD10000)
#define NO_ANIMATION ((Place)0xD1FFFF)
#define HELD ((Place)0xD40000)
#define TILES ((Place)0xD50000)

static const Span link_lists[] = { { 0xD13040, 0xD13EB6 }, { 0xD149B6, 0xD15C00 } };    /* the last ones are 0xFFFF: no such animation */
static const Span frame_lists[] = { { 0xD10640, 0xD11040 }, { 0xD12040, 0xD13040 }, { 0xD13EB6, 0xD149B6 } };
static const Span steps[] = { { 0xD15C00, 0xD185C6 }, { 0xD19800, 0xD1EFF7 } };         /* other data lies between them */
static const Span person_lists = { 0xD20000, 0xD20A7A }, enemy_lists = { 0xD30000, 0xD306A6 }, held_lists = { 0xD43000, 0xD44B92 };

/* The tiles of the bodies lie in two runs. The holes in the first hold other things, and no body has a tile there: the last tile
   of 32 KB, an empty one, belongs to the tiles again. */
static const Span tile_runs[] = { { 0xD50000, 0xDA1000 }, { 0xDC0000, 0xDCD240 } };
static const Span tile_holes[] = { { 0xD8FB80, 0xD8FFE0 }, { 0xD97DC0, 0xD97FE0 }, { 0xD9FBA0, 0xD9FFE0 } };

/* Their pictures are their own code's, and all links of their kinds are 0xFFFF. */
static bool is_great_enemy(int kind) { return kind >= 0x57 && kind < 0x80; }

/* ---- the kinds ---- */

/* Where a list lies in a set; NOWHERE if the link is none, or leads behind the lists of that set. */
static Place list_in(Place at, unsigned link, Span lists)
{
    if (link == 0xFFFF || lists.first + link >= lists.end)
        return NOWHERE;
    if (link & 1)
        stop("%06llX: the list at %04X begins between two links", (unsigned long long)at + 2, link);
    return lists.first + link;
}

/* Where in the set the tiles of a body begin, in units of 64 bytes. */
static unsigned tile_unit(Place at, Place tiles)
{
    Place before = 0;

    for (int i = 0; i < COUNT(tile_runs); i++) {
        if (span_of(tiles, &tile_runs[i], 1))
            return (unsigned)((before + tiles - tile_runs[i].first) / TILE_UNIT);
        before += tile_runs[i].end - tile_runs[i].first;
    }
    stop("%06llX: the tiles at %06llX are not among those of the bodies", (unsigned long long)at, (unsigned long long)tiles);
}

/* 16 bytes: the place of the tiles with the traits, the list of body pictures, the height with the shadow, the lists of the
   animations and of the deeds, the script, two frame lists, the sound of the blows. */
static void kinds(const Source *rom, Part *table)
{
    static const uint8_t link_fields[] = { 0, 2, 5, 7, 0x0B, 0x0D };

    for (int kind = 0; kind < table_count(table) / KIND_SIZE; kind++) {
        const Place at = table_at(table, kind * KIND_SIZE);
        const bool great = is_great_enemy(kind);
        const unsigned place = u16_at(rom, at), bodies = u16_at(rom, at + 2), height = u8_at(rom, at + 4);
        unsigned unit = 0;

        for (int i = 0; i < COUNT(link_fields); i++)
            if ((u16_at(rom, at + link_fields[i]) == 0xFFFF) != great)
                stop("%06llX: kind %02X has only a part of the links", (unsigned long long)at, kind);
        if (!great)
            unit = tile_unit(at, TILES + ((Place)(place >> 10 & 7) << 16) + (place & 0x3FF) * TILE_UNIT);
        put(table, at, (uint8_t[]){ (uint8_t)unit, (uint8_t)(unit >> 8), place >> 8 & 0xE0 }, 3, 2);

        /* One list of body pictures, which can mean either set. Each half of the link becomes the one for its set. */
        link_to(table, at + 2, list_in(at, bodies, person_lists), "PERSON_FRAMES", 1);
        link_to(table, at + 3, list_in(at, bodies, enemy_lists), "ENEMY_FRAMES", 1);

        put(table, at + 4, (uint8_t[]){ height & 0x7F, (uint8_t)(height >> 7) }, 2, 1);
        for (int i = 2; i < COUNT(link_fields); i++)
            link_to(table, at + link_fields[i], great ? NOWHERE : ANIMATIONS + u16_at(rom, at + link_fields[i]), "OBJECT_ANIMATIONS", 2);
        link_to(table, at + 9, SCRIPTS + u16_at(rom, at + 9), "ACTOR_SCRIPTS", 2);
        plain(table, at + 0x0F, 1);
    }
}

/* ---- the tiles ---- */

/* The two runs. The holes are filled with zeros, so that every tile keeps its distance to the first one of its body. The second run
   is added as bytes, for the map's tiles and turning pictures use parts of it too (map_load.c). */
static void body_tiles(const Source *rom, Part *s)
{
    Place first = tile_runs[0].first;

    for (int i = 0; i < COUNT(tile_holes); i++) {
        size_t hole = (size_t)(tile_holes[i].end - tile_holes[i].first);

        set_stretch(s, first, tile_holes[i].first);
        set_add(s, keep(hole), hole, NOWHERE);
        first = tile_holes[i].end;
    }
    set_stretch(s, first, tile_runs[0].end);
    first = tile_runs[1].first;
    set_add(s, bytes_at(rom, first, tile_runs[1].end - first), (size_t)(tile_runs[1].end - first), NOWHERE);
}

/* ---- the animations ---- */

static int order_size(unsigned order)
{
    if (order < 0xB0 || order >= 0xFB)
        return 1;
    if (order < 0xF0)
        return 2;
    return order == 0xF8 || order == 0xFA ? 4 : 3;
}

/* A list, which is taken whole with all of its sort beside it, or the steps of one animation. A step has two bytes. An order
   is a byte from 0x80 on, with 0 to 3 more behind it. 0xF1 goes to steps somewhere else, and another order can come back
   behind it. 0xFF starts the animation over, and with 0x89 the object is gone. */
static void animation(const Source *rom, Part *s, Place at)
{
    const Span *list = span_of(at, frame_lists, COUNT(frame_lists));

    if (list != NULL) {
        plain(s, list->first, list->end - list->first);
        return;
    }
    list = span_of(at, link_lists, COUNT(link_lists));
    if (list != NULL) {
        for (Place link = list->first; link < list->end; link += 2)
            link_to(s, link, ANIMATIONS + u16_at(rom, link), "OBJECT_ANIMATIONS", 2);
        return;
    }
    for (;;) {
        unsigned order = u8_at(rom, at);
        int size = order < 0x80 ? 2 : order_size(order);

        if (order == 0xF1) {
            plain(s, at, 1);
            any_link(s, at + 1, ANIMATIONS + u16_at(rom, at + 1), 2);
        } else {
            plain(s, at, size);
        }
        if (order == 0x89 || order == 0xFF)
            return;
        at += size;
    }
}

/* ---- the pictures of the bodies ---- */

static void link_all(const Source *rom, Part *s, Span lists, const char *name)
{
    for (Place link = lists.first; link < lists.end; link += 2) {
        unsigned to = u16_at(rom, link);

        link_to(s, link, to == 0xFFFF ? NOWHERE : near_to(link, to), name, 2);
    }
}

/* All lists, or one picture: a byte with the number of pieces (0 counts as 1), bit 4 the long form of the boxes, bits 6 and 5
   a box each; words for four tiles a piece, one or with bit 15 up to 16 at a time; two bytes a piece; the boxes. */
static void body_frame(const Source *rom, Part *s, Place at, Span lists, const char *name)
{
    if (span_of(at, &lists, 1)) {
        link_all(rom, s, lists, name);
        return;
    }
    unsigned form = u8_at(rom, at);
    int pieces = form & 0x0F ? form & 0x0F : 1;
    Place end = at + 1;
    if (pieces > MOST_BODY_PIECES)
        stop("%06llX: a body of %d pieces", (unsigned long long)at, pieces);
    for (int tiles = pieces * 4; tiles > 0; end += 2) {
        unsigned word = u16_at(rom, end);

        tiles -= word & 0x8000 ? (int)(word & 0x0F) + 1 : 1;
    }
    end += pieces * 2 + (int)((form >> 6 & 1) + (form >> 5 & 1)) * (form & 0x10 ? 3 : 2);
    plain(s, at, end - at);
}

static void person_frame(const Source *rom, Part *s, Place at) { body_frame(rom, s, at, person_lists, "PERSON_FRAMES"); }
static void enemy_frame(const Source *rom, Part *s, Place at) { body_frame(rom, s, at, enemy_lists, "ENEMY_FRAMES"); }

/* All lists, or one picture: a byte with the number of pieces, bit 4 the long form of the box, bit 6 the box; bytes for four
   tiles a piece, one tile, or with bit 7 up to 64 and a second byte; two bytes a piece; the box. */
static void held_frame(const Source *rom, Part *s, Place at)
{
    if (span_of(at, &held_lists, 1)) {
        link_all(rom, s, held_lists, "HELD_FRAMES");
        return;
    }
    unsigned form = u8_at(rom, at);
    int pieces = form & 0x0F;
    Place end = at + 1;
    if (pieces > MOST_HELD_PIECES)
        stop("%06llX: something held of %d pieces", (unsigned long long)at, pieces);
    for (int tiles = pieces * 4; tiles > 0;) {
        unsigned code = u8_at(rom, end);

        tiles -= code & 0x80 ? (int)(code & 0x3F) + 1 : 1;
        end += code & 0x80 ? 2 : 1;
    }
    end += pieces * 2 + (int)(form >> 6 & 1) * (form & 0x10 ? 3 : 2);
    plain(s, at, end - at);
}

void walk_object_move(const Source *rom)
{
    Part *animations = out_set("OBJECT_ANIMATIONS", animation);
    Bytes none = { 0 };

    set_stretch(animations, frame_lists[0].first, frame_lists[0].end);
    set_stretch(animations, frame_lists[1].first, link_lists[1].end);           /* the lists of both sorts lie one behind the other */
    for (int i = 0; i < COUNT(steps); i++)
        set_stretch(animations, steps[i].first, steps[i].end);

    /* An event makes a man of map 368 pose in a way his kind has none for. The original then reads on from the bank's last byte at its
       beginning, where a table of other things gives him steps enough to outlast the event. */
    put_bytes(&none, bytes_at(rom, NO_ANIMATION, 1), 1);
    put_bytes(&none, bytes_at(rom, ANIMATIONS, NO_ANIMATION_BYTES), NO_ANIMATION_BYTES);
    put8(&none, 0xFF);
    set_add(animations, none.data, none.count, NO_ANIMATION);

    set_stretch(out_set("PERSON_FRAMES", person_frame), person_lists.first, 0xD27D0C);
    set_stretch(out_set("ENEMY_FRAMES", enemy_frame), enemy_lists.first, 0xD36668);
    Part *held = out_set("HELD_FRAMES", held_frame);
    set_stretch(held, held_lists.first, held_lists.end);
    set_stretch(held, 0xD4C124, 0xD4FDB3);

    body_tiles(rom, out_set("BODY_TILES", NULL));
    kinds(rom, out_table("object_kinds", 20));

    Part *lists = out_table("shape_frame_lists", 0);
    for (int i = 0; i < table_count(lists); i++)
        link_to(lists, table_at(lists, i), ANIMATIONS + u16_at(rom, table_at(lists, i)), "OBJECT_ANIMATIONS", 2);
    Part *shapes = out_table("shape_held_table", 0);    /* two words for each shape: its tiles, its list */
    for (int i = 1; i < table_count(shapes); i += 2)
        link_to(shapes, table_at(shapes, i), HELD + u16_at(rom, table_at(shapes, i)), "HELD_FRAMES", 2);
}
