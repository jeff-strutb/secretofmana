/*
 * art.c: the pictures of the "New Game +", made from the game's own. Nothing here is somebody else's: a picture is one of the cartridge's
 * with other colours, a part of one, two of them put together, or a few dots written out below.
 *
 * Each piece of work changes a copy of the converted data, and what is then different is a pack. What comes out: "SOMGART2", all its bytes
 * and how many packs; then each pack: its name (32 bytes), its bytes, and runs: which part of game.dat, how many bytes, where in the part,
 * the bytes. All numbers are of 32 bits, the low byte first. A pack that says OWN has one run that belongs to no part: the game reads it
 * where it is (src/plus/art.c).
 */
#include <stdlib.h>
#include <string.h>

#include "convert.h"
#include "lists.h"

enum { HEAD = 32, TABLES_AT = 20, SETS_AT = 24, NAME = 32, APART = 12 };

static struct {
    const uint8_t *was;             /* the American version's data */
    const uint8_t *japanese;        /* the other's, or NULL */
    uint8_t *is;                    /* the copy that is changed */
    size_t size;
    char *why;
    size_t room;
    bool failed;
} now;

static void fail(const char *what, const char *name)
{
    if (!now.failed)
        snprintf(now.why, now.room, "the pictures of the New Game +: %s: %s", what, name);
    now.failed = true;
}

/* ---- the parts of the data ---- */

static uint32_t u32_of(const uint8_t *at) { return at[0] | at[1] << 8 | at[2] << 16 | (uint32_t)at[3] << 24; }
static int u16_of(const uint8_t *at) { return at[0] | at[1] << 8; }

static void set16(uint8_t *at, int value)
{
    at[0] = (uint8_t)value;
    at[1] = (uint8_t)(value >> 8);
}

static void set32(uint8_t *at, size_t value)
{
    for (int i = 0; i < 4; i++)
        at[i] = (uint8_t)(value >> 8 * i);
}

/* A table's or a set's number among the parts. */
static uint32_t part_of(const char *name)
{
    const Lists *lists = &som_lists[0];

    for (int i = 0; i < lists->field_count; i++)
        if (strcmp(lists->fields[i].name, name) == 0)
            return (uint32_t)i;
    for (int i = 0; i < lists->set_count; i++)
        if (strcmp(lists->sets[i], name) == 0)
            return (uint32_t)(lists->field_count + i);
    fail("there is no such part", name);
    return 0;
}

static uint32_t place_of(const uint8_t *version, uint32_t part) { return u32_of(version + HEAD + 8 * part); }
static uint32_t size_of(uint32_t part) { return u32_of(now.was + HEAD + 8 * part + 4); }

/* As the cartridge has it, and the copy to be changed. */
static const uint8_t *plain_part(const char *name) { return now.was + place_of(now.was, part_of(name)); }
static uint8_t *changed_part(const char *name) { return now.is + place_of(now.was, part_of(name)); }

/* ---- packs ---- */

typedef struct Out { uint8_t *data; size_t count, room; } Out;
static Out out;

/* Bytes behind what is there, NULL for zeros. */
static void add(const void *data, size_t count)
{
    if (now.failed)
        return;
    if (out.count + count > out.room) {
        size_t room = (out.count + count) * 2;
        uint8_t *more = realloc(out.data, room);

        if (more == NULL) {
            fail("there is no memory", "");
            return;
        }
        out.data = more;
        out.room = room;
    }
    if (data != NULL)
        memcpy(out.data + out.count, data, count);
    else
        memset(out.data + out.count, 0, count);
    out.count += count;
}

static void add32(size_t value)
{
    uint8_t bytes[4];

    set32(bytes, value);
    add(bytes, sizeof bytes);
}

static size_t pack_start;
static int packs;

static void begin_pack(const char *name)
{
    pack_start = out.count;
    packs++;
    add(name, strlen(name));
    add(NULL, NAME - strlen(name));
    add32(0);
}

static void end_pack(void)
{
    if (!now.failed)
        set32(out.data + pack_start + NAME, out.count - pack_start - NAME - 4);
}

static void put_run(uint32_t part, size_t at, const uint8_t *data, size_t count)
{
    add32(part);
    add32(count);
    add32(at);
    add(data, count);
    add(NULL, (4 - count % 4) % 4);
}

/* A pack that is OWN. */
static void put_own(const char *name, const uint8_t *data, size_t count)
{
    begin_pack(name);
    put_run(0, 0, data, count);
    end_pack();
}

/* The runs in which one part is another; two that are close by are one. */
static void compare_part(uint32_t part, const uint8_t *was, const uint8_t *is, size_t size)
{
    size_t from = 0;

    while (from < size) {
        if (was[from] == is[from]) {
            from++;
            continue;
        }
        size_t end = from + 1;
        for (size_t i = end; i < size && i < end + APART; i++)
            if (was[i] != is[i])
                end = i + 1;
        put_run(part, from, is + from, end - from);
        from = end;
    }
}

/* What has been changed since the last time is a feature's pack, and the copy is the cartridge's again. */
static void put_changes(const char *name)
{
    const uint32_t parts = u32_of(now.was + TABLES_AT) + u32_of(now.was + SETS_AT);

    begin_pack(name);
    for (uint32_t i = 0; i < parts && !now.failed; i++)
        compare_part(i, now.was + place_of(now.was, i), now.is + place_of(now.was, i), size_of(i));
    end_pack();
    memcpy(now.is, now.was, now.size);
}

/* ---- dots and colours ---- */

enum { TILE = 8 };                              /* dots each way */

/* The byte of a row of a tile that has one bit of its dots. With three planes they stand side by side, else two and two. */
static int plane_place(int planes, int row, int plane) { return planes == 3 ? row * 3 + plane : row * 2 + plane % 2 + plane / 2 * 16; }

static int dot_of(const uint8_t *tile, int planes, int x, int y)
{
    int dot = 0;

    for (int plane = 0; plane < planes; plane++)
        dot |= (tile[plane_place(planes, y, plane)] >> (TILE - 1 - x) & 1) << plane;
    return dot;
}

static void set_dot(uint8_t *tile, int planes, int x, int y, int dot)
{
    for (int plane = 0; plane < planes; plane++) {
        uint8_t *at = &tile[plane_place(planes, y, plane)];

        *at = (uint8_t)((*at & ~(1 << (TILE - 1 - x))) | (dot >> plane & 1) << (TILE - 1 - x));
    }
}

/* A picture of tiles that stand in rows, `wide` of them side by side. */
typedef struct Picture { uint8_t *tiles; int planes, wide; } Picture;

static uint8_t *tile_at(const Picture *p, int x, int y) { return p->tiles + (y / TILE * p->wide + x / TILE) * TILE * p->planes; }
static int dot_at(const Picture *p, int x, int y) { return dot_of(tile_at(p, x, y), p->planes, x % TILE, y % TILE); }
static void put_dot(const Picture *p, int x, int y, int dot) { set_dot(tile_at(p, x, y), p->planes, x % TILE, y % TILE, dot); }

static int red(int colour) { return colour & 31; }
static int green(int colour) { return colour >> 5 & 31; }
static int blue(int colour) { return colour >> 10 & 31; }
static int brightness(int colour) { return 2 * red(colour) + 4 * green(colour) + blue(colour); }

/* ---- icons, and what goes by their colours ---- */

enum { ICON_COLOURS = 5, ICON_BYTES = 96, ICON = 16, ICON_CLEAR = 7, ICON_ROW = 2, ICONS_WEAPONS = 50, WEAPONS = 72 };

static Picture icon(int number) { return (Picture){ changed_part("ring_icon_pictures") + number * ICON_BYTES, 3, 2 }; }

/* The five colours of a set, the brightest first. In every icon they are: a gleam, light, middle, dark, and the lines round it. */
static void by_brightness(int set, int colours[ICON_COLOURS])
{
    const uint8_t *from = plain_part("ring_icon_colors") + set * ICON_COLOURS * 2;

    for (int i = 0; i < ICON_COLOURS; i++) {
        const int colour = u16_of(from + 2 * i);
        int at = i;

        for (; at > 0 && brightness(colours[at - 1]) < brightness(colour); at--)
            colours[at] = colours[at - 1];
        colours[at] = colour;
    }
}

/* For each set of colours three: what is light, middle and dark, for clothes in the colours of the armour. */
static void make_shades(void)
{
    enum { SHADES = 3, SETS = 256 };
    const int sets = (int)size_of(part_of("ring_icon_colors")) / (ICON_COLOURS * 2);
    uint8_t made[SETS * SHADES * 2];
    int colours[ICON_COLOURS];

    for (int set = 0; set < sets && set < SETS; set++) {
        by_brightness(set, colours);
        for (int i = 0; i < SHADES; i++)
            set16(made + (set * SHADES + i) * 2, colours[1 + i]);
    }
    put_own("SHADES", made, (size_t)sets * SHADES * 2);
}

/* A weapon in the hand has the colours of its icon, but for the dark lines round it. */
static void make_weapon_colours(void)
{
    enum { RECORD = 15, COLOURS_AT = 7, LINES = 3, FROM_ICON = 0 };
    static const int from[ICON_COLOURS] = { 0, 1, 3, LINES, 2 };
    const uint8_t *icons = plain_part("ring_icons"), *weapons = plain_part("weapons"), *held = plain_part("effect_colours");
    uint8_t made[WEAPONS * ICON_COLOURS * 2];
    int colours[ICON_COLOURS];

    for (int weapon = 0; weapon < WEAPONS; weapon++) {
        const uint8_t *own = held + weapons[weapon * RECORD + COLOURS_AT] * ICON_COLOURS * 2;

        by_brightness(icons[(ICONS_WEAPONS + weapon) * ICON_ROW + 1], colours);
        for (int i = 0; i < ICON_COLOURS; i++)
            set16(made + (weapon * ICON_COLOURS + i) * 2, i == LINES ? u16_of(own + 2 * i) : colours[from[i]]);
    }
    put_own("WEAPON_COLOURS", made, sizeof made);
}

/* In the icon of the skills a staff stands beside the sword. */
static void draw_staff(void)
{
    enum { SKILLS = 171, LEFT = 9, TOP = 6 };
    static const char staff[][8] = { "....11.", "...1211", "...1111", "..3.11.", ".23....", "23.....", "3......", ".......", "......." };
    const Picture to = icon(SKILLS);

    for (int y = 0; y < (int)COUNT(staff); y++)
        for (int x = 0; staff[y][x] != 0; x++)
            put_dot(&to, LEFT + x, TOP + y, staff[y][x] == '.' ? ICON_CLEAR : staff[y][x] - '0');
}

/* A dot of the first picture of an enemy, 0 where there is none; places are counted from its middle. */
static int enemy_dot(int kind, int x, int y)
{
    enum { KIND = 20, FRAMES_AT = 5, PIECE = 16, PIECES = 15, MOST = PIECES * 4, RUN = 0x8000, IN_A_ROW = 0x4000, ACROSS = 0x80 };
    const uint8_t *own = plain_part("object_kinds") + kind * KIND, *frames = plain_part("ENEMY_FRAMES");
    const uint8_t *at = frames + u16_of(frames + u16_of(own + FRAMES_AT)), *tiles = plain_part("BODY_TILES") + u16_of(own) * 64;
    const int pieces = *at & 15 ? *at & 15 : 1;
    int list[MOST + 16], count = 0;

    for (at++; count < pieces * 4; at += 2) {
        const int word = u16_of(at), more = word & RUN ? word & 15 : 0;

        for (int i = 0; i <= more; i++)
            list[count++] = (word >> 4 & 0x3FF) + (word & RUN && word & IN_A_ROW ? i : 0);
    }
    for (int i = 0; i < pieces; i++, at += 2) {
        const int down = y - (((at[0] & 0x7F) ^ 0x40) - 0x40);
        int across = x - (((at[1] & 0x7F) ^ 0x40) - 0x40);

        if (across < 0 || across >= PIECE || down < 0 || down >= PIECE)
            continue;
        if (at[1] & ACROSS)
            across = PIECE - 1 - across;
        const int dot = dot_of(tiles + list[4 * i + down / TILE * 2 + across / TILE] * 32, 4, across % TILE, down % TILE);
        if (dot != 0)
            return dot;
    }
    return 0;
}

/* The cap of a Mushboom, a little narrower, in the red of the Ruby Armet and with a light heart. */
static void draw_mushroom_cap(void)
{
    enum { MUSHBOOM = 2, EMPTY_ICON = 119, HELMET = 134, WIDE = 22, LEFT = -11, TOP = -12, ROWS = 14 };
    static const uint8_t colours[16] = { ICON_CLEAR, 5, 1, 1, 1, 4, 4, 4, 3, 2, 2, 3, 3, 2, 1, 2 };
    const Picture to = icon(EMPTY_ICON);

    for (int y = 0; y < ICON; y++)
        for (int x = 0; x < ICON; x++) {
            const int from = (x * WIDE + WIDE / 2) / ICON;

            put_dot(&to, x, y, y >= 1 && y <= ROWS ? colours[enemy_dot(MUSHBOOM, LEFT + from, TOP + y - 1)] : ICON_CLEAR);
        }
    changed_part("ring_icons")[HELMET * ICON_ROW] = EMPTY_ICON;
}

/* The nut that nobody can have is one ring in another: a coconut cut in two, its shell the walnut's. The set is behind all others. */
static void colour_coconut(void)
{
    enum { NUT = 196, WALNUT_SET = 136, WHITE = 0x7FFF, SHADE = 0x5F7C, HOLLOW = 0x4AD6 };
    const int set = (int)size_of(part_of("ring_icon_colors")) / (ICON_COLOURS * 2);
    const uint8_t *walnut = plain_part("ring_icon_colors") + WALNUT_SET * ICON_COLOURS * 2;
    const int colours[ICON_COLOURS] = { HOLLOW, SHADE, WHITE, u16_of(walnut + 4), u16_of(walnut + 8) };
    uint8_t made[ICON_COLOURS * 2];

    for (int i = 0; i < ICON_COLOURS; i++)
        set16(made + 2 * i, colours[i]);
    begin_pack("FAERIE_COCONUT_REPLACEMENT");
    put_run(part_of("ring_icon_colors"), (size_t)set * sizeof made, made, sizeof made);
    put_run(part_of("ring_icons"), NUT * ICON_ROW + 1, &(uint8_t){ (uint8_t)set }, 1);
    end_pack();
}

/* A spell has the picture of another, in the colours of darkness. */
static void take_icon(int spell, int from)
{
    enum { DARKNESS = 188 };
    uint8_t *icons = changed_part("ring_icons");

    icons[spell * ICON_ROW] = icons[from * ICON_ROW];
    icons[spell * ICON_ROW + 1] = DARKNESS;
}

/* ---- the heroes and the enemies ---- */

/*
 * The girl's light yellow is in her hair and in the folds of her dress, and her bracelets have the greens of her ribbon. With the hair's
 * own light one and the dress's light one for the first, a colour is left, and the bracelets get it: so they can go by what she wears on
 * her arms. Two tiles side by side are looked at together.
 */
enum { HER_HAIR_FIRST = 2, HER_HAIR_LAST = 4, HER_SKIN_LAST = 6, HER_LIGHT = 7, HER_RIBBON_DARK, HER_RIBBON_LIGHT, HER_DRESS_FIRST,
    HER_DRESS_LIGHT = 12, HER_FREE_ONE };
enum { PAIR = 16 };

static bool is_ribbon(int dot) { return dot == HER_RIBBON_DARK || dot == HER_RIBBON_LIGHT; }
static bool is_hair(int dot) { return dot >= HER_HAIR_FIRST && dot <= HER_HAIR_LAST; }
static bool is_dress(int dot) { return dot >= HER_DRESS_FIRST && dot <= HER_DRESS_LIGHT; }
static bool is_skin(int dot) { return dot > HER_HAIR_LAST && dot <= HER_LIGHT; }

/* How many of the dots round one are of a kind. */
static int count_round(const Picture *p, int x, int y, bool (*kind)(int dot))
{
    int count = 0;

    for (int j = y - 1; j <= y + 1; j++)
        for (int i = x - 1; i <= x + 1; i++)
            if ((i != x || j != y) && i >= 0 && i < PAIR && j >= 0 && j < TILE)
                count += kind(dot_at(p, i, j));
    return count;
}

/* The dots of the ribbon's colours that hang together with this one, into `blob`; how many. */
static int find_blob(const Picture *p, bool seen[TILE][PAIR], int x, int y, uint8_t blob[TILE * PAIR][2])
{
    int count = 0;

    blob[count][0] = (uint8_t)x;
    blob[count++][1] = (uint8_t)y;
    seen[y][x] = true;
    for (int n = 0; n < count; n++)
        for (int j = blob[n][1] - 1; j <= blob[n][1] + 1; j++)
            for (int i = blob[n][0] - 1; i <= blob[n][0] + 1; i++)
                if (i >= 0 && i < PAIR && j >= 0 && j < TILE && !seen[j][i] && is_ribbon(dot_at(p, i, j))) {
                    seen[j][i] = true;
                    blob[count][0] = (uint8_t)i;
                    blob[count++][1] = (uint8_t)j;
                }
    return count;
}

static void free_her_colour(uint8_t *tiles, int pairs)
{
    enum { BRACELET_MOST = 14, BYTES = 64 };

    for (int n = 0; n < pairs; n++) {
        uint8_t was[BYTES], blob[TILE * PAIR][2];
        bool seen[TILE][PAIR] = { { false } };
        const Picture from = { was, 4, 2 }, to = { tiles + n * BYTES, 4, 2 };

        memcpy(was, to.tiles, BYTES);
        for (int y = 0; y < TILE; y++)
            for (int x = 0; x < PAIR; x++) {
                const int dot = dot_at(&from, x, y);

                if (dot == HER_FREE_ONE) {
                    const int others = count_round(&from, x, y, is_hair) + count_round(&from, x, y, is_skin);
                    put_dot(&to, x, y, count_round(&from, x, y, is_dress) > others ? HER_DRESS_LIGHT : HER_LIGHT);
                }
                if (!is_ribbon(dot) || seen[y][x])
                    continue;
                const int count = find_blob(&from, seen, x, y, blob);
                int skin = 0, hair = 0;
                for (int i = 0; i < count; i++) {
                    skin += count_round(&from, blob[i][0], blob[i][1], is_skin);
                    hair += count_round(&from, blob[i][0], blob[i][1], is_hair);
                }
                for (int i = 0; i < count && count <= BRACELET_MOST && skin > hair; i++)
                    if (dot_at(&from, blob[i][0], blob[i][1]) == HER_RIBBON_LIGHT)
                        put_dot(&to, blob[i][0], blob[i][1], HER_FREE_ONE);
            }
    }
}

static void retouch_her(void)
{
    enum { FIRST = 1024, BEHIND = 2044, FACE = 2, BODY = 32, FACE_BYTES = 128, IN_A_MENU = 8 };

    free_her_colour(changed_part("BODY_TILES") + FIRST * BODY, (BEHIND - FIRST) / 2);
    free_her_colour(changed_part("STATUS_ICONS") + FACE_BYTES, FACE);
    free_her_colour(changed_part("menu_hero_2_tiles"), IN_A_MENU / 2);
}

/* The heart of these two flowers has a colour that nobody set; it is that of their pollen. */
static void colour_flowers(void)
{
    enum { LULLABUD = 4, TRAP_FLOWER = 43, COLOURS = 15, POLLEN = 13 };
    static const int flowers[] = { LULLABUD, TRAP_FLOWER };

    for (int i = 0; i < (int)COUNT(flowers); i++) {
        uint8_t *set = changed_part("object_colour_sets") + flowers[i] * COLOURS * 2;

        memcpy(set + (COLOURS - 1) * 2, set + POLLEN * 2, 2);
    }
}

/* ---- the second looks of weapons ---- */

enum { HELD_BYTES = 24, LOOK_TILES = 64, HELD_LINES = 4, FULL = TILE * TILE };

static bool held_clear(int dot) { return dot == 0 || dot > ICON_COLOURS; }

/* A dot of a tile, 0 beyond its edge. */
static int dot_or_none(const int dots[FULL], int x, int y) { return x < 0 || x >= TILE || y < 0 || y >= TILE ? 0 : dots[y * TILE + x]; }

/* The colour most of the four dots beside one have, of those that are clear or not lines; 0: none. `lines`: they count too. */
static int beside(const int dots[FULL], int x, int y, bool lines)
{
    static const int ways[4][2] = { { 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 } };
    int count[8] = { 0 }, best = 0;

    for (int i = 0; i < 4; i++) {
        const int dot = dot_or_none(dots, x + ways[i][0], y + ways[i][1]);

        if (!held_clear(dot) && (lines || dot != HELD_LINES) && ++count[dot] > count[best])
            best = dot;
    }
    return best;
}

/* A dot larger on every side: where the lines were is what they were round, and they are drawn anew. */
static void grow(int dots[FULL])
{
    int was[FULL];

    memcpy(was, dots, sizeof was);
    for (int i = 0; i < FULL; i++) {
        const int x = i % TILE, y = i / TILE;

        if (was[i] == HELD_LINES && beside(was, x, y, false) != 0)
            dots[i] = beside(was, x, y, false);
        else if (held_clear(was[i]) && beside(was, x, y, true) != 0)
            dots[i] = HELD_LINES;
    }
}

/* Every other two dots are darker: a chain. */
static void link(int dots[FULL])
{
    static const int darker[8] = { 0, 2, 3, 4, 4, 2, 6, 7 };

    for (int i = 0; i < FULL; i++)
        if ((i % TILE + i / TILE) & 2 && !held_clear(dots[i]))
            dots[i] = darker[dots[i]];
}

/*
 * Axes and spears have a larger head, whips are chains, and the better bows shoot what the imps strike with. A trail through the air has
 * no lines round it and stays; a shaft is too thin to be a head.
 */
static void make_looks(void)
{
    enum { AXE = 2, SPEAR, WHIP, BOW, LOOKS = BOW - AXE + 1, FORK = 384, FORK_TILES = 22, HEAD_DOTS = 20, SHAPE = 4 };
    static uint8_t made[LOOKS * LOOK_TILES * HELD_BYTES];
    const uint8_t *shapes = plain_part("shape_held_table"), *held = plain_part("HELD_TILES");

    for (int n = 0; n < LOOKS * LOOK_TILES; n++) {
        const int shape = AXE + n / LOOK_TILES, tile = n % LOOK_TILES;
        const bool fork = shape == BOW && tile >= LOOK_TILES - FORK_TILES;
        const uint8_t *from = held + (fork ? FORK + tile - (LOOK_TILES - FORK_TILES) : u16_of(shapes + shape * SHAPE) + tile) * HELD_BYTES;
        uint8_t *to = made + n * HELD_BYTES;
        int dots[FULL], lines = 0, inside = 0;

        memcpy(to, from, HELD_BYTES);
        for (int i = 0; i < FULL; i++) {
            dots[i] = dot_of(from, 3, i % TILE, i / TILE);
            lines += dots[i] == HELD_LINES;
            inside += dots[i] != HELD_LINES && !held_clear(dots[i]);
        }
        if (shape == BOW || lines == 0)
            continue;
        if (shape == WHIP)
            link(dots);
        else if (inside >= HEAD_DOTS)
            grow(dots);
        for (int i = 0; i < FULL; i++)
            set_dot(to, 3, i % TILE, i / TILE, dots[i]);
    }
    put_own("SECOND_LOOKS", made, sizeof made);
}

/* ---- windows and maps ---- */

/* The Japanese cartridge has the six-pointed star on the tiles that lead elsewhere, which the American one makes a triangle. */
static void take_warp_tiles(void)
{
    enum { FIRST = 3522, TILES = 8, BYTES = 32 };

    if (now.japanese != NULL)
        memcpy(changed_part("MAP_TILES_WHOLE") + FIRST * BYTES,
               now.japanese + place_of(now.japanese, part_of("MAP_TILES_WHOLE")) + FIRST * BYTES, TILES * BYTES);
}

/* ---- the boss with the chainsaw ---- */

/*
 * The American version took the saw from "Death Machine", which it calls Kettle Kin, and gave it the hammers of the robot before it: another
 * sheet of tiles, other steps, and in the place of its own animations and pictures the robot's. Its tiles are on both cartridges; all else is
 * taken from the Japanese one. What is longer than what it replaces goes behind the end of its set, GAP bytes on, since the numbers of
 * "New Game +" (src/plus/data_rows.inc) and the repairs begin right at the end.
 */
enum { GAP = 1024, SAW_FIRST = 0x41, SAW_LAST = 0x4D, SAW_KIND = 6 };

/* The other version's part, and how large it is. */
static const uint8_t *japanese_part(const char *name) { return now.japanese + place_of(now.japanese, part_of(name)); }
static uint32_t japanese_size(const char *name) { return u32_of(now.japanese + HEAD + 8 * part_of(name) + 4); }

/* What is added behind a set. */
typedef struct Added { const char *set; uint8_t bytes[8192]; size_t count; } Added;
static Added added_pictures, added_animations, added_steps;

static int place_added(const Added *a) { return (int)(size_of(part_of(a->set)) + GAP + a->count); }

static int add_to(Added *a, const uint8_t *bytes, size_t count)
{
    const int at = place_added(a);

    if (a->count + count > sizeof a->bytes) {
        fail("there is too much to add to", a->set);
        return 0;
    }
    memcpy(a->bytes + a->count, bytes, count);
    a->count += count;
    return at;
}

/* The bytes of a picture of sprites: its head, four a sprite, and three boxes, which have a place only when they have a size. */
static size_t picture_bytes(const uint8_t *picture)
{
    enum { PICTURE_HEAD = 2, SPRITE = 4, BOXES = 3, IS_MAP = 0x80 };
    size_t at = PICTURE_HEAD + picture[0] * SPRITE;

    if (picture[1] & IS_MAP)
        fail("a picture of the saw is a piece of map", "");
    for (int i = 0; i < BOXES; i++)
        at += u16_of(picture + at) != 0 ? 4 : 2;
    return at;
}

/* A picture out of the other version, once for all animations that show it. Its place is even, or it would be taken for a command. */
static int take_picture(int from)
{
    enum { MOST = 128 };
    static struct { int from, to; } taken[MOST];
    static int count;
    const uint8_t *picture = japanese_part("ACTOR_PICTURES") + from;

    if (added_pictures.count == 0)
        count = 0;
    for (int i = 0; i < count; i++)
        if (taken[i].from == from)
            return taken[i].to;
    if (count == MOST) {
        fail("the saw has too many pictures", "");
        return 0;
    }
    if (place_added(&added_pictures) % 2 != 0)
        add_to(&added_pictures, &(uint8_t){ 0 }, 1);
    taken[count].from = from;
    taken[count].to = add_to(&added_pictures, picture, picture_bytes(picture));
    return taken[count++].to;
}

/* An animation out of the other version, with its pictures; returns its place. Those of the saw go nowhere else. */
static int take_animation(int number)
{
    enum { MOVE = 0x0D, TURN = 0x01, SOUND = 0x17, REPEAT = 0x1B, PICTURE = 3 };
    const uint8_t *at = japanese_part("ACTOR_ANIMATIONS") + u16_of(japanese_part("animation_scripts") + 2 * number);
    const int start = place_added(&added_animations);

    for (bool goes_on = true; goes_on && !now.failed;) {
        if (*at % 2 == 0) {
            uint8_t shown[PICTURE] = { 0, 0, at[2] };

            set16(shown, take_picture(u16_of(at)));
            add_to(&added_animations, shown, PICTURE);
            goes_on = at[2] != 0;
            at += PICTURE;
            continue;
        }
        if (*at != MOVE && *at != TURN && *at != SOUND && *at != REPEAT)
            fail("an animation of the saw has an order that is not known", "");
        const int bytes = *at == MOVE || *at == SOUND ? 3 : 1;

        goes_on = *at != REPEAT;
        add_to(&added_animations, at, (size_t)bytes);
        at += bytes;
    }
    return start;
}

/* The bytes of a step of a great enemy: orders with what belongs to them, up to 0xFF. */
static size_t step_bytes(const uint8_t *step)
{
    static const uint8_t operands[] = { 2, 12, 2, 2, 2, 2, 0, 0, 0, 0, 0, 0, 2, 2, 2, 3, 2, 4, 2, 2, 2 };
    size_t at = 0;

    for (; step[at] != 0xFF; at += 1 + operands[step[at]])
        if (step[at] >= COUNT(operands)) {
            fail("a step of the saw has an order that is not known", "");
            return 0;
        }
    return at + 1;
}

/* The table of the steps of a kind, whose first row ends it. */
static int steps_of(const uint8_t *version, int kind)
{
    enum { STEP_TABLE = 16 };
    const uint8_t *kinds = version + place_of(version, part_of("ENEMY_KINDS"));

    return u16_of(kinds + u16_of(version + place_of(version, part_of("enemy_descriptions")) + 2 * kind) + STEP_TABLE);
}

static void take_steps(void)
{
    const uint8_t *was = plain_part("ENEMY_SCRIPTS"), *theirs = japanese_part("ENEMY_SCRIPTS");
    const int table = steps_of(now.was, SAW_KIND), their_table = steps_of(now.japanese, SAW_KIND);
    const int count = (u16_of(was + table) - table) / 2;

    if ((u16_of(theirs + their_table) - their_table) / 2 != count)
        fail("the steps of the saw are not as many in both versions", "");
    for (int i = 0; i < count && !now.failed; i++) {
        const uint8_t *step = was + u16_of(was + table + 2 * i), *their_step = theirs + u16_of(theirs + their_table + 2 * i);
        const size_t bytes = step_bytes(their_step);

        if (bytes != step_bytes(step) || memcmp(step, their_step, bytes) != 0)
            set16(changed_part("ENEMY_SCRIPTS") + table + 2 * i, add_to(&added_steps, their_step, bytes));
    }
}

/* A table or a set that is as long in both versions. */
static void take_part(const char *name)
{
    if (japanese_size(name) != size_of(part_of(name)))
        fail("the versions differ in the length of", name);
    else
        memcpy(changed_part(name), japanese_part(name), size_of(part_of(name)));
}

static void put_added(const Added *a)
{
    if (a->count != 0)
        put_run(part_of(a->set), size_of(part_of(a->set)) + GAP, a->bytes, a->count);
}

/* All that the Japanese cartridge shows and the American one does not. An empty pack without that cartridge. */
static void put_uncensored(void)
{
    const uint32_t parts = u32_of(now.was + TABLES_AT) + u32_of(now.was + SETS_AT);

    added_pictures = (Added){ .set = "ACTOR_PICTURES" };
    added_animations = (Added){ .set = "ACTOR_ANIMATIONS" };
    added_steps = (Added){ .set = "ENEMY_SCRIPTS" };
    if (now.japanese != NULL) {
        take_warp_tiles();
        take_part("SETUP_SCRIPTS");                     /* the sheet of tiles with the saw */
        take_part("second_part_animations_other");      /* its drill */
        take_part("ring_icon_pictures");                /* the catfish that shakes the earth, for Earth Slide */
        take_part("ring_icon_colors");
        for (int i = SAW_FIRST; i <= SAW_LAST; i++)
            set16(changed_part("animation_scripts") + 2 * i, take_animation(i));
        take_steps();
    }
    begin_pack("UNCENSORED");
    for (uint32_t i = 0; i < parts && !now.failed; i++)
        compare_part(i, now.was + place_of(now.was, i), now.is + place_of(now.was, i), size_of(i));
    put_added(&added_pictures);
    put_added(&added_animations);
    put_added(&added_steps);
    end_pack();
    memcpy(now.is, now.was, now.size);
}

/* The water of a temple's fountain runs because four colours go round. In two tiles they are in the other order than in those beside them, and
   the stream that lies across runs back into the fountain. There two dots or more side by side have one colour; those that fall have not. */
static void turn_fountain(void)
{
    enum { FIRST = 5843, TILES = 2, PLANES = 4, BYTES = 32, WATER_FIRST = 12, WATER_LAST = 15 };
    const uint8_t *was = plain_part("MAP_TILES_WHOLE") + FIRST * BYTES;
    uint8_t *is = changed_part("MAP_TILES_WHOLE") + FIRST * BYTES;

    for (int i = 0; i < TILES * FULL; i++) {
        const uint8_t *tile = was + i / FULL * BYTES;
        const int x = i % TILE, y = i % FULL / TILE, dot = dot_of(tile, PLANES, x, y);
        const bool across = (x > 0 && dot_of(tile, PLANES, x - 1, y) == dot) || (x < TILE - 1 && dot_of(tile, PLANES, x + 1, y) == dot);

        if (dot >= WATER_FIRST && dot <= WATER_LAST && across)
            set_dot(is + i / FULL * BYTES, PLANES, x, y, WATER_FIRST + WATER_LAST - dot);
    }
}

/* In the small picture of a controller a dot is missing at the seam of its two lower tiles: it is as the one to its right. The tiles
   before them are not beside them in the picture, and those behind are the frame of the menus' windows. */
static void mend_controller(void)
{
    enum { FIRST = 14, WIDE = 2, HIGH = 1, BYTES = 16 };
    const Picture p = { changed_part("window_frame_tiles") + FIRST * BYTES, 2, WIDE };

    for (int y = 0; y < HIGH * TILE; y++)
        for (int x = 1; x < WIDE * TILE - 1; x++)
            if (dot_at(&p, x, y) == 0 && dot_at(&p, x - 1, y) != 0 && dot_at(&p, x + 1, y) != 0)
                put_dot(&p, x, y, dot_at(&p, x + 1, y));
}

/* Patterns of windows that are drawn twice as large, from their upper left quarter. A window has the first tile of its pattern alone. The
   fourth and the fifth stay: one is what a game begins with, the other is empty. */
static void enlarge_patterns(void)
{
    enum { PATTERNS = 8, BYTES = 128, LINES = 3, EMPTY = 4 };

    for (int i = 0; i < PATTERNS; i++) {
        const uint8_t *was = plain_part("window_background_tiles") + i * BYTES;
        uint8_t *is = changed_part("window_background_tiles") + i * BYTES;

        for (int dot = 0; dot < FULL && i != LINES && i != EMPTY; dot++)
            set_dot(is, 2, dot % TILE, dot / TILE, dot_of(was, 2, dot % TILE / 2, dot / TILE / 2));
    }
}

/* ---- the world from the air ---- */

enum { WORLD = 512, FIRST_NEW = 0xC0, NEW_KINDS = 48, GRASS = 0x1D, BUSH = 0x17, MEADOW = 0x3C, FLOWERS = 0x3D, WOOD = 0x1A, SAND = 0x6F,
    SEA = 0xB0, CHIMNEY = 0xB7, ROCKS = 0xB8, SNOW = 0xBA, PLAIN_SNOW = 0x71, MIST = 0xBB, MIST_WITHIN = 0xAF };

/* Kinds the usual world has not: those of a moving one a quarter of its movement later stand below it, 16 apart. */
static uint8_t usual_kind[NEW_KINDS];

static int ground_colour(int dot)
{
    const int row = dot >> 4, in_row = dot & 15;

    return in_row == 0 ? 0 : u16_of(plain_part("FLIGHT_PALETTES") + (row * 15 + in_row - 1) * 2);
}

static bool is_pale(int colour) { return red(colour) >= 16 && green(colour) >= 18 && blue(colour) >= 18; }
static bool is_water(int colour) { return blue(colour) >= red(colour) + 8 && blue(colour) >= green(colour); }

/* A new kind of field: a tile with some of its colours taken from another one. */
static uint8_t mix_field(int kind, bool (*replaced)(int colour), int with)
{
    static const uint8_t free_kinds[] = {
        0xC1, 0xC2, 0xC3, 0xC4, 0xC5, 0xC6, 0xC9, 0xCB, 0xCC, 0xCE, 0xD1, 0xD2, 0xD3, 0xD4, 0xD5, 0xD6, 0xD9, 0xDB, 0xDC, 0xDE
    };
    static uint8_t mixed[256];
    static int used;
    const uint8_t *ground = plain_part("FLIGHT_GROUND");

    if (kind < 0) {                             /* from the beginning */
        memset(mixed, 0, sizeof mixed);
        used = 0;
        return 0;
    }
    if (mixed[kind] != 0)
        return mixed[kind];
    if (used == (int)COUNT(free_kinds)) {
        fail("too many kinds of field", "");
        return 0;
    }
    const uint8_t made = free_kinds[used++];
    for (int i = 0; i < FULL; i++) {
        const uint8_t dot = ground[kind * FULL + i];

        changed_part("FLIGHT_GROUND")[made * FULL + i] = replaced(ground_colour(dot)) ? ground[with * FULL + i] : dot;
    }
    usual_kind[made - FIRST_NEW] = (uint8_t)kind;
    return mixed[kind] = made;
}

/* Any number for a field, always the same. */
static int chance(int x, int y)
{
    uint32_t mixed = ((uint32_t)x << 16 | (uint32_t)y) * 0x9E3779B1u;

    mixed = (mixed ^ mixed >> 15) * 0x85EBCA6Bu;
    return (int)((mixed ^ mixed >> 13) & 0x7FFF);
}

/* A wood and a desert are drawn with one tile. Turned over it makes three more. */
static void turn_tiles(void)
{
    static const struct { int from, to; } kinds[] = { { SAND, 0x0D }, { WOOD, 0x0F } };
    const uint8_t *ground = plain_part("FLIGHT_GROUND");

    for (int i = 0; i < (int)COUNT(kinds); i++)
        for (int turned = 1; turned < 4; turned++) {
            const int to = 0xB0 + 16 * turned + kinds[i].to;

            for (int dot = 0; dot < FULL; dot++) {
                const int x = turned & 1 ? TILE - 1 - dot % TILE : dot % TILE, y = turned & 2 ? TILE - 1 - dot / TILE : dot / TILE;

                changed_part("FLIGHT_GROUND")[to * FULL + dot] = ground[kinds[i].from * FULL + y * TILE + x];
            }
            usual_kind[to - FIRST_NEW] = (uint8_t)kinds[i].from;
        }
}

/* The same world, but waves run over the sea, and woods and deserts are not the same tile over and over. */
static uint8_t livelier(int kind, int x, int y)
{
    const int turned = chance(x, y) & 3, later = (x + 2 * y) / 3 & 3;

    switch (kind) {
    case SEA: case ROCKS: return (uint8_t)(kind + 16 * later);
    case CHIMNEY: case SNOW: return (uint8_t)(kind + (turned & 1 ? 32 : 0));
    case SAND: return (uint8_t)(turned == 0 ? kind : 0xB0 + 16 * turned + 0x0D);
    case WOOD: return (uint8_t)(turned == 0 ? kind : 0xB0 + 16 * turned + 0x0F);
    default: return (uint8_t)kind;
    }
}

/* The mist over the pure land has gone when the fortress rises, and there are meadows below. */
static uint8_t under_the_mist(int kind, int x, int y)
{
    static const uint8_t meadow[] = { GRASS, GRASS, MEADOW, GRASS, FLOWERS, GRASS, BUSH, GRASS };

    switch (kind) {
    case MIST: return meadow[chance(x, y) & 7];
    case MIST_WITHIN: return chance(x, y) & 1 ? GRASS : MEADOW;
    case 0x40: case 0x41: case 0x50: case 0x51: case 0x6D: case 0x6E: case 0x7D: case 0x7E: return mix_field(kind, is_pale, GRASS);
    default: return (uint8_t)kind;
    }
}

/* The warm place in the frozen land has frozen too. */
static uint8_t frozen(int kind, int x, int y)
{
    static const uint8_t warm[] = { 0x17, 0x1D, 0x3C, 0x3D, 0x59, 0x5A, 0x6A, 0x6B, 0x6C, 0x7A, 0x7B, 0x7C, 0x7F };
    static const uint8_t shore[] = { 0x60, 0x80, 0x82 };
    enum { HOUSE = 0x68, HOUSE_ALONE = 0x88, HOUSE_IN_SNOW = 0x77, HOUSE_ALONE_IN_SNOW = 0x87 };

    if (kind == HOUSE)
        return HOUSE_IN_SNOW;
    if (kind == HOUSE_ALONE)
        return HOUSE_ALONE_IN_SNOW;
    if (memchr(shore, kind, sizeof shore) != NULL)
        return PLAIN_SNOW;
    return memchr(warm, kind, sizeof warm) != NULL ? livelier(SNOW, x, y) : (uint8_t)kind;
}

/* The desert's town has no water until it is given back. */
static uint8_t dried_up(int kind, int x, int y)
{
    static const uint8_t wet[] = { 0x33, 0x34, 0x35, 0x3A, 0x43, 0x45, 0x4A, 0x53, 0x54, 0x55, 0x74 };

    (void)x, (void)y;
    return memchr(wet, kind, sizeof wet) != NULL ? mix_field(kind, is_water, SAND) : (uint8_t)kind;
}

/* The great tree, a wood by itself in the middle of the pure land. */
static uint8_t great_tree(int kind, int x, int y)
{
    enum { LEFT = 76, TOP = 46 };
    static const uint8_t tree[5][5] = {
        { 0, 0x09, 0x0A, 0x0B, 0 }, { 0x09, WOOD, 0xDF, WOOD, 0x0B }, { 0x19, 0xCF, WOOD, 0xEF, 0x1B },
        { 0x29, WOOD, 0xEF, WOOD, 0x2B }, { 0, 0x29, 0x2A, 0x2B, 0 }
    };

    return tree[y - TOP][x - LEFT] != 0 ? tree[y - TOP][x - LEFT] : (uint8_t)kind;
}

/* What the story changes, each a pack of its own that the game lays over the others. */
static const struct Story {
    const char *pack;
    int left, top, right, bottom;               /* the last two are the first behind it */
    uint8_t (*becomes)(int kind, int x, int y);
} STORY[] = {
    { "WORLD_PURE_LAND", 72, 41, 88, 56, under_the_mist },
    { "WORLD_TROPICS", 276, 43, 287, 55, frozen },
    { "WORLD_DRY_DESERT", 70, 178, 86, 191, dried_up },
    { "WORLD_MANA_TREE", 76, 46, 81, 51, great_tree }
};

static void put_story(const struct Story *story)
{
    const uint8_t *world = plain_part("WORLD_FIELDS");
    uint8_t row[WORLD];

    begin_pack(story->pack);
    for (int y = story->top; y < story->bottom; y++) {
        int first = -1, end = 0;

        for (int x = story->left; x < story->right; x++) {
            const int kind = world[y * WORLD + x];

            row[x] = story->becomes(kind, x, y);
            if (row[x] == kind)
                row[x] = livelier(kind, x, y);
            else if (first < 0)
                first = x;
            if (story->becomes(kind, x, y) != kind)
                end = x + 1;
        }
        if (first >= 0)
            put_run(part_of("WORLD_FIELDS"), (size_t)y * WORLD + (size_t)first, row + first, (size_t)(end - first));
    }
    end_pack();
}

static void make_world(void)
{
    const uint8_t *world = plain_part("WORLD_FIELDS");
    uint8_t *fields = changed_part("WORLD_FIELDS");

    for (int i = 0; i < NEW_KINDS; i++)
        usual_kind[i] = (uint8_t)(SEA + i % 16);
    mix_field(-1, NULL, 0);
    for (int i = 0; i < WORLD * WORLD; i++)
        fields[i] = livelier(world[i], i % WORLD, i / WORLD);
    turn_tiles();
    for (int i = 0; i < (int)COUNT(STORY); i++)
        put_story(&STORY[i]);
    put_changes("ENHANCED_WORLD_MAP");
    put_own("WORLD_KINDS", usual_kind, sizeof usual_kind);
}

/* ---- all of it ---- */

uint8_t *som_art(const uint8_t *american, size_t size, const uint8_t *japanese, size_t *count, char *why, size_t room)
{
    enum { EXPLODER = 13, FIRE_BOUQUET = 16, EVIL_GATE = 36, LIGHT_SABER = 39 };

    memset(&now, 0, sizeof now);
    now.was = american;
    now.japanese = japanese;
    now.size = size;
    now.why = why;
    now.room = room;
    now.is = malloc(size);
    out = (Out){ 0 };
    packs = 0;
    if (now.is == NULL) {
        fail("there is no memory", "");
        return NULL;
    }
    memcpy(now.is, american, size);
    add("SOMGART2", 8);
    add32(0);
    add32(0);

    turn_fountain();
    put_changes("REPAIRS");
    put_uncensored();
    make_shades();
    make_weapon_colours();
    make_looks();
    retouch_her();
    put_changes("RETOUCHED_CHARACTERS");
    colour_flowers();
    put_changes("MANICURED_MONSTERS");
    draw_staff();
    put_changes("MODIFY_MENU_ICONS");
    draw_mushroom_cap();
    put_changes("MUSHROOM_CAP_REPLACEMENT");
    colour_coconut();
    take_icon(EXPLODER, FIRE_BOUQUET);
    put_changes("HELLFIRE_REPLACES_EXPLODER");
    take_icon(EVIL_GATE, LIGHT_SABER);
    put_changes("SHADOW_SABER_REPLACES_EVIL_GATE");
    mend_controller();
    put_changes("MENU_CONTROLLER_ICON");
    enlarge_patterns();
    put_changes("ALTERNATE_TEXT_BOXES");
    make_world();

    free(now.is);
    if (now.failed) {
        free(out.data);
        return NULL;
    }
    set32(out.data + 8, out.count);
    set32(out.data + 12, (size_t)packs);
    *count = out.count;
    return out.data;
}
