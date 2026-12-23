/* ring_targets.c: whom a spell or an item goes to: the list of possible targets and the choice among them. */
#include "menu/ring_targets.h"

#include "audio/orders.h"
#include "input/controls.h"
#include "menu/ring_exchange.h"
#include "menu/ring_list.h"
#include "menu/ring_open.h"
#include "menu/ring_wait.h"
#include "plus/plus.h"

enum { FIRST_ENEMY = 3, SWORD = 1 };

static KEEP bool blink_off;             /* the marks of all at once are shown in every other frame */

/* ---- the list ---- */

/* Whether he is in play and well on the screen. */
static bool is_there(const Actor *a)
{
    return a->screen_x >= 8 && a->screen_x < 0xF8 && a->screen_y >= 0 && a->screen_y < 0xD8 && a->state == 1;
}

/* The boy, and the sword is his. */
static bool bears_sword(const Actor *a)
{
    return a == &g.actors[BOY] && g.pack[PACK_WEAPONS + SWORD].wearer == BOY + 1;
}

/*
 * @routine D0:DAA1 RingAddTarget
 * WHAT IT DOES: Tells whether a hero or an enemy can be a target.
 * HOW: The medical herb needs an ailment it heals, the cup of wishes and one spell somebody who has fallen, all else one who
 * has not. A special enemy, of a kind from $80 on, can be a target only for what goes at kind $EA alone. The kinds $54 and
 * $55 can be targets even when marked as dead.
 */
static bool is_target(const Actor *a, u8 targets, TargetUse use)
{
    enum { SPECIAL = 0x80, THE_ONE_KIND = 0xEA, KIND_ALWAYS_A = 0x54, KIND_ALWAYS_B = 0x55, HERB_HEALS = 0x73FC };

    if (!is_there(a))
        return false;
    if (targets & TARGET_ENEMIES) {
        if (a->kind & SPECIAL)
            return (targets & TARGET_ONE_KIND) && a->kind == THE_ONE_KIND;
    } else {
        if (targets == TARGET_SWORD_BEARER && !bears_sword(a))
            return false;
        if (use == FOR_THE_AILING)
            return (a->condition & HERB_HEALS) != 0;
        if (use == FOR_CASTERS && a == &g.actors[BOY])
            return false;
        if (use == FOR_THE_FALLEN)
            return (a->condition & AILMENT_DEAD) != 0;
    }
    return a->kind == KIND_ALWAYS_A || a->kind == KIND_ALWAYS_B || !(a->condition & AILMENT_DEAD);
}

/*
 * @routine D0:DA60 RingListTargets
 * WHAT IT DOES: Makes the list of those a spell or an item can go to. With a single one there is no choice of all at once.
 */
bool TargetsList(RingTargets *list, u8 targets, TargetUse use)
{
    Actor *first = &g.actors[targets & TARGET_ENEMIES ? FIRST_ENEMY : BOY];

    list->count = 0;
    for (int i = 0; i < 3; i++) {
        list->who[i] = is_target(first + i, targets, use) ? first + i : NULL;
        if (list->who[i] != NULL)
            list->count++;
    }
    if (list->count == 0 && (targets & TARGET_OTHER_SIDE))
        return TargetsList(list, (targets ^ TARGET_ENEMIES) & (u8)~TARGET_OTHER_SIDE, use);
    list->at_enemies = (targets & TARGET_ENEMIES) != 0;
    list->all_allowed = (targets & TARGET_ALL) && list->count != 1;
    return list->count != 0;
}

bool RingListTargets(u8 targets, TargetUse use) { return TargetsList(&ring.targets, targets, use); }

/* ---- the marks ---- */

/*
 * @routine D0:DC74 RingMarkTarget
 * WHAT IT DOES: Puts a mark's sprite above the head of a target, on its right; near the right edge turned round and on its
 * left.
 */
static void mark_target(Sprite *mark, const Actor *target)
{
    enum { TILE_MARK = 0x120, TURNED = 0x4000, HIGHER = 22, FULL_HEIGHT = 256 };
    int line = (u8)(target->screen_y - HIGHER - target->lift);      /* above the top it goes on from below, as there */
    int column = (u8)(target->screen_x + 4);

    mark->look = RingMarkColours(1) + TILE_MARK;
    if (column >= 0xF0) {
        column -= 24;
        mark->look |= TURNED;
    }
    mark->x = (s16)column;
    mark->y = (s16)(line >= 0xF0 ? line - FULL_HEIGHT : line);
    if (view.y != 0)
        mark->y = (s16)(target->screen_y - HIGHER - target->lift);
}

/*
 * @routine D0:DC44 RingMarkTargets
 * WHAT IT DOES: Shows the mark at the chosen target, or in every other frame at all of them.
 */
static void mark_targets(void)
{
    Sprite *mark = &g.sprites[RING_MARK_SPRITES];

    RingHideMarks();
    if (ring.targets.chosen != RING_ALL_TARGETS) {
        mark_target(mark, ring.targets.who[ring.targets.chosen]);
        return;
    }
    blink_off = !blink_off;
    if (blink_off)
        return;
    for (int i = 0; i < 3; i++)
        if (ring.targets.who[i] != NULL)
            mark_target(mark++, ring.targets.who[i]);
}

/* ---- the choice ---- */

/* Whether something stands at a place of the choice: one of the three, or all at once. */
static bool can_choose(int place)
{
    return place == RING_ALL_TARGETS ? ring.targets.all_allowed : ring.targets.who[place] != NULL;
}

/*
 * @routine D0:DC14 RingNextTarget
 * WHAT IT DOES: Goes to the next target, `step` 1, or to the one before, 3. After the third comes all at once, then the
 * first.
 */
static void next_target(int step)
{
    do {
        ring.targets.chosen = (ring.targets.chosen + step) % (RING_ALL_TARGETS + 1);
    } while (!can_choose(ring.targets.chosen));
}

/* The hero whose ring it is, if he can be a target, else the first who can. */
static int first_alone(void)
{
    int first = 0;

    if (ring.targets.who[ring.hero] == RingHero())
        return ring.hero;
    while (ring.targets.who[first] == NULL)
        first++;
    return first;
}

/* The choice begins with him; in a "New Game +" with all of them at once, where that is allowed. */
static int first_choice(void)
{
    return ring.targets.all_allowed && plus(PLUS_MULTI_TARGET_DEFAULT) ? RING_ALL_TARGETS : first_alone();
}

/* Which way the pad goes, for next_target(); 0: nowhere. */
static int step_of_pad(void)
{
    if (ring.pad & (BUTTON_LEFT | BUTTON_UP))
        return RING_ALL_TARGETS;
    return ring.pad & (BUTTON_RIGHT | BUTTON_DOWN) ? 1 : 0;
}

/* "New Game +": up is all at once, down one alone, and the other two go round among the single ones. False: up, but not all are allowed. */
static bool go_by_direction(void)
{
    if (ring.pad & BUTTON_UP) {
        if (ring.targets.all_allowed)
            ring.targets.chosen = RING_ALL_TARGETS;
        return ring.targets.all_allowed;
    }
    if (ring.pad & BUTTON_DOWN || ring.targets.chosen == RING_ALL_TARGETS)
        ring.targets.chosen = first_alone();
    if (ring.pad & BUTTON_DOWN)
        return true;
    do {
        next_target(ring.pad & BUTTON_LEFT ? RING_ALL_TARGETS : 1);
    } while (ring.targets.chosen == RING_ALL_TARGETS);
    return true;
}

/*
 * @routine D0:DB58 RingChooseTarget
 * @routine D0:DBB5 RingTargetButtons
 * @routine D0:DC02 RingTargetWaitUp
 * @routine D0:DC12 RingTargetAgain
 * WHAT IT DOES: Lets the player choose a target from the list, take it, or call the choice off, after which the ring flies in
 * again.
 * HOW: The button that opened the choice must be up before anything counts, and after each step to another target the pad
 * must be let go, but for the button that calls off.
 */
RingChoice RingChooseTarget(void)
{
    enum { BEGIN, OPENED, LOOK, STEPPED, CALLED_OFF };
    enum { DIRECTIONS = BUTTON_LEFT | BUTTON_RIGHT | BUTTON_UP | BUTTON_DOWN };
    static KEEP Step step;

    if (step_at(&step) == BEGIN) {
        RingSoundAccept();
        RingHideSprites();
        blink_off = false;
        ring.targets.chosen = first_choice();
        mark_targets();
        ring.picking_target = true;
        ring.caption_wanted = true;
        step_to(&step, OPENED);
        RingWait();
        return CHOICE_WAITING;
    }
    if (step_at(&step) != CALLED_OFF) {
        RingFrame();
        if (flow_leaving())
            return CHOICE_WAITING;
        mark_targets();
    }
    if (step_at(&step) == LOOK) {
        int way = step_of_pad();

        if (ring.pad & BUTTON_Y) {
            ring.picking_target = false;
            step_to(&step, CALLED_OFF);
        } else if (ring.pad & BUTTON_B) {
            ring.picking_target = false;
            step_end(&step);
            return CHOICE_MADE;
        } else if (way != 0) {
            const bool gone = !plus(PLUS_NEW_SPELL_TARGETING_CONTROLS) || go_by_direction();

            if (gone)
                RingSoundTarget();
            else
                RingSoundRefuse();
            ring.caption_wanted = true;
            if (!plus(PLUS_NEW_SPELL_TARGETING_CONTROLS))
                next_target(way);
            mark_targets();
            step_to(&step, STEPPED);
        }
    } else if (step_at(&step) == OPENED && !(ring.pad & BUTTON_B)) {
        step_to(&step, LOOK);
    } else if (step_at(&step) == STEPPED && !(ring.pad & (BUTTON_B | DIRECTIONS))) {
        step_to(&step, LOOK);
    }
    if (step_at(&step) == CALLED_OFF) {
        if (RingMakeAndSettle() == WAITING)
            return CHOICE_WAITING;
        step_end(&step);
        return CHOICE_CALLED_OFF;
    }
    RingWait();
    return CHOICE_WAITING;
}
