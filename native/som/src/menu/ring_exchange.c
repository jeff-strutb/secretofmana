/* ring_exchange.c: weapons and armour on the ring: two picks change who has what. */
#include "menu/ring_exchange.h"

#include "audio/orders.h"
#include "menu/actor_values.h"
#include "menu/ring_buttons.h"
#include "menu/ring_list.h"
#include "menu/ring_open.h"
#include "menu/ring_wait.h"
#include "menu/shop.h"
#include "plus/fashion.h"
#include "plus/plus.h"

enum { STAND_IN_WEAPON = 0xF1 };                /* from here on what is in hand hides the real weapon */
enum { NOTHING_WORN = 21 };                     /* the body armour's first number: put on whoever may not wear what he got */
enum { GEAR_MASK = 0x3F };

/* ---- what a hero wears ---- */

/*
 * @routine C0:79C7 GearMayWear
 * WHAT IT DOES: Tells whether a hero may wear a piece of armour. On the ring of weapons it tells whether the hero shown can
 * change his weapon now: not while an ailment has made him something that holds none.
 */
bool GearMayWear(int thing, int hero)
{
    enum { NO_CHANGE_OF_WEAPON = 0xC700, WEARER_BOY = 0x80 };

    if (ring.kind == RING_WEAPONS)
        return !(RingHero()->condition & NO_CHANGE_OF_WEAPON);
    return (data.armour_data[thing & GEAR_MASK].wearers & WEARER_BOY >> hero) != 0;
}

/*
 * @routine C0:79F9 GearIsFixed
 * @routine C0:7A02 GearFlags
 * WHAT IT DOES: Tells whether a piece of armour is one that cannot be thrown away.
 */
bool GearIsFixed(int thing)
{
    return (data.armour_data[thing & GEAR_MASK].fixed & 0x80) != 0;
}

/*
 * @routine C0:7A54 GearReadWorn
 * WHAT IT DOES: Gives the number of what a hero wears. In place of a weapon he may hold a stand-in; then it is the real one.
 */
int GearReadWorn(const Actor *hero, RingKind kind)
{
    if (kind >= RING_HELMETS)
        return hero->armour[kind - RING_HELMETS];
    return hero->weapon_in_hand >= STAND_IN_WEAPON ? hero->first_weapon : hero->weapon_in_hand;
}

/*
 * @routine C0:7A7D GearWriteWorn
 * WHAT IT DOES: Writes down what a hero wears from now on. While he holds a stand-in only the real weapon changes.
 */
void GearWriteWorn(Actor *hero, RingKind kind, int thing)
{
    if (kind >= RING_HELMETS) {
        hero->armour[kind - RING_HELMETS] = (u8)thing;
        plus_dress_anew(hero);
        return;
    }
    if (hero->weapon_in_hand < STAND_IN_WEAPON)
        hero->weapon_in_hand = (u8)thing;
    hero->first_weapon = (u8)thing;
}

/*
 * @routine C0:7A28 GearWorkOutAgain
 * WHAT IT DOES: Works out a hero's values after a change of gear. The charge he goes for is cut to his skill with the weapon.
 */
void GearWorkOutAgain(Actor *hero)
{
    u8 *wanted = &g.hero_charge_wanted[actor_number(hero)];

    StatusActorUpdate(hero);
    if (*wanted >= hero->weapon_skill)
        *wanted = hero->weapon_skill;
}

/*
 * @routine C0:7699 ExchangeWeaponLook
 * WHAT IT DOES: Takes the magic off a weapon that has just changed hands; in a "New Game +" it goes over to the new one.
 * HOW: Original: it also means to note the new weapon's type, but takes the byte from four times the weapon's number where
 * a record has twelve bytes. GearWorkOutAgain follows at once, notes the right type, and asks nothing of the wrong one but
 * its top bit, which is clear in all of those bytes; so nothing comes of it, and it is not done here.
 */
static void take_magic_off(Actor *hero)
{
    if (plus(PLUS_PERSISTENT_SABER_BUFFS) && hero->weapon_magic_left != 0)
        return;
    hero->weapon_elements = 0;
    hero->weapon_magic_left = 0;
}

void GearTakeWeapon(Actor *hero, int kind)
{
    PackPlace *weapons = &g.pack[PACK_WEAPONS];

    for (int i = 0; i < WEAPON_KINDS; i++)
        if (weapons[i].thing != PACK_FREE && weapons[i].wearer == actor_number(hero) + 1)
            weapons[i].wearer = 0;
    weapons[kind].wearer = (u8)(actor_number(hero) + 1);
    GearWriteWorn(hero, RING_WEAPONS, RingWeaponNumber(kind));
    take_magic_off(hero);
    GearWorkOutAgain(hero);
}

/* ---- the ring while things change hands ---- */

/*
 * @routine C0:7908 RingStopBlinking
 * WHAT IT DOES: Lets no entry of the ring blink.
 */
void RingStopBlinking(void)
{
    for (int i = 0; i < RING_ENTRIES; i++)
        ring.entries[i].blinks = false;
}

/*
 * @routine C0:793D RingHideMarks
 * WHAT IT DOES: Takes the three marks of the wearers off the screen.
 */
void RingHideMarks(void)
{
    for (int i = 0; i < HEROES; i++) {
        g.sprites[RING_MARK_SPRITES + i].x = 0;
        g.sprites[RING_MARK_SPRITES + i].y = RING_LINE_HIDDEN;
    }
}

/*
 * @routine C0:794A RingPickEntry
 * WHAT IT DOES: Lets the entry at the top blink, and tells whose it is.
 * HOW: The bin is known by its picture alone.
 */
int RingPickEntry(void)
{
    const RingListed *listed = &ring.list[ring.entry];

    ring.entries[ring.entry].blinks = true;
    if (listed->icon.picture == data.ring_icons[ICON_BIN].picture)
        return RING_THE_BIN;
    return listed->wearer - 1;
}

/*
 * @routine C0:7971 RingListAgain
 * WHAT IT DOES: Gives every entry of a ring of weapons or armour the mark of who has it now.
 * HOW: Goes through as many places of the pack as there are entries, less one for the bin.
 * Original: the weapons can have free places between them, and then the last weapons are not reached and keep the mark they
 * had; a free place at the end even gives its entry the sprite child's.
 */
static void list_again(void)
{
    int first = RingGearPlaces(ring.kind).first_place;
    int places = ring.kind == RING_WEAPONS ? ring.count : ring.count - 1;

    for (int i = 0; i < places; i++)
        RingNoteWearer(first + i);
    for (int i = 0; i < ring.count; i++)
        RingSetMark(i);
}

/*
 * @routine C0:761A ExchangeShowRing
 * @routine C0:7922 RingClearRecords
 * WHAT IT DOES: Shows the ring as it is after an exchange, with its caption.
 */
static Progress show_ring(void)
{
    enum { MARK, CAPTION, MOVE };
    static KEEP Step step;

    if (step_at(&step) == MARK) {
        ring.caption_wanted = true;
        ring.gear_changed = true;
        RingStopBlinking();
        RingHideMarks();
        list_again();
        step_to(&step, CAPTION);
        return RingWait();
    }
    if (step_at(&step) == CAPTION) {
        RingCaptionFrame();
        step_to(&step, MOVE);
    }
    if (RingMove() == WAITING)
        return WAITING;
    return step_end(&step);
}

/* ---- how an exchange ends ---- */

/*
 * @routine C0:760D ExchangeForgetPick
 * WHAT IT DOES: Forgets the first pick, and notes that the ring stays as it is.
 */
static void forget_pick(void)
{
    ring.first_picked = false;
    ring.gear_changed = true;
}

/*
 * @routine C0:760A ExchangeEmptyAction
 * WHAT IT DOES: The menu goes on, ready for a new first pick.
 */
static void go_on(void)
{
    RingClearResult();
    forget_pick();
}

/*
 * @routine C0:7601 ExchangeTellGame
 * WHAT IT DOES: A change of weapons is left for the game, and the menu closes; after any other the menu goes on.
 */
static void tell_game(void)
{
    if (g.menu_action == ACTION_WEAPONS)
        forget_pick();
    else
        go_on();
}

/*
 * @routine C0:7598 ExchangeRefuse
 * @routine C0:7732 ExchangeNoPartner
 * @routine C0:777D ExchangeCannotSwap
 * WHAT IT DOES: Refuses an exchange: nothing changes hands.
 */
static Progress refuse(void)
{
    RingStopBlinking();
    go_on();
    return DONE;
}

/*
 * @routine C0:7594 ExchangeRefuseAloud
 * WHAT IT DOES: Refuses a pick, with the sound for it.
 */
void ExchangeRefuseAloud(void)
{
    RingSoundRefuse();
    refuse();
}

/* The bit of a hero in g.menu_action_who. */
static u8 hero_bit(int hero)
{
    return (u8)(1 << hero);
}

/*
 * @routine C0:75E4 ExchangeFinish
 * WHAT IT DOES: After a change of the gear of the hero shown: works out his values, shows the ring as it is now, and tells
 * the game.
 */
static Progress finish(void)
{
    enum { WORK_OUT, SHOW };
    static KEEP Step step;

    if (step_at(&step) == WORK_OUT) {
        GearWorkOutAgain(RingHero());
        step_to(&step, SHOW);
    }
    if (show_ring() == WAITING)
        return WAITING;
    g.menu_action_who = hero_bit(ring.hero);
    tell_game();
    return step_end(&step);
}

/*
 * @routine C0:7589 ExchangeDoneQuietly
 * WHAT IT DOES: The end of a throwing away or a taking off: as any other, but the ring is made anew afterwards.
 */
static Progress finish_with_new_ring(void)
{
    if (finish() == WAITING)
        return WAITING;
    ring.first_picked = false;
    ring.gear_changed = false;
    return DONE;
}

/* ---- the places of the pack ---- */

/* The place of the number-th weapon the party has, from 0. */
static int weapon_place(int number)
{
    int place = PACK_WEAPONS;

    for (;; place++) {
        if (g.pack[place].thing == PACK_FREE)
            continue;
        if (number == 0)
            return place;
        number--;
    }
}

/*
 * @routine C0:7635 ExchangeFindSlot
 * WHAT IT DOES: Finds the place of the pack that an entry of the ring stands for.
 * HOW: The entry is counted from where the ring was turned when it opened. The bin of the rings of armour stands between
 * the last thing and the first and has no place of its own.
 */
static int place_of_entry(int entry)
{
    int number = entry + ring.turned;

    if (number >= ring.count) {
        number -= ring.count;
        if (ring.kind >= RING_HELMETS)
            number++;
    }
    if (ring.kind == RING_WEAPONS)
        return weapon_place(number);
    if (number + 1 == ring.count)
        number = 0;
    return RingGearPlaces(ring.kind).first_place + number;
}

/*
 * @routine C0:76C7 ExchangeFindWorn
 * @routine C0:76D5 ExchangeSearchWorn
 * WHAT IT DOES: Finds what a hero wears of this ring's kind in the pack. NULL if there is nothing.
 */
static PackPlace *find_worn(int hero)
{
    int first = RingGearPlaces(ring.kind).first_place;
    int places = ring.kind == RING_WEAPONS ? PACK_PLACES - PACK_WEAPONS : PACK_ROW_USED;

    for (int place = first; place < first + places; place++)
        if (g.pack[place].thing != PACK_FREE && g.pack[place].wearer == hero + 1)
            return &g.pack[place];
    return NULL;
}

/*
 * @routine C0:76CC ExchangeUnmarkWorn
 * WHAT IT DOES: Takes a hero's mark off what he wears of this ring's kind. The result is the place, NULL if there is none.
 */
static PackPlace *unmark_worn(int hero)
{
    PackPlace *worn = find_worn(hero);

    if (worn != NULL)
        worn->wearer = 0;
    return worn;
}

/* ---- one hero's gear ---- */

/*
 * @routine C0:7527 ExchangePutOn
 * @routine C0:759E ExchangeWeaponValues
 * WHAT IT DOES: Puts the thing at a place of the pack on the hero shown, if he may wear it.
 */
static Progress put_on(int place)
{
    enum { CHANGE, FINISH };
    static KEEP Step step;

    if (step_at(&step) == CHANGE) {
        if (!GearMayWear(g.pack[place].thing, ring.hero))
            return refuse();
        unmark_worn(ring.hero);
        g.pack[place].wearer |= (u8)(ring.hero + 1);
        GearWriteWorn(RingHero(), ring.kind, RingThingNumber(place));
        if (ring.kind == RING_WEAPONS)
            take_magic_off(RingHero());
        step_to(&step, FINISH);
    }
    if (finish() == WAITING)
        return WAITING;
    return step_end(&step);
}

/* The second pick is nobody's, the first was what the hero wears. */
static Progress put_on_second(void)
{
    return put_on(place_of_entry(ring.entry));
}

/*
 * @routine C0:751F ExchangePutOnFirst
 * WHAT IT DOES: Puts on what was picked first; the second pick was what the hero wears.
 */
static Progress put_on_first(void)
{
    return put_on(place_of_entry(ring.first_pick));
}

/*
 * @routine C0:7504 ExchangeBothLoose
 * WHAT IT DOES: Two picks of things nobody wears: the same one twice puts it on, another one becomes the first pick.
 */
static Progress both_loose(void)
{
    if (ring.entry == ring.first_pick)
        return put_on(place_of_entry(ring.entry));
    ring.first_pick = ring.entry;
    RingStopBlinking();
    ring.first_owner = RingPickEntry();
    RingCallOff();
    return DONE;
}

/*
 * @routine C0:7571 ExchangeTakeOff
 * WHAT IT DOES: Takes off what the hero wears. A weapon cannot be taken off.
 */
static Progress take_off(void)
{
    enum { CHANGE, FINISH };
    static KEEP Step step;

    if (step_at(&step) == CHANGE) {
        if (ring.kind == RING_WEAPONS)
            return refuse();
        unmark_worn(ring.hero);
        GearWriteWorn(RingHero(), ring.kind, RingGearPlaces(ring.kind).first_thing);
        step_to(&step, FINISH);
    }
    if (finish_with_new_ring() == WAITING)
        return WAITING;
    return step_end(&step);
}

/* Whether the hero shown has something on, of this ring's kind, that he cannot part with. */
static bool wears_fixed(void)
{
    return GearIsFixed(GearReadWorn(RingHero(), ring.kind));
}

/*
 * @routine C0:75AE ExchangeThrowAway
 * WHAT IT DOES: Throws a thing away. One of the two picks was the bin, the other is the thing.
 * HOW: Original: it is refused when the hero shown wears something he cannot part with, not when the thing is one.
 */
static Progress throw_away(void)
{
    enum { CHANGE, FINISH };
    static KEEP Step step;

    if (step_at(&step) == CHANGE) {
        if (wears_fixed())
            return refuse();
        int place = place_of_entry(ring.entry);
        if (RingPickEntry() == RING_THE_BIN)
            place = place_of_entry(ring.first_pick);
        PackCloseUp(place, RingGearPlaces(ring.kind).first_place + PACK_ROW_USED);
        step_to(&step, FINISH);
    }
    if (finish_with_new_ring() == WAITING)
        return WAITING;
    return step_end(&step);
}

/*
 * @routine C0:7561 ExchangeThrowAwayWorn
 * WHAT IT DOES: Throws away what the hero wears: out of the pack, then off him.
 */
static Progress throw_away_worn(void)
{
    enum { ASK, THROW, TAKE_OFF };
    static KEEP Step step;

    if (step_at(&step) == ASK) {
        if (wears_fixed())
            return refuse();
        step_to(&step, THROW);
    }
    if (step_at(&step) == THROW) {
        if (throw_away() == WAITING)
            return WAITING;
        step_to(&step, TAKE_OFF);
    }
    if (take_off() == WAITING)
        return WAITING;
    return step_end(&step);
}

/* ---- two heroes ---- */

/*
 * @routine C0:781E ExchangeGive
 * WHAT IT DOES: Gives a thing to a hero and works out his values. Armour he may not wear becomes nothing.
 * HOW: Original: that nothing is the body armour's number for all three kinds.
 */
static void give(Actor *hero, int thing)
{
    if (ring.kind != RING_WEAPONS && !GearMayWear(thing, actor_number(hero)))
        thing = NOTHING_WORN;
    GearWriteWorn(hero, ring.kind, thing);
    if (ring.kind == RING_WEAPONS)
        take_magic_off(hero);
    GearWorkOutAgain(hero);
}

/*
 * @routine C0:77E7 ExchangeMarkSlot
 * WHAT IT DOES: Marks a thing of the pack as worn by a hero, unless he was given nothing.
 * HOW: `thing` is NULL where the ring's mark was wrong and he had nothing of this kind; the original then marks the byte
 * behind the row, which changes nothing that is ever read.
 */
static void mark_as_worn(const Actor *hero, PackPlace *thing)
{
    if (ring.kind != RING_WEAPONS && GearReadWorn(hero, ring.kind) == NOTHING_WORN)
        return;
    if (thing != NULL)
        thing->wearer |= (u8)(actor_number(hero) + 1);
}

/*
 * @routine C0:777F ExchangeDoSwap
 * WHAT IT DOES: Swaps what the two heroes of the picks wear.
 */
static void swap_gear(void)
{
    Actor *first = ring.swap_first, *second = ring.swap_second;
    PackPlace *of_first = unmark_worn(actor_number(first));
    PackPlace *of_second = unmark_worn(actor_number(second));
    int first_thing = GearReadWorn(first, ring.kind);
    int second_thing = GearReadWorn(second, ring.kind);

    give(first, second_thing);
    give(second, first_thing);
    mark_as_worn(first, of_second);
    mark_as_worn(second, of_first);
    g.menu_action_who = hero_bit(actor_number(first)) | hero_bit(actor_number(second));
}

/*
 * @routine C0:7866 ExchangeFindWearer
 * WHAT IT DOES: Finds the hero who has an entry of the ring.
 */
static Actor *wearer_of(int entry)
{
    return &g.actors[ring.list[entry].wearer - 1];
}

/*
 * @routine C0:773A ExchangeSwap
 * WHAT IT DOES: Swaps what two heroes have, shows the ring and tells the game. Weapons stay where they are while one of the
 * two is doing something with his.
 */
static Progress swap(void)
{
    enum { CHANGE, SHOW };
    static KEEP Step step;

    if (step_at(&step) == CHANGE) {
        ring.swaps = true;
        ring.swap_first = wearer_of(ring.first_pick);
        ring.swap_second = wearer_of(ring.entry);
        if (ring.kind == RING_WEAPONS && (ring.swap_first->deed != 0 || ring.swap_second->deed != 0))
            return refuse();
        swap_gear();
        step_to(&step, SHOW);
    }
    if (show_ring() == WAITING)
        return WAITING;
    tell_game();
    return step_end(&step);
}

/*
 * @routine C0:7715 ExchangeSameOther
 * @routine C0:7735 ExchangeSwapOwn
 * WHAT IT DOES: Both picks belong to other heroes: if they are the same one, the hero shown swaps with its wearer.
 * HOW: What he himself wears is looked for on the ring and becomes the first pick. Once it is, the picks differ, so only
 * the first call may ask.
 */
static Progress swap_with_other(void)
{
    enum { FIND, SWAP };
    static KEEP Step step;

    if (step_at(&step) == FIND) {
        int own = 0;

        if (ring.first_pick != ring.entry)
            return refuse();
        while (own < ring.count && ring.list[own].wearer != ring.hero + 1)
            own++;
        if (own == ring.count)
            return refuse();
        ring.first_pick = own;
        step_to(&step, SWAP);
    }
    if (swap() == WAITING)
        return WAITING;
    return step_end(&step);
}

/* ---- the second pick ---- */

typedef Progress (*Exchange)(void);

/* whose a pick is, for the table */
typedef enum Side { THE_BIN, NOBODYS, OWN, ANOTHERS, SIDES } Side;

/*
 * @routine C0:74D2 ExchangeSortOwner
 * WHAT IT DOES: Sorts a pick by whose it is.
 */
static Side side_of(int owner)
{
    if (owner == RING_THE_BIN)
        return THE_BIN;
    if (owner == RING_NOBODYS)
        return NOBODYS;
    return owner == ring.hero ? OWN : ANOTHERS;
}

/*
 * @routine C0:748A ExchangeSecondPick
 * WHAT IT DOES: Decides from the two picks what is to be done, and does it: put on, take off, swap or throw away.
 */
Progress ExchangeSecondPick(void)
{
    static const Exchange exchanges[SIDES][SIDES] = {   /* [the second pick][the first] */
        [THE_BIN]  = { refuse,          throw_away,   throw_away_worn, refuse },
        [NOBODYS]  = { throw_away,      both_loose,   put_on_second,   refuse },
        [OWN]      = { throw_away_worn, put_on_first, take_off,        swap },
        [ANOTHERS] = { refuse,          refuse,       swap,            swap_with_other }
    };
    enum { DECIDE, ACT };
    static KEEP Step step;
    static KEEP Exchange exchange;
    KEPT_LINK(exchange);

    if (step_at(&step) == DECIDE) {
        Side first = side_of(ring.first_owner);

        exchange = exchanges[side_of(RingPickEntry())][first];
        step_to(&step, ACT);
    }
    if (exchange() == WAITING)
        return WAITING;
    return step_end(&step);
}

/*
 * @routine C0:747F ExchangePressWeapon
 * WHAT IT DOES: Acts on the second pick on the ring of weapons: the game is to hear of the change.
 */
Progress ExchangePressWeapon(void)
{
    enum { BEGIN, EXCHANGE };
    static KEEP Step step;

    if (step_at(&step) == BEGIN) {
        RingSoundAccept();
        g.menu_action = ACTION_WEAPONS;
        step_to(&step, EXCHANGE);
    }
    if (ExchangeSecondPick() == WAITING)
        return WAITING;
    return step_end(&step);
}
