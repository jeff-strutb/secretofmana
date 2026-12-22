/* Actor scripts: weapons, strikes and the other orders an actor gets. */
#include "som.h"

enum { RECORDS = 0xE000 };
enum { STAND = 1, STRIKE = 2, VANISH = 4, POSE = 0x40 };        /* orders, at $0140 of the record */
enum { SIXTH_GIVEN = 1 };               /* a script flag, at $014C */

/* The byte after the script's command. */
static u8 operand(u16 actor)
{
    return rd8(actor_script_byte_1 + rd16(actor_script_pos + actor));
}

/* Gives the order and steps over the command. */
static u16 order(u16 actor, u8 number, u8 length)
{
    wr8(actor_order + actor, number);
    return ActorScriptAdvanceStop(length, actor);
}

/*
 * @routine C1:1657 ActorScriptSetChargeFromCounter
 * WHAT IT DOES: Script command $FB. Sets the charge of the actor's next strike to the first
 * of the script's small counters.
 * HOW: Copies the four bits to $019B, the level a strike is worked out with.
 * WAITS: no.
 * Entry: the actor's record. Exit: $FFFF, the script goes on with its next command.
 */
u16 ActorScriptSetChargeFromCounter(u16 actor)
{
    wr8(actor_strike_charge + actor, ActorScriptCounter1(actor));
    return ActorScriptAdvance1(actor);
}

/*
 * @routine C1:1660 ActorScriptReloadWeapon
 * WHAT IT DOES: Works out an actor's fighting numbers again after its weapon has changed.
 * HOW: A door to the routine in bank C0, with the data bank set for it.
 * WAITS: no.
 * Entry: the actor's record. Exit: nothing.
 */
void ActorScriptReloadWeapon(u16 actor)
{
    StatusDoorActorMarkUpdate(actor);
}

/*
 * @routine C1:1673 ActorScriptSwapWeapon
 * WHAT IT DOES: Script command $FC. Has the actor change over to the other of its two
 * weapons.
 * HOW: Bit 7 of $01E4 says which of the two at $01E8 and $01E9 is in hand. It is turned
 * over, the weapon's number goes to $01E3, and the first byte of its 12-byte record in the
 * weapon table is put in with the bit. The number of the second weapon is stored first and
 * then put right if the first one is meant. Nothing changes while one of the states in
 * $0191 (all but bit 5) holds the actor.
 * WAITS: no.
 * Entry: the actor's record. Exit: $FFFF, the script goes on with its next command.
 */
u16 ActorScriptSwapWeapon(u16 actor)
{
    enum { SECOND_IN_HAND = 0x80, WEAPON_RECORD = 12 };

    if ((rd8(actor_condition + 1 + actor) & 0xDF) == 0) {
        u8 weapon = rd8(actor_weapon_second + actor);
        wr8(actor_weapon + actor, weapon);
        u8 in_hand = (rd8(actor_weapon_look + actor) & SECOND_IN_HAND) ^ SECOND_IN_HAND;
        wr8(actor_weapon_look + actor, in_hand);
        if (in_hand == 0) {
            weapon = rd8(actor_weapon_first + actor);
            wr8(actor_weapon + actor, weapon);
        }
        wr16(WRMPYA, W(weapon, WEAPON_RECORD));
        u16 record = rd16(RDMPYL);
        u8 look = rd8(kind_look_table + record);
        set8(actor_weapon_look + actor, look);
        ActorScriptReloadWeapon(actor);
    }
    return ActorScriptAdvance1(actor);
}

/*
 * @routine C1:19F1 ActorScriptSetCharge
 * WHAT IT DOES: Script command $F9. Sets the charge of the actor's next strike to a number
 * from the script.
 * HOW: Copies the byte to $019B, the level a strike is worked out with.
 * WAITS: no.
 * Entry: the actor's record. Exit: $FFFF, the script goes on with its next command.
 */
u16 ActorScriptSetCharge(u16 actor)
{
    wr8(actor_strike_charge + actor, operand(actor));
    return ActorScriptAdvance2(actor);
}

/*
 * @routine C1:1D52 ActorScriptStand
 * WHAT IT DOES: Script command $E1. Has the actor stand still.
 * HOW: Orders are told apart by a number at $0140 of the record. The code in bank C1 that
 * carries them out stops the actor's movement for this one.
 * WAITS: no.
 * Entry: the actor's record. Exit: 0, the actor has something to do and the script rests.
 */
u16 ActorScriptStand(u16 actor)
{
    return order(actor, STAND, 1);
}

/*
 * @routine C1:1D5C ActorScriptStrike
 * WHAT IT DOES: Script command $E8. Has the actor strike with its weapon, charged as far as
 * its skill at $01C0 goes.
 * HOW: Only when the byte at $01ED is 0; until then the command is stepped over. The skill
 * is copied to $019B, the charge.
 * WAITS: no.
 * Entry: the actor's record. Exit: 0 if the order was given and the script rests, $FFFF if
 * it goes on.
 */
u16 ActorScriptStrike(u16 actor)
{
    if (rd8(actor_strike_recharge + actor) != 0) {
        return ActorScriptAdvance1(actor);
    }
    wr8(actor_strike_charge + actor, rd8(actor_strike_skill + actor));
    return order(actor, STRIKE, 1);
}

/*
 * @routine C1:1D74 ActorScriptStrikePlain
 * WHAT IT DOES: Script command $DF. Has the actor strike with its weapon and the charge it
 * has.
 * HOW: Only when the byte at $01ED is 0; until then the command is stepped over. Bit 0 of
 * the script's flags, which order 6 sets, is cleared.
 * WAITS: no.
 * Entry: the actor's record. Exit: 0 if the order was given and the script rests, $FFFF if
 * it goes on.
 */
u16 ActorScriptStrikePlain(u16 actor)
{
    if (rd8(actor_strike_recharge + actor) != 0) {
        return ActorScriptAdvance1(actor);
    }
    clear8(actor_script_flags + actor, SIXTH_GIVEN);
    return order(actor, STRIKE, 1);
}

/*
 * @routine C1:1D8E ActorScriptStrikeWith
 * WHAT IT DOES: Script command $FA. Has the actor strike with its weapon and a charge from
 * the script.
 * HOW: Only when the byte at $01ED is 0; until then the command is stepped over. The charge
 * goes to $019B.
 * WAITS: no.
 * Entry: the actor's record. Exit: 0 if the order was given and the script rests, $FFFF if
 * it goes on.
 */
u16 ActorScriptStrikeWith(u16 actor)
{
    if (rd8(actor_strike_recharge + actor) != 0) {
        return ActorScriptAdvance2(actor);
    }
    wr8(actor_strike_charge + actor, operand(actor));
    return order(actor, STRIKE, 2);
}

/*
 * @routine C1:1DAA ActorScriptOrder3
 * WHAT IT DOES: Script command $EC. Gives the actor order 3.
 * HOW: Stores the order's number.
 * WAITS: no.
 * Entry: the actor's record. Exit: 0, the actor has something to do and the script rests.
 */
u16 ActorScriptOrder3(u16 actor)
{
    return order(actor, 3, 1);
}

/*
 * @routine C1:1DB4 ActorScriptOrder7
 * WHAT IT DOES: Script command $F4. Gives the actor order 7, which ends what order 6 began.
 * HOW: Only if order 6 was given before, by bit 0 of the script's flags, which is cleared;
 * else the command is stepped over.
 * WAITS: no.
 * Entry: the actor's record. Exit: 0 if the order was given and the script rests, $FFFF if
 * it goes on.
 */
u16 ActorScriptOrder7(u16 actor)
{
    u8 flags = rd8(actor_script_flags + actor);

    if (!(flags & SIXTH_GIVEN)) {
        return ActorScriptAdvance1(actor);
    }
    wr8(actor_script_flags + actor, (u8)(flags & ~SIXTH_GIVEN));
    return order(actor, 7, 1);
}

/*
 * @routine C1:1DCD ActorScriptOrder6
 * WHAT IT DOES: Script command $F3. Gives the actor order 6.
 * HOW: Only if the actor's byte in the list at $CC7D, the charge set for each hero, is not
 * 0 and the order was not given already; else the command is stepped over. Bit 0 of the
 * script's flags keeps that it was given.
 * WAITS: no.
 * Entry: the actor's record. Exit: 0 if the order was given and the script rests, $FFFF if
 * it goes on.
 */
u16 ActorScriptOrder6(u16 actor)
{
    u16 half = (u16)(actor - RECORDS) >> 1;
    u16 number = W(half, half >> 8);        /* $100 for each record: the bytes change places */

    if (rd8(hero_charge_wanted + number) != 0) {
        u8 flags = rd8(actor_script_flags + actor);
        if (!(flags & SIXTH_GIVEN)) {
            wr8(actor_script_flags + actor, flags | SIXTH_GIVEN);
            return order(actor, 6, 1);
        }
    }
    return ActorScriptAdvance1(actor);
}

/*
 * @routine C1:1DF8 ActorScriptVanish
 * WHAT IT DOES: Script command $EE. Takes the actor away.
 * HOW: Stores the order's number; the code that carries it out marks the record as free.
 * WAITS: no.
 * Entry: the actor's record. Exit: 0, the actor has something to do and the script rests.
 */
u16 ActorScriptVanish(u16 actor)
{
    return order(actor, VANISH, 1);
}

/*
 * @routine C1:1E02 ActorScriptPose
 * WHAT IT DOES: Script command $E2. Has the actor stand still in a pose from the script.
 * HOW: The pose is a byte that goes to $11 of the record when the order is carried out.
 * WAITS: no.
 * Entry: the actor's record. Exit: 0, the actor has something to do and the script rests.
 */
u16 ActorScriptPose(u16 actor)
{
    wr8(actor_order + actor, POSE);
    wr8(actor_order_way + actor, operand(actor));
    return ActorScriptAdvanceStop(2, actor);
}
