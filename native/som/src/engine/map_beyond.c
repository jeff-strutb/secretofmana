/*
 * map_beyond.c: how a map goes on past its edges.
 *
 * It goes on with its own fields, a line of them after the other, from the edge outwards. What may stand beside what is learnt from the map: two
 * kinds of field that are neighbours in it fit, and the more often they are, the better. Of all lines the one is taken that fits best to the line
 * before it and in itself. So a wood goes on as a wood, a river as a river, and nothing is cut off or begins in the middle.
 *
 * Only whole numbers are used: every machine has to find the same.
 */
#include "engine/map_beyond.h"

#include <string.h>

enum { CHOICES = 28, STRANGERS = 6 };   /* kinds looked at for a place; of them, those that are no neighbours in the map */
enum { UNIT = 16 };                     /* the cost of what is half as likely */
enum { DEAREST = 6 * UNIT, STRANGE = 9 * UNIT };
enum { DEAD_END = 5 * UNIT };

typedef struct Neighbour { u16 kind, times; } Neighbour;

/* What stood on one side of each kind, in the map: a list for each, one behind the other. */
typedef struct Neighbours {
    Neighbour all[MAP_FIELDS * MAP_FIELDS];
    int first[MOST_KINDS + 1];
    int times[MOST_KINDS];
    u16 onwards[MOST_KINDS];            /* what it costs to go on from here to that side, some lines far */
} Neighbours;

/* All this is made anew for each map and is no part of the game's state. */
static Neighbours neighbours[SIDES];
static const KindSides *kind_sides;
static int kinds, nothing;

static const Side facing[SIDES] = { RIGHT_SIDE, LEFT_SIDE, LOWER_SIDE, UPPER_SIDE };

/* ---- what is learnt from the map ---- */

static void learn(const BeyondMap *map, Side side)
{
    static const struct { s8 across, down; } to_side[SIDES] = { { -1, 0 }, { 1, 0 }, { 0, -1 }, { 0, 1 } };
    static u16 count[MOST_KINDS][MOST_KINDS];
    Neighbours *n = &neighbours[side];
    int next = 0;

    for (int kind = 0; kind < kinds; kind++)
        memset(count[kind], 0, (size_t)kinds * sizeof count[kind][0]);
    for (int row = 0; row < map->height; row++) {
        for (int column = 0; column < map->width; column++) {
            int x = column + to_side[side].across, y = row + to_side[side].down;

            if (x < 0 || x >= map->width || y < 0 || y >= map->height)
                continue;

            int kind = map->at[BEYOND + row][BEYOND + column], other = map->at[BEYOND + y][BEYOND + x];
            if (kind != NO_KIND && other != NO_KIND)
                count[kind][other]++;
        }
    }
    for (int kind = 0; kind < kinds; kind++) {
        n->first[kind] = next;
        n->times[kind] = 0;
        for (int other = 0; other < kinds; other++) {
            if (count[kind][other] == 0)
                continue;
            n->all[next++] = (Neighbour){ (u16)other, count[kind][other] };
            n->times[kind] += count[kind][other];
        }
    }
    n->first[kinds] = next;
}

/* The logarithm of a number to the base 2, in 16ths. */
static int logarithm(int number)
{
    int whole = 0, scaled;

    while (number >> (whole + 1) != 0)
        whole++;
    scaled = (int)(((s64)number << 8 >> whole) - 256);          /* 0 to 255 */
    return whole * UNIT + (scaled * UNIT + scaled * (256 - scaled) * 5 / 256) / 256;
}

static int cost_of_times(int times, int all)
{
    int cost = logarithm(all) - logarithm(times);

    return cost < 0 ? 0 : cost > DEAREST ? DEAREST : cost;
}

static int apart(int one, int other)
{
    enum { PART = 31 };
    int across = 0;

    for (int shift = 0; shift < 15; shift += 5) {
        int by = (one >> shift & PART) - (other >> shift & PART);

        across += by < 0 ? -by : by;
    }
    return across;
}

/* Two kinds that never stand together in the map: the more their dots differ along the edge between them, the dearer. */
static int strange_cost(int kind, int other, Side side)
{
    const u16 *here = kind_sides[kind].dots[side], *there = kind_sides[other].dots[facing[side]];
    int all = 0;

    for (int i = 0; i < SIDE_DOTS; i++)
        all += apart(here[i], there[i]);
    return STRANGE + all * 2 / SIDE_DOTS;
}

static int find_pair_cost(int kind, int other, Side side)
{
    const Neighbours *n = &neighbours[side];
    int low = n->first[kind], high = n->first[kind + 1];

    while (low < high) {
        int middle = (low + high) / 2;

        if (n->all[middle].kind < other)
            low = middle + 1;
        else
            high = middle;
    }
    if (low < n->first[kind + 1] && n->all[low].kind == other)
        return cost_of_times(n->all[low].times, n->times[kind]);
    return strange_cost(kind, other, side);
}

/* One more than the cost of each pair, 0 for one that nobody asked for yet: the same few are asked for over and over. */
static u16 pair_costs[SIDES][MOST_KINDS][MOST_KINDS];

static int pair_cost(int kind, int other, Side side)
{
    if (kind == NO_KIND || other == NO_KIND)
        return 0;                       /* a place that is not made yet */

    u16 *known = &pair_costs[side][kind][other];
    if (*known == 0)
        *known = (u16)(find_pair_cost(kind, other, side) + 1);
    return *known - 1;
}

/* Some kinds stand at the map's edge alone and have nothing behind them, or only what has nothing: they should not be led to. */
static void look_onwards(Side side)
{
    enum { LINES_FAR = 8 };
    static u16 before[MOST_KINDS];
    Neighbours *n = &neighbours[side];

    memset(before, 0, sizeof before);
    for (int line = 0; line < LINES_FAR; line++) {
        for (int kind = 0; kind < kinds; kind++) {
            int least = STRANGE + DEAD_END;

            for (int i = n->first[kind]; i < n->first[kind + 1]; i++) {
                int cost = cost_of_times(n->all[i].times, n->times[kind]) + before[n->all[i].kind] * 3 / 4;

                if (cost < least)
                    least = cost;
            }
            n->onwards[kind] = (u16)least;
        }
        memcpy(before, n->onwards, sizeof before);
    }
}

/* ---- a line ---- */

typedef struct Choice { u16 kind, cost; s16 from; int sum; } Choice;

/* Puts one more among the cheapest, which are kept in order; `most` of them at most. */
static void put_choice(Choice choices[], int *count, int most, int kind, int cost)
{
    int at = *count;

    if (at == most) {
        if (cost >= choices[most - 1].cost)
            return;
        at--;
    } else {
        ++*count;
    }
    for (; at > 0 && choices[at - 1].cost > cost; at--)
        choices[at] = choices[at - 1];
    choices[at] = (Choice){ .kind = (u16)kind, .cost = (u16)cost };
}

/* The strangers that fit a kind best, found when they are first asked for. */
typedef struct Strangers { bool known; u8 count; Choice best[STRANGERS]; } Strangers;
static Strangers strangers[SIDES][MOST_KINDS];

static const Strangers *strangers_of(int kind, Side side)
{
    Strangers *s = &strangers[side][kind];
    int count = 0;

    if (s->known)
        return s;
    for (int other = 0; other < kinds; other++)
        put_choice(s->best, &count, STRANGERS, other, pair_cost(kind, other, side) + neighbours[side].onwards[other]);
    s->count = (u8)count;
    s->known = true;
    return s;
}

static bool are_neighbours(int kind, int other, Side side)
{
    const Neighbours *n = &neighbours[side];

    for (int i = n->first[kind]; i < n->first[kind + 1]; i++) {
        if (n->all[i].kind == other)
            return true;
    }
    return false;
}

/* A room is closed on a side where it has its outline, which is of one colour. What stands beside itself on that side is no outline but
   water, say, unless nothing stands beside it too. */
static bool is_outline(int kind, Side side)
{
    const u16 *dots = kind_sides[kind].dots[side];

    for (int i = 1; i < SIDE_DOTS; i++) {
        if (dots[i] != dots[0])
            return false;
    }
    return !are_neighbours(kind, kind, side) || are_neighbours(kind, nothing, side) || are_neighbours(kind, nothing, facing[side]);
}

/* Finds where rooms are closed along a line. One that is so for the most part is it altogether: the corners can look open. */
static void find_closed(const u16 line[], bool closed[], int length, Side side)
{
    int first = 0, outlines = 0;

    for (int i = 0; i <= length; i++) {
        if (i < length && nothing != NO_KIND && line[i] != nothing && line[i] != NO_KIND) {
            closed[i] = is_outline(line[i], side);
            outlines += closed[i];
            continue;
        }
        for (int k = first; k < i && outlines * 2 > i - first; k++)
            closed[k] = true;
        if (i < length)
            closed[i] = nothing != NO_KIND && line[i] == nothing;
        first = i + 1;
        outlines = 0;
    }
}

/* What can stand behind a kind of the line before, where nothing is closed. */
static int choices_behind(int before, Side side, Choice choices[CHOICES])
{
    const Neighbours *n = &neighbours[side];
    int count = 0;

    for (int i = n->first[before]; i < n->first[before + 1]; i++)
        put_choice(choices, &count, CHOICES - STRANGERS, n->all[i].kind,
                   cost_of_times(n->all[i].times, n->times[before]) + n->onwards[n->all[i].kind]);

    const Strangers *s = strangers_of(before, side);
    for (int i = 0; i < s->count; i++) {
        bool is_there = false;

        for (int k = 0; k < count; k++)
            is_there = is_there || choices[k].kind == s->best[i].kind;
        if (!is_there)
            choices[count++] = s->best[i];
    }
    return count;
}

/* What can stand at a place of a line. One that has its kind keeps it, and one with nothing before it has to wait. */
static int choices_at(int before, bool closed, int there, int ahead, Side side, Choice choices[CHOICES])
{
    int count;

    if (there != NO_KIND || before == NO_KIND || closed) {
        choices[0] = (Choice){ .kind = (u16)(there == NO_KIND && closed ? nothing : there) };
        return 1;
    }
    count = choices_behind(before, side, choices);
    for (int i = 0; i < count; i++)
        choices[i].cost = (u16)(choices[i].cost + pair_cost(choices[i].kind, ahead, side));
    return count;
}

/* Finds the line behind `before` on a side: of all ways through the choices of its places the cheapest one. `line` has NO_KIND where something is
   to be found, and `ahead`, unless it is NULL, what stands on its other side. */
static void find_line(const u16 before[], u16 line[], const u16 ahead[], int length, Side side)
{
    static Choice choices[BEYOND_WIDEST][CHOICES];
    static int counts[BEYOND_WIDEST];
    static bool closed[BEYOND_WIDEST];
    Side along = side == LEFT_SIDE || side == RIGHT_SIDE ? LOWER_SIDE : RIGHT_SIDE;
    int best = 0;

    find_closed(before, closed, length, side);
    for (int i = 0; i < length; i++) {
        counts[i] = choices_at(before[i], closed[i], line[i], ahead != NULL ? ahead[i] : NO_KIND, side, choices[i]);
        for (int k = 0; k < counts[i]; k++) {
            Choice *to = &choices[i][k];

            to->from = 0;
            to->sum = 0;
            for (int from = 0; i > 0 && from < counts[i - 1]; from++) {
                const Choice *last = &choices[i - 1][from];

                if (from > 0 && last->sum >= to->sum)
                    continue;           /* already too dear */
                int sum = last->sum + pair_cost(last->kind, to->kind, along);
                if (from == 0 || sum < to->sum) {
                    to->sum = sum;
                    to->from = (s16)from;
                }
            }
            to->sum += to->cost;
        }
    }
    for (int k = 1; k < counts[length - 1]; k++) {
        if (choices[length - 1][k].sum < choices[length - 1][best].sum)
            best = k;
    }
    for (int i = length - 1; i >= 0; i--) {
        line[i] = choices[i][best].kind;
        best = choices[i][best].from;
    }
}

/* ---- all of it ---- */

/* Puts in what is missing in the map itself, on a side of what is there: line after line, each from the one before it. */
static void fill_towards(BeyondMap *map, Side side)
{
    bool across = side == LEFT_SIDE || side == RIGHT_SIDE, back = side == LEFT_SIDE || side == UPPER_SIDE;
    int lines = across ? map->width : map->height, length = across ? map->height : map->width;
    u16 row[3][MAP_FIELDS];             /* before, the line itself, ahead */

    for (int i = 1; i < lines; i++) {
        bool any = false;

        for (int k = 0; k < 3; k++) {
            int at = back ? lines - i - k : i - 1 + k;

            for (int j = 0; j < length; j++)
                row[k][j] = at < 0 || at >= lines ? NO_KIND : across ? map->at[BEYOND + j][BEYOND + at] : map->at[BEYOND + at][BEYOND + j];
        }
        for (int j = 0; j < length; j++)
            any = any || (row[1][j] == NO_KIND && row[0][j] != NO_KIND);
        if (!any)
            continue;
        find_line(row[0], row[1], row[2], length, side);
        for (int j = 0; j < length; j++) {
            int at = back ? lines - 1 - i : i;

            *(across ? &map->at[BEYOND + j][BEYOND + at] : &map->at[BEYOND + at][BEYOND + j]) = row[1][j];
        }
    }
}

static void add_columns(BeyondMap *map, Side side)
{
    u16 before[MAP_FIELDS], line[MAP_FIELDS], ahead[MAP_FIELDS];
    int step = side == LEFT_SIDE ? -1 : 1;
    int column = side == LEFT_SIDE ? BEYOND : BEYOND + map->width - 1;

    for (int row = 0; row < map->height; row++)
        before[row] = map->at[BEYOND + row][column];
    for (int i = 1; i <= BEYOND; i++) {
        column += step;
        for (int row = 0; row < map->height; row++) {
            line[row] = map->at[BEYOND + row][column];
            ahead[row] = i < BEYOND ? map->at[BEYOND + row][column + step] : NO_KIND;
        }
        find_line(before, line, ahead, map->height, side);
        for (int row = 0; row < map->height; row++)
            map->at[BEYOND + row][column] = line[row];
        memcpy(before, line, sizeof before);
    }
}

/* The rows are as long as the map with what was added beside it. */
static void add_rows(BeyondMap *map, Side side)
{
    int step = side == UPPER_SIDE ? -1 : 1;
    int row = side == UPPER_SIDE ? BEYOND : BEYOND + map->height - 1;

    for (int i = 1; i <= BEYOND; i++) {
        row += step;
        find_line(map->at[row - step], map->at[row], i < BEYOND ? map->at[row + step] : NULL, map->width + 2 * BEYOND, side);
    }
}

void MapBeyondMake(BeyondMap *map, const KindSides sides[])
{
    kinds = map->kinds;
    nothing = map->nothing;
    kind_sides = sides;
    memset(strangers, 0, sizeof strangers);
    for (int side = 0; side < SIDES; side++) {
        for (int kind = 0; kind < kinds; kind++)
            memset(pair_costs[side][kind], 0, (size_t)kinds * sizeof pair_costs[side][kind][0]);
    }
    for (int side = 0; side < SIDES; side++) {
        learn(map, (Side)side);
        look_onwards((Side)side);
    }
    fill_towards(map, RIGHT_SIDE);
    fill_towards(map, LEFT_SIDE);
    fill_towards(map, LOWER_SIDE);
    fill_towards(map, UPPER_SIDE);
    add_columns(map, LEFT_SIDE);
    add_columns(map, RIGHT_SIDE);
    add_rows(map, UPPER_SIDE);
    add_rows(map, LOWER_SIDE);
}
