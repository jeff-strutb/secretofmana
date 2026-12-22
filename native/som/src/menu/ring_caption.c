/* ring_caption.c: the line of text at a ring: the name of the entry at the top, and the text machine that writes it. */
#include "menu/ring_look.h"

#include "data/data.h"
#include "menu/ring.h"
#include "menu/ring_list.h"
#include "menu/ring_open.h"
#include "menu/ring_wait.h"
#include "menu/shop.h"
#include "menu/text.h"

enum { NAME_BIN = 0x9B, NAME_ALL = 0x9C, FIRST_ELEMENT = 0x2A };

/* The caption is a little text of its own: codes for a name, each with a number behind it, and what belongs to it. */
static KEEP u8 caption[40];

/* The caption while a target is picked: a hero's or an enemy's name, or that it is for all. */
static u8 *name_target(u8 *to)
{
    enum { UNNAMED_ENEMY = 0xEA, NAME_OF_UNNAMED = 0x56 };

    if (ring.targets.chosen == RING_ALL_TARGETS) {
        *to++ = TEXT_THING_NAME;
        *to++ = NAME_ALL;
        return to;
    }
    const Actor *target = ring.targets.who[ring.targets.chosen];
    if (actor_number(target) < HEROES) {
        *to++ = TEXT_PERSON_NAME;
        *to++ = (u8)actor_number(target);
        return to;
    }
    *to++ = TEXT_ENEMY_NAME;
    *to++ = target->kind == UNNAMED_ENEMY ? NAME_OF_UNNAMED : target->kind;
    return to;
}

/* The number of a shop's thing among the names. */
static int name_of_goods(int code)
{
    enum { FIRST_ITEM_CODE = 0xBA };

    return (u8)(code < FIRST_ITEM_CODE ? code + 0xCD : code - 0x32);
}

/* The number among the names of the thing at the top of a ring of items or armour. An empty place is the bin in a
   character's own menu; in a shop it is nothing, -1. */
static int name_of_thing(void)
{
    int row = ring.kind == RING_ITEMS ? RingEntryNumber() : RingEntryPlace();
    int first = ring.kind == RING_ITEMS ? PACK_ITEMS : RingGearPlaces(ring.kind).first_place;
    int thing = g.pack[first + row].thing;

    if (thing == PACK_FREE && ring.menu != RING_MENU_CHARACTER)
        return -1;
    if (thing == PACK_FREE || thing == PACK_CLOSED)
        return NAME_BIN;
    return data.ring_first_names[ring.kind][1] + thing;
}

/*
 * @routine D0:D3F0 RingCaptionName
 * WHAT IT DOES: Writes the name of the entry at the top into the caption, which list it is in and its number, and what
 * belongs behind it.
 */
static void RingCaptionName(u8 *to)
{
    int name;

    if (ring.picking_target) {
        *name_target(to) = 0;
        return;
    }
    if (ring.menu != RING_MENU_BUY && ring.kind == RING_MAGIC) {
        *to++ = TEXT_SPELL_NAME;
        *to++ = (u8)(ring.spells_open ? RingChosenSpell() : RingMagicElement() + FIRST_ELEMENT);
        RingCaptionNumbers(to);
        return;
    }

    if (ring.menu == RING_MENU_BUY)
        name = name_of_goods(ring.goods[RingEntryNumber()]);
    else if (ring.kind == RING_WEAPONS)
        name = data.ring_first_names[RING_WEAPONS][1] + RingWeaponNumber(ForgeFindWeapon());
    else if (ring.kind == RING_SETTINGS)
        name = data.ring_first_names[RING_SETTINGS][1] + RingEntryNumber();
    else
        name = name_of_thing();
    if (name < 0) {
        *to = 0;
        return;
    }
    *to++ = TEXT_THING_NAME;
    *to++ = (u8)name;
    if (name == NAME_BIN && ring.menu == RING_MENU_CHARACTER)
        *to = 0;
    else
        RingCaptionNumbers(to);
}

/*
 * @routine D0:D397 RingCaptionFrame
 * WHAT IT DOES: Every frame: writes the caption of the entry at the top when it is wanted, and lets the text machine go on
 * while it has something to write.
 */
void RingCaptionFrame(void)
{
    if (ring.caption_wanted) {
        ring.caption_wanted = false;
        caption[0] = TEXT_LINE_END;
        caption[1] = TEXT_NEW_PAGE;
        RingCaptionName(caption + 2);
        RingStartText(caption);
        TextMessageFrame(false);
        return;
    }
    if (g.text_status.runs)
        TextMessageFrame(false);
}

/*
 * @routine D0:D530 RingEntryPlace
 * WHAT IT DOES: Gives the place in its row of the bags of the entry at the top of an armour ring.
 * HOW: The place on the ring and how far it was turned at the start, going round at the number of entries. The last entry
 * is the bin, which was added after the turning: where the sum comes back to the start of the turn, it is the bin. When
 * selling there is no bin.
 */
int RingEntryPlace(void)
{
    if (ring.menu == RING_MENU_SELL)
        return RingEntryNumber();

    int place = ring.entry + ring.turned;
    if (place + 1 >= ring.count) {
        place = place + 1 - ring.count;
        if (place == ring.turned)
            place = ring.count - 1;
    }
    return place;
}

/*
 * @routine D0:D572 RingWaitText
 * @routine D0:D576 RingOpenWindow
 * WHAT IT DOES: Opens the text window for a ring menu.
 * HOW: A character's menu waits until a text that is running has ended; a window that is then open is to stay so.
 */
Progress RingOpenWindow(void)
{
    enum { LOOK, FRAME, OPEN };
    static const u8 open[] = { TEXT_OPEN_WINDOW, 0 };
    static KEEP Step step;

    if (step_at(&step) == FRAME) {
        RingCaptionFrame();
        step_to(&step, LOOK);
    }
    if (step_at(&step) == LOOK) {
        if (ring.menu == RING_MENU_CHARACTER) {
            if (g.text_status.runs) {
                step_to(&step, FRAME);
                return RingWait();
            }
            if (g.text_window_open) {
                ring.window_was_open = true;
                return step_end(&step);
            }
        }
        step_to(&step, OPEN);
    }
    return RingRunTextOf(open) == WAITING ? WAITING : step_end(&step);
}

/*
 * @routine D0:D599 ShopRingWriteMoney
 * WHAT IT DOES: Writes the party's money anew in the money window.
 */
Progress ShopRingWriteMoney(void)
{
    static const u8 money[] = { TEXT_PRINT_MONEY, 0 };

    return RingRunTextOf(money);
}

/*
 * @routine D0:D5A0 RingCloseWindow
 * WHAT IT DOES: Closes the text window when a ring menu ends, unless it was open before.
 */
Progress RingCloseWindow(void)
{
    enum { BEGIN, FRAME, CLOSE };
    static const u8 close[] = { TEXT_CLOSE_WINDOW, 0 };
    static KEEP Step step;

    switch (step_at(&step)) {
    case BEGIN:
        if (ring.window_was_open)
            return DONE;
        step_to(&step, FRAME);
        return RingWait();
    case FRAME:
        RingCaptionFrame();
        step_to(&step, CLOSE);
        break;
    }
    return RingRunTextOf(close) == WAITING ? WAITING : step_end(&step);
}

/*
 * @routine D0:D5B2 RingRunText
 * @routine D0:D5B5 RingRunTextOf
 * WHAT IT DOES: Runs a text to its end; its first frame comes at once.
 */
Progress RingRunTextOf(const u8 *text)
{
    enum { BEGIN, RUN };
    static KEEP Step step;

    if (step_at(&step) == BEGIN) {
        RingStartText(text);
        TextMessageFrame(false);
        step_to(&step, RUN);
    }
    return RingWaitTextEnd() == WAITING ? WAITING : step_end(&step);
}

/*
 * @routine D0:D5C1 RingWaitTextEnd
 * WHAT IT DOES: Waits until the text that is running has ended, one frame at least.
 */
Progress RingWaitTextEnd(void)
{
    enum { BEGIN, FRAME };
    static KEEP Step step;

    if (step_at(&step) == FRAME) {
        RingCaptionFrame();
        if (!g.text_status.runs)
            return step_end(&step);
    }
    step_to(&step, FRAME);
    return RingWait();
}

/*
 * @routine D0:D5D7 RingStartText
 * WHAT IT DOES: Gives the text machine a new text.
 */
void RingStartText(const u8 *text)
{
    if (g.text_status.runs)
        TextResetSteps();
    g.text_pointer = text;
}
