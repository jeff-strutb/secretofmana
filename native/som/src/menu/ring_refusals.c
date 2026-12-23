/* ring_refusals.c: what cannot be chosen: the entries of a ring that are shown grey, and bags with nothing in them. */
#include "menu/ring_list.h"
#include "plus/spells.h"

/*
 * @routine D9:FC90 RingAreBagsEmpty
 * WHAT IT DOES: Tells whether the party has nothing to show on the ring that is to open.
 */
bool RingAreBagsEmpty(void)
{
    int end;

    if (ring.menu == RING_MENU_CHARACTER)
        end = PACK_ITEMS;
    else if (ring.menu == RING_MENU_SELL)
        end = PACK_WEAPONS;
    else
        return false;
    for (int place = PACK_HELMETS; place < end; place++)
        if (g.pack[place].thing != PACK_FREE && g.pack[place].thing != PACK_CLOSED)
            return false;
    return true;
}

/*
 * @routine D9:FD72 RingRefuseAll
 * WHAT IT DOES: Marks every place of the list as refused, whether there is an entry or not.
 */
static void refuse_all(void)
{
    for (int i = 0; i < RING_PLACES; i++)
        ring.list[i].refused = true;
}

/* At the smith's: the weapons that are forged as far as they go, or as their orbs allow. */
static void refuse_forged(void)
{
    enum { HIGHEST_LEVEL = 8 };
    int entry = 0;

    for (int kind = 0; kind < WEAPON_KINDS; kind++) {
        u8 level = g.event_flags[FLAG_WEAPON_LEVELS + kind];

        if (g.pack[PACK_WEAPONS + kind].thing == PACK_FREE)
            continue;
        if (level >= HIGHEST_LEVEL || level >= g.event_flags[FLAG_WEAPON_ORBS + kind])
            ring.list[entry].refused = true;
        entry++;
    }
}

/*
 * @routine D9:FDE4 RingRefuseSettings
 * WHAT IT DOES: Marks the settings that the hero's ailments forbid; each has its own.
 */
static void refuse_settings(u16 condition)
{
    int entry = 0;

    for (int setting = 0; setting < SETTINGS; setting++) {
        if (!RingHasSetting(setting))
            continue;
        if (data.setting_refusal_ailments[setting] & condition)
            ring.list[entry].refused = true;
        entry++;
    }
}

/*
 * @routine D9:FD69 RingRefuseForState
 * WHAT IT DOES: Marks what the ailments forbid on a ring: some of the settings, all of any other.
 */
static void refuse_for_state(u16 condition)
{
    if (ring.kind == RING_SETTINGS)
        refuse_settings(condition);
    else
        refuse_all();
}

/* Whether somebody holds a weapon and is doing something with it. */
static bool is_in_use(const PackPlace *weapon)
{
    return weapon->wearer != 0 && g.actors[weapon->wearer - 1].deed != 0;
}

/*
 * @routine D9:FD82 RingRefuseWeapons
 * WHAT IT DOES: Marks the weapons that the hero cannot take: those in use, and while the Mana Magic works for the boy all
 * but the sword, for the others the sword.
 * HOW: Original: of the two Mana Magic spells the first one's time is asked for twice. And for the boy a kind of weapon the
 * party does not have takes an entry all the same, so that the marks behind it are one too far.
 */
static void refuse_weapons(void)
{
    enum { SWORD = 1 };
    bool mana_sword = g.mana_magic_timers[0] != 0;
    int entry = 0;

    for (int kind = 0; kind < WEAPON_KINDS; kind++) {
        const PackPlace *weapon = &g.pack[PACK_WEAPONS + kind];

        if (mana_sword && ring.hero == BOY && kind != SWORD) {
            ring.list[entry++].refused = true;
            continue;
        }
        if (weapon->thing == PACK_FREE)
            continue;
        if ((mana_sword && ring.hero != BOY && kind == SWORD) || is_in_use(weapon))
            ring.list[entry].refused = true;
        entry++;
    }
}

/*
 * @routine D9:FD2C RingRefuseMagic
 * WHAT IT DOES: Tells whether the hero is busy with magic: he gathers power, or a spell runs. A number over his head does
 * not count.
 */
static bool is_busy_with_magic(void)
{
    enum { ANY_SPELL = 0xE0 };
    u8 effect = RingHero()->effect;

    return effect != EFFECT_NUMBER && (effect & ANY_SPELL);
}

/*
 * @routine D9:FCBD RingMarkRefusedFar
 * @routine D9:FCC1 RingMarkRefused
 * @routine D9:FD46 RingRefuseByState
 * @routine D9:FDFC RingRefuseNothing
 * @routine D9:FDFD RingRefuseKeeping
 * @routine D9:FE08 RingRefuseEntry
 * WHAT IT DOES: Marks the entries of the ring that cannot be chosen now.
 * HOW: In a barrel nothing can be. Else each ring has the ailments that forbid it, and only magic and weapons ask for more.
 * Armour can always be changed.
 */
void RingMarkRefused(void)
{
    u16 condition = RingHero()->condition;

    if (ring.menu == RING_MENU_FORGE)
        refuse_forged();
    else if (condition & AILMENT_BARREL)
        refuse_all();
    else if (ring.kind >= RING_HELMETS)
        return;
    else if ((ring.kind == RING_MAGIC && (is_busy_with_magic() || plus_spell_waits(RingHero())))
        || (data.ring_refusal_ailments[ring.kind] & condition))
        refuse_for_state(condition);
    else if (ring.kind == RING_WEAPONS)
        refuse_weapons();
}
