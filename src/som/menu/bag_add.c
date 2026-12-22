/* Putting a thing into the party's bags. */
#include "som.h"

/*
 * @routine C0:6420 SaveBagAddDoor
 * WHAT IT DOES: Door to the routine that puts a thing into the bags.
 * HOW: A jump.
 * WAITS: no.
 * Entry: the thing's number. Exit: the place looked at last.
 */
u16 SaveBagAddDoor(u8 thing)
{
    return SaveBagAdd(thing);
}

/*
 * @routine C0:6423 SaveBagAddMarkedDoor
 * WHAT IT DOES: Door to the routine that puts a thing into the bags with a mark.
 * HOW: A jump.
 * WAITS: no.
 * Entry: the thing's number and the mark. Exit: nothing.
 */
void SaveBagAddMarkedDoor(u8 thing, u8 mark)
{
    SaveBagAddMarked(thing, mark);
}

/*
 * @routine C0:64B3 SaveBagAddMarked
 * WHAT IT DOES: Puts a thing into the bags with a mark in its two top bits, for
 * who has it on.
 * HOW: Notes the mark and goes on as for a thing without one.
 * WAITS: no.
 * Entry: the thing's number and the mark (0 to 3). Exit: nothing.
 */
void SaveBagAddMarked(u8 thing, u8 mark)
{
    wr8(ring_scratch_word + 1, mark);
    (void)SaveBagAddNoted(thing);
}

/*
 * @routine C0:64BD SaveBagAdd
 * WHAT IT DOES: Puts a thing into the bags without a mark.
 * HOW: Mark 0, then as with one.
 * WAITS: no.
 * Entry: the thing's number. Exit: the place looked at last.
 */
u16 SaveBagAdd(u8 thing)
{
    wr8(ring_scratch_word + 1, 0);
    return SaveBagAddNoted(thing);
}

/*
 * @routine C0:64C5 SaveBagAddNoted
 * WHAT IT DOES: Notes the thing's number and puts it into the bags.
 * HOW: Two calls and the common way out.
 * WAITS: no.
 * Entry: the thing's number; the mark at $1821. Exit: the place looked at last.
 */
u16 SaveBagAddNoted(u8 thing)
{
    wr8(ring_scratch_word, thing);
    RingSetBanks();
    u8 place = SaveBagPlace();
    RingFarReturn();
    return place;
}

/* The first empty place of a row; false when the row is full. */
static bool find_empty(u16 *row, u16 *place, u16 places)
{
    while (rd8(names_and_pack + *row) != 0xFF) {
        (*row)++;
        (*place)++;
        if (*place >= places) {
            return false;
        }
    }
    return true;
}

/*
 * @routine C0:64D1 SaveBagPlace
 * WHAT IT DOES: Finds the place for a thing in the bags and writes it there.
 * HOW: The number says which row: helmets (1 to $14), armor ($16 to $29) and
 * accessories ($2B to $3E), of 11 places each, take the number in the first
 * empty one, with the mark in the top two bits. Items ($40 to $4B) have 12
 * places; one that is there already is counted up in the top three bits, from 1
 * to 4. A weapon ($80 to $C7, nine for each kind) replaces what its kind's
 * place holds and keeps that byte's top two bits. The first number of each
 * armor row and numbers outside all rows do nothing. The outcome is at $CF0F: 0
 * done, 1 no room for armor, 2 no room for the item. An item clears the mark.
 * WAITS: no.
 * Entry: the number at $1820, the mark at $1821. Exit: the place looked at last
 * within the row.
 */
u8 SaveBagPlace(void)
{
    enum {
        HELMETS = 0x24, ARMOR = 0x30, ACCESSORIES = 0x3C, ITEMS = 0x48, WEAPONS = 0x54,
        NO_ARMOR = 0x15, NO_ACCESSORY = 0x2A, ARMOR_END = 0x3F,
        GROUP_SIZE = 0x40, ITEM_KINDS = 12, GEAR_PLACES = 11, ITEM_PLACES = 12,
        WEAPON_NUMBERS = 0x48, WEAPON_FORMS = 9,
        ONE_ITEM = 0x20, FIVE_ITEMS = 0x9F,
        DONE = 0, GEAR_FULL = 1, ITEMS_FULL = 2
    };

    u16 place = 0;
    u16 row;
    u8 value;
    u8 thing = rd8(ring_scratch_word);
    if (thing == 0 || thing == NO_ARMOR || thing == NO_ACCESSORY) {
        wr8(pack_or_money_refusal, DONE);
        return (u8)place;
    }

    if (thing < ARMOR_END) {
        row = thing < NO_ARMOR ? HELMETS : thing < NO_ACCESSORY ? ARMOR : ACCESSORIES;
        if (!find_empty(&row, &place, GEAR_PLACES)) {
            wr8(pack_or_money_refusal, GEAR_FULL);
            return (u8)place;
        }
        value = rd8(ring_scratch_word);
    } else {
        thing = (u8)(thing - GROUP_SIZE);
        wr8(ring_scratch_word, thing);
        if (thing < ITEM_KINDS) {
            row = ITEMS;
            for (;;) {
                wr8(ring_scratch_word + 1, 0);
                u8 held = rd8(names_and_pack + row);
                if (held == 0xFF) {
                    value = rd8(ring_scratch_word) | ONE_ITEM;
                    break;
                }
                if ((held & 0x1F) == rd8(ring_scratch_word)) {
                    value = (u8)(rd8(names_and_pack + row) + ONE_ITEM);
                    if (value >= FIVE_ITEMS) {
                        wr8(pack_or_money_refusal, ITEMS_FULL);
                        return (u8)place;
                    }
                    break;
                }
                row++;
                place++;
                if (place >= ITEM_PLACES) {
                    wr8(pack_or_money_refusal, ITEMS_FULL);
                    return (u8)place;
                }
            }
        } else {
            thing = (u8)(thing - GROUP_SIZE);
            wr8(ring_scratch_word, thing);
            if (thing >= WEAPON_NUMBERS) {
                wr8(pack_or_money_refusal, DONE);
                return (u8)place;
            }
            row = (u16)(WEAPONS + thing / WEAPON_FORMS);
            wr8(ring_scratch_word, thing % WEAPON_FORMS);
            u8 held = rd8(names_and_pack + row);
            if (held == 0xFF) {
                value = rd8(ring_scratch_word);
            } else {
                value = (u8)((held & 0xC0) | rd8(ring_scratch_word));
            }
        }
    }

    value |= (u8)(rd8(ring_scratch_word + 1) << 6);
    wr8(names_and_pack + row, value);
    wr8(pack_or_money_refusal, DONE);
    return (u8)place;
}
