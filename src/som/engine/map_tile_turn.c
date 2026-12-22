/* Moving map tiles: each picture is made from the one before, moved by a dot or turned over. */
#include "som.h"

/*
 * A picture is two tiles of 32 bytes, 16 dots side by side or one above the
 * other. $06 is the place of the last one made, in bank 7F; the next goes right
 * behind it. In a tile every row has two bytes for planes 0 and 1, and in the
 * second half of the tile two for planes 2 and 3.
 */
enum { TILE = 0x20, HALF_TILE = 0x10, PICTURE = 2 * TILE, STEPS = 15, PICTURES_BANK = 0x7F };

/* The kinds of movement, as the table of moving tiles numbers them. */
enum { SWAY_LEFT = 8, SWAY_RIGHT = 9, ALL_LEFT = 10, MIRROR_ROWS = 12, MIRROR_ALL = 13, ROLL_UP = 14 };

/* The two tiles of the last picture and of the next one. */
struct step { u32 first, second, first_to, second_to; };

/* Lays the next picture behind the last. The three sums carry into each other,
   which shows only at the end of the bank. */
static struct step open_step(void)
{
    bool carry = false;
    u16 first = rd16(scratch_g);
    u16 second = add16(first, TILE, &carry);
    wr16(scratch_k, second);
    u16 first_to = add16(second, TILE, &carry);
    wr16(scratch_i, first_to);
    u16 second_to = add16(first_to, TILE, &carry);
    wr16(scratch_m, second_to);
    return (struct step){ AT(PICTURES_BANK, first), AT(PICTURES_BANK, second),
                          AT(PICTURES_BANK, first_to), AT(PICTURES_BANK, second_to) };
}

/* The picture just made is the last one now. */
static u16 close_step(void)
{
    u16 made = rd16(scratch_i);
    wr16(scratch_g, made);
    return made;
}

/* One plane of one row, 16 dots, moved a dot to the left; the dot that leaves comes in on the right. */
static void row_left(const struct step *s, u8 at)
{
    u8 left = rd8(s->first + at);
    u8 right = rd8(s->second + at);
    wr8(s->second_to + at, (u8)(right << 1 | left >> 7));
    wr8(s->first_to + at, (u8)(left << 1 | right >> 7));
}

static void row_right(const struct step *s, u8 at)
{
    u8 right = rd8(s->second + at);
    u8 left = rd8(s->first + at);
    wr8(s->first_to + at, (u8)(left >> 1 | right << 7));
    wr8(s->second_to + at, (u8)(right >> 1 | left << 7));
}

/* One plane of one row turned over, left for right. */
static void row_mirror(const struct step *s, u8 at)
{
    u8 left = rd8(s->first + at);
    u8 right = rd8(s->second + at);
    u16 turned = MapTileMirrorBits(W(left, right));
    wr8(s->second_to + at, LO(turned));
    wr8(s->first_to + at, HI(turned));
}

/* Two planes of one row as they were. */
static void row_keep(const struct step *s, u8 at)
{
    wr16(s->first_to + at, rd16(s->first + at));
    wr16(s->second_to + at, rd16(s->second + at));
}

typedef void row_change(const struct step *s, u8 at);

/* The next picture with every second row changed, beginning with the first one. */
static void change_even_rows(row_change *change)
{
    struct step s = open_step();
    for (u8 at = 0; at < TILE; at += 4) {
        change(&s, at);
        change(&s, (u8)(at + 1));
        row_keep(&s, (u8)(at + 2));
    }
    (void)close_step();
}

/* The same for the rows between. */
static void change_odd_rows(row_change *change)
{
    struct step s = open_step();
    for (u8 at = 0; at < TILE; at += 4) {
        row_keep(&s, at);
        change(&s, (u8)(at + 2));
        change(&s, (u8)(at + 3));
    }
    (void)close_step();
}

/* The next picture with all rows changed, from the last byte to the first.
   Hands back its place. */
static u16 change_all_rows(row_change *change)
{
    struct step s = open_step();
    for (int at = TILE - 1; at >= 0; at--) {
        change(&s, (u8)at);
    }
    return close_step();
}

/*
 * @routine C1:C162 MapTilesSwayLeft
 * WHAT IT DOES: Makes the pictures of a moving map tile whose rows go to the left by turns.
 * HOW: Fifteen times a picture with the even rows a dot further and one with
 * the odd rows, then the even rows once more: 31 pictures.
 * WAITS: no.
 * Entry: $06 the first picture in bank 7F. Exit: the place behind the pictures.
 */
u16 MapTilesSwayLeft(void)
{
    for (int step = STEPS; step > 0; step--) {
        MapTileEvenRowsLeft();
        MapTileOddRowsLeft();
    }
    MapTileEvenRowsLeft();
    return MapTilesCloseList();
}

/*
 * @routine C1:C175 MapTilesSwayRight
 * WHAT IT DOES: Makes the pictures of a moving map tile whose rows go to the right by turns.
 * HOW: As MapTilesSwayLeft, the other way.
 * WAITS: no.
 * Entry: $06 the first picture in bank 7F. Exit: the place behind the pictures.
 */
u16 MapTilesSwayRight(void)
{
    for (int step = STEPS; step > 0; step--) {
        MapTileEvenRowsRight();
        MapTileOddRowsRight();
    }
    MapTileEvenRowsRight();
    return MapTilesCloseList();
}

/*
 * @routine C1:C188 MapTilesAllLeft
 * WHAT IT DOES: Makes the pictures of a map tile that moves to the left as a whole.
 * HOW: Fifteen pictures, each a dot further than the one before.
 * WAITS: no.
 * Entry: $06 the first picture in bank 7F. Exit: the place behind the pictures.
 */
u16 MapTilesAllLeft(void)
{
    for (int step = STEPS; step > 0; step--) {
        MapTileAllRowsLeft();
    }
    return MapTilesCloseList();
}

/*
 * @routine C1:C195 MapTilesAllRight
 * WHAT IT DOES: Makes the pictures of a map tile that moves to the right as a whole.
 * HOW: Meant as fifteen steps like MapTilesAllLeft, but the count is never
 * taken down: the loop goes by the zero flag the step leaves, which is that of
 * the new picture's place. An original bug: it writes pictures up to the end of
 * the bank and stops when the place comes round to 0.
 * WAITS: no.
 * Entry: $06 the first picture in bank 7F. Exit: the place behind the pictures.
 */
u16 MapTilesAllRight(void)
{
    bool at_bank_start;
    do {
        at_bank_start = MapTileAllRowsRight();
    } while (!at_bank_start);
    return MapTilesCloseList();
}

/*
 * @routine C1:C1A1 MapTilesMoveByKind
 * WHAT IT DOES: Makes the pictures of a 16-dot moving map tile, by its kind of movement.
 * HOW: 8 and 9 rows by turns to the left or right, 10 and 11 the whole tile,
 * 12 every second row turned over by turns, 13 the whole tile turned over, 14
 * and 15 rolling up or down, fifteen steps each.
 * WAITS: no.
 * Entry: the kind, 8 to 15; $06 the first picture in bank 7F. Exit: the place
 * behind the pictures.
 */
u16 MapTilesMoveByKind(u8 kind)
{
    if (kind < MIRROR_ROWS) {
        switch (kind) {
        case SWAY_LEFT:
            return MapTilesSwayLeft();
        case SWAY_RIGHT:
            return MapTilesSwayRight();
        case ALL_LEFT:
            return MapTilesAllLeft();
        default:
            return MapTilesAllRight();
        }
    }
    if (kind == MIRROR_ROWS) {
        MapTileEvenRowsMirror();
        MapTileOddRowsMirror();
        MapTileEvenRowsMirror();
    } else if (kind == MIRROR_ALL) {
        MapTileAllRowsMirror();
    } else if (kind == ROLL_UP) {
        for (int step = STEPS; step > 0; step--) {
            MapTileRollUp();
        }
    } else {
        for (int step = STEPS; step > 0; step--) {
            MapTileRollDown();
        }
    }
    return MapTilesCloseList();
}

/*
 * @routine C1:C1EF MapTileEvenRowsLeft
 * WHAT IT DOES: Makes the next picture with the even rows a dot further to the left.
 * HOW: Each plane of a row is 16 bits in two bytes that are turned round; the
 * odd rows are copied.
 * WAITS: no.
 * Entry: $06 the last picture. Exit: $06 the new one.
 */
void MapTileEvenRowsLeft(void)
{
    change_even_rows(row_left);
}

/*
 * @routine C1:C23E MapTileEvenRowsRight
 * WHAT IT DOES: Makes the next picture with the even rows a dot further to the right.
 * HOW: As MapTileEvenRowsLeft, the other way.
 * WAITS: no.
 * Entry: $06 the last picture. Exit: $06 the new one.
 */
void MapTileEvenRowsRight(void)
{
    change_even_rows(row_right);
}

/*
 * @routine C1:C28B MapTileOddRowsLeft
 * WHAT IT DOES: Makes the next picture with the odd rows a dot further to the left.
 * HOW: As MapTileEvenRowsLeft, the copied and the moved rows changed about.
 * WAITS: no.
 * Entry: $06 the last picture. Exit: $06 the new one.
 */
void MapTileOddRowsLeft(void)
{
    change_odd_rows(row_left);
}

/*
 * @routine C1:C2DA MapTileOddRowsRight
 * WHAT IT DOES: Makes the next picture with the odd rows a dot further to the right.
 * HOW: As MapTileOddRowsLeft, the other way.
 * WAITS: no.
 * Entry: $06 the last picture. Exit: $06 the new one.
 */
void MapTileOddRowsRight(void)
{
    change_odd_rows(row_right);
}

/*
 * @routine C1:C327 MapTileAllRowsLeft
 * WHAT IT DOES: Makes the next picture a dot further to the left.
 * HOW: All 32 pairs of bytes are turned round, from the last to the first.
 * WAITS: no.
 * Entry: $06 the last picture. Exit: $06 the new one.
 */
void MapTileAllRowsLeft(void)
{
    (void)change_all_rows(row_left);
}

/*
 * @routine C1:C357 MapTileAllRowsRight
 * WHAT IT DOES: Makes the next picture a dot further to the right.
 * HOW: As MapTileAllRowsLeft, the other way.
 * WAITS: no.
 * Entry: $06 the last picture. Exit: $06 the new one; true when that lies at
 * address 0 of the bank (the zero flag, which its caller takes for a count).
 */
bool MapTileAllRowsRight(void)
{
    return change_all_rows(row_right) == 0;
}

/*
 * @routine C1:C386 MapTileEvenRowsMirror
 * WHAT IT DOES: Makes the next picture with the even rows turned over, left for right.
 * HOW: The 16 bits of each plane are put in the opposite order; the odd rows
 * are copied.
 * WAITS: no.
 * Entry: $06 the last picture. Exit: $06 the new one.
 */
void MapTileEvenRowsMirror(void)
{
    change_even_rows(row_mirror);
}

/*
 * @routine C1:C3D3 MapTileOddRowsMirror
 * WHAT IT DOES: Makes the next picture with the odd rows turned over, left for right.
 * HOW: As MapTileEvenRowsMirror, the copied and the turned rows changed about.
 * WAITS: no.
 * Entry: $06 the last picture. Exit: $06 the new one.
 */
void MapTileOddRowsMirror(void)
{
    change_odd_rows(row_mirror);
}

/*
 * @routine C1:C420 MapTileAllRowsMirror
 * WHAT IT DOES: Makes the next picture turned over as a whole, left for right.
 * HOW: All 32 pairs of bytes, from the last to the first.
 * WAITS: no.
 * Entry: $06 the last picture. Exit: $06 the new one.
 */
void MapTileAllRowsMirror(void)
{
    (void)change_all_rows(row_mirror);
}

/*
 * @routine C1:C44F MapTileMirrorBits
 * WHAT IT DOES: Puts the bits of a word in the opposite order.
 * HOW: Sixteen times the lowest bit goes out and into the word at $00 from
 * below; what lay there before is pushed out.
 * WAITS: no.
 * Entry: the word. Exit: the word turned over, also at $00.
 */
u16 MapTileMirrorBits(u16 bits)
{
    for (int i = 0; i < 16; i++) {
        u16 turned = rd16(scratch_a);
        wr16(scratch_a, (u16)(turned << 1 | (bits & 1)));
        bits >>= 1;
    }
    return rd16(scratch_a);
}

/*
 * @routine C1:C486 MapTilesCloseList
 * WHAT IT DOES: Goes past the last picture made, to where the next tile's first one goes.
 * HOW: 64 bytes further.
 * WAITS: no.
 * Entry: $06 the last picture. Exit: $06 the place behind it, also handed back.
 */
u16 MapTilesCloseList(void)
{
    u16 behind = (u16)(rd16(scratch_g) + PICTURE);
    wr16(scratch_g, behind);
    return behind;
}

/* Half of each tile (two planes) a row up; the upper tile's top row, kept
   at $02, comes in below. */
static void roll_half_up(const struct step *s, u8 half)
{
    const u8 last = (u8)(half + HALF_TILE - 2);

    wr16(scratch_c, rd16(s->first + half));
    for (u8 at = half; at < last; at += 2) {
        wr16(s->first_to + at, rd16(s->first + at + 2));
    }
    wr16(s->first_to + last, rd16(s->second + half));
    for (u8 at = half; at < last; at += 2) {
        wr16(s->second_to + at, rd16(s->second + at + 2));
    }
    wr16(s->second_to + last, rd16(scratch_c));
}

static void roll_half_down(const struct step *s, u8 half)
{
    const u8 last = (u8)(half + HALF_TILE - 2);

    wr16(scratch_c, rd16(s->second + last));
    for (u8 at = last; at > half; at -= 2) {
        wr16(s->second_to + at, rd16(s->second + at - 2));
    }
    wr16(s->second_to + half, rd16(s->first + last));
    for (u8 at = last; at > half; at -= 2) {
        wr16(s->first_to + at, rd16(s->first + at - 2));
    }
    wr16(s->first_to + half, rd16(scratch_c));
}

/*
 * @routine C1:C491 MapTileRollUp
 * WHAT IT DOES: Makes the next picture of two tiles one above the other, a row further up.
 * HOW: First planes 0 and 1, then 2 and 3; the row that leaves at the top comes
 * in at the bottom.
 * WAITS: no.
 * Entry: $06 the last picture. Exit: $06 the new one.
 */
void MapTileRollUp(void)
{
    struct step s = open_step();
    roll_half_up(&s, 0);
    roll_half_up(&s, HALF_TILE);
    (void)close_step();
}

/*
 * @routine C1:C50A MapTileRollDown
 * WHAT IT DOES: Makes the next picture of two tiles one above the other, a row further down.
 * HOW: As MapTileRollUp the other way, from the last byte to the first: planes
 * 2 and 3 before 0 and 1.
 * WAITS: no.
 * Entry: $06 the last picture. Exit: $06 the new one.
 */
void MapTileRollDown(void)
{
    struct step s = open_step();
    roll_half_down(&s, HALF_TILE);
    roll_half_down(&s, 0);
    (void)close_step();
}
