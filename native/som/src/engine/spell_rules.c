/* spell_rules.c: what every spell goes through when it reaches a target: its cost, its strength and what stands against it. */
#include "data/data.h"
#include "engine/ailments.h"
#include "engine/spell_work.h"
#include "engine/spells.h"
#include "menu/battle_messages.h"
#include "menu/status_random.h"
#include "menu/strike_damage.h"
#include "plus/plus.h"
#include "plus/spells.h"

enum {
    REST = 16,                          /* turns in which nothing is worked in */
    KIND_OPENED_CHEST = 0xEA,
    MOST_PERCENT = 99,
    MOST = 999,
    PERCENT_ROLL = 101                  /* a roll of 0 to 100 */
};

/* What each spell does, by its number: six for each spirit. */
static const SpellRule spell_rules[SPELLS] = {
    MagicHarmPlain, MagicHarmPlain, MagicSlowDown, MagicSaberEarth, MagicSpeedUp, MagicDefenceUp,
    MagicHarmPlain, MagicHarmDefence, MagicDrainHitPoints, MagicSaberWater, MagicRemedy, MagicHeal,
    MagicHarmPlain, MagicHarmPlain, MagicHarmPlain, MagicSaberFire, MagicHarmAttack, MagicHarmAilment,
    MagicHarmPlain, MagicHarmPlain, MagicAilment, MagicSaberWind, MagicAilment, MagicAnalyze,
    MagicAilment, MagicDrainMagicPoints, MagicLunarRandom, MagicSaberMoon, MagicMoonBoost, MagicMoonEnergy,
    MagicAilment, MagicHarmPlain, MagicManaFirst, MagicRevive, MagicWall, MagicManaSecond,
    MagicHarmByHalf, MagicHarmPlain, MagicTakeOff, MagicSaberLight, MagicHarmPlain, MagicBarrier
};

static SpellRule rule_of(int spell)
{
    SpellRule other = plus_spell_rule(spell);

    return other != NULL ? other : spell_rules[spell];
}

int MagicTakerOff(void) { return plus(PLUS_BLACK_HEX_REPLACES_EVIL_GATE) ? 0x0D : SPELL_TAKES_MAGIC_OFF; }
int MagicReviver(void) { return plus(PLUS_HERBAL_BOOST_REPLACES_MOON_ENERGY) ? 0x1D : 0x21; }

/* The first target pays for the spell. */
static void pay(Actor *caster, const Spell *spell)
{
    MagicSkillGain(caster);
    caster->magic_points = caster->magic_points > spell->cost ? caster->magic_points - spell->cost : 0;
}

/* Notes the target among those the spell has worked on. False when it is there already, or there is no place left. */
static bool note_reached(Actor *caster, u8 number)
{
    for (int i = 0; i < COUNT(caster->spell_reached); i++) {
        if (caster->spell_reached[i] == number)
            return false;
    }
    for (int i = 0; i < COUNT(caster->spell_reached); i++) {
        if (caster->spell_reached[i] == ACTOR_NOBODY) {
            caster->spell_reached[i] = number;
            return true;
        }
    }
    return false;
}

static bool can_be_touched(const Actor *target, const Actor *caster)
{
    if (caster->condition & AILMENT_DEAD)
        return false;
    return (target->marks & MARK_WAITS_FOR_SPELL) || caster->spell == MagicReviver() || target->kind == KIND_OPENED_CHEST
        || !(target->condition & AILMENT_DEAD);
}

/* The ability the spell goes by: the first three of a spirit's spells go by intelligence, the other three by wisdom. An
   enemy has a strength of its own for each. */
static void MagicTakeAbility(SpellWork *w)
{
    bool by_wisdom = w->caster->spell % SPELLS_OF_SPIRIT >= SPELLS_OF_SPIRIT / 2;

    w->ability = by_wisdom ? w->caster->wisdom : w->caster->intelligence;
    w->strength = w->caster->magic_forces[by_wisdom];
}

/*
 * @routine C8:E6D4 MagicSpellWorks
 * @routine C8:E855 MagicTakeAbility
 * WHAT IT DOES: What a spell does to one actor it has reached; the first time the caster also pays for it.
 * HOW: A dead caster's spell does nothing, nor does one to a dead target, unless it is the reviving one or the target is a
 * chest. For a target that waits for a spell the caster's player is marked, whose buttons do not count until its event is
 * over. Damage a hero still had to take is forgotten on both sides. The magic that is new on the target is told.
 */
void MagicSpellWorks(Actor *caster, Actor *target)
{
    SpellWork w = { .caster = caster, .target = target, .spell = &data.spells[caster->spell] };

    target->rest = REST;
    caster->rest = REST;
    if (caster->spell_reached[0] == ACTOR_NOBODY && caster->spell_reached[1] == ACTOR_NOBODY
        && caster->spell_reached[2] == ACTOR_NOBODY)
        pay(caster, w.spell);
    g.rules_ailments_given = 0;
    g.magic_level = caster->spell_level;
    if (!note_reached(caster, target - g.actors) || !can_be_touched(target, caster))
        return;

    target->killer = caster - g.actors;
    target->attacker = ACTOR_NOBODY;
    if (target->marks & MARK_WAITS_FOR_SPELL) {
        if (caster->player != 0)
            g.player_hero_bits[caster->player - 1] |= 0x80;
        return;
    }
    if (target->marks & MARK_BOSS) {
        target->stun = caster->spell;                   /* the zooming boss looks which spell it was; to the others it is a stun */
        target->boss.spell_last_on_it = caster->spell;
    }
    if (target->marks & MARK_HERO)
        target->damage = 0;
    if (caster->marks & MARK_HERO)
        caster->damage = 0;

    MagicTakeAbility(&w);
    if (caster->marks & MARK_HERO)
        w.strength = w.spell->power;
    g.rules_strength = (g.rules_strength & 0xFF00) | w.strength;    /* stays for a spell that works out no strength */
    if (caster->spell_target_count == 0)
        return;
    u8 magic_before = target->magic;
    rule_of(caster->spell)(&w);
    TextSayStrengthChanges(target, target->magic & ~magic_before);
}

/*
 * @routine C8:E88E MagicGiveAilments
 * WHAT IT DOES: Gives the target the ailments of the spell.
 */
void MagicGiveAilments(SpellWork *w)
{
    g.rules_ailments_given = w->spell->ailments;
    StatusAilmentsEnforce(w->target);
}

/*
 * @routine C8:E8A0 MagicElement
 * WHAT IT DOES: Finds what the spell's element does to the target: half, whole or double, in halves.
 */
void MagicElement(SpellWork *w)
{
    if (w->spell->element & w->target->resisted_elements)
        g.magic_element_factor = 1;
    else if (w->spell->element & w->target->weak_elements)
        g.magic_element_factor = 4;
    else
        g.magic_element_factor = 2;
}

/*
 * @routine C8:E8C0 MagicStrength
 * WHAT IT DOES: Works out how strong the spell comes down on one target.
 * HOW: The base is strength and ability together, times the level and 2, halved. If the roll is under the hit percentage,
 * which grows with a quarter of the ability, the square of the extra force and a random part of up to a sixteenth are added;
 * else only that percentage is left. Then comes the element, and the whole is shared among the targets.
 */
void MagicStrength(SpellWork *w)
{
    MagicDefence(w, w->target);

    int percent = w->spell->hit_percent + w->ability / 4;
    if (percent > MOST_PERCENT)
        percent = MOST_PERCENT;
    /* the sum is kept to a byte: the two Mana Magic spells, with a strength of 250, are weak in the hands of one with an
       ability of 6 or more */
    int value = (u8)(w->strength + w->ability) * (g.magic_level + 2) / 2;
    if (value > MOST)
        value = MOST;

    if (StatusRandomBelow(PERCENT_ROLL) < percent) {
        value = (u16)(value + w->caster->extra_force * w->caster->extra_force);
        value = (u16)(value + StatusRandomBelow((u8)(value >> 4)));
    } else {
        value = StatusPercentOf(value, percent);
    }

    value = (u16)(value * g.magic_element_factor) / 2 / w->caster->spell_target_count;
    if (value > MOST)
        value = MOST;
    w->strength = value;
    g.rules_strength = value;
    w->effect_time = (u8)(value >> 2);
    if (plus(PLUS_EXTEND_BUFF_TIME))
        w->effect_time = w->effect_time < 170 ? w->effect_time + w->effect_time / 2 : 0xFF;
}

/*
 * @routine C8:E990 MagicDefence
 * WHAT IT DOES: Works out an actor's defence against this spell.
 * HOW: If the roll is under his evade percentage against magic it is his defence and a random part of up to a sixteenth. Else
 * it is that percentage of five quarters of his defence.
 */
void MagicDefence(SpellWork *w, const Actor *who)
{
    if (StatusRandomBelow(PERCENT_ROLL) < who->magic_evade_percent) {
        w->defence = plus_stat_defence(who) + StatusRandomBelow((u8)(who->magic_defence >> 4));
        if (w->defence > MOST)
            w->defence = MOST;
        return;
    }
    w->defence = StatusPercentOf(plus_stat_defence(who) + who->magic_defence / 4, who->magic_evade_percent);
}

/*
 * @routine C8:E9DF MagicDealDamage
 * WHAT IT DOES: Gives the target the spell's damage: strength less defence, 1 at the least.
 */
void MagicDealDamage(SpellWork *w)
{
    w->strength = w->strength > w->defence ? w->strength - w->defence : 1;
    w->target->damage += w->strength;
}

/*
 * @routine C8:EA69 MagicShareLevel
 * WHAT IT DOES: Shares the spell's level among its targets.
 */
void MagicShareLevel(SpellWork *w)
{
    g.magic_level /= w->caster->spell_target_count;
}
