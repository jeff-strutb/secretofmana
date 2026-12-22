/* Actor scripts: casting a spell. */
#include "som.h"

enum { HERO_RECORDS = 0xE000, ENEMY_RECORDS = 0xE600, SIDE = 3 };   /* three heroes, three enemies */
enum { CAST = 0x44 };                   /* an order, at $0140 of the record */
enum { CANNOT_CAST = 0x80 };            /* a state, at $0190 */
enum { SPELL_LENGTH = 3 };              /* the command's bytes */

/* The order to cast, with the two bytes after the command: the pose and the spell. */
static void order_spell(u16 actor)
{
    wr8(actor_order + actor, CAST);
    u16 at = rd16(actor_script_pos + actor);
    wr8(actor_order_way + actor, rd8(actor_script_byte_1 + at));
    wr8(actor_spell + actor, rd8(actor_script_byte_2 + at));
}

/*
 * @routine C1:1E16 ActorScriptStartSpell
 * WHAT IT DOES: Starts the spell written in an actor's record.
 * HOW: A door to the routine in bank C0, with the data bank set for it. The actor is both
 * the caster and the second record the routine is given.
 * WAITS: no.
 * Entry: the actor's record. Exit: nothing.
 */
void ActorScriptStartSpell(u16 actor)
{
    (void)StatusDoorPairHit(actor, actor, 0);     /* it only saves the direct page it is given */
}

/*
 * @routine C1:1E2C ActorScriptSpellPaid
 * WHAT IT DOES: Tells whether an actor has the magic points for the spell the script names.
 * HOW: The spell's number is the second byte after the command; the spells' records are 64
 * bytes each and the cost lies in them.
 * WAITS: no.
 * Entry: the actor's record. Exit: true if the points are enough.
 */
bool ActorScriptSpellPaid(u16 actor)
{
    u8 spell = rd8(actor_script_byte_2 + rd16(actor_script_pos + actor));
    u16 record = (u16)(spell * 64);
    u8 points = rd8(actor_magic_points + actor);
    u8 cost = rd8(spell_record_cost + record);

    return points >= cost;
}

/*
 * @routine C1:1E47 ActorScriptCastOnSecond
 * WHAT IT DOES: Script command $E9. Has the actor cast a spell from the script on its
 * second target.
 * HOW: Needs a target on the screen and the magic points, bit 7 of $0190 clear and $0060
 * not $E0. If anything is missing the actor walks a little the way it faces instead.
 * WAITS: no.
 * Entry: the actor's record. Exit: 0, the actor has something to do and the script rests.
 */
u16 ActorScriptCastOnSecond(u16 actor)
{
    struct r_x16_z target = ActorTargetSecond(0, actor);

    if (target.z && ActorScriptSpellPaid(actor) && !(rd8(actor_condition + actor) & CANNOT_CAST)
        && rd8(actor_effect + actor) != 0xE0) {
        order_spell(actor);
        wr8(cast_spell_spirit + actor, 0);
        u8 number = rd8(actor_second_target + actor);
        wr8(actor_spell_target_1 + actor, (u8)(number + 1));
        wr8(actor_spell_target_2 + actor, 0);
        wr8(actor_spell_target_3 + actor, 0);
        wr8(actor_spell_target_count + actor, 1);
        ActorScriptStartSpell(actor);
    } else {
        ActorScriptWalkAhead(actor);
    }
    return ActorScriptAdvanceStop(SPELL_LENGTH, actor);
}

/*
 * @routine C1:1E98 ActorScriptCastOnSide
 * WHAT IT DOES: Script command $EA. Has the actor cast a spell from the script on the whole
 * side its second target is on, heroes or enemies.
 * HOW: Fills the list of up to three targets, each a number from 1 on, and counts them.
 * Original bugs: bit 7 of $0190 and $E0 at $0060, which forbid casting, are looked at only
 * when the magic points are too few, and if neither is there the spell is cast all the
 * same; the loops never go on to the next record, so the first record of the side decides
 * for all three; and once a target is listed the test that leaves out the caster is given
 * the caster's record plus the number listed. With nobody listed the actor walks a little
 * the way it faces instead.
 * WAITS: no.
 * Entry: the actor's record. Exit: 0, the actor has something to do and the script rests.
 */
u16 ActorScriptCastOnSide(u16 actor)
{
    bool may_cast = ActorScriptSpellPaid(actor)
        || (rd8(actor_effect + actor) != 0xE0 && !(rd8(actor_condition + actor) & CANNOT_CAST));

    if (may_cast) {
        wr8(actor_spell_target_count + actor, 0);
        wr8(cast_spell_spirit + actor, 0);
        wr8(actor_spell_target_1 + actor, 0);
        wr8(actor_spell_target_2 + actor, 0);
        wr8(actor_spell_target_3 + actor, 0);

        u16 slot = actor;
        if (rd8(actor_second_target + actor) >= SIDE) {
            for (u8 left = SIDE; left > 0; left--) {
                if (!ActorIsNoMonsterTarget(ENEMY_RECORDS, slot)) {      /* no carry: it is an enemy that will do */
                    wr8(actor_spell_target_1 + slot, (u8)(2 * SIDE + 1 - left));
                    slot++;
                }
            }
        } else {
            for (u8 left = SIDE; left > 0; left--) {
                if (ActorIsTarget(HERO_RECORDS, slot)) {
                    wr8(actor_spell_target_1 + slot, (u8)(SIDE + 1 - left));
                    slot++;
                }
            }
        }

        if (rd8(actor_spell_target_1 + actor) != 0) {
            inc8(actor_spell_target_count + actor);
            if (rd8(actor_spell_target_2 + actor) != 0) {
                inc8(actor_spell_target_count + actor);
                if (rd8(actor_spell_target_3 + actor) != 0) {
                    inc8(actor_spell_target_count + actor);
                }
            }
            order_spell(actor);
            ActorScriptStartSpell(actor);
            return ActorScriptAdvanceStop(SPELL_LENGTH, actor);
        }
    }
    ActorScriptWalkAhead(actor);
    return ActorScriptAdvanceStop(SPELL_LENGTH, actor);
}
