/* ring_wait.c: the frames of a ring menu: reading the pad, and letting a movement of the ring run to its end. */
#include "menu/ring_wait.h"

#include "engine/pads.h"
#include "engine/party_icons.h"
#include "input/controls.h"
#include "menu/ring_menu.h"
#include "menu/ring_open.h"
#include "menu/ring_touch.h"
#include "plus/plus.h"

/*
 * @routine C0:68EA RingMakeAndSettle
 * WHAT IT DOES: Makes the ring now chosen and lets it fly in to the end.
 */
Progress RingMakeAndSettle(void)
{
    enum { MAKE, SETTLE };
    static KEEP Step step;

    if (step_at(&step) == MAKE) {
        RingMake();
        step_to(&step, SETTLE);
    }
    if (RingRunToRest() == WAITING)
        return WAITING;
    return step_end(&step);
}

/*
 * @routine C0:68F1 RingRunToRest
 * WHAT IT DOES: Lets the ring's movement run to its end, one step a frame.
 */
Progress RingRunToRest(void)
{
    enum { BEGIN, FRAME, MOVE };
    static KEEP Step step;

    if (step_at(&step) == BEGIN) {
        step_to(&step, FRAME);
        return RingWait();
    }
    if (step_at(&step) == FRAME) {
        RingCaptionFrame();
        step_to(&step, MOVE);
    }
    if (RingMove() == WAITING)
        return WAITING;
    if (ring.motion != RING_AT_REST) {
        step_to(&step, FRAME);
        return RingWait();
    }
    return step_end(&step);
}

/*
 * @routine C0:68FF RingMakePlain
 * WHAT IT DOES: Makes the ring now chosen, no longer as an element's spells.
 */
void RingMakePlain(void)
{
    ring.spells_open = false;
    RingMake();
}

/*
 * @routine C0:6906 RingMake
 * WHAT IT DOES: Makes the ring now chosen and sets it flying in.
 */
void RingMake(void)
{
    ring.motion = RING_GROWS_OPEN;
    ring.step = 1;
    RingOpenSame();
}

/*
 * @routine C0:6914 RingRecallRing
 * WHAT IT DOES: Takes up the ring the hero now shown had open last.
 */
void RingRecallRing(void)
{
    ring.kind = ring.kind_left[ring.hero];
}

/*
 * @routine C0:6896 RingWaitButtonsUp
 * WHAT IT DOES: Waits until buttons are let go. The original has it for the two that choose and go back, with the ring
 * moving, and the same loop for one button in three other places.
 */
Progress RingWaitButtonsUp(u16 buttons, bool moves)
{
    enum { BEGIN, FRAME, MOVE };
    static KEEP Step step;

    if (step_at(&step) == BEGIN) {
        step_to(&step, FRAME);
        return RingWait();
    }
    if (step_at(&step) == FRAME) {
        ring.lets_go = true;
        RingFrame();
        ring.lets_go = false;
        if (flow_leaving())
            return WAITING;
        step_to(&step, MOVE);
    }
    if (moves && RingMove() == WAITING)
        return WAITING;
    if (ring.pad & buttons) {
        step_to(&step, FRAME);
        return RingWait();
    }
    return step_end(&step);
}

/*
 * @routine C0:692D RingClearResult
 * WHAT IT DOES: Says that the menu goes on and that nothing is chosen yet.
 */
void RingClearResult(void)
{
    ring.stays_open = true;
    g.menu_action = ACTION_NONE;
    g.menu_action_what = ACTION_NONE;
    g.menu_action_who = ACTION_NONE;
    g.menu_action_target = ACTION_NONE;
}

/*
 * @routine C0:695E RingFrame
 * WHAT IT DOES: What a frame of the menu begins with: the caption goes on, and the pad is read.
 */
void RingFrame(void)
{
    RingCaptionFrame();
    if (plus(PLUS_RING_MENU_HIGHLIGHT))
        ScreenIconsForRing();
    RingReadPad();
}

/* "New Game +": left and right are exchanged, in the rings or in a shop's; with both switches in the rings alone. */
static u16 as_it_turns(u16 pad)
{
    const u16 aside = pad & (BUTTON_LEFT | BUTTON_RIGHT);
    const bool shop = ring.menu == RING_MENU_BUY && plus(PLUS_INVERTED_SHOP_MENU_ROTATION);

    if (aside == 0 || plus(PLUS_INVERTED_RING_MENU_ROTATION) == shop)
        return pad;
    return (u16)((pad & ~(BUTTON_LEFT | BUTTON_RIGHT)) | (aside & BUTTON_LEFT ? BUTTON_RIGHT : 0)
        | (aside & BUTTON_RIGHT ? BUTTON_LEFT : 0));
}

/*
 * @routine C0:6961 RingReadPad
 * WHAT IT DOES: Reads the pads and keeps the one that guides the menu.
 * HOW: A press while the ring moves is noted for when it stands still; the original loses it unless it is held until then.
 */
void RingReadPad(void)
{
    u16 pressed;

    ScreenReadPads();
    ring.pad = as_it_turns(g.pads_held[ring.player]);
    pressed = ring.pad & (u16)~ring.pad_before;
    ring.pad_before = ring.pad;
    if (pressed != 0 && (ring.motion != RING_AT_REST || ring.turn != 0))
        ring.pressed_early = pressed;
    ring.pad |= RingTouchPad();
}

/* The ring stands still: a press that came too early counts now, as one of this frame. */
void RingTakeEarlyPress(void)
{
    if (ring.turn != 0 || ring.pressed_early == 0)
        return;
    if (ring.pressed_early & BUTTON_Y)
        ring.back_held = false;         /* it was let go since the menu opened, or this were no new press */
    ring.pad |= ring.pressed_early;
    ring.pressed_early = 0;
}
