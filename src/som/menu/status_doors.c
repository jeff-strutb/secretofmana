/* The fighting rules' table of ways in, behind the doors at the head of the bank. */
#include "som.h"

/*
 * @routine C0:3800 StatusGateRandom
 * WHAT IT DOES: Way to the random number generator of the fighting rules.
 * HOW: A jump, so that callers do not depend on where the routine lies.
 * WAITS: no.
 * Entry: nothing. Exit: the number in the low byte.
 */
u16 StatusGateRandom(void)
{
    return StatusRandomFar();
}

/*
 * @routine C0:3803 StatusGateSpellCast
 * WHAT IT DOES: Way to the rule for casting a spell.
 * HOW: A jump, so that callers do not depend on where the routine lies.
 * WAITS: no.
 * Entry: two actor records, and the direct page of the caller. Exit: A, X and Y as the rule leaves them.
 */
struct r_a16_x8_y8 StatusGateSpellCast(u16 caster, u16 target, u16 dp)
{
    return StatusFarSpellCast(caster, target, dp);
}

/*
 * @routine C0:3806 StatusGateSpellLand
 * WHAT IT DOES: Way to the rule for a spell that reaches its target.
 * HOW: A jump, so that callers do not depend on where the routine lies.
 * WAITS: no.
 * Entry: two actor records. Exit: A as the rule leaves it.
 */
u8 StatusGateSpellLand(u16 target, u16 caster)
{
    return StatusFarSpellLand(target, caster);
}

/*
 * @routine C0:3809 StatusGatePartyClear
 * WHAT IT DOES: Way to the routine that clears what fighting left in the party's records.
 * HOW: A jump, so that callers do not depend on where the routine lies.
 * WAITS: no.
 * Entry: an actor record. Exit: Y as the routine leaves it.
 */
u16 StatusGatePartyClear(u16 who)
{
    return StatusPartyClear(who);
}

/*
 * @routine C0:380C StatusGateChestSpring
 * WHAT IT DOES: Way to the rule for the trap or the orb of an opened chest.
 * HOW: A jump; the American version goes on by a far one, for its rule stands in another bank.
 * WAITS: no.
 * Entry: the records of the character and of the chest. Exit: nothing.
 */
void StatusGateChestSpring(u16 opener, u16 chest)
{
#if JP
    EnemyChestSpring(opener, chest);
#else
    StatusFarChestSpring(opener, chest);
#endif
}

/*
 * @routine C0:380F StatusGateMessage
 * WHAT IT DOES: Way to the routine that queues the name of an enemy's attack as a message.
 * HOW: A jump, so that callers do not depend on where the routine lies.
 * WAITS: no.
 * Entry: the message's number. Exit: nothing.
 */
void StatusGateMessage(u16 message)
{
    TextSayEnemyAttack(message);
}

/*
 * @routine C0:3812 StatusGateItemUse
 * WHAT IT DOES: Way to the rule for an item used on an actor.
 * HOW: A jump; the two versions have a rule each.
 * WAITS: no.
 * Entry: the item and the actor record. Exit: A and Y as the rule leaves them.
 */
struct r_a16_y8 StatusGateItemUse(u16 item, u16 who)
{
#if JP
    return StatusItemUse(item, who);
#else
    return StatusItemUseOrChestOpen(item, who);
#endif
}

/*
 * @routine C0:3815 StatusGateActorTurn
 * WHAT IT DOES: Way to the routine that settles what has happened to an actor.
 * HOW: A jump, so that callers do not depend on where the routine lies.
 * WAITS: no.
 * Entry: the mode, $FF for a mere refresh, the actor record, and Y, handed through. Exit: the answer in
 * A with its details in A's high byte, X and Y.
 */
struct r_a16_x16_y16 StatusGateActorTurn(u8 mode, u16 who, u16 y)
{
    return StatusActorTurn(mode, who, y);
}

/*
 * @routine C0:3818 StatusGateNewGame
 * WHAT IT DOES: Way to the routine that fills the bags for a new game.
 * HOW: A jump, so that callers do not depend on where the routine lies.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void StatusGateNewGame(void)
{
    SaveNewGameBags();
}

/*
 * @routine C0:381B StatusGateNothing
 * WHAT IT DOES: Way to a routine that does nothing.
 * HOW: A jump, so that callers do not depend on where the routine lies.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void StatusGateNothing(void)
{
    StatusNothing();
}

/*
 * @routine C0:381E StatusGateActorUpdate
 * WHAT IT DOES: Way to the routine that works an actor's values out.
 * HOW: A jump; the caller's direct page is 0. One caller comes in with a 16-bit A, and the routine then runs
 * at that width.
 * WAITS: no.
 * Entry: an actor record, and Y, handed through. Exit: A and Y as the routine leaves them.
 */
struct r_a16_y16 StatusGateActorUpdate(u16 who, u16 y)
{
    struct r_a16_x16_y16 done = StatusActorUpdate(who, y, 0);

    return (struct r_a16_y16){ done.a, done.y };
}

void StatusGateActorUpdate_a16(u16 who)
{
    StatusActorUpdate_a16(who, 0);
}

/*
 * @routine C0:3821 StatusGateActorBuild
 * WHAT IT DOES: Way to the routine that builds a character's record.
 * HOW: A jump, so that callers do not depend on where the routine lies.
 * WAITS: no.
 * Entry: an actor record. Exit: nothing.
 */
void StatusGateActorBuild(u16 who)
{
    StatusHeroBuild(who);
}

/*
 * @routine C0:3824 StatusGateActorMarkUpdate
 * WHAT IT DOES: Way to the routine that marks an actor and works its values out.
 * HOW: A jump. The caller's direct page, which the routine puts back, is 0.
 * WAITS: no.
 * Entry: an actor record. Exit: nothing.
 */
void StatusGateActorMarkUpdate(u16 who)
{
    (void)StatusEnemyUpdate(who, 0);
}

/*
 * @routine C0:3827 StatusGateEnemySetUp
 * WHAT IT DOES: Way to the routine that loads an enemy's values.
 * HOW: A jump, so that callers do not depend on where the routine lies.
 * WAITS: no.
 * Entry: the enemy's number and the actor record. Exit: nothing.
 */
void StatusGateEnemySetUp(u8 enemy, u16 who)
{
    EnemySetUpRecord(enemy, who);
}

/*
 * @routine C0:382D StatusGateRandomStart
 * WHAT IT DOES: Way to the routine that clears the fighting variables and starts the random numbers.
 * HOW: A jump, so that callers do not depend on where the routine lies.
 * WAITS: no.
 * Entry: a number to start from, 0 for a fixed one. Exit: nothing.
 */
void StatusGateRandomStart(u16 seed)
{
    StatusVariablesClear(seed);
}

/*
 * @routine C0:383C StatusGateWeaponHit
 * WHAT IT DOES: Way to the rule for one actor striking another.
 * HOW: A jump, so that callers do not depend on where the routine lies.
 * WAITS: no.
 * Entry: two actor records. Exit: A and X as the rule leaves them.
 */
struct r_a8_x16 StatusGateWeaponHit(u16 first, u16 second)
{
    return StatusFarWeaponHit(first, second);
}

/*
 * @routine C0:383F StatusGateMoney
 * WHAT IT DOES: Way to the routine that adds to the money or pays from it.
 * HOW: A jump, so that callers do not depend on where the routine lies.
 * WAITS: no.
 * Entry: the amount, and $37 to pay. Exit: nothing.
 */
void StatusGateMoney(u16 amount, u8 order)
{
    StatusMoneyChange(amount, order);
}

/*
 * @routine C0:3842 StatusGatePartyWeapons
 * WHAT IT DOES: Way to the routine that looks through the party's weapons.
 * HOW: A jump, so that callers do not depend on where the routine lies.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void StatusGatePartyWeapons(void)
{
    StatusPartyWeapons();
}

/*
 * @routine C0:3845 StatusGateMessageFrame
 * WHAT IT DOES: Way to the routine that shows the next queued message.
 * HOW: A jump, so that callers do not depend on where the routine lies.
 * WAITS: no.
 * Entry: Y, handed through. Exit: Y as the routine leaves it.
 */
u8 StatusGateMessageFrame(u16 y)
{
    return TextQueueShowNext(y);
}

/*
 * @routine C0:3848 StatusGateFightReset
 * WHAT IT DOES: Way to the routine that clears the message queue and what a fight left.
 * HOW: A jump, so that callers do not depend on where the routine lies.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void StatusGateFightReset(void)
{
    (void)TextQueueReset();
}

/*
 * @routine C0:384B StatusGateSkillPercent
 * WHAT IT DOES: Way to the routine that turns weapon skill points into a percentage.
 * HOW: A jump, so that callers do not depend on where the routine lies.
 * WAITS: no.
 * Entry: the points, the character's record in X's high byte, and the weapon. Exit: the percentage.
 */
u8 StatusGateSkillPercent(u16 points, u16 who, u16 weapon)
{
    return StatusSkillPercent(points, who, weapon);
}

/*
 * @routine C0:384E StatusGateChestTouch
 * WHAT IT DOES: Way to the rule for a character laying hands on a chest.
 * HOW: A jump; the American version goes on by a far one, for its rule stands in another bank.
 * WAITS: no.
 * Entry: the records of the character and of the chest. Exit: nothing.
 */
void StatusGateChestTouch(u16 opener, u16 chest)
{
#if JP
    (void)StatusItemUseOrChestOpen(opener, chest);
#else
    StatusFarChestTouch(opener, chest);
#endif
}

/*
 * @routine C0:3854 StatusGateActorSetWeapon
 * WHAT IT DOES: Way to the routine that gives an actor a weapon and works its values out.
 * HOW: A jump, so that callers do not depend on where the routine lies.
 * WAITS: no.
 * Entry: the weapon and the actor record. Exit: nothing.
 */
void StatusGateActorSetWeapon(u8 weapon, u16 who)
{
    StatusActorSetWeapon(weapon, who);
}

/*
 * @routine C0:3857 StatusGateActorEnd
 * WHAT IT DOES: Way to the routine that gives out the reward for a beaten enemy.
 * HOW: A jump, so that callers do not depend on where the routine lies.
 * WAITS: no.
 * Entry: an actor record. Exit: nothing.
 */
void StatusGateActorEnd(u16 who)
{
    StatusEnemyBeaten(who);
}

/*
 * @routine C0:385A StatusGatePlaceMark
 * WHAT IT DOES: Way to the routine that marks the place where a player's character stands.
 * HOW: A jump, so that callers do not depend on where the routine lies.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void StatusGatePlaceMark(void)
{
    StatusPlaceMark();
}

/*
 * @routine C0:385D StatusNothing
 * WHAT IT DOES: Nothing; the end of a way that has no routine.
 * HOW: Returns.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void StatusNothing(void)
{
}

/*
 * @routine C0:385E StatusFarSpellLand
 * WHAT IT DOES: Goes on to the rule for a spell that reaches its target.
 * HOW: A far jump; the two versions keep the rule in different banks.
 * WAITS: no.
 * Entry: two actor records. Exit: A as the rule leaves it.
 */
u8 StatusFarSpellLand(u16 target, u16 caster)
{
#if JP
    return StatusSpellStrikes(target, caster);
#else
    return StatusSpellLand(target, caster);
#endif
}

/*
 * @routine C0:3862 StatusFarSpellCast
 * WHAT IT DOES: Goes on to the rule for casting a spell.
 * HOW: A far jump.
 * WAITS: no.
 * Entry: two actor records, and the direct page of the caller. Exit: A, X and Y as the rule leaves them.
 */
struct r_a16_x8_y8 StatusFarSpellCast(u16 caster, u16 target, u16 dp)
{
    return MagicSpellCast(caster, target, dp);
}

/*
 * @routine C0:3866 StatusFarWeaponHit
 * WHAT IT DOES: Goes on to the rule for one actor striking another.
 * HOW: A far jump.
 * WAITS: no.
 * Entry: two actor records. Exit: A and X as the rule leaves them.
 */
struct r_a8_x16 StatusFarWeaponHit(u16 first, u16 second)
{
    return MagicSpellReach(first, second);
}

#if !JP
/*
 * @routine C0:386A StatusFarChestTouch
 * WHAT IT DOES: Goes on to the rule for a character laying hands on a chest.
 * HOW: A far jump; only the American version has moved the rule away.
 * WAITS: no.
 * Entry: the records of the character and of the chest. Exit: nothing.
 */
void StatusFarChestTouch(u16 opener, u16 chest)
{
    StatusChestOpen(opener, chest);
}

/*
 * @routine C0:386E StatusFarChestSpring
 * WHAT IT DOES: Goes on to the rule for the trap or the orb of an opened chest.
 * HOW: A far jump; only the American version has moved the rule away.
 * WAITS: no.
 * Entry: the records of the character and of the chest. Exit: nothing.
 */
void StatusFarChestSpring(u16 opener, u16 chest)
{
    StatusChestSpring(opener, chest);
}
#endif
