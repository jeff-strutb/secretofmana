/* The ring menu in motion: opening, closing, turning, and its sprites. */
#include "som.h"

/* What the ring is doing ($1812). */
enum { AT_REST = 0, SHRINK_IN = 3, SPLIT_IN = 5, GROW_OUT = 6 };
enum { FULL_RADIUS = 0x24, OUT_OF_SIGHT = 0xFE, SMALLEST = 0x10, RADIUS_STEP = 0x0A };
enum { STEP_PER_FRAME = 0x12, FULL_TURN = 0x0400 };
enum { OFF_SCREEN = 0xE8 };
enum { SHOP_BUY = 1 };
/* The sprite list: four corners of the frame round the chosen entry, then the entries. */
enum { FRAME_SPRITES = 0x0838, ENTRY_SPRITES = 0x0848 };
/* The entries' records, 16 bytes each. */
enum { ENTRIES = 0x18C0, ENTRY_SIZE = 0x10 };

/*
 * @routine C0:6BF8 RingMove
 * WHAT IT DOES: Moves the ring on by one frame: opening, closing or turning, whichever is under way.
 * HOW: Assumes that the ring stands and is turned ($180C and $1807 are set, and cleared by what finds
 * otherwise), then goes through the table at C0:6C0F by what the ring is doing.
 * WAITS: no.
 * Entry: a value that some ways through hand back. Exit: what the end of the drawing leaves.
 */
struct r_a16_x8_y16 RingMove(u8 kept)
{
    wr8(ring_out_of_sight, 1);
    wr8(ring_turning, 1);
    u8 index = (u8)(rd8(ring_motion) << 1);
    return RingMotionTable(index, rd16(ring_radius), index, kept);
}

/*
 * @routine C0:6C1D RingShrinkAway
 * WHAT IT DOES: Draws the ring together until it is gone.
 * HOW: Ten less each frame; below 16 the motion is over.
 * WAITS: no.
 * Entry: the radius; two values for the end of the motion. Exit: as the drawing leaves it.
 */
struct r_a16_x8_y16 RingShrinkAway(u16 radius, u8 x, u16 y)
{
    if (radius < SMALLEST) {
        return RingMotionDone(x, y);
    }
    return RingSetRadius((u16)(radius - RADIUS_STEP));
}

/*
 * @routine C0:6C28 RingGrowOpen
 * WHAT IT DOES: Opens the ring from its middle.
 * HOW: Ten more each frame until the full radius is reached; then it settles.
 * WAITS: no.
 * Entry: the radius. Exit: as the drawing leaves it.
 */
struct r_a16_x8_y16 RingGrowOpen(u16 radius)
{
    if (radius >= FULL_RADIUS) {
        return RingSettle();
    }
    return RingSetRadius((u16)(radius + RADIUS_STEP));
}

/*
 * @routine C0:6C33 RingGrowAway
 * WHAT IT DOES: Drives the ring apart until it has left the screen.
 * HOW: Ten more each frame; at 254 the motion is over.
 * WAITS: no.
 * Entry: the radius; two values for the end of the motion. Exit: as the drawing leaves it.
 */
struct r_a16_x8_y16 RingGrowAway(u16 radius, u8 x, u16 y)
{
    if (radius >= OUT_OF_SIGHT) {
        return RingMotionDone(x, y);
    }
    return RingSetRadius((u16)(radius + RADIUS_STEP));
}

/*
 * @routine C0:6C3E RingShrinkOpen
 * WHAT IT DOES: Brings the ring in from outside the screen.
 * HOW: Ten less each frame; below the full radius it settles.
 * WAITS: no.
 * Entry: the radius. Exit: as the drawing leaves it.
 */
struct r_a16_x8_y16 RingShrinkOpen(u16 radius)
{
    if (radius < FULL_RADIUS) {
        return RingSettle();
    }
    return RingSetRadius((u16)(radius - RADIUS_STEP));
}

/*
 * @routine C0:6C47 RingSetRadius
 * WHAT IT DOES: Keeps the ring's new radius and draws it.
 * HOW: Stores it and goes on with the drawing.
 * WAITS: no.
 * Entry: the radius. Exit: as the drawing leaves it.
 */
struct r_a16_x8_y16 RingSetRadius(u16 radius)
{
    wr16(ring_radius, radius);
    return RingDraw();
}

/*
 * @routine C0:6C4C RingMotionDone
 * WHAT IT DOES: The ring has gone: on to what follows.
 * HOW: A jump to the end of the motion, without drawing.
 * WAITS: no.
 * Entry: two values that may be handed back. Exit: as RingMotionNext leaves it.
 */
struct r_a16_x8_y16 RingMotionDone(u8 x, u16 y)
{
    return RingMotionNext(x, y);
}

/*
 * @routine C0:6C4F RingSettle
 * WHAT IT DOES: The ring has opened: it stands still at its full size and its text is written.
 * HOW: Clears the motion and the turning, forgets a held left or right, and asks for the text with bit 2
 * of $1802.
 * WAITS: no.
 * Entry: nothing. Exit: as the drawing leaves it.
 */
struct r_a16_x8_y16 RingSettle(void)
{
    wr16(ring_motion, AT_REST);
    wr16(ring_step, 0);
    wr16(ring_radius, FULL_RADIUS);
    clear8(ring_pad_high, 0x03);
    set8(ring_flags, 0x04);
    wr8(ring_turn, 0);
    return RingDraw();
}

/* The four corners of the frame, above or below the ring's middle, or off the screen while the ring moves. */
static void place_frame(void)
{
    u8 row;

    if (rd8(ring_motion) == AT_REST) {
        bool buying = rd8(ring_menu_kind) == SHOP_BUY;
        u8 middle = rd8(ring_middle_y);
        u8 radius = rd8(ring_place_radius);
        row = (u8)((buying ? middle + radius : middle - radius) - 8);
        wr8(DP(at_pointer + 1, FRAME_SPRITES), row);
        wr8(DP(at_pointer + 5, FRAME_SPRITES), row);
        row = (u8)(row + 0x10);
    } else {
        row = OFF_SCREEN;
        wr8(DP(at_pointer + 1, FRAME_SPRITES), row);
        wr8(DP(at_pointer + 5, FRAME_SPRITES), row);
    }
    wr8(DP(at_pointer + 9, FRAME_SPRITES), row);
    wr8(DP(at_pointer + 13, FRAME_SPRITES), row);
}

/* The last step of a turn is only what is left to the top; true if that is this step. */
static bool shorten_last_step(void)
{
    u16 entry = (u16)(ENTRIES + (RingNextEntry() << 4));
    u16 step;

    if (rd8(ring_turn) & 0x80) {
        u16 angle = (u16)(rd16(DP(at_pointer + 8, entry)) + STEP_PER_FRAME);
        if (angle < FULL_TURN) {
            return false;
        }
        step = (u16)(FULL_TURN - rd16(DP(at_pointer + 8, entry)));
    } else {
        u16 angle = (u16)(rd16(DP(at_pointer + 8, entry)) - STEP_PER_FRAME);
        if ((angle & 0xFC00) == 0) {
            return false;
        }
        step = rd16(DP(at_pointer + 8, entry));
    }
    wr16(ring_turn_step, step);
    return true;
}

/*
 * @routine C0:6C6D RingDraw
 * WHAT IT DOES: Draws the ring for this frame, and turns it when left or right was pressed.
 * HOW: The frame round the chosen entry stands above the middle by the radius, in a shop that sells below
 * it, and is off the screen while the ring opens or closes. If the ring turns and neither side is held any
 * more, the entry that is coming to the top is looked at: if this step would take it past the top, the
 * step is cut to what is left. A count in $1848 then makes the ring pause there.
 * WAITS: no, but for the pause.
 * Entry: nothing. Exit: what the last routine leaves.
 */
struct r_a16_x8_y16 RingDraw(void)
{
    wr16(ring_place_y, rd16(ring_middle_y));
    wr16(ring_place_radius, rd16(ring_radius));
    wr16(ring_turn_step, STEP_PER_FRAME);
    wr16(ring_sprite_next, ENTRY_SPRITES);
    place_frame();

    if (rd8(ring_motion) == AT_REST && rd8(ring_turn) != 0 && (rd8(ring_pad_high) & 0x03) == 0
        && shorten_last_step() && rd8(ring_turn_delay) != 0) {
        return RingTurnOn();
    }
    struct r_a16_x8_y16 drawn = RingDrawEntries();
    return RingMotionNext(drawn.x, drawn.y);
}

/*
 * @routine C0:6D1C RingDrawEntries
 * WHAT IT DOES: Moves and draws every entry of the ring.
 * HOW: One record of 16 bytes at $18C0 for each. There is always at least one entry.
 * WAITS: no.
 * Entry: nothing. Exit: 0, the low byte of the address behind the last record, and what its drawing handed
 * back.
 */
struct r_a16_x8_y16 RingDrawEntries(void)
{
    u16 entry = ENTRIES;
    u16 left = rd16(ring_count) & 0xFF;
    u16 last;

    do {
        last = RingDrawEntry(entry);
        entry = (u16)(entry + ENTRY_SIZE);
        left--;
    } while (left != 0);
    return (struct r_a16_x8_y16){ 0, LO(entry), last };
}

/*
 * @routine C0:6D37 RingNextEntry
 * WHAT IT DOES: Tells which entry comes to the top when the ring turns on.
 * HOW: The one before or behind the one at the top, by the way it turns, going round at both ends.
 * WAITS: no.
 * Entry: nothing. Exit: its place on the ring.
 */
u8 RingNextEntry(void)
{
    u8 next = (u8)(rd8(ring_entry) - 1);

    if (!(rd8(ring_turn) & 0x80)) {
        next = (u8)(next + 2);
    }
    u8 count = rd8(ring_count);
    if (next < count) {
        return next;
    }
    return ((u8)(next - count) & 0x80) ? (u8)(rd8(ring_count) - 1) : 0;
}

/*
 * @routine C0:6D55 RingTurnOn
 * WHAT IT DOES: Holds the ring still after a turn while left or right stays pressed, before it turns
 * again.
 * HOW: Draws it, then counts $1848 down with a frame and a reading of the pad each time. Letting go ends
 * it.
 * WAITS: a frame for each count.
 * Entry: nothing. Exit: what the last frame left.
 */
struct r_a16_x8_y16 RingTurnOn(void)
{
    struct r_a16_x8_y16 last = RingDrawEntries();

    for (;;) {
        u8 count = rd8(ring_turn_delay);
        last.a = W(HI(last.a), count);
        if (count == 0) {
            return last;
        }
        dec8(ring_turn_delay);
        last = RingFrame_x16(last.a, LO(last.y));
        u8 pressed = rd8(ring_pad_high);
        last.a = W(HI(last.a), pressed);
        if ((pressed & 0x03) == 0) {
            wr8(ring_turn_delay, 0);
            return last;
        }
    }
}

/* Turns one entry by a step. True when it has just come to the top of the ring. */
static bool turn_entry(u16 entry, bool forward)
{
    u16 before = rd16(DP(at_pointer + 8, entry));
    u16 step = rd16(ring_turn_step);
    u16 after = forward ? (u16)(before + step) : (u16)(before - step);

    wr16(DP(at_pointer + 8, entry), after & (FULL_TURN - 1));
    if ((after & (FULL_TURN - 1)) == 0) {
        wr8(ring_turning, 0);
        return true;
    }
    return (after & 0xFC00) != 0 && before != 0;
}

/* The next or the last entry is the chosen one now. */
static void step_choice(void)
{
    u8 entry = rd8(ring_turn);
    entry = (u8)(entry + rd8(ring_entry));
    wr8(ring_entry, 0);
    u8 count = rd8(ring_count);
    if (entry < count) {
        wr8(ring_entry, entry);
    } else if ((u8)(entry - count) & 0x80) {
        wr8(ring_entry, (u8)(rd8(ring_count) - 1));
    }
    if (rd8(ring_motion) == AT_REST) {
        RingSoundTurn();
    }
}

/*
 * @routine C0:6D74 RingDrawEntry
 * WHAT IT DOES: Turns one entry of the ring by this frame's step and puts its sprite, and the mark of who
 * has it equipped, on the list.
 * HOW: While the ring opens or closes all entries spin, one way or the other by the motion; at rest they
 * go the way that was pressed. An entry that passes the top becomes the chosen one ($180A), with a sound.
 * Angle, middle and radius go to D9:FC00, which gives the place; in a shop that sells, the ring stands on
 * its head. An entry outside the screen is put at line $E8; one inside it says so in $180C. An entry with
 * bit 15 in its first word blinks: $1822 counts, and it is hidden from 5 to 9. The mark is a second
 * sprite, given by its own address, five to the right and five down; when buying there is none.
 * WAITS: no.
 * Entry: the entry's record. Exit: the address of its mark, or where the next sprite goes if it has none.
 */
u16 RingDrawEntry(u16 entry)
{
    bool moves = true, forward;
    u8 motion = rd8(ring_motion);

    if (motion == AT_REST) {
        u8 way = rd8(ring_turn);
        moves = way != 0;
        forward = (way & 0x80) != 0;
    } else {
        forward = motion >= SHRINK_IN;
    }
    if (moves && turn_entry(entry, forward)) {
        step_choice();
    }

    wr16(ring_place_x, rd16(ring_middle_x));
    u16 angle = rd16(DP(at_pointer + 8, entry));
    if ((rd16(ring_menu_kind) & 0xFF) == SHOP_BUY) {
        angle = (u16)(angle + FULL_TURN / 2);
    }
    wr16(ring_place_angle, angle);
    struct r_a16_y16 place = RingPlaceOnCircle();
    wr16(DP(at_pointer + 4, entry), place.a);
    wr16(DP(at_pointer + 2, entry), place.y);
    if (RingIsOutside(entry)) {
        wr16(DP(at_pointer + 4, entry), OFF_SCREEN);
    } else {
        wr16(ring_out_of_sight, 0);
    }

    u16 sprite = rd16(ring_sprite_next);
    if (rd8(DP(at_pointer, entry)) & 0x80) {
        inc8(ring_scratch);
        u8 blink = rd8(ring_scratch);
        if (blink >= 5) {
            if (blink >= 9) {
                wr8(ring_scratch, 0);
            }
            wr8(DP(at_pointer + 4, entry), OFF_SCREEN);
        }
    }
    u8 row = rd8(DP(at_pointer + 4, entry));
    u8 column = rd8(DP(at_pointer + 2, entry));
    wr16(PTR(at_pointer) + sprite, W(row, column));
    sprite = (u16)(sprite + 2);

    u16 tile;
    if (rd16(ring_scratch) != 0 && (rd16(DP(at_pointer, entry)) & 0x8000)) {
        tile = rd16(DP(at_pointer + 6, entry));
        tile = (u16)(tile + rd16(ring_scratch));
    } else {
        tile = rd16(DP(at_pointer + 6, entry));
    }
    wr16(PTR(at_pointer) + sprite, tile);
    sprite = (u16)(sprite + 2);
    wr16(ring_sprite_next, sprite);

    u16 mark = rd16(DP(at_pointer + 10, entry));
    if (mark == 0) {
        return sprite;
    }
    if (rd8(ring_menu_kind) != SHOP_BUY) {
        bool hidden = true;
        row = rd8(DP(at_pointer + 4, entry));
        if (row != OFF_SCREEN) {
            column = rd8(DP(at_pointer + 2, entry));
            wr16(PTR(at_pointer) + mark, (u16)(W(row, column) + 0x0505));
            hidden = rd16(DP(at_pointer + 2, entry)) >= 0xFB;
        }
        if (hidden) {
            wr8(PTR(at_pointer + 1) + mark, OFF_SCREEN);
        }
    }
    return mark;
}

/*
 * @routine C0:6E8D RingIsOutside
 * WHAT IT DOES: Tells whether an entry of the ring lies outside the screen.
 * HOW: 256 dots wide and 232 lines high; what is left of or above it counts as far to the right or below.
 * WAITS: no.
 * Entry: the entry's record. Exit: true if it is outside.
 */
bool RingIsOutside(u16 entry)
{
    if (rd16(DP(at_pointer + 2, entry)) >= 0x0100) {
        return true;
    }
    return rd16(DP(at_pointer + 4, entry)) >= OFF_SCREEN;
}

/*
 * @routine C0:6E9F RingMotionNext
 * WHAT IT DOES: When every entry has left the screen or the middle is reached, goes on to what follows:
 * the next ring opens, or the menu is over.
 * HOW: $180C is still set only if no entry was drawn inside the screen this frame. Then the choice is
 * remembered and the table at C0:6EE9 gives the next motion for the one that ended. Motion 3 has no next
 * one. Motion 5 goes on only at the full radius. Motion 6 ends the ring: all its sprites go and a frame is
 * waited.
 * WAITS: for the vertical blank when the ring ends.
 * Entry: two values that are handed on when nothing has ended. Exit: what the last routine leaves.
 */
struct r_a16_x8_y16 RingMotionNext(u8 x, u16 y)
{
    enum { NEXT_MOTION = 0x6EE9, LEFT_BY_HIDING = 0x79 };

    if (rd16(ring_out_of_sight) != 0) {
        x = RingRemember().x;
        u16 motion = rd16(ring_motion);
        if (motion != SHRINK_IN) {
            u16 next = rd16(rules_data_bank + (u16)(motion + NEXT_MOTION)) & 0xFF;
            u16 radius = rd16(ring_radius);
            x = LO(next);
            y = motion;
            if (motion == GROW_OUT) {
                RingHideSprites();
                wr16(ring_motion, AT_REST);
                return (struct r_a16_x8_y16){ RingWaitFrame_a16x16(radius), LEFT_BY_HIDING, y };
            }
            if (motion != SPLIT_IN || radius == FULL_RADIUS) {
                wr16(ring_motion, next);
                struct r_x8_y16 opened = RingOpenNext();
                x = opened.x;
                y = opened.y;
            }
        }
    }
    return RingGlow(x, y);
}
