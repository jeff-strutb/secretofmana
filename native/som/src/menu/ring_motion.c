/* ring_motion.c: the ring in motion: opening, closing, turning, and its sprites. */
#include "menu/ring_look.h"

#include "audio/orders.h"
#include "input/controls.h"
#include "menu/ring.h"
#include "menu/ring_list.h"
#include "menu/ring_open.h"
#include "menu/ring_place.h"
#include "menu/ring_touch.h"
#include "menu/ring_wait.h"

enum { STEP_PER_FRAME = RING_STEP_TURN, RADIUS_STEP = RING_STEP_RADIUS, SMALLEST = 16, GONE_RADIUS = 254 };
enum { TURN_BUTTONS = BUTTON_LEFT | BUTTON_RIGHT };

static KEEP int turn_step;              /* how far the entries turn in this frame */
static KEEP bool out_of_sight;          /* no entry has been drawn inside the screen in this frame */

int RingFurtherSteps(void)
{
    int further = view.x > view.y ? view.x : view.y;

    return (further + RING_STEP_RADIUS - 1) / RING_STEP_RADIUS;
}

/*
 * @routine C0:6C4F RingSettle
 * WHAT IT DOES: The ring has opened: it stands still at its full size, its text is wanted, and left or right held until
 * now is forgotten.
 */
static void RingSettle(void)
{
    ring.motion = RING_AT_REST;
    ring.step = 0;
    ring.radius = RING_FULL_RADIUS;
    ring.pad &= ~TURN_BUTTONS;
    ring.caption_wanted = true;
    ring.turn = 0;
}

/* The four corners of the frame round the entry at the top, in a shop that sells at the bottom, or hidden while the ring
   moves. */
static void place_frame(void)
{
    Sprite *corner = &g.sprites[RING_FRAME_SPRITES];
    int upper = RING_LINE_HIDDEN, lower = RING_LINE_HIDDEN;

    if (ring.motion == RING_AT_REST) {
        upper = ring.menu == RING_MENU_BUY ? ring.middle_y + ring.radius - 8 : ring.middle_y - ring.radius - 8;
        lower = upper + 16;
    }
    corner[0].y = corner[1].y = (s16)upper;
    corner[2].y = corner[3].y = (s16)lower;
}

/*
 * @routine C0:6D37 RingNextEntry
 * WHAT IT DOES: Tells which entry comes to the top when the ring turns on.
 */
static int RingNextEntry(void)
{
    int next = ring.entry + (ring.turn < 0 ? -1 : 1);

    return next < 0 ? ring.count - 1 : next >= ring.count ? 0 : next;
}

/* Would this frame's step take the entry that is coming past the top, it is only what is left. True if so. */
static bool shorten_last_step(void)
{
    int angle = ring.entries[RingNextEntry()].angle;
    int left = ring.turn < 0 ? RING_FULL_TURN - angle : angle;

    if (ring.turn < 0 ? left > STEP_PER_FRAME : left >= STEP_PER_FRAME)
        return false;
    turn_step = left;
    return true;
}

/* Turns one entry by a step. True when it has just come to the top of the ring, or past it. */
static bool turn_entry(RingEntry *entry, bool forward)
{
    int before = entry->angle;
    int after = forward ? before + turn_step : before - turn_step;

    entry->angle = after & (RING_FULL_TURN - 1);
    if (entry->angle == 0) {
        ring.between = false;
        return true;
    }
    return (after < 0 || after >= RING_FULL_TURN) && before != 0;
}

/* The entry before or behind is the one at the top now; nothing changes while the ring opens or closes. */
static void step_choice(void)
{
    int entry = ring.entry + ring.turn;

    ring.entry = entry < 0 ? ring.count - 1 : entry >= ring.count ? 0 : entry;
    if (ring.motion == RING_AT_REST)
        RingSoundTurn();
}

/*
 * @routine C0:6E8D RingIsOutside
 * WHAT IT DOES: Tells whether an entry of the ring lies outside the view.
 */
static bool RingIsOutside(const RingEntry *entry)
{
    enum { LOWER_END = 0xE8 };

    return entry->x < -view.x || entry->x >= SCREEN_ACROSS + view.x || entry->y < -view.y || entry->y >= LOWER_END + view.y;
}

/* The blinking of a picked entry: true in the frames in which it is hidden. */
static bool blink_hides(void)
{
    enum { HIDDEN_FROM = 5, HIDDEN_TO = 9 };

    ring.blink = (ring.blink + 1) & 0xFF;
    if (ring.blink < HIDDEN_FROM)
        return false;
    if (ring.blink >= HIDDEN_TO)
        ring.blink = 0;
    return true;
}

/* The mark of who has the thing equipped: a second sprite, five dots to the right and below. */
static void draw_mark(const RingEntry *entry)
{
    enum { LAST_COLUMN = 0xFA };
    Sprite *mark = &g.sprites[RING_MARK_SPRITES + entry->mark - 1];

    if (entry->y == RING_LINE_HIDDEN || entry->x < -view.x || entry->x > LAST_COLUMN + view.x) {
        mark->y = RING_LINE_HIDDEN;
        return;
    }
    mark->x = entry->x + 5;
    mark->y = entry->y + 5;
}

/*
 * @routine C0:6D74 RingDrawEntry
 * WHAT IT DOES: Turns one entry of the ring by this frame's step and puts its sprite, and the mark of who has it equipped,
 * in its place.
 * HOW: While the ring opens or closes all entries spin, one way or the other by the motion; at rest they go the way that
 * was pressed, and one that comes to the top is the chosen one, with a sound. In a shop that sells the ring stands on its
 * head, and bears no marks.
 */
static void RingDrawEntry(RingEntry *entry, Sprite *sprite)
{
    bool moves = ring.motion != RING_AT_REST || ring.turn != 0;
    bool forward = ring.motion == RING_AT_REST ? ring.turn < 0 : ring.motion >= RING_COMES_IN;

    if (moves && turn_entry(entry, forward))
        step_choice();

    int angle = ring.menu == RING_MENU_BUY ? entry->angle + RING_FULL_TURN / 2 : entry->angle;
    RingPoint place = RingPlaceOnCircle(angle, ring.radius, ring.middle_x, ring.middle_y);
    entry->x = place.x;
    entry->y = place.y;
    if (RingIsOutside(entry))
        entry->y = RING_LINE_HIDDEN;
    else
        out_of_sight = false;
    if (entry->blinks && blink_hides())
        entry->y = RING_LINE_HIDDEN;

    *sprite = (Sprite){
        .x = entry->x, .y = entry->y, .look = entry->look + (entry->two_pictures ? ring.picture_shift : 0)
    };
    if (entry->mark != 0 && ring.menu != RING_MENU_BUY)
        draw_mark(entry);
}

/*
 * @routine C0:6D1C RingDrawEntries
 * WHAT IT DOES: Moves and draws every entry of the ring.
 */
static void RingDrawEntries(void)
{
    for (int i = 0; i < ring.count; i++)
        RingDrawEntry(&ring.entries[i], &g.sprites[RING_ENTRY_SPRITES + i]);
}

/*
 * @routine C0:6C6D RingDraw
 * WHAT IT DOES: Draws the ring for this frame, and turns it when left or right was pressed.
 * HOW: When neither is held any more, the step that would take the next entry past the top is cut to what is left. True if
 * the ring is to pause there.
 */
static bool RingDraw(void)
{
    bool pauses = false;

    turn_step = STEP_PER_FRAME;
    RingTouchSpin();
    place_frame();
    if (ring.motion == RING_AT_REST && ring.turn != 0 && !(ring.pad & TURN_BUTTONS))
        pauses = shorten_last_step() && ring.turn_delay != 0;
    RingDrawEntries();
    return pauses;
}

/*
 * @routine C0:6C1D RingShrinkAway
 * @routine C0:6C28 RingGrowOpen
 * @routine C0:6C33 RingGrowAway
 * @routine C0:6C3E RingShrinkOpen
 * @routine C0:6C47 RingSetRadius
 * WHAT IT DOES: Changes the radius by this frame's step, or lets a ring that has opened settle. False when a ring that
 * leaves has gone, and is not to be drawn any more.
 */
static bool step_radius(void)
{
    switch (ring.motion) {
    case RING_AT_REST:
        break;
    case RING_GROWS_OPEN:
        if (ring.radius >= RING_FULL_RADIUS)
            RingSettle();
        else
            ring.radius += RADIUS_STEP;
        break;
    case RING_COMES_IN:
    case RING_OPENS:
        if (ring.radius < RING_FULL_RADIUS)
            RingSettle();
        else
            ring.radius -= RADIUS_STEP;
        break;
    case RING_GROWS_AWAY:
    case RING_CLOSES:
        if (ring.radius >= GONE_RADIUS + RingFurtherSteps() * RADIUS_STEP)
            return false;
        ring.radius += RADIUS_STEP;
        break;
    case RING_SHRINKS_AWAY:
        if (ring.radius < SMALLEST)
            return false;
        ring.radius -= RADIUS_STEP;
        break;
    }
    return true;
}

/*
 * @routine C0:6C4C RingMotionDone
 * @routine C0:6E9F RingMotionNext
 * WHAT IT DOES: When no entry is inside the screen any more, goes on to what follows: the next ring opens, or the menu is
 * over. True when it is over.
 * HOW: A ring that comes in from outside is out of sight at first, which means nothing.
 */
static bool RingMotionNext(void)
{
    static const u8 following[] = {
        [RING_AT_REST] = RING_AT_REST, [RING_GROWS_OPEN] = RING_GROWS_AWAY, [RING_GROWS_AWAY] = RING_GROWS_OPEN,
        [RING_COMES_IN] = RING_SHRINKS_AWAY, [RING_SHRINKS_AWAY] = RING_COMES_IN, [RING_OPENS] = RING_AT_REST
    };

    if (out_of_sight) {
        RingRemember();
        if (ring.motion == RING_CLOSES) {
            RingHideSprites();
            ring.motion = RING_AT_REST;
            return true;
        }
        if (ring.motion != RING_COMES_IN && (ring.motion != RING_OPENS || ring.radius == RING_FULL_RADIUS)) {
            ring.motion = following[ring.motion];
            RingOpenNext();
        }
    }
    RingGlow();
    return false;
}

/*
 * @routine C0:6BF8 RingMove
 * @routine C0:6D55 RingTurnOn
 * WHAT IT DOES: Moves the ring on by one frame: opening, closing or turning, whichever is under way.
 * HOW: After a turn, while the count of ring.turn_delay lasts, the ring holds still; letting go of left and right ends it.
 */
Progress RingMove(void)
{
    enum { MOVE, PAUSE, GONE };
    static KEEP Step step;

    switch (step_at(&step)) {
    case MOVE:
        out_of_sight = true;
        ring.between = true;
        if (step_radius() && RingDraw()) {
            step_to(&step, PAUSE);
            break;
        }
        if (!RingMotionNext())
            return step_end(&step);
        step_to(&step, GONE);
        return RingWait();

    case PAUSE:
        RingFrame();
        if (flow_leaving())
            return WAITING;
        if (!(ring.pad & TURN_BUTTONS))
            ring.turn_delay = 0;
        break;

    case GONE:
        RingCaptionFrame();
        return step_end(&step);
    }

    if (ring.turn_delay == 0)
        return step_end(&step);
    ring.turn_delay--;
    return RingWait();
}
