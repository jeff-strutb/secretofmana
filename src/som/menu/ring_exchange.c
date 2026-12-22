/* Weapons and armour on the ring: two picks change who has what. */
#include "som.h"

enum { RING_WEAPONS = 3, RING_HELMETS = 4 };
enum { TEXT_AGAIN = 0x04 };                             /* bit of $1802 */
enum { GEAR_CHANGED = 0x02, FIRST_PICKED = 0x40 };      /* bits of $1803 */
enum { EXCHANGES = 0x20 };                              /* bit of $1804 */
enum { THE_BIN = 0xFE };                                /* in place of an owner's number */
enum { NOTHING_THERE = 0xFF };                          /* a free slot in the pack */
enum { WEAPON_WORN = 0x63 };                            /* the weapon's place in a character's record */
enum { STAND_IN_WEAPON = 0xF1 };                        /* from here on a weapon hides the real one */
enum { NOTHING_WORN = 0x15 };
enum { SELF = 2, OTHER = 3 };

/*
 * @routine C0:747F ExchangePressWeapon
 * WHAT IT DOES: Acts on the second pick on the weapon ring.
 * HOW: The sound, and 2 as the number of the action, which the game hears of as soon as the exchange is
 * done.
 * WAITS: as the exchange does.
 * Entry: nothing. Exit: what the exchange leaves.
 */
struct r_a16_y8 ExchangePressWeapon(void)
{
    RingSoundAccept_a16x16();
    wr8(menu_action, 2);
    return ExchangeSecondPick();
}

/*
 * @routine C0:748A ExchangeSecondPick
 * WHAT IT DOES: Decides from the two picks what is to be done: put on, take off, swap or throw away.
 * HOW: The ring's kind gives its part of the pack, the place in the character's record, and what stands
 * for nothing worn. Each pick is sorted into the bin, nobody's, the character's own or another's; the two
 * together are the index into the table at C0:74E4.
 * WAITS: as what it goes on to does.
 * Entry: nothing. Exit: what the last routine leaves.
 */
struct r_a16_y8 ExchangeSecondPick(void)
{
    struct r_a16_x16_y16 kind = RingGearPlaces();
    wr16(ring_place_x, kind.x);
    wr16(ring_place_y, kind.y);
    wr16(ring_opener_record, kind.a);
    u16 record = (u16)((rd16(ring_character) & 3) << 9);
    wr16(ring_worn_place, (u16)(record + 0xE180 + kind.y));
    wr16(ring_scratch_word, kind.x);

    u16 slot = ExchangeFindSlot(rd16(ring_entry));
    u8 first = ExchangeSortOwner(rd8(first_pick_owner));
    u8 second = ExchangeSortOwner(RingPickEntry().a);
    u8 index = (u8)((second * 4 + first) << 1);
    return ExchangePicksTable(index, W(HI(slot), index), first);
}

/*
 * @routine C0:74D2 ExchangeSortOwner
 * WHAT IT DOES: Sorts a pick by whose it is.
 * HOW: The bin ($FE) gives 0, nobody's ($FF) 1, the character's own 2, another's 3.
 * WAITS: no.
 * Entry: the owner's number, $FE or $FF. Exit: 0 to 3.
 */
u8 ExchangeSortOwner(u8 owner)
{
    if (owner & 0x80) {
        return (u8)(owner + 2);
    }
    return owner == rd8(ring_character) ? SELF : OTHER;
}

/*
 * @routine C0:7504 ExchangeBothLoose
 * WHAT IT DOES: Two picks of things nobody wears: the same one twice puts it on, two different ones only
 * make the second the first pick.
 * HOW: The blinking goes over to the new entry.
 * WAITS: as the putting on does.
 * Entry: nothing. Exit: what the last routine leaves.
 */
struct r_a16_y8 ExchangeBothLoose(void)
{
    u8 entry = rd8(ring_entry);
    if (entry == rd8(first_pick)) {
        return ExchangePutOn();
    }
    wr8(first_pick, entry);
    (void)RingStopBlinking();
    struct r_a8_x8_y8 owner = RingPickEntry();
    wr8(first_pick_owner, owner.a);
    return (struct r_a16_y8){ RingCallOff(), owner.y };
}

/*
 * @routine C0:751F ExchangePutOnFirst
 * WHAT IT DOES: Puts on what was picked first; the second pick was what the character wears.
 * HOW: Finds the first pick's slot in the pack and goes on as for the second.
 * WAITS: as the putting on does.
 * Entry: nothing. Exit: what the last routine leaves.
 */
struct r_a16_y8 ExchangePutOnFirst(void)
{
    (void)ExchangeFindSlot(rd16(first_pick));
    return ExchangePutOn();
}

/*
 * @routine C0:7527 ExchangePutOn
 * WHAT IT DOES: Puts on the thing in the slot at $182C, if the character may wear it.
 * HOW: What was worn before loses its mark in the pack, the new thing gets the character's, in the upper
 * two bits of its byte; its code is written into the character's record.
 * WAITS: as the end of the exchange does.
 * Entry: nothing. Exit: what the last routine leaves.
 */
struct r_a16_y8 ExchangePutOn(void)
{
    u16 slot = rd16(ring_first_place);
    u16 thing = rd16(names_and_pack + slot) & 0x3F;
    u16 who = rd16(ring_character);
    struct r_a8_y8_z may = GearMayWear(LO(thing), LO(who));
    if (may.z) {
        return (struct r_a16_y8){ ExchangeRefuse(), may.y };
    }
    u8 mark = LO(ExchangeUnmarkWorn(rd16(ring_character)));
    slot = rd16(ring_first_place);
    u8 marked = rd8(names_and_pack + slot) | mark;
    wr8(names_and_pack + slot, marked);
    u16 code = RingThingNumber(marked, LO(slot));
    u16 worn = rd16(ring_worn_place);
    GearWriteWorn(code, worn);
    return ExchangeWeaponValues(worn);
}

/*
 * @routine C0:7561 ExchangeThrowAwayWorn
 * WHAT IT DOES: Throws away what the character wears.
 * HOW: Nothing happens if it may not be parted with. The thing leaves the pack and then the record.
 * WAITS: as the end of the exchange does.
 * Entry: a value that is handed back on one way. Exit: what the last routine leaves.
 */
struct r_a16_y8 ExchangeThrowAwayWorn(u8 kept)
{
    u16 worn = GearReadWorn(rd16(ring_worn_place));
    if (!GearIsFixed(LO(worn)).z) {
        return (struct r_a16_y8){ ExchangeRefuse(), kept };
    }
    struct r_a16_y8 thrown = ExchangeThrowAway(kept);
    return ExchangeTakeOff(thrown.a, thrown.y);
}

/*
 * @routine C0:7571 ExchangeTakeOff
 * WHAT IT DOES: Takes off what the character wears. A weapon cannot be taken off.
 * HOW: The mark in the pack goes, and the record gets the code that stands for nothing on this ring.
 * WAITS: as the end of the exchange does.
 * Entry: a value of which the high byte is handed on, one that may be handed back. Exit: what the last
 * routine leaves.
 */
struct r_a16_y8 ExchangeTakeOff(u16 rest, u8 kept)
{
    if (rd8(ring_kind) == RING_WEAPONS) {
        return (struct r_a16_y8){ ExchangeRefuse(), kept };
    }
    rest = ExchangeUnmarkWorn(W(HI(rest), rd8(ring_character)));
    u16 worn = rd16(ring_worn_place);
    GearWriteWorn(W(HI(rest), rd8(ring_opener_record)), worn);
    return ExchangeDoneQuietly();
}

/*
 * @routine C0:7589 ExchangeDoneQuietly
 * WHAT IT DOES: Ends a throwing away or a taking off.
 * HOW: As any exchange, but neither a first pick nor a change is left noted.
 * WAITS: as the end of the exchange does.
 * Entry: nothing. Exit: what the end leaves.
 */
struct r_a16_y8 ExchangeDoneQuietly(void)
{
    struct r_a16_y8 done = ExchangeFinish();
    clear8(ring_pick_flags, FIRST_PICKED | GEAR_CHANGED);
    return done;
}

/*
 * @routine C0:7594 ExchangeRefuseAloud
 * WHAT IT DOES: Refuses a pick, with the sound for it.
 * HOW: The sound, then the refusal.
 * WAITS: no.
 * Entry: nothing. Exit: what the refusal leaves.
 */
u16 ExchangeRefuseAloud(void)
{
    RingSoundRefuse_a16();
    return ExchangeRefuse();
}

/*
 * @routine C0:7598 ExchangeRefuse
 * WHAT IT DOES: Refuses an exchange; nothing changes hands.
 * HOW: No entry blinks any more, and the waiting action is emptied.
 * WAITS: no.
 * Entry: nothing. Exit: what the emptying leaves.
 */
u16 ExchangeRefuse(void)
{
    (void)RingStopBlinking();
    return ExchangeEmptyAction();
}

/*
 * @routine C0:759E ExchangeWeaponValues
 * WHAT IT DOES: After something was put on: if it is a weapon, the character's record gets its values.
 * HOW: The action number at $19F0 tells: on the armour rings it is empty (bit 7).
 * WAITS: as the end of the exchange does.
 * Entry: the place in the record. Exit: what the end leaves.
 */
struct r_a16_y8 ExchangeWeaponValues(u16 worn)
{
    if (!(rd8(menu_action) & 0x80)) {
        wr8(menu_action_who, rd8(ring_character));
        ExchangeWeaponLook(worn);
    }
    return ExchangeFinish();
}

/*
 * @routine C0:75AE ExchangeThrowAway
 * WHAT IT DOES: Throws a thing out of the pack.
 * HOW: One of the two picks was the bin; the other one's slot is closed up by those behind it. Nothing
 * happens if what the character wears on this ring may not be parted with. Where the second pick was the
 * bin, finding the first one's slot has left the index registers at 16 bits, and the closing up counts and
 * compares with words.
 * WAITS: as the end of the exchange does.
 * Entry: a value that is handed back on one way. Exit: what the last routine leaves.
 */
struct r_a16_y8 ExchangeThrowAway(u8 kept)
{
    enum { SLOTS_OF_A_RING = 11 };

    u16 worn = GearReadWorn(rd16(ring_worn_place));
    struct r_a16_z fixed = GearIsFixed(LO(worn));
    if (!fixed.z) {
        return (struct r_a16_y8){ ExchangeRefuse(), kept };
    }
    u16 at = ExchangeFindSlot(W(HI(fixed.a), rd8(ring_entry)));
    if (RingPickEntry().a == THE_BIN) {
        (void)ExchangeFindSlot(W(HI(at), rd8(first_pick)));
        u16 slot = rd16(ring_first_place);
        wr16(swap_second_record, (u16)(rd16(ring_place_x) + SLOTS_OF_A_RING));
        (void)PackCloseUp_a16x16(slot);
    } else {
        u8 slot = rd8(ring_first_place);
        wr16(swap_second_record, (u16)(rd16(ring_place_x) + SLOTS_OF_A_RING));
        (void)PackCloseUp(slot);
    }
    return ExchangeDoneQuietly();
}

/*
 * @routine C0:75E4 ExchangeFinish
 * WHAT IT DOES: After a change of one character's gear: works out its strength anew, shows the ring as it
 * is now, and tells the game.
 * HOW: The character's bit goes to $19F2.
 * WAITS: for a frame.
 * Entry: nothing. Exit: what the last routine leaves.
 */
struct r_a16_y8 ExchangeFinish(void)
{
    u16 record = (u16)(rd16(ring_character) << 9);
    GearWorkOutAgain(record);
    struct r_a16_y8 shown = ExchangeShowRing();
    u8 who = (u8)(rd8(ring_character) << 1);
    if (who == 0) {
        who = 1;
    }
    wr8(menu_action_who, who);
    return (struct r_a16_y8){ ExchangeTellGame(W(HI(shown.a), who)), shown.y };
}

/*
 * @routine C0:7601 ExchangeTellGame
 * WHAT IT DOES: Leaves a change of weapons waiting for the game, and empties any other action.
 * HOW: Action 2 at $19F0 is the change of weapons.
 * WAITS: no.
 * Entry: a value of which the high byte is handed back. Exit: that, or what the emptying leaves.
 */
u16 ExchangeTellGame(u16 rest)
{
    if (rd8(menu_action) == 2) {
        ExchangeForgetPick();
        return rest;
    }
    return ExchangeEmptyAction();
}

/*
 * @routine C0:760A ExchangeEmptyAction
 * WHAT IT DOES: Empties the waiting action and gets ready for a new first pick.
 * HOW: The two one after the other.
 * WAITS: no.
 * Entry: nothing. Exit: what the emptying leaves.
 */
u16 ExchangeEmptyAction(void)
{
    u16 rest = RingClearResult();
    ExchangeForgetPick();
    return rest;
}

/*
 * @routine C0:760D ExchangeForgetPick
 * WHAT IT DOES: Forgets the first pick, and notes that the ring stays where it is.
 * HOW: Bit 6 of $1803 off, bit 1 on.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void ExchangeForgetPick(void)
{
    clear8(ring_pick_flags, FIRST_PICKED);
    set8(ring_pick_flags, GEAR_CHANGED);
}

/*
 * @routine C0:761A ExchangeShowRing
 * WHAT IT DOES: Shows the ring as it is after an exchange.
 * HOW: No entry blinks, the list is made anew, and the ring drawn once with its text.
 * WAITS: for the vertical blank.
 * Entry: nothing. Exit: what the drawing leaves.
 */
struct r_a16_y8 ExchangeShowRing(void)
{
    set8(ring_flags, TEXT_AGAIN);
    set8(ring_pick_flags, GEAR_CHANGED);
    (void)RingStopBlinking();
    RingClearRecords();
    struct r_a16_y8 list = RingListAgain();
    (void)RingWaitFrame_a16x16(list.a);
    struct r_a16_x8_y16 drawn = RingMove(list.y);
    return (struct r_a16_y8){ drawn.a, LO(drawn.y) };
}

/*
 * @routine C0:7635 ExchangeFindSlot
 * WHAT IT DOES: Finds the slot of the pack that an entry of the ring stands for.
 * HOW: The entry is counted from where the ring was turned when it opened ($182E). The weapon ring leaves
 * out the free slots, so they are passed over in the pack; the armour rings show theirs in order, with the
 * bin between the last and the first. The slot goes to $182C.
 * WAITS: no.
 * Entry: the entry in the low byte. Exit: the slot.
 */
u16 ExchangeFindSlot(u16 entry)
{
    u8 number = (u8)(LO(entry) + rd8(ring_turned));
    if (number >= rd8(ring_count)) {
        number = (u8)(number - rd8(ring_count));
        if (rd8(ring_kind) >= RING_HELMETS) {
            number++;
        }
    }
    u8 ring = rd8(ring_kind);
    if (ring == RING_WEAPONS) {
        u16 slot = rd16(ring_place_x);
        for (int left = number; left >= 0; left--) {
            while (rd8(names_and_pack + slot) == NOTHING_THERE) {
                slot++;
            }
            slot++;
        }
        number = LO(slot - 1 - rd16(ring_scratch_word));
    } else if (ring >= RING_HELMETS && (u8)(number + 1) == rd8(ring_count)) {
        number = 0;
    }
    u16 slot = (u16)(number + rd16(ring_scratch_word));
    wr16(ring_first_place, slot);
    return slot;
}

/*
 * @routine C0:7699 ExchangeWeaponLook
 * WHAT IT DOES: After a change of weapons, gives the character's record a byte out of the weapons' data
 * and starts its two counters at 0.
 * HOW: The data are 12 bytes for each weapon at D0:1000. The byte goes behind the weapon's code; the
 * counters are at $15 and $1D of that part of the record.
 * Original: twelve times the code is worked out, but the four times that was put aside for the sum is
 * pulled back over it, so the byte comes from four times the code: a weapon's own first byte only for code
 * 0, else one of another weapon's.
 * WAITS: no.
 * Entry: the weapon's place in the record. Exit: nothing.
 */
void ExchangeWeaponLook(u16 worn)
{
    u16 data = (u16)(GearReadWorn(worn) * 4);
    wr8(at_pointer + 1 + worn, rd8(kind_look_table + data));
    u16 part = worn & 0xFF80;
    wr8(at_pointer + 21 + part, 0);
    wr8(at_pointer + 29 + part, 0);
}

/*
 * @routine C0:76C7 ExchangeFindWorn
 * WHAT IT DOES: Finds the slot of what a character wears, for this ring; the mark is taken off if $1820 is
 * set.
 * HOW: Goes on into the search.
 * WAITS: no.
 * Entry: the character. Exit: the slot.
 */
u16 ExchangeFindWorn(u16 who)
{
    return ExchangeSearchWorn(who).x;
}

/*
 * @routine C0:76CC ExchangeUnmarkWorn
 * WHAT IT DOES: Takes a character's mark off what it wears, for this ring.
 * HOW: Sets $1820 for the search, so that it clears what it finds.
 * WAITS: no.
 * Entry: the character. Exit: the character's mark.
 */
u16 ExchangeUnmarkWorn(u16 who)
{
    wr8(ring_scratch_word, 0);
    inc8(ring_scratch_word);
    return ExchangeSearchWorn(who).a;
}

/*
 * @routine C0:76D5 ExchangeSearchWorn
 * WHAT IT DOES: Searches the ring's part of the pack for the thing that bears a character's mark.
 * HOW: The mark is the character's number and one in bits 6 and 7. The weapons have eight slots, each kind
 * of armour eleven. With $1820 set, the mark is cleared.
 * WAITS: no.
 * Entry: the character in the low byte. Exit: the mark; the slot, or the one behind the last if there is
 * none.
 */
struct r_a16_x8 ExchangeSearchWorn(u16 who)
{
    u8 mark = (u8)((LO(who) + 1) << 6);
    u8 slot = rd8(ring_place_x);
    int slots = rd8(ring_kind) == RING_WEAPONS ? 8 : 11;

    for (; slots != 0; slots--, slot++) {
        u8 thing = rd8(names_and_pack + slot);
        if (thing != NOTHING_THERE && (thing & 0xC0) == mark) {
            if (rd8(ring_scratch_word) != 0) {
                wr8(names_and_pack + slot, rd8(names_and_pack + slot) & 0x3F);
            }
            break;
        }
    }
    return (struct r_a16_x8){ mark, slot };
}

/*
 * @routine C0:7715 ExchangeSameOther
 * WHAT IT DOES: Both picks belong to others: if they are the same one, the character swaps with its
 * wearer.
 * HOW: The entry that the character itself wears is looked for in the ring's list and becomes the first
 * pick.
 * WAITS: as the exchange does.
 * Entry: a value that is handed back when the picks differ. Exit: what the last routine leaves.
 */
struct r_a16_y8 ExchangeSameOther(u8 kept)
{
    u8 first = rd8(first_pick);
    if (first != rd8(ring_entry)) {
        return (struct r_a16_y8){ ExchangeCannotSwap(), kept };
    }
    u8 left = rd8(ring_count);
    u8 at = 0;
    u8 wearer = (u8)(rd8(ring_character) + 1);
    do {
        if (wearer == rd8(ring_entry_marks + at)) {
            return ExchangeSwapOwn(at);
        }
        at = (u8)(at + 2);
        left--;
    } while (left != 0);
    return (struct r_a16_y8){ ExchangeNoPartner(), 0 };
}

/*
 * @routine C0:7732 ExchangeNoPartner
 * WHAT IT DOES: Refuses a swap.
 * HOW: A jump to the refusal.
 * WAITS: no.
 * Entry: nothing. Exit: what the refusal leaves.
 */
u16 ExchangeNoPartner(void)
{
    return ExchangeRefuse();
}

/*
 * @routine C0:7735 ExchangeSwapOwn
 * WHAT IT DOES: Makes the character's own thing the first pick and swaps.
 * HOW: The place in the list of words becomes the entry's number.
 * WAITS: as the swap does.
 * Entry: the place in the list. Exit: what the swap leaves.
 */
struct r_a16_y8 ExchangeSwapOwn(u8 at)
{
    wr8(first_pick, at >> 1);
    return ExchangeSwap();
}

/*
 * @routine C0:773A ExchangeSwap
 * WHAT IT DOES: Swaps what two characters wear, if they may.
 * HOW: Both wearers' records and slots are found from the two entries. With weapons, nothing is swapped
 * while the byte at $E01C of either record is not 0.
 * WAITS: as the end of the exchange does.
 * Entry: nothing. Exit: what the last routine leaves.
 */
struct r_a16_y8 ExchangeSwap(void)
{
    set8(ring_end_flags, EXCHANGES);
    struct r_a16_x16_y16 kind = RingGearPlaces();
    wr16(swap_place, kind.y);
    wr16(ring_scratch_word, 0);
    struct r_x16_y16 wearer = ExchangeFindWearer(LO(rd16(first_pick)));
    wr16(swap_first_record, wearer.x);
    wr16(swap_first_slot, wearer.y);
    wearer = ExchangeFindWearer(LO(rd16(ring_entry)));
    wr16(swap_second_record, wearer.x);
    wr16(swap_second_slot, wearer.y);

    if (rd8(menu_action) == 2) {
        if (rd8(object_deed + wearer.x) != 0) {
            return (struct r_a16_y8){ ExchangeCannotSwap(), LO(wearer.y) };
        }
        u16 first = rd16(swap_first_record);
        if (rd8(object_deed + first) != 0) {
            return (struct r_a16_y8){ ExchangeCannotSwap(), LO(wearer.y) };
        }
    }
    return ExchangeDoSwap();
}

/*
 * @routine C0:777D ExchangeCannotSwap
 * WHAT IT DOES: Refuses a swap.
 * HOW: A jump to the refusal.
 * WAITS: no.
 * Entry: nothing. Exit: what the refusal leaves.
 */
u16 ExchangeCannotSwap(void)
{
    return ExchangeNoPartner();
}

/* A place in one of the two records: the record that is kept in a variable, and the ring's place in it. */
static u16 worn_place(u32 record)
{
    u16 place = rd16(record);
    return (u16)(place + rd16(swap_place));
}

/* The bit of the character whose record's high byte this is. */
static u8 character_bit(u32 record_high)
{
    u8 bit = rd8(record_high);
    return bit == 0 ? 1 : bit;
}

/*
 * @routine C0:777F ExchangeDoSwap
 * WHAT IT DOES: Swaps what two characters wear, shows the ring and tells the game.
 * HOW: Both marks are cleared in the pack, both codes read, each written to the other's record, and the
 * marks set the other way round. The bits of both characters go to $19F2.
 * WAITS: for a frame.
 * Entry: nothing. Exit: what the last routine leaves.
 */
struct r_a16_y8 ExchangeDoSwap(void)
{
    inc16(ring_scratch_word);
    (void)ExchangeFindWearer(LO(rd16(first_pick)));
    (void)ExchangeFindWearer(LO(rd16(ring_entry)));

    u16 first_place = worn_place(swap_first_record);
    u16 first_thing = GearReadWorn(first_place);
    u16 second_thing = GearReadWorn(worn_place(swap_second_record));
    ExchangeGive(second_thing, first_place);
    ExchangeGive(first_thing, worn_place(swap_second_record));

    u16 record = rd16(swap_first_record);
    ExchangeMarkSlot(record, rd16(swap_second_slot));
    record = rd16(swap_second_record);
    ExchangeMarkSlot(record, rd16(swap_first_slot));

    wr8(menu_action_who, character_bit(swap_first_record + 1));
    u8 both = character_bit(swap_second_record + 1);
    both |= rd8(menu_action_who);
    wr8(menu_action_who, both);
    struct r_a16_y8 shown = ExchangeShowRing();
    return (struct r_a16_y8){ ExchangeTellGame(shown.a), shown.y };
}

/*
 * @routine C0:77E7 ExchangeMarkSlot
 * WHAT IT DOES: Marks a thing in the pack as worn by a character.
 * HOW: The character's number and one go into bits 6 and 7. An armour ring's thing is left unmarked when
 * the record has $15, which is written when a character may not wear what it was given.
 * WAITS: no.
 * Entry: the character's record behind $E000, the slot. Exit: nothing.
 */
void ExchangeMarkSlot(u16 record, u16 slot)
{
    u8 worn = LO(GearReadWorn((u16)(record + rd16(swap_place))));
    if (worn == NOTHING_WORN && rd8(ring_kind) != RING_WEAPONS) {
        return;
    }
    u8 thing = rd8(names_and_pack + slot);
    u8 mark = (u8)(((record >> 1) + 0x0100) >> 2);
    wr8(names_and_pack + slot, thing | mark);
}

/*
 * @routine C0:781E ExchangeGive
 * WHAT IT DOES: Gives a thing to a character, and works out the character's strength anew.
 * HOW: Armour it may not wear becomes $15 (nothing). A weapon also gets its values into the record.
 * WAITS: no.
 * Entry: the thing's code, its place in the character's record. Exit: nothing.
 */
void ExchangeGive(u16 thing, u16 place)
{
    u8 who = LO(place >> 9);
    if (GearMayWear(LO(thing), who).z && rd8(ring_kind) != RING_WEAPONS) {
        thing = NOTHING_WORN;
    }
    GearWriteWorn(thing & 0xFF7F, place);
    if (rd8(ring_kind) == RING_WEAPONS) {
        ExchangeWeaponLook(place | 0xE180);
    }
    GearWorkOutAgain(place & 0x0600);
}

/*
 * @routine C0:7866 ExchangeFindWearer
 * WHAT IT DOES: Finds the character who wears an entry of the ring, and the slot in the pack.
 * HOW: The entry's word at $18A0 has the wearer's number and one in its low four bits.
 * WAITS: no.
 * Entry: the entry. Exit: the wearer's record behind $E000; the slot.
 */
struct r_x16_y16 ExchangeFindWearer(u8 entry)
{
    u16 who = (u16)((rd16(ring_entry_marks + (u16)(entry << 1)) & 0x0F) - 1);
    u16 slot = ExchangeFindWorn(who);
    u16 record = (u16)(W(LO(who), HI(who)) << 1);
    return (struct r_x16_y16){ record, slot };
}

/*
 * @routine C0:7908 RingStopBlinking
 * WHAT IT DOES: Lets no entry of the ring blink.
 * HOW: Bit 7 of the first byte of all twelve records at $18C0 is cleared.
 * WAITS: no.
 * Entry: nothing. Exit: $00C0, how far the records go.
 */
u16 RingStopBlinking(void)
{
    u16 at = 0;

    for (; at < 0x00C0; at += 0x10) {
        wr16(ring_entries + at, rd16(ring_entries + at) & 0xFF7F);
    }
    return at;
}

/*
 * @routine C0:7922 RingClearRecords
 * WHAT IT DOES: Empties the first word of the ring's records and hides the marks.
 * HOW: Original: the loop ends at $1C, so only the first two of the twelve records are done.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void RingClearRecords(void)
{
    for (u16 at = 0; at < 0x001C; at += 0x10) {
        wr16(ring_entries + at, 0);
    }
    RingHideMarks();
}

/*
 * @routine C0:793D RingHideMarks
 * WHAT IT DOES: Takes the three marks of the wearers off the screen.
 * HOW: Their sprites go to line $E8, column 0.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void RingHideMarks(void)
{
    wr16(ring_mark_sprite_boy, 0xE800);
    wr16(ring_mark_sprite_girl, 0xE800);
    wr16(ring_mark_sprite_sprite, 0xE800);
}

/*
 * @routine C0:794A RingPickEntry
 * WHAT IT DOES: Lets the chosen entry blink, and tells whose it is.
 * HOW: Bit 7 of its record at $18C0 is set. The owner is one less than its byte at $18A0, so $FF is
 * nobody; the entry whose picture is that of the bin (D8:FF16) gives $FE.
 * WAITS: no.
 * Entry: nothing. Exit: the owner, twice; between them the entry's place in the lists of words.
 */
struct r_a8_x8_y8 RingPickEntry(void)
{
    u8 at = (u8)(rd8(ring_entry) << 1);
    u8 record = (u8)(at << 3);

    set8(ring_entries + record, 0x80);
    u8 owner = (u8)(rd8(ring_entry_marks + at) - 1);
    u8 picture = rd8(ring_icon_list + at);
    if (picture == rd8(ring_bin_picture)) {
        owner = THE_BIN;
    }
    return (struct r_a8_x8_y8){ owner, at, owner };
}

/*
 * @routine C0:7971 RingListAgain
 * WHAT IT DOES: Makes the weapon or armour ring's list anew and gives each entry the mark of its wearer.
 * HOW: Goes through the ring's slots in the pack; on the armour rings one fewer than there are entries,
 * since the bin has no slot. $182A is used for the place in the record meanwhile and put back.
 * WAITS: no.
 * Entry: nothing. Exit: the place in the character's record at $182A, the number of entries.
 */
struct r_a16_y8 RingListAgain(void)
{
    u16 worn = rd16(ring_worn_place);
    wr16(ring_first_place, rd16(ring_place_x));
    wr16(ring_worn_place, rd16(ring_place_y));

    u16 slot = rd16(ring_first_place);
    u16 ring = rd16(ring_kind) & 0xFF;
    u16 left = rd16(ring_count) & 0xFF;
    if (ring != RING_WEAPONS) {
        left--;
    }
    do {
        (void)rd16(names_and_pack + slot);
        RingNoteWearerFar(slot);
        slot++;
        left--;
    } while (left != 0);

    u16 entry = PTR(ring_entries), number = 0;
    left = rd16(ring_count) & 0xFF;
    do {
        RingSetMark(entry, number);
        entry += 0x10;
        number++;
        left--;
    } while (left != 0);
    wr16(ring_worn_place, worn);
    return (struct r_a16_y8){ worn, LO(number) };
}

/*
 * @routine C0:79C7 GearMayWear
 * WHAT IT DOES: Tells whether a character may wear a piece of armour, or change its weapon now.
 * HOW: Armour has a bit for each character. For weapons the byte at $11 of the second part of the
 * character's record must have none of the bits $C7.
 * WAITS: no.
 * Entry: the thing's code, the character. Exit: 1 if it may, else 0 with `z` set; the character less what
 * was counted off.
 */
struct r_a8_y8_z GearMayWear(u8 thing, u8 who)
{
    bool may;

    if (rd8(ring_kind) == RING_WEAPONS) {
        u16 record = rd16(ring_worn_place) & 0xFE00;
        may = (rd8(actor_condition + 1 + record) & 0xC7) == 0;
    } else {
        u8 wearers = LO(GearFlags(thing));
        who--;
        if (!(who & 0x80)) {
            wearers = (u8)(wearers << 1);
            who--;
            if (!(who & 0x80)) {
                wearers = (u8)(wearers << 1);
            }
        }
        may = (wearers & 0x40) != 0;
    }
    return (struct r_a8_y8_z){ may, who, !may };
}

/*
 * @routine C0:79F9 GearIsFixed
 * WHAT IT DOES: Tells whether a piece of armour is one that cannot be thrown away.
 * HOW: Bit 7 of the first byte of its data.
 * WAITS: no.
 * Entry: the thing's code. Exit: its flags; `z` if it may be thrown away.
 */
struct r_a16_z GearIsFixed(u8 thing)
{
    u16 flags = GearFlags(thing);
    return (struct r_a16_z){ flags, (flags & 0x80) == 0 };
}

/*
 * @routine C0:7A02 GearFlags
 * WHAT IT DOES: Gives a piece of armour's flags: that it cannot be thrown away, and who may wear it.
 * HOW: Its data are ten bytes at D0:3ED0. Bit 7 is that of the first byte; bits 4 to 6 are the upper three
 * of the sixth, the boy's the highest.
 * WAITS: no.
 * Entry: the thing's code; the upper two bits do not count. Exit: the flags.
 */
u16 GearFlags(u8 thing)
{
    u16 data = (u16)((thing & 0x3F) * 10);
    u8 fixed = rd8(armour_data + data) & 0x80;
    u8 wearers = rd8(armour_data + 5 + data) & 0xE0;
    return fixed | wearers >> 1;
}

/*
 * @routine C0:7A28 GearWorkOutAgain
 * WHAT IT DOES: Works out a character's strength after a change of gear, and lets no value stay above its
 * limit.
 * HOW: The byte for the character at $CC7D is cut to the one at $E19C of its record.
 * WAITS: no.
 * Entry: the character's record behind $E000. Exit: nothing.
 */
void GearWorkOutAgain(u16 record)
{
    StatusDoorActorUpdate_a16(record);
    u16 who = (record >> 9) & 3;
    u8 value = rd8(hero_charge_wanted + who);
    if (value >= rd8(actor_weapon_skill + record)) {
        wr8(hero_charge_wanted + who, rd8(actor_weapon_skill + record));
    }
}

/*
 * @routine C0:7A54 GearReadWorn
 * WHAT IT DOES: Gives the code of what a character wears.
 * HOW: From the second part of its record at $E180. A weapon of $F1 or more is only a stand-in; the real
 * one is then five bytes further on.
 * WAITS: no.
 * Entry: the place in the record. Exit: the code.
 */
u16 GearReadWorn(u16 place)
{
    u16 at = place & 0x067F;
    u8 worn = rd8(member_kind + at);

    if (LO(at) == WEAPON_WORN && worn >= STAND_IN_WEAPON) {
        worn = rd8(object_hit_points_most + 1 + at);
    }
    return worn;
}

/*
 * @routine C0:7A7D GearWriteWorn
 * WHAT IT DOES: Writes down what a character wears from now on.
 * HOW: A weapon goes into two places, the one that is used and, five bytes further on, the real one. While
 * a stand-in ($F1 or more) is used, only the real one changes.
 * WAITS: no.
 * Entry: the code in the low byte, the place in the record. Exit: nothing.
 */
void GearWriteWorn(u16 code, u16 place)
{
    u16 at = place & 0x067F;

    if (LO(at) != WEAPON_WORN) {
        wr8(member_kind + at, LO(code));
        return;
    }
    if (rd8(member_kind + at) < STAND_IN_WEAPON) {
        wr8(member_kind + at, LO(code));
    }
    wr8(object_hit_points_most + 1 + at, LO(code));
}
