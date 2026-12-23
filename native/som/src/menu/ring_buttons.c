/* ring_buttons.c: what the pad does while a ring menu stands still. */
#include "menu/ring_buttons.h"

#include "audio/orders.h"
#include "input/controls.h"
#include "input/told.h"
#include "menu/ring_exchange.h"
#include "menu/ring_list.h"
#include "menu/ring_open.h"
#include "menu/ring_touch.h"
#include "menu/ring_wait.h"
#include "menu/shop.h"
#include "plus/plus.h"
#include "plus/second_weapon.h"

/* the buttons of a ring menu */
enum { CHOOSE = BUTTON_B, BACK = BUTTON_Y, NEXT_MEMBER = BUTTON_X };

/*
 * @routine C0:66F3 RingTurn
 * WHAT IT DOES: Left and right: sets the ring turning by one entry. When the pad is let go and the turn is done, the place
 * is remembered and the entry's caption is asked for.
 * HOW: A ring at rest turns by one and waits 30 frames before it goes on by itself. While it turns, the other direction can
 * be taken up only between two turns.
 */
void RingTurn(void)
{
    enum { FIRST_DELAY = 30 };

    if (ring.step != 0)
        return;
    if (!(ring.pad & (BUTTON_LEFT | BUTTON_RIGHT))) {
        if (ring.between)
            return;
        ring.caption_wanted = ring.turn != 0;
        if (ring.turn != 0) {
            ring.turn = 0;
            RingRemember();
        }
        return;
    }

    int turn = ring.pad & BUTTON_RIGHT ? -1 : 1;

    if (ring.turn == 0) {
        ring.turn_delay = FIRST_DELAY;
        ring.turn = turn;
    } else if (!ring.between) {
        ring.turn = turn;
    }
    ring.caption_wanted = false;
}

bool RingHasOtherKinds(void)
{
    return !ring.spells_open && (ring.menu == RING_MENU_CHARACTER || ring.menu == RING_MENU_SELL);
}

/*
 * @routine C0:6740 RingUpDown
 * WHAT IT DOES: Up and down: goes to the ring after or before. Not while the ring turns, nor from an element's spells.
 */
void RingUpDown(void)
{
    if (ring.turn != 0 || ring.spells_open || !(ring.pad & (BUTTON_UP | BUTTON_DOWN)))
        return;
    if (ring.pad & BUTTON_UP) {
        ring.motion = RING_GROWS_AWAY;
        ring.step = 1;
    } else {
        ring.motion = RING_SHRINKS_AWAY;
        ring.step = -1;
    }
    ring.first_picked = false;
}

/* ---- the button that chooses ---- */

/*
 * @routine C0:6887 RingShowNew
 * WHAT IT DOES: Makes the ring now chosen, sets it flying in and waits for the buttons to be let go.
 */
static Progress show_new(void)
{
    enum { MAKE, LET_GO };
    static KEEP Step step;

    if (step_at(&step) == MAKE) {
        RingMake();
        ring.caption_wanted = true;
        step_to(&step, LET_GO);
    }
    if (RingWaitButtonsUp(BACK | CHOOSE, true) == WAITING)
        return WAITING;
    return step_end(&step);
}

/*
 * @routine C0:6875 RingShowChosen
 * WHAT IT DOES: Shows the ring a choice has led to; that of settings if the party has no armour left.
 */
static Progress show_chosen(void)
{
    enum { DECIDE, SHOW };
    static KEEP Step step;

    if (step_at(&step) == DECIDE) {
        if (RingAreBagsEmpty()) {
            ring.kind = RING_SETTINGS;
            ring.gear_changed = false;
            ring.armour_only = false;
            ring.first_picked = false;
            ring.spells_open = false;
        }
        step_to(&step, SHOW);
    }
    if (show_new() == WAITING)
        return WAITING;
    return step_end(&step);
}

/*
 * @routine C0:68A7 RingChoose
 * WHAT IT DOES: Carries out the choice of the entry at the top, and shows what follows it: the ring as it is once the
 * buttons are up, or a new one. When the menu is to close its sprites go.
 */
static RingResult choose_entry(void)
{
    enum { PRESS, LET_GO, SHOW };
    static KEEP Step step;

    if (step_at(&step) == PRESS) {
        RingResult pressed = RingPress();

        if (pressed != RING_GOES_ON)
            return pressed;
        if (!ring.stays_open) {
            RingHideSprites();
            return RING_GOES_ON;
        }
        if (ring.trading) {
            ring.gear_changed = false;
            return RING_GOES_ON;
        }
        if (!ring.refused && !ring.first_picked) {
            step_to(&step, ring.gear_changed ? LET_GO : SHOW);
        } else if (g.menu_action != ACTION_SCREEN) {
            step_to(&step, LET_GO);
        } else {
            ring.gear_changed = false;
            return RING_GOES_ON;
        }
    }
    if (step_at(&step) == LET_GO ? RingWaitButtonsUp(BACK | CHOOSE, true) == WAITING : show_chosen() == WAITING)
        return RING_WAITING;
    ring.gear_changed = false;
    step_end(&step);
    return RING_GOES_ON;
}

/*
 * @routine C0:6894 RingButtonsDoneNear
 * @routine C0:68E0 RingButtonsDone
 * WHAT IT DOES: The button that chooses, in a ring at rest. In the ring of magic the first press opens the element's
 * spells; any other carries the choice out.
 */
static RingResult choose(void)
{
    enum { LOOK, OPEN_SPELLS, ENTRY };
    static KEEP Step step;

    if (step_at(&step) == LOOK) {
        if (ring.turn != 0 || ring.motion != RING_AT_REST || !(ring.pad & CHOOSE)) {
            ring.gear_changed = false;
            return RING_GOES_ON;
        }
        RingRemember();
        if (ring.kind == RING_MAGIC && !ring.spells_open) {
            ring.spells_open = true;
            step_to(&step, OPEN_SPELLS);
        } else {
            step_to(&step, ENTRY);
        }
    }
    if (step_at(&step) == OPEN_SPELLS) {
        if (show_new() == WAITING)
            return RING_WAITING;
        ring.gear_changed = false;
        step_end(&step);
        return RING_GOES_ON;
    }

    RingResult result = choose_entry();

    if (result != RING_WAITING)
        step_end(&step);
    return result;
}

/* ---- the button that goes back ---- */

/* The first pick of an exchange is given up. */
static Progress give_up_pick(void)
{
    enum { FORGET, MOVE, LET_GO };
    static KEEP Step step;

    if (step_at(&step) == FORGET) {
        ring.first_picked = false;
        RingStopBlinking();
        ring.pad = 0;
        step_to(&step, MOVE);
    }
    if (step_at(&step) == MOVE) {
        if (RingMove() == WAITING)
            return WAITING;
        step_to(&step, LET_GO);
    }
    if (RingWaitButtonsUp(BACK, false) == WAITING)
        return WAITING;
    return step_end(&step);
}

/* Back from an element's spells to the elements, or from the rings of armour to the settings. */
static Progress leave_inner_ring(void)
{
    enum { MAKE, SETTLE, LET_GO };
    static KEEP Step step;

    if (step_at(&step) == MAKE) {
        if (ring.armour_only) {
            ring.armour_only = false;
            ring.kind = RING_SETTINGS;
        }
        RingMakePlain();
        step_to(&step, SETTLE);
    }
    if (step_at(&step) == SETTLE) {
        if (RingRunToRest() == WAITING)
            return WAITING;
        step_to(&step, LET_GO);
    }
    if (RingWaitButtonsUp(BACK | CHOOSE, true) == WAITING)
        return WAITING;
    return step_end(&step);
}

/* Back from another hero's menu to the one's who opened it. */
static Progress return_to_opener(void)
{
    enum { MAKE, SETTLE, LET_GO };
    static KEEP Step step;

    if (step_at(&step) == MAKE) {
        ring.hero = ring.opener;
        RingRecallRing();
        RingMake();
        step_to(&step, SETTLE);
    }
    if (step_at(&step) == SETTLE) {
        if (RingRunToRest() == WAITING)
            return WAITING;
        step_to(&step, LET_GO);
    }
    if (RingWaitButtonsUp(BACK, false) == WAITING)
        return WAITING;
    return step_end(&step);
}

/* The ring flies out, and the menu closes. */
static Progress close_menu(void)
{
    enum { BEGIN, FLY };
    static KEEP Step step;

    if (step_at(&step) == BEGIN) {
        RingSoundOpen();
        ring.motion = RING_CLOSES;
        ring.step = 1;
        step_to(&step, FLY);
    }
    if (RingRunToRest() == WAITING)
        return WAITING;
    ring.stays_open = false;
    return step_end(&step);
}

typedef Progress (*WayBack)(void);

static WayBack way_back(void)
{
    if (ring.first_picked)
        return give_up_pick;
    if (ring.armour_only || ring.spells_open)
        return leave_inner_ring;
    if (ring.hero != ring.opener)
        return return_to_opener;
    return close_menu;
}

/*
 * @routine C0:67A8 RingButtons
 * WHAT IT DOES: The two buttons every ring menu has: one goes back a step, the other chooses the entry at the top.
 * HOW: Going back undoes, in this order, a first pick, a ring opened by a choice, another hero's menu; with none of these
 * the menu closes. A button held since the menu opened does not count until it was let go. With both pressed at once only
 * the one that goes back counts.
 */
RingResult RingButtons(void)
{
    enum { LOOK, GO_BACK, CHOOSE_ENTRY };
    static KEEP Step step;
    static KEEP WayBack back;
    KEPT_LINK(back);

    if (step_at(&step) == LOOK) {
        if (!(ring.pad & BACK))
            ring.back_held = false;
        if ((ring.pad & BACK) && !ring.back_held) {
            RingRemember();
            back = way_back();
            step_to(&step, GO_BACK);
        } else {
            step_to(&step, CHOOSE_ENTRY);
        }
    }
    if (step_at(&step) == GO_BACK) {
        if (back() == WAITING)
            return RING_WAITING;
        ring.pad &= (u8)~CHOOSE;
        step_to(&step, CHOOSE_ENTRY);
    }

    RingResult result = choose();

    if (result != RING_WAITING)
        step_end(&step);
    return result;
}

/* The next hero's ring is wanted, or that of one whose face was touched. False: there is none to go to. */
static bool to_other_member(void)
{
    int touched = RingTouchHero();

    if (touched < 0 && !(ring.pad & NEXT_MEMBER))
        return false;
    RingRemember();
    if (touched < 0)
        return RingNextMember();
    ring.hero = touched;
    return true;
}

/* "New Game +": the button for strafing, or a finger, makes the weapon at the top the second one of the hero shown. */
static void note_second_weapon(void)
{
    const u16 strafe = plus(PLUS_REVERSE_L_AND_R_HOTKEYS) ? BUTTON_L : BUTTON_R;

    if (!plus(PLUS_EQUIP_2ND_WEAPON) || ring.kind != RING_WEAPONS || !(ring.pad & strafe || told_piece(ring.player, TOUCH_SET_SECOND)))
        return;
    if (plus_second_weapon(RingHero()) == ForgeFindWeapon())
        return;
    plus_set_second_weapon(RingHero(), (u8)ForgeFindWeapon());
    RingSoundAccept();
}

/*
 * @routine C0:6775 RingButtonsMember
 * WHAT IT DOES: The buttons in a hero's menu: one goes on to the next hero's, the others are as in every menu. The button
 * must be let go before anything else counts.
 */
RingResult RingButtonsMember(void)
{
    enum { LOOK, LET_GO, OTHERS };
    static KEEP Step step;

    if (step_at(&step) == LOOK) {
        step_to(&step, OTHERS);
        if (ring.motion == RING_AT_REST)
            note_second_weapon();
        if (ring.motion == RING_AT_REST && to_other_member()) {
            RingRecallRing();
            RingMakePlain();
            ring.first_picked = false;
            ring.armour_only = false;
            step_to(&step, LET_GO);
        }
    }
    if (step_at(&step) == LET_GO) {
        if (RingWaitButtonsUp(NEXT_MEMBER, true) == WAITING)
            return RING_WAITING;
        step_to(&step, OTHERS);
    }

    RingResult result = RingButtons();

    if (result != RING_WAITING)
        step_end(&step);
    return result;
}
