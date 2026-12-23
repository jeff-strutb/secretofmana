/* ring_numbers.c: the numbers behind a name in the ring's caption: how many, what it costs, what it does. */
#include "menu/ring_look.h"

#include "data/data.h"
#include "menu/actor_values.h"
#include "menu/ring.h"
#include "menu/ring_exchange.h"
#include "menu/ring_list.h"
#include "menu/ring_open.h"
#include "menu/shop.h"
#include "menu/text.h"
#include "system/language.h"

/* A number begins at a column of the line, which the two versions count in their own way. */
#define COLUMN (japanese ? TEXT_COLUMN : TEXT_COLUMN_WIDE)

static u8 *put(u8 *to, const u8 *bytes, int count)
{
    for (int i = 0; i < count; i++)
        *to++ = bytes[i];
    return to;
}
#define PUT(to, ...) put(to, (const u8[]){ __VA_ARGS__ }, (int)sizeof((const u8[]){ __VA_ARGS__ }))

/*
 * @routine D0:D7F9 RingWriteDigitOf
 * @routine D0:D7FD RingWriteDigit
 * WHAT IT DOES: Writes one digit, or a blank for a zero in front.
 * HOW: The first digit that is not 0 makes the zeros behind it count. In SD2 a digit is a letter of another page of the
 * font, two bytes, and a blank one byte.
 */
u8 *RingWriteDigit(u8 *to, int digit, bool *started)
{
    const int BLANK = japanese ? 0xFF : 0x80;

    if (digit != 0)
        *started = true;
    if (!*started) {
        *to++ = BLANK;
        return to;
    }
    if (japanese) {
        *to++ = 0x60;
        *to++ = (u8)(digit | 0x80);
    } else {
        *to++ = (u8)(digit + 0xB5);
    }
    return to;
}

/*
 * @routine D0:D7B8 RingWriteNumber
 * WHAT IT DOES: Writes a number of up to three digits, with blanks for the zeros in front; on the magic ring of two, both
 * always written.
 */
static u8 *RingWriteNumber(u8 *to, int number)
{
    bool started = ring.kind == RING_MAGIC;

    if (!started)
        to = RingWriteDigit(to, number / 100, &started);
    to = RingWriteDigit(to, number % 100 / 10, &started);
    started = true;
    return RingWriteDigit(to, number % 10, &started);
}

/*
 * @routine D0:D787 RingWriteFirstNumber
 * @routine D0:D7A5 RingWriteSign
 * WHAT IT DOES: Writes the first of two numbers and the sign between them: one for magic points, another between old and new.
 */
static u8 *RingWriteFirstNumber(u8 *to, int number)
{
    to = RingWriteNumber(to, number);
    if (ring.kind == RING_MAGIC)
        return PUT(to, japanese ? 0xF8 : 0xC1);
    return japanese ? PUT(to, 0x68, 0xFF) : PUT(to, 0xD0);
}

/*
 * @routine D0:D7A9 RingWriteSecondNumber
 * @routine D0:D7AE RingWriteLastNumber
 * @routine D0:D7B1 RingWriteEnd
 * WHAT IT DOES: Writes the second number and the end of the text.
 */
static void RingWriteSecondNumber(u8 *to, int number)
{
    *RingWriteNumber(to, number) = 0;
}

/*
 * @routine D0:D624 RingCaptionItemCount
 * @routine D0:D9B4 RingItemCount
 * @routine D0:D9BF RingItemByte
 * WHAT IT DOES: Writes how many of the item at the top there are. Those of which there is only ever one get no number.
 */
static void RingCaptionItemCount(u8 *to)
{
    const PackPlace *place = &g.pack[PACK_ITEMS + RingEntryNumber()];

    if (place->thing >= ITEM_MAGIC_ROPE && place->thing <= ITEM_MIDGE_MALLET) {
        *to = 0;
        return;
    }
    if (japanese) {
        to = PUT(to, COLUMN, 0x0C);
        to = RingWriteNumber(to, place->count);
        to = PUT(to, 0x60, 0x92);
    } else {
        bool started = true;
        to = PUT(to, COLUMN, 0x1A, 0xCD);
        to = RingWriteDigit(to, place->count, &started);
    }
    *to = 0;
}

/*
 * @routine D0:D66F RingCaptionMagicPoints
 * WHAT IT DOES: Writes the hero's magic points, now and at most; before them, with an element's spells open, what the
 * chosen one costs.
 */
static void RingCaptionMagicPoints(u8 *to)
{
    const Actor *hero = &g.actors[ring.hero == GIRL ? GIRL : SPRITE_CHILD];

    if (ring.spells_open) {
        to = PUT(to, COLUMN, japanese ? 0x08 : 0x13);
        to = RingWriteNumber(to, data.spells[RingChosenSpell()].cost);
    } else {
        to = PUT(to, COLUMN, japanese ? 0x0A : 0x15);
    }
    to = PUT(to, japanese ? 0x68 : 0xA7, japanese ? 0xFB : 0xAA);
    to = RingWriteFirstNumber(to, hero->magic_points);
    RingWriteSecondNumber(to, hero->magic_points_most);
}

/*
 * @routine D0:D6C0 RingCaptionAttack
 * @routine D0:D9CE RingWorkOutMember
 * WHAT IT DOES: Writes the hero's attack, as it is and as it would be with the weapon at the top.
 * HOW: The weapon in his record is exchanged for the other one, his values are worked out and read, and all is put back.
 */
static void RingCaptionAttack(u8 *to)
{
    Actor *hero = RingHero();

    StatusActorUpdate(hero);
    to = PUT(to, COLUMN, japanese ? 0x09 : 0x15);
    to = RingWriteFirstNumber(to, hero->attack);

    u8 worn = hero->first_weapon;
    hero->first_weapon = (u8)RingWeaponNumber(ForgeFindWeapon());
    StatusActorUpdate(hero);
    RingWriteSecondNumber(to, hero->attack);
    hero->first_weapon = worn;
    StatusActorUpdate(hero);
}

/*
 * @routine D0:D720 RingCaptionDefense
 * @routine D0:D9DE RingArmorDefense
 * WHAT IT DOES: Writes the defence of the armour the hero wears and of the piece at the top; signs stand for the second
 * number if he cannot wear it.
 */
static void RingCaptionDefense(u8 *to)
{
    int thing = g.pack[RingGearPlaces(ring.kind).first_place + RingEntryPlace()].thing;

    to = PUT(to, COLUMN, japanese ? 0x09 : 0x15);
    to = RingWriteFirstNumber(to, data.armour_data[RingHero()->armour[ring.kind - RING_HELMETS]].defence);
    if (GearMayWear(thing, ring.hero)) {
        RingWriteSecondNumber(to, data.armour_data[thing].defence);
        return;
    }
    to = japanese ? PUT(to, 0x85, 0x85) : PUT(to, 0xBF, 0xBF, 0xBF);
    *to = 0;
}

/*
 * @routine D0:D5F3 RingCaptionNumbers
 * @routine D0:D6BF RingCaptionNoNumbers
 * WHAT IT DOES: Writes the numbers that belong to the entry at the top: in a shop the price, else by the ring. The settings
 * have none.
 */
void RingCaptionNumbers(u8 *to)
{
    if (ring.menu != RING_MENU_CHARACTER) {
        ShopRingWritePrice(to);
        return;
    }
    switch (ring.kind) {
    case RING_ITEMS:
        RingCaptionItemCount(to);
        break;
    case RING_MAGIC:
        RingCaptionMagicPoints(to);
        break;
    case RING_WEAPONS:
        RingCaptionAttack(to);
        break;
    case RING_HELMETS:
    case RING_ARMOUR:
    case RING_ACCESSORIES:
        RingCaptionDefense(to);
        break;
    default:
        *to = 0;
        break;
    }
}
