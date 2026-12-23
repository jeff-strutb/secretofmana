/* blows.c: see blows.h. */
#include "plus/blows.h"

#include "data/data.h"
#include "plus/plus.h"

/* The blow is this many quarters of its plain strength stronger, or weaker; NOTHING_LEFT where the element of the magic can do nothing
   to the one struck. The magic on the weapon of him who is struck counts as well: it is a shield, or a danger. */
enum { NOTHING_LEFT = -100 };
static int parts_more(const Blow *blow)
{
    const Actor *struck = blow->struck;
    const Actor *attacker = blow->attacker;
    const WeaponRecord *weapon = &data.weapons[attacker->weapon_in_hand];
    int parts = 0;

    if (plus(PLUS_ELEMENT_MATCH_DEFENSE)) {
        if (struck->weapon_elements & struck->resisted_elements)
            parts--;
        else if (struck->weapon_elements & struck->weak_elements)
            parts++;
    }
    if (!(attacker->marks & MARK_BOSS) && !(struck->marks & MARK_HERO) && (weapon->against & struck->family))
        parts++;
    if (attacker->magic & MAGIC_ATTACK_DOWN)
        parts--;
    else if (attacker->magic & MAGIC_ATTACK_UP)
        parts++;
    if (attacker->weapon_elements & struck->resisted_elements)
        return plus(PLUS_STRONG_ELEMENT_IMMUNITY) ? NOTHING_LEFT : parts - 1;
    if (attacker->weapon_elements & struck->weak_elements)
        parts++;
    return parts;
}

int plus_blow_strength(const Blow *blow, int plain)
{
    const Actor *attacker = blow->attacker;
    int parts = parts_more(blow);
    int strength = plain;

    if (parts == NOTHING_LEFT)
        return 0;
    if (attacker->weapon_magic_left != 0)
        strength += plain / (10 - attacker->weapon_magic);
    strength += plain / (plus(PLUS_DOUBLED_BONUS_DAMAGE) ? 2 : 4) * parts;
    return strength > 0 ? strength : 0;
}

u16 plus_weapon_magic_ailments(const Actor *who)
{
    /* the spell for a weapon that each element has: the earth's, the wind's, the water's, the fire's, none, the light's, the moon's */
    static const u8 spells[] = { 0x03, 0x15, 0x09, 0x0F, 0, 0x27, 0x1B };

    for (int i = 0; i < COUNT(spells) && who->weapon_magic_left != 0; i++)
        if (who->weapon_elements & 1 << i)
            return spells[i] != 0 ? data.spells[spells[i]].ailments : 0;
    return 0;
}
