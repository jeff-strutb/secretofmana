/* Moving colours of a map: rows of the palette that turn, swing or run through sets. */
#include "engine/screen_colours.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "data/data.h"

typedef enum MotionKind {
    TURN_ON, TURN_BACK, TURN_BOTH,      /* the colours of a part of the row go round */
    SWING_TO_ODD_SET,                   /* swings between the row and a set of its own, see odd_set */
    SWING,                              /* the same with a set of the data */
    ONE_COLOUR,                         /* the last colour of the row alone changes */
    SETS_8,                             /* runs through 7 sets and the map's own row */
    SETS_16                             /* the same with 15 sets */
} MotionKind;

enum { ROW = 16, SET = 15, PALETTE_COLOURS = 128, STAYS = 0x8000 };
enum { SHADES = 16 };                   /* a swing has so many sets between its two ends */

typedef struct Motion {
    MotionKind kind;
    int row;                            /* number of its first colour */
    bool back;
    int wait, pace;                     /* moves until the next step, and from one step to the next */
    int step;
    const u16le *sets;                  /* for the kinds that run through sets of the data */
    int swing;                          /* for those that swing: which entry of `mixed` is theirs */
    int first, last;                    /* the part that goes round, in the row; 16 is the next row's first */
} Motion;

/* The original has room for 16; its lists have up to 7, of which 2 swing. */
enum { MOTIONS = 16, SWINGS = 5 };
static KEEP Motion motions[MOTIONS];
KEPT_LINKS(motions, sets);
static KEEP int motion_count;
static KEEP u16 mixed[SWINGS * SHADES * SET + SET];  /* the sets of the swings, one behind the other; see mix_colour for the last ones */
static KEEP int swing_count;

/* A colour of the picture by its number: behind the layers' 128 come the sprites'. */
static u16 *colour_at(int number)
{
    return number < PALETTE_COLOURS ? &g.screen_palettes[number] : &g.sprite_palettes[number - PALETTE_COLOURS];
}

/* ---- each step ---- */

/* The colours of a part of the row go round by one place. Where the part takes in the next row's first colour the original joins
   the numbers of row and colour bit by bit, and in every second row that gives the first colour of the row itself. */
static void turn_part(const Motion *motion, bool back)
{
    int length = motion->last - motion->first;
    int at;
    u16 kept;

    if (length == 0)
        return;
    at = motion->row | (back ? motion->first : motion->last);
    kept = *colour_at(at);
    for (; length != 0; length--) {
        int next = back ? at + 1 : at - 1;

        *colour_at(at) = *colour_at(next);
        at = next;
    }
    *colour_at(at) = kept;
}

static void turn_both_ways(Motion *motion)
{
    bool back = motion->back;

    motion->step++;
    if (motion->step >= motion->last - motion->first) {
        motion->back = !motion->back;
        motion->step = 0;
    }
    turn_part(motion, back);
}

static void swing(Motion *motion)
{
    int now = motion->step;

    if (!motion->back) {
        motion->step++;
        if (motion->step >= SHADES - 1) {
            motion->back = true;
            motion->step = SHADES - 1;
        }
    } else {
        motion->step--;
        if (motion->step < 0) {
            motion->back = false;
            motion->step = 0;
        }
    }
    memcpy(&g.screen_palettes[motion->row + 1], &mixed[(motion->swing * SHADES + now) * SET], SET * sizeof(u16));
}

/* 15 values from the data for the row's last colour, then its own. */
static void change_one_colour(Motion *motion)
{
    int colour = motion->row + ROW - 1;

    motion->step = (motion->step + 1) % ROW;
    g.screen_palettes[colour] = motion->step == ROW - 1 ? g.map_colours[colour] : motion->sets[motion->step];
}

/* The next of `sets` sets; the last one is the map's own row. */
static void next_set(Motion *motion, int sets)
{
    motion->step = (motion->step + 1) % sets;
    for (int i = 0; i < SET; i++) {
        int colour = motion->row + 1 + i;

        g.screen_palettes[colour] = motion->step == sets - 1 ? g.map_colours[colour] : motion->sets[motion->step * SET + i];
    }
}

/*
 * @routine C2:BB0F MapColourMotionMove
 * WHAT IT DOES: Takes one step of one motion.
 */
static void move(Motion *motion)
{
    switch (motion->kind) {
    case TURN_ON:
        turn_part(motion, false);
        break;
    case TURN_BACK:
        turn_part(motion, true);
        break;
    case TURN_BOTH:
        turn_both_ways(motion);
        break;
    case SWING_TO_ODD_SET:
    case SWING:
        swing(motion);
        break;
    case ONE_COLOUR:
        change_one_colour(motion);
        break;
    case SETS_8:
        next_set(motion, 8);
        break;
    case SETS_16:
        next_set(motion, 16);
        break;
    }
}

/*
 * @routine C2:BAD6 MapColourMotionStep
 * WHAT IT DOES: Moves the colours of the map on, every other frame.
 */
void MapColourMotionStep(void)
{
    if (g.frame_counter & 1)
        return;
    for (int i = 0; i < motion_count; i++) {
        Motion *motion = &motions[i];

        motion->wait--;
        if (motion->wait < 0) {
            motion->wait = motion->pace;
            move(motion);
        }
    }
}

/* ---- a map begins ---- */

/* One part of a colour between the row's own, share 0, and the other set's, share 255. */
static int between(int other, int own, int share)
{
    if (share == 0)
        return own;
    if (share == 255)
        return other;
    share++;
    return (other * share + own * (256 - share)) >> 8;
}

static u16 mixed_colour(u16 other, u16 own, int share)
{
    enum { PART = 31, GREEN_AT = 5, BLUE_AT = 10 };
    int red = between(other & PART, own & PART, share);
    int green = between(other >> GREEN_AT & PART, own >> GREEN_AT & PART, share);
    int blue = between(other >> BLUE_AT & PART, own >> BLUE_AT & PART, share);

    return (u16)(red | green << GREEN_AT | blue << BLUE_AT);
}

/*
 * @routine C2:BD8D MapColourMotionMix
 * WHAT IT DOES: Mixes the steps from one colour to another, one for each set of a swing.
 * HOW: A colour of the row with bit 15 set goes into all sets as it is. An error of the original puts it twice as far from the
 * set's start as it belongs, often into the next set, and behind the last one of all; colours that come later are laid
 * over it, and its own place keeps what the map before has left there.
 */
static void mix_colour(u16 *sets, int number, u16 other, u16 own)
{
    enum { SHARE_STEP = 0x11 };

    for (int i = 0; i < SHADES; i++) {
        if (own & STAYS)
            sets[i * SET + 2 * number] = own;
        else
            sets[i * SET + number] = mixed_colour(other, own, i * SHARE_STEP);
    }
}

/* What the row swings to when the order names no set. The original meant to take 15 times black, but names the wrong bank,
   and takes pieces of its program for colours; both versions have the same there. These are what a player would see. No map
   of either version uses it. */
static const u16le odd_set[SET] = {
    0x0585, 0x09A5, 0x0806, 0x292A, 0x3A7F, 0x0310, 0x9DA5, 0x4A3A, 0x0985, 0x0866, 0x08A4, 0x0AB7, 0x20C2, 0xFF29, 0x0A00
};

static void begin_swing(Motion *motion, const u16le *other)
{
    u16 *sets = &mixed[swing_count * SHADES * SET];

    if (swing_count == SWINGS) {
        fprintf(stderr, "more than %d rows of the map's colours swing\n", (int)SWINGS);
        exit(1);
    }
    motion->swing = swing_count++;
    for (int i = 0; i < SET; i++)
        mix_colour(sets, i, other[i], g.screen_palettes[motion->row + 1 + i]);
}

/*
 * @routine C2:BEB1 MapColourMotionFindPart
 * WHAT IT DOES: Finds the part of a row whose colours go round.
 * HOW: Bit 15 of a colour marks those that stay. The part begins at the first colour without it and ends before the next one with
 * it. In a row where all stay it becomes 1 to 15. If only the last colour is free, the first of the next row is looked at
 * too, and taken in if it is free.
 */
static void find_part(Motion *motion)
{
    int number = 1;

    motion->first = 1;
    motion->last = ROW - 1;
    while (number < ROW && (*colour_at(motion->row + number) & STAYS))
        number++;
    if (number == ROW)
        return;
    motion->first = number;
    number++;
    while (!(*colour_at(motion->row + number) & STAYS)) {
        number++;
        if (number >= ROW)
            break;
    }
    motion->last = number - 1;
}

/*
 * @routine C2:BCD9 MapColourMotionAdd
 * WHAT IT DOES: Makes one motion of an order of the list; hands back the next order.
 * HOW: The order has the row in its low three bits, the speed in the next two and the kind in the top three. The kinds that take
 * their colours from sets of the data have the number of the first in a second byte.
 */
static const u8 *add_motion(const u8 *order)
{
    enum { ROW_BITS = 7, SPEED_AT = 3, SPEED_BITS = 3, KIND_AT = 5, SET_FOLLOWS = 0x80 };
    Motion *motion = &motions[motion_count];
    const u8 *next = order + 1;

    if (motion_count == MOTIONS) {
        fprintf(stderr, "more than %d rows of the map's colours move\n", (int)MOTIONS);
        exit(1);
    }
    motion_count++;
    *motion = (Motion){
        .kind = (MotionKind)(*order >> KIND_AT),
        .row = (*order & ROW_BITS) * ROW,
        .wait = *order >> SPEED_AT & SPEED_BITS,
        .pace = *order >> SPEED_AT & SPEED_BITS
    };
    if (*order & SET_FOLLOWS)
        motion->sets = &data.colour_motion_sets[*next++ * SET];

    if (motion->kind < SWING_TO_ODD_SET)
        find_part(motion);
    else if (motion->kind == SWING_TO_ODD_SET)
        begin_swing(motion, odd_set);
    else if (motion->kind == SWING)
        begin_swing(motion, motion->sets);
    return next;
}

/*
 * @routine C2:BC7E MapColourMotionBegin
 * WHAT IT DOES: Sets up the moving colours of a map, and keeps its own ones.
 */
void MapColourMotionBegin(u8 motions_of_map)
{
    enum { HAS_SOME = 0x80, LISTS = 116 };
    int list = motions_of_map & ~HAS_SOME;
    const u8 *order;

    motion_count = 0;
    swing_count = 0;
    if (!(motions_of_map & HAS_SOME))
        return;
    if (list >= LISTS) {
        fprintf(stderr, "the map's colours move by list %d, which does not exist\n", list);
        exit(1);
    }
    for (int i = 0; i < PALETTE_COLOURS; i++) {
        g.map_colours[i] = g.screen_palettes[i];
        g.sprite_palettes_plain[i] = g.sprite_palettes[i];
    }
    order = &data.colour_motion_orders[data.colour_motion_lists[list]];
    do {
        order = add_motion(order);
    } while (order < &data.colour_motion_orders[data.colour_motion_lists[list + 1]]);
}
