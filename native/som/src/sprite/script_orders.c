/* The scripts of actors: the orders that say what the actor does, but for walking (script_walk.c). */
#include "data/data.h"
#include "engine/chests.h"
#include "engine/spell_levels.h"
#include "menu/actor_values.h"
#include "sprite/script_commands.h"
#include "video/view.h"

/*
 * @routine C1:1D52 ActorScriptStand
 * @routine C1:1DAA ActorScriptOrder3
 * @routine C1:1DF8 ActorScriptVanish
 * @routine C1:1E02 ActorScriptPose
 * @routine C1:1F37 ActorScriptChangeKind
 * @routine C1:1F4B ActorScriptChangeSprite
 * @routine C1:1F98 ActorScriptOrder82
 * WHAT IT DOES: Commands 0xE1, 0xEC, 0xEE, 0xE2, 0xED, 0xEF and 0xF7: an order, with the bytes that follow the command.
 */
ScriptEnd script_order_plain(Actor *a, const ScriptStep *step)
{
    a->order = step->command->which;
    for (int i = 0; i < step->command->own_bytes; i++)
        a->order_values[i] = step->own[i];
    return REST;
}

/*
 * @routine C1:1F66 ActorScriptSound
 * WHAT IT DOES: Command 0xEB: an order and a number for the sound program, heard from the side where the actor stands.
 */
ScriptEnd script_order_sound(Actor *a, const ScriptStep *step)
{
    enum { SIDE_LEAST = 1, SIDE_MOST = 15 };
    int side = (view_side_of(a->screen_x) / 2 + 4) / 8;

    a->order = ORDER_SOUND;
    a->order_values[0] = step->own[0];
    a->order_values[1] = step->own[1];
    a->order_values[2] = (u8)(side < SIDE_LEAST ? SIDE_LEAST : side > SIDE_MOST ? SIDE_MOST : side);
    return REST;
}

/* ---- weapons. While one recharges, a command to strike is passed over. ---- */

/* An enemy's one level of skill; of a hero the original takes the byte with his skills for the first two kinds of weapon. */
static u8 skill_to_strike(const Actor *a)
{
    return actor_is_hero(a) ? (u8)(a->weapon_skills[0] << 4 | a->weapon_skills[1]) : a->weapon_skills[0];
}

/*
 * @routine C1:1D5C ActorScriptStrike
 * WHAT IT DOES: Command 0xE8: a strike, charged as far as the actor's skill goes.
 */
ScriptEnd script_strike(Actor *a, const ScriptStep *step)
{
    (void)step;
    if (a->recharge != 0)
        return GO_ON;
    a->charge = skill_to_strike(a);
    a->order = ORDER_STRIKE;
    return REST;
}

/*
 * @routine C1:1D74 ActorScriptStrikePlain
 * WHAT IT DOES: Command 0xDF: a strike with the charge the weapon has.
 */
ScriptEnd script_strike_plain(Actor *a, const ScriptStep *step)
{
    (void)step;
    if (a->recharge != 0)
        return GO_ON;
    a->charge_ordered = false;
    a->order = ORDER_STRIKE;
    return REST;
}

/*
 * @routine C1:1D8E ActorScriptStrikeWith
 * WHAT IT DOES: Command 0xFA: a strike with a charge from the script.
 */
ScriptEnd script_strike_with(Actor *a, const ScriptStep *step)
{
    if (a->recharge != 0)
        return GO_ON;
    a->charge = step->own[0];
    a->order = ORDER_STRIKE;
    return REST;
}

/*
 * @routine C1:1DCD ActorScriptOrder6
 * WHAT IT DOES: Command 0xF3: a hero begins to charge his weapon, if his player has set a charge and it is not ordered yet.
 * HOW: For the girl on map 38, who is no hero yet but has a hero's script, the original finds a byte that nothing sets: 0.
 */
ScriptEnd script_order_charge(Actor *a, const ScriptStep *step)
{
    bool wanted = actor_is_hero(a) && g.hero_charge_wanted[actor_number(a)] != 0;

    (void)step;
    if (!wanted || a->charge_ordered)
        return GO_ON;
    a->charge_ordered = true;
    a->order = ORDER_CHARGE;
    return REST;
}

/*
 * @routine C1:1DB4 ActorScriptOrder7
 * WHAT IT DOES: Command 0xF4: he gives up the charge that was ordered.
 */
ScriptEnd script_end_charge(Actor *a, const ScriptStep *step)
{
    (void)step;
    if (!a->charge_ordered)
        return GO_ON;
    a->charge_ordered = false;
    a->order = ORDER_END_CHARGE;
    return REST;
}

/*
 * @routine C1:19F1 ActorScriptSetCharge
 * WHAT IT DOES: Command 0xF9: sets the charge of the actor's next strike.
 */
ScriptEnd script_set_charge(Actor *a, const ScriptStep *step)
{
    a->charge = step->own[0];
    return GO_ON;
}

/*
 * @routine C1:1657 ActorScriptSetChargeFromCounter
 * WHAT IT DOES: Command 0xFB: the same from the script's first counter.
 */
ScriptEnd script_charge_from_counter(Actor *a, const ScriptStep *step)
{
    (void)step;
    a->charge = a->script_counters[0];
    return GO_ON;
}

/*
 * @routine C1:1673 ActorScriptSwapWeapon
 * @routine C1:1660 ActorScriptReloadWeapon
 * WHAT IT DOES: Command 0xFC: an enemy changes over to the other of its two weapons, unless an ailment holds it.
 */
ScriptEnd script_swap_weapon(Actor *a, const ScriptStep *step)
{
    enum {
        HELD = AILMENT_BALLOON | AILMENT_TINY | AILMENT_BARREL | AILMENT_OTHER_SHAPE | AILMENT_MOOGLE | AILMENT_ON_FIRE
            | AILMENT_DEAD
    };

    (void)step;
    if (a->condition & HELD)
        return GO_ON;
    a->second_in_hand = !a->second_in_hand;
    a->weapon_in_hand = a->second_in_hand ? a->second_weapon : a->first_weapon;
    a->weapon_type = data.weapons[a->weapon_in_hand].type;
    StatusEnemyUpdate(a);
    return GO_ON;
}

/* ---- spells ---- */

static bool spell_paid(const Actor *a, u8 spell)
{
    return a->magic_points >= data.spells[spell].cost;
}

/* Bit 7 of the conditions, which confuses, and a spell of his own that is on its way keep an actor from casting. */
static bool can_cast(const Actor *a)
{
    return !(a->condition & AILMENT_CONFUSED) && a->effect != EFFECT_SHOTS;
}

/* Its targets are from the actor with number `first` on. */
static void cast(Actor *a, const ScriptStep *step, int first, int count)
{
    a->order = ORDER_CAST;
    a->order_values[0] = step->own[0];
    a->spell = step->own[1];
    a->spell_target_count = (u8)count;
    for (int i = 0; i < count; i++)
        a->spell_targets[i] = (u8)(first + i + 1);
    MagicSpellCast(a);
}

static void forget_spell_targets(Actor *a)
{
    a->spell_spirit = 0;
    a->spell_target_count = 0;
    for (int i = 0; i < 3; i++)
        a->spell_targets[i] = 0;
}

/*
 * @routine C1:1E47 ActorScriptCastOnSecond
 * @routine C1:1E2C ActorScriptSpellPaid
 * @routine C1:1E16 ActorScriptStartSpell
 * WHAT IT DOES: Command 0xE9: casts a spell on the second target. If that is not possible the actor walks a little instead.
 */
ScriptEnd script_cast_on_second(Actor *a, const ScriptStep *step)
{
    if (ActorTargetSecond(a) == NULL || !spell_paid(a, step->own[1]) || !can_cast(a)) {
        ActorScriptWalkAhead(a);
        return REST;
    }
    forget_spell_targets(a);
    cast(a, step, a->turn_targets[1], 1);
    return REST;
}

/*
 * @routine C1:1E98 ActorScriptCastOnSide
 * WHAT IT DOES: Command 0xEA: casts a spell on the whole side its second target is on, heroes or enemies.
 * HOW: Two original mistakes. What forbids casting counts only when the magic points are too few, and if it is not there the
 * spell is cast all the same. And the search never goes on from the first of the side to the others: if he can be a target,
 * all three are taken, whether they are there or not, and else none.
 */
ScriptEnd script_cast_on_side(Actor *a, const ScriptStep *step)
{
    enum { SIDE = 3 };
    bool on_enemies = a->turn_targets[1] >= SIDE;
    int first = on_enemies ? HEROES : BOY;
    bool found;

    if (!spell_paid(a, step->own[1]) && !can_cast(a)) {
        ActorScriptWalkAhead(a);
        return REST;
    }
    forget_spell_targets(a);
    found = on_enemies ? ActorIsMonsterTarget(&g.actors[first], a) : ActorIsTarget(&g.actors[first], a);
    if (found)
        cast(a, step, first, SIDE);
    else
        ActorScriptWalkAhead(a);
    return REST;
}

/* ---- chests ---- */

/*
 * @routine C1:1FC8 ActorScriptChestSpring
 * @routine C1:1FB3 ActorScriptCallChest
 * WHAT IT DOES: Command 0x61: the chest springs its trap or gives its orb.
 * HOW: The rule looks for the hero who was marked when he opened the chest. Only without one does it take the first target,
 * which the scripts of chests never choose: NULL then.
 */
ScriptEnd script_chest_spring(Actor *a, const ScriptStep *step)
{
    u8 opener = a->turn_targets[0];

    (void)step;
    StatusChestSpring(opener != ACTOR_NOBODY ? script_actor(opener) : NULL, a);
    return GO_ON;
}
