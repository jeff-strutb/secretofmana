/* ring_owner.c: whose ring menu it is: the player who opened it, the hero it is for, and where each ring was left. */
#include "menu/ring_open.h"

#include "menu/ring_list.h"
#include "menu/ring_owner.h"

KEEP Ring ring;
KEPT_LINK(ring.targets.who);
KEPT_LINK(ring.keeper);
KEPT_LINK(ring.goods);
KEPT_LINK(ring.swap_first);
KEPT_LINK(ring.swap_second);

enum { HERO_BITS = 7, PLAYER_ACTS = 0x80 };     /* g.player_hero_bits: his hero, and that he asked */

/*
 * @routine C0:6433 RingStartGame
 * WHAT IT DOES: Sets the ring menus up for a new game: nobody's rings were ever open, and each hero begins with the
 * weapons.
 */
void RingStartGame(void)
{
    ring.turn = 0;
    ring.between = false;
    ring.items_left_at = 0;
    ring.settings_left_at = 0;
    ring.other_hero = BOY;
    for (int hero = 0; hero < HEROES; hero++) {
        ring.kind_left[hero] = RING_WEAPONS;
        ring.magic_left_at[hero] = 0;
        for (int element = 0; element < COUNT(ring.spell_left_at[hero]); element++)
            ring.spell_left_at[hero][element] = 0;
    }
}

/*
 * @routine C0:6A73 RingFindPad
 * WHAT IT DOES: Finds which player leads a hero; if neither of the first two does, it is the third.
 */
void RingFindPad(int hero)
{
    for (ring.player = 0; ring.player < 2; ring.player++)
        if ((g.player_hero_bits[ring.player] & HERO_BITS) == 1 << hero)
            break;
}

/*
 * @routine C0:6AA5 ShopRingFindCustomer
 * WHAT IT DOES: Sets the ring up for a shop: the customer is the hero of the player who asked, and the shop's list of
 * goods is looked up.
 * HOW: The first player who asked; the third is taken without a look.
 */
void ShopRingFindCustomer(void)
{
    int player = 0;

    ring.kind = RING_ITEMS;
    while (player < 2 && !(g.player_hero_bits[player] & PLAYER_ACTS))
        player++;
    ring.hero = (g.player_hero_bits[player] & HERO_BITS) >> 1;
    ring.opener = ring.hero;
    RingFindPad(ring.hero);
    ring.goods = ring.menu == RING_MENU_BUY ? data_at(SET_SHOP_GOODS, data.shop_goods[g.shop_number]) : NULL;
}

/*
 * @routine C0:6B03 RingDrivenCharacters
 * WHAT IT DOES: Tells whether a player leads a hero.
 */
bool RingIsLed(int hero)
{
    return ((g.player_hero_bits[0] | g.player_hero_bits[1] | g.player_hero_bits[2]) >> hero & 1) != 0;
}

/*
 * @routine C0:6B0A RingIsCharacterFree
 * WHAT IT DOES: Tests whether a hero can be given a ring by somebody else: no player leads him, he is there, and he is
 * not dead.
 */
static bool is_free(int hero)
{
    return !RingIsLed(hero) && g.actors[hero].state == 1 && !(g.actors[hero].condition & AILMENT_DEAD);
}

/*
 * @routine C0:6ADE RingPickOther
 * WHAT IT DOES: When the ring is asked for another hero than the opener, picks the one it shows.
 * HOW: The one the last such ring was for is tried first, then the next; if neither is free it is the third, as he is.
 */
void RingPickOther(void)
{
    ring.hero = ring.other_hero;
    for (int tries = 0; tries < 2 && !is_free(ring.hero); tries++)
        ring.hero = (ring.hero + 1) % HEROES;
}

/*
 * @routine C0:6B4C RingRemember
 * WHAT IT DOES: Remembers where the ring stands, so that it opens there again: the hero's kind of ring, and the entry
 * chosen in it.
 * HOW: The ring of weapons keeps no entry, and with only the rings of armour open nothing is kept.
 */
void RingRemember(void)
{
    if (!ring.armour_only) {
        ring.kind_left[ring.hero] = ring.kind;
        if (ring.kind == RING_ITEMS)
            ring.items_left_at = RingEntryNumber();
        else if (ring.kind == RING_SETTINGS)
            ring.settings_left_at = RingSetting();
        else if (ring.kind == RING_MAGIC && ring.spells_open)
            ring.spell_left_at[ring.hero][RingMagicElement()] = (u8)RingEntryNumber();
        else if (ring.kind == RING_MAGIC)
            ring.magic_left_at[ring.hero] = RingEntryNumber();
    }
    if (ring.hero != ring.opener)
        ring.other_hero = ring.hero;
}

/*
 * @routine C0:6BE2 RingEntryNumber
 * WHAT IT DOES: Turns the place on the ring into the number of the entry shown there.
 * HOW: Original: a ring can open turned by more than it has entries, when all but a few items were sold and the entry
 * from before the shop is brought back. The number is then too large, and RingUseItem finds an empty place.
 */
int RingEntryNumber(void)
{
    int number = ring.entry + ring.turned;

    return number >= ring.count ? number - ring.count : number;
}

int RingSetting(void)
{
    int shown = RingEntryNumber();
    int setting = 0;

    while (setting < SETTINGS - 1 && (!RingHasSetting(setting) || shown-- > 0))
        setting++;
    return setting;
}
