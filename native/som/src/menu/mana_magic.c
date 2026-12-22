/* mana_magic.c: magic paid for, and magic that reaches its target: the Mana Magic, and actors that wait for a spell. */
#include "menu/mana_magic.h"

#if !JP
#include "data/data.h"
#include "engine/ailments.h"
#include "engine/events.h"
#include "menu/actor_values.h"
#include "menu/battle_messages.h"

/*
 * @routine C0:3F69 StatusSpellCost
 * WHAT IT DOES: Tells whether the magic points are enough for a spell, and if so announces it.
 */
bool StatusSpellCost(const Actor *caster, int spell)
{
    if (caster->magic_points < data.spells[spell].cost)
        return false;
    TextSaySpellCast(caster, g.magic_level);
    return true;
}

/*
 * @routine C0:3F94 StatusSpellLand
 * WHAT IT DOES: What a spell sets going when it reaches its target, besides its own effect.
 * HOW: Neither actor rests any longer. A target that waits for a spell keeps the spell's number in the place of its level
 * and its event starts. Else the two Mana Magic spells count: while both of them last, the boy's weapon becomes the Mana
 * Sword, the one he had is kept for later, and an event starts.
 */
void StatusSpellLand(Actor *target, Actor *caster)
{
    enum { SPELL_MANA_GIRL = 0x20, SPELL_MANA_SPRITE = 0x23, WEAPON_MANA_SWORD = 0x11, EVENT_MANA_SWORD = 8 };

    caster->rest = 0;
    target->rest = 0;
    if (target->marks & MARK_WAITS_FOR_SPELL) {
        target->level = caster->spell;
        EventStart(target->event);
        return;
    }

    if (caster->spell != SPELL_MANA_GIRL && caster->spell != SPELL_MANA_SPRITE)
        return;
    if (g.mana_magic_timers[0] == 0 || g.mana_magic_timers[1] == 0)
        return;
    Actor *boy = &g.actors[BOY];
    if (boy->first_weapon != WEAPON_MANA_SWORD) {
        g.hero_weapon_kept = boy->first_weapon;
        boy->first_weapon = WEAPON_MANA_SWORD;
    }
    StatusLookSetHeld(boy);
    StatusActorUpdate(boy);
    EventStart(EVENT_MANA_SWORD);
}
#endif
