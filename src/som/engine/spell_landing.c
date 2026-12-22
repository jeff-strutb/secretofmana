/* The end of two spell rules, as the Japanese version has them outside the bank of the fighting rules. */
#include "som.h"

#if JP

enum {
    RULES_PAGE = 0x0300,        /* the rules' direct page */
    WAITS_FOR_SPELL = 0x10,     /* $E1FB */
    SPELL_MANA_GIRL = 0x20,     /* the two Mana Magic spells */
    SPELL_MANA_SPRITE = 0x23,
    WEAPON_MANA_SWORD = 0x11,
    EVENT_MANA_SWORD = 8
};

/*
 * @routine_jp CA:7433 StatusSpellAfford
 * WHAT IT DOES: The end of the rule for casting a spell: says whether the magic points are enough.
 * HOW: The caller has started the multiplication of the spell's number by 64, the length of its record, whose
 * byte at $2ADF is the cost. With enough points the spell's name is put in the message queue; the points
 * themselves are not taken here.
 * WAITS: no.
 * Entry: Y, handed through; the caster's offset at $0383. Exit: A's low byte 0, or $FF if the points are too
 * few; X and Y as the last step leaves them.
 */
struct r_a16_x8_y8 StatusSpellAfford(u8 y)
{
    struct r_a16_x8_y8 said;
    u16 spell = rd16(RDMPYL);
    u8 cost = rd8(spell_record_cost + spell);
    u16 caster = rd16(rules_first);
    u8 left;

    wr8(rules_scratch, cost);
    left = rd8(object_magic_points + caster);
    left = (u8)(left - rd8(rules_scratch));
    if (left & 0x80) {
        StatusSpellLeave();
        return (struct r_a16_x8_y8){ 0xFF, LO(caster), y };
    }
    said = TextSaySpellCast();
    said.a = W(HI(said.a), 0);
    StatusSpellLeave();
    return said;
}

/* What the landing of a spell sets going; gives the low byte of A at its end. */
static u8 spell_lands(u16 target, u16 caster)
{
    struct r_a16_x16_y16 pair = StatusTakePairFar(target, caster);
    u8 spell, weapon;

    caster = pair.x;
    target = pair.y;
    wr8(actor_rest + caster, 0);
    wr8(actor_rest + target, 0);
    if (rd8(actor_marks + target) & WAITS_FOR_SPELL) {
        wr8(actor_level + target, rd8(object_cast_spell + caster));
        return LO(EventDoorStart(rd16(object_event + target) & 0x0FFF, LO(target)).a);
    }

    caster = rd16(rules_second);
    spell = rd8(object_cast_spell + caster);
    if (spell != SPELL_MANA_GIRL && spell != SPELL_MANA_SPRITE) {
        return spell;
    }
    if (rd8(mana_magic_timers + 1) == 0 || rd8(mana_magic_timers) == 0) {
        return 0;
    }
    weapon = rd8(actor_first_weapon);
    if (weapon != WEAPON_MANA_SWORD) {
        wr8(hero_weapon_kept, weapon);
        weapon = WEAPON_MANA_SWORD;
    }
    wr8(actor_first_weapon, weapon);
    (void)StatusLookSetHeld(W(HI(pair.a), weapon), 0);
    target = StatusActorUpdate(0, target, RULES_PAGE).y;
    return LO(EventDoorStart(EVENT_MANA_SWORD, LO(target)).a);
}

/*
 * @routine_jp CA:745E StatusSpellStrikes
 * WHAT IT DOES: What a spell sets going when it reaches its target, besides its own effect.
 * HOW: Both actors stop waiting. A target that waits for a spell keeps the spell's number in the place of its
 * level and runs its own event, the number at $E03E. Otherwise the two Mana Magic spells count: while both of
 * their timers run, the first character's weapon becomes the Mana Sword, the one he had is kept for later,
 * his look and values are worked out anew and event 8 runs.
 * WAITS: as the event does.
 * Entry: the target's and the caster's records. Exit: A: the spell's number for other spells, 0 if only one
 * of the two timers runs, else the event's.
 */
u8 StatusSpellStrikes(u16 target, u16 caster)
{
    u8 left = spell_lands(target, caster);

    StatusSpellLeave();
    return left;
}

/*
 * @routine_jp CA:74C9 StatusSpellLeave
 * WHAT IT DOES: The common way out of the two routines above.
 * HOW: The original pulls the flags, the data bank and the direct page saved at the start. Nothing of that is
 * left in the C.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void StatusSpellLeave(void)
{
}

#endif
