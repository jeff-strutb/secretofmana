/* Actor scripts: is there a fight, and how far away are the heroes the players lead? */
#include "som.h"

enum { ENEMY_RECORDS = 0xE600, RECORD_SIZE = 0x200, ENEMIES = 3 };
enum { BEYOND_96 = 0x20 };              /* the bit only the outermost distance has */

/* An enemy other than the actor is on the screen and can be a target. */
static bool enemy_near_by(u16 actor)
{
    u16 enemy = ENEMY_RECORDS;

    for (int left = ENEMIES; left > 0; left--) {
        if (!ActorIsNoMonsterTarget(enemy, actor)) {     /* no carry: it is an enemy that will do */
            return true;
        }
        enemy = (u16)(enemy + RECORD_SIZE);
    }
    return false;
}

/*
 * @routine C1:1CB0 ActorScriptIfPlayerFarOrCalm
 * WHAT IT DOES: Script command $62. Goes on if there is no enemy on the screen, or if a
 * hero a player leads is more than 96 pixels away from the actor. Else jumps.
 * HOW: Looks for an enemy in the three enemy records first, then through the three
 * controllers. A distance of 256 or more along one axis does not count as far: the distance
 * routine calls it 64.
 * WAITS: no.
 * Entry: the actor's record. Exit: $FFFF, the script goes on with its next command.
 */
u16 ActorScriptIfPlayerFarOrCalm(u16 actor)
{
    if (enemy_near_by(actor)) {
        for (u8 player = 0; player < 3; player++) {
            u16 hero = ActorOfPlayer(player).x;
            if (hero != 0 && (ActorRangeTo(hero, actor) & BEYOND_96)) {
                return ActorScriptSkipJumpAt1(actor);
            }
        }
        return ActorScriptJumpAt1(actor);
    }
    return ActorScriptSkipJumpAt1(actor);
}

/*
 * @routine C1:1CFF ActorScriptIfPlayerNearInFight
 * WHAT IT DOES: Script command $F6. Goes on if there is an enemy on the screen and a hero a
 * player leads is within 96 pixels of the actor. Else jumps.
 * HOW: Looks for an enemy in the three enemy records first, then through the three
 * controllers. A distance of 256 or more along one axis counts as near: the distance
 * routine calls it 64.
 * WAITS: no.
 * Entry: the actor's record. Exit: $FFFF, the script goes on with its next command.
 */
u16 ActorScriptIfPlayerNearInFight(u16 actor)
{
    if (enemy_near_by(actor)) {
        for (u8 player = 0; player < 3; player++) {
            u16 hero = ActorOfPlayer(player).x;
            if (hero != 0 && !(ActorRangeTo(hero, actor) & BEYOND_96)) {
                return ActorScriptSkipJumpAt1(actor);
            }
        }
    }
    return ActorScriptJumpAt1(actor);
}
