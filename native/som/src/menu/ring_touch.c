/*
 * ring_touch.c: a finger on a ring menu. The ring goes with it like a dial, or to the side when it is beside the ring, and settles on an
 * entry when it is lifted; a stroke up or down brings the ring after or before. A tap on an entry turns the ring to it and picks it. When a
 * target is wanted, that is tapped.
 *
 * What is picked or left comes to the button a player would press, so the ring's own routines do the rest.
 */
#include "menu/ring_touch.h"

#include <math.h>
#include <stdlib.h>

#include "audio/orders.h"
#include "input/controls.h"
#include "input/told.h"
#include "menu/ring_open.h"

enum { ICON_HALF = 8 };                 /* an entry's place is its upper left corner */

enum { AT_REST, WITH_FINGER, TO_ENTRY };

/* How the ring turns by touch. */
typedef struct Turning {
    int state;
    int entry;                          /* TO_ENTRY: the one that is to come to the top */
    bool picks;                         /* and is chosen then */
    float spin;                         /* for this frame, clockwise, as RingEntry.angle counts */
    float rest;                         /* of that, less than a whole one */
} Turning;

static KEEP Turning turning;

/* The finger that turns it. */
typedef struct Stroke {
    u8 number;                          /* as TouchFinger.number */
    bool begun;                         /* it has moved, and it is known what it does: */
    bool on_dial;                       /* it goes round with the ring */
    bool upright;                       /* it goes up or down */
    bool done;                          /* it does nothing more */
    int x, y;                           /* where it was last */
    float pace;                         /* as turning.spin, over the last frames */
} Stroke;

static KEEP Stroke finger;

/* ---- where a finger is ---- */

/* From the ring's middle, in dots as wide as they are high. */
typedef struct Offset { float x, y; } Offset;

static Offset from_middle(int x, int y)
{
    const float wide = 7.0f / 6;

    return (Offset){ (float)(x - ring.middle_x - ICON_HALF) * wide, (float)(y - ring.middle_y - ICON_HALF) };
}

static int squared(int x) { return x * x; }

static int entry_at(int x, int y)
{
    enum { REACH = 15 };
    int least = REACH * REACH;
    int nearest = -1;

    for (int i = 0; i < ring.count; i++) {
        const int away = squared(x - ring.entries[i].x - ICON_HALF) + squared(y - ring.entries[i].y - ICON_HALF);

        if (ring.entries[i].y != RING_LINE_HIDDEN && away < least) {
            least = away;
            nearest = i;
        }
    }
    return nearest;
}

/* ---- turning ---- */

/* How far an entry is from the top, the shorter way, clockwise. */
static int beside_top(int entry)
{
    int angle = ring.entries[entry].angle;

    return angle >= RING_FULL_TURN / 2 ? angle - RING_FULL_TURN : angle;
}

/* The one that will be nearest to the top once all have turned on. */
static int nearest_to_top(float further)
{
    float least = RING_FULL_TURN;
    int nearest = ring.entry;

    for (int i = 0; i < ring.count; i++) {
        float away = fabsf(remainderf((float)ring.entries[i].angle + further, RING_FULL_TURN));

        if (away < least) {
            least = away;
            nearest = i;
        }
    }
    return nearest;
}

static void turn_to(int entry, bool picks)
{
    turning.state = TO_ENTRY;
    turning.entry = entry;
    turning.picks = picks;
}

static void begin_stroke(const TouchFinger *f)
{
    enum { INNER = 16, OUTER = 62 };
    const Offset at = from_middle(f->from_x, f->from_y);
    const float away = at.x * at.x + at.y * at.y;       /* squared */

    finger.begun = true;
    finger.on_dial = away > INNER * INNER && away < OUTER * OUTER;
    finger.upright = !finger.on_dial && abs(f->y - f->from_y) > abs(f->x - f->from_x);
    finger.x = f->from_x;
    finger.y = f->from_y;
}

/* The angle of a direction, from -pi to pi. Not atan2f(): each system's rounds in its own way, and in a network game all machines must come to
   the same turn. This is out by no more than 0.0002. */
static float angle_of(float along, float across)
{
    const float a = fabsf(along), b = fabsf(across), most = fmaxf(a, b);
    float t, z, angle;

    if (most == 0)
        return 0;
    t = fminf(a, b) / most;
    z = t * t;
    angle = t * (0.99997726f + z * (-0.33262347f + z * (0.19354346f + z * (-0.11643287f + z * (0.05265332f - z * 0.01191911f)))));
    if (b > a)
        angle = 1.57079633f - angle;
    if (along < 0)
        angle = 3.14159265f - angle;
    return across < 0 ? -angle : angle;
}

/* From one place of the finger to the next: the part of a full turn it makes round the middle. Beside the ring the entry at the top goes
   to the side with it; in a shop that sells it stands at the bottom. */
static float turned(int x, int y)
{
    const float whole = 6.2831853f, around = whole * RING_FULL_RADIUS;
    const Offset from = from_middle(finger.x, finger.y), to = from_middle(x, y);

    if (finger.on_dial)
        return angle_of(from.x * to.x + from.y * to.y, from.x * to.y - from.y * to.x) / whole;
    return (to.x - from.x) / around * (ring.menu == RING_MENU_BUY ? -1 : 1);
}

/* A stroke up or down: the next ring or the one before comes. */
static u16 other_kind(const TouchFinger *f)
{
    enum { FAR = 24 };
    const int down = f->y - f->from_y;

    if (abs(down) < FAR || !RingHasOtherKinds())
        return 0;
    finger.done = true;
    return down < 0 ? BUTTON_UP : BUTTON_DOWN;
}

/* The finger that is on the glass now, or was lifted in this frame: a quick stroke carries the ring on for a while. */
static u16 follow_finger(void)
{
    enum { CARRIES = 7, MOST = RING_FULL_TURN * 3 / 8 };        /* no further than the shorter way leads there */
    const TouchFinger f = told_finger(ring.player);

    if (f.number == 0 || !f.moved)
        return 0;
    if (f.number != finger.number) {
        if (!f.held)                            /* it was lifted before the ring was there */
            return 0;
        finger = (Stroke){ .number = f.number };
        begin_stroke(&f);
    }
    if (finger.done)
        return 0;
    if (finger.upright)
        return other_kind(&f);
    turning.state = WITH_FINGER;
    turning.spin = turned(f.x, f.y) * RING_FULL_TURN;
    finger.pace = (finger.pace * 2 + turning.spin) / 3;
    finger.x = f.x;
    finger.y = f.y;
    if (!f.held) {
        finger.done = true;
        turn_to(nearest_to_top(fminf(fmaxf(finger.pace * CARRIES, -MOST), MOST)), false);
    }
    return 0;
}

static void obey_tap(void)
{
    int x, y, entry;

    if (!told_tap(ring.player, &x, &y))
        return;
    entry = entry_at(x, y);
    if (entry >= 0)
        turn_to(entry, true);
}

/* The last way to an entry gets slower. True: it is at the top. */
static bool go_to_entry(void)
{
    enum { SLOWEST = 10, FASTEST = 64, SHARE = 4 };
    const int left = -beside_top(turning.entry);
    int step = abs(left) / SHARE;

    step = step < SLOWEST ? SLOWEST : step > FASTEST ? FASTEST : step;
    turning.rest = 0;
    turning.spin = (float)(abs(left) <= step ? left : left > 0 ? step : -step);
    return left == 0;
}

/* It rests again, as after a turn by the buttons, and the place is kept. */
static u16 come_to_rest(void)
{
    turning.state = AT_REST;
    RingRemember();
    return turning.picks ? BUTTON_B : 0;
}

static u16 turn_or_pick(void)
{
    const u16 button = follow_finger();

    if (turning.state != WITH_FINGER)
        obey_tap();
    if (turning.state == TO_ENTRY && go_to_entry())
        return come_to_rest();
    return button;
}

bool RingTouchTurns(void) { return turning.state != AT_REST; }

void RingTouchSpin(void)
{
    const float wanted = turning.spin + turning.rest;
    const int spin = (int)floorf(wanted), before = ring.entry;

    if (turning.state == AT_REST || ring.motion != RING_AT_REST)
        return;
    turning.rest = wanted - (float)spin;
    turning.spin = 0;
    for (int i = 0; i < ring.count; i++)
        ring.entries[i].angle = (u16)((ring.entries[i].angle + spin) & (RING_FULL_TURN - 1));
    ring.entry = nearest_to_top(0);
    if (ring.entry != before) {
        ring.caption_wanted = true;
        RingSoundTurn();
    }
}

/* ---- the controls beside it ---- */

/* A button for each control the menu takes. */
static u16 button_touched(void)
{
    if (told_piece(ring.player, TOUCH_BACK))
        return BUTTON_Y;
    if (told_piece(ring.player, TOUCH_ACT))
        return BUTTON_B;
    if (told_piece(ring.player, TOUCH_NEXT_KIND))
        return BUTTON_UP;
    return told_piece(ring.player, TOUCH_KIND_BEFORE) ? BUTTON_DOWN : 0;
}

int RingTouchHero(void)
{
    for (int which = 0; which < 2; which++) {
        int hero = touch_other_hero(ring.hero, which);

        if (ring.motion == RING_AT_REST && told_piece(ring.player, TOUCH_ALLY + which) && hero >= 0 && RingMayGoTo(hero))
            return hero;
    }
    return -1;
}

/* ---- whom it is for ---- */

static int target_at(int x, int y)
{
    enum { REACH = 28 };
    int least = REACH * REACH, nearest = -1;

    for (int i = 0; i < COUNT(ring.targets.who); i++) {
        const Actor *who = ring.targets.who[i];
        int away;

        if (who == NULL)
            continue;
        away = squared(x - who->screen_x) + squared(y - (who->screen_y - who->lift - who->height / 2));
        if (away < least) {
            least = away;
            nearest = i;
        }
    }
    return nearest;
}

/* The mark goes with the finger, from one who can be the target to another; where it is lifted it stays, and he is taken. */
static u16 aim(void)
{
    const TouchFinger f = told_finger(ring.player);
    TouchFinger lifted;
    int target;

    if (told_piece(ring.player, TOUCH_ALL) && ring.targets.all_allowed) {
        ring.targets.chosen = RING_ALL_TARGETS;
        return BUTTON_B;
    }
    if (f.held && (target = target_at(f.x, f.y)) >= 0 && target != ring.targets.chosen) {
        ring.targets.chosen = target;
        ring.caption_wanted = true;
        RingSoundTarget();
    } else if (told_lift(ring.player, &lifted) && target_at(lifted.x, lifted.y) >= 0) {
        ring.targets.chosen = target_at(lifted.x, lifted.y);
        return BUTTON_B;
    }
    return button_touched();
}

/* The shopkeeper has spoken: a tap anywhere goes on, a question wants its answer. */
static u16 answer(void)
{
    int x, y;
    const u16 button = ring.talk_waits ? button_touched() & (BUTTON_B | BUTTON_Y) : 0;

    if (ring.talk_waits && ring.talk == RING_TALK_TELLS && told_tap(ring.player, &x, &y))
        return BUTTON_B;
    return button;
}

u16 RingTouchPad(void)
{
    int x, y;

    if (ring.lets_go)
        return 0;
    if (ring.motion != RING_AT_REST || ring.picking_target || ring.talk != RING_TALK_NONE)
        turning = (Turning){ .state = AT_REST };
    if (ring.talk != RING_TALK_NONE)
        return answer();
    if (ring.picking_target)
        return aim();
    if (ring.motion != RING_AT_REST) {
        (void)told_tap(ring.player, &x, &y);           /* what it was meant for is not there any more */
        return 0;
    }
    if (ring.turn != 0)
        return 0;
    if (turning.state == AT_REST) {
        const u16 button = button_touched();

        if (button != 0)
            return button;
    }
    return turn_or_pick();
}
