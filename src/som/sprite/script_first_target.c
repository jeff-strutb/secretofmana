/* Actor scripts: choosing the actor's first target. */
#include "som.h"

enum { RECORDS = 0xE000, NOBODY = 0xFF };

/* Forgets the first target and takes the one the search finds, if any. */
static u16 take_target(u16 actor, u8 (*search)(u16 actor))
{
    wr8(actor_first_target + actor, NOBODY);
    u8 found = search(actor);
    if (found != NOBODY) {
        wr8(actor_first_target + actor, found);
    }
    return ActorScriptAdvance1(actor);
}

/*
 * @routine C1:131F ActorScriptFirstTargetHeroAt16
 * WHAT IT DOES: Script command $A5. Makes the first hero found up to 16 pixels away the
 * actor's first target.
 * HOW: The place says nobody while the search runs, and still does if nothing is found. The
 * search takes the lowest number, not the nearest.
 * WAITS: no.
 * Entry: the actor's record. Exit: $FFFF, the script goes on with its next command.
 */
u16 ActorScriptFirstTargetHeroAt16(u16 actor)
{
    return take_target(actor, ActorFindHeroAt16);
}

/*
 * @routine C1:1331 ActorScriptFirstTargetHeroAt32
 * WHAT IT DOES: Script command $A8. Makes the first hero found 17 to 32 pixels away the
 * actor's first target.
 * HOW: The place says nobody while the search runs, and still does if nothing is found. The
 * search takes the lowest number, not the nearest.
 * WAITS: no.
 * Entry: the actor's record. Exit: $FFFF, the script goes on with its next command.
 */
u16 ActorScriptFirstTargetHeroAt32(u16 actor)
{
    return take_target(actor, ActorFindHeroAt32);
}

/*
 * @routine C1:1343 ActorScriptFirstTargetHeroAt48
 * WHAT IT DOES: Script command $AB. Makes the first hero found 33 to 48 pixels away the
 * actor's first target.
 * HOW: The place says nobody while the search runs, and still does if nothing is found. The
 * search takes the lowest number, not the nearest.
 * WAITS: no.
 * Entry: the actor's record. Exit: $FFFF, the script goes on with its next command.
 */
u16 ActorScriptFirstTargetHeroAt48(u16 actor)
{
    return take_target(actor, ActorFindHeroAt48);
}

/*
 * @routine C1:1355 ActorScriptFirstTargetHeroAt64
 * WHAT IT DOES: Script command $AE. Makes the first hero found 49 to 64 pixels away the
 * actor's first target.
 * HOW: The place says nobody while the search runs, and still does if nothing is found. The
 * search takes the lowest number, not the nearest.
 * WAITS: no.
 * Entry: the actor's record. Exit: $FFFF, the script goes on with its next command.
 */
u16 ActorScriptFirstTargetHeroAt64(u16 actor)
{
    return take_target(actor, ActorFindHeroAt64);
}

/*
 * @routine C1:1367 ActorScriptFirstTargetHeroBeyond64
 * WHAT IT DOES: Script command $5D. Makes the first hero found more than 64 pixels away the
 * actor's first target.
 * HOW: The place says nobody while the search runs, and still does if nothing is found. The
 * search takes the lowest number, not the nearest.
 * WAITS: no.
 * Entry: the actor's record. Exit: $FFFF, the script goes on with its next command.
 */
u16 ActorScriptFirstTargetHeroBeyond64(u16 actor)
{
    return take_target(actor, ActorFindHeroBeyond64);
}

/*
 * @routine C1:1379 ActorScriptFirstTargetHeroWithin32
 * WHAT IT DOES: Script command $B1. Makes the first hero found within 32 pixels the actor's
 * first target.
 * HOW: The place says nobody while the search runs, and still does if nothing is found. The
 * search takes the lowest number, not the nearest.
 * WAITS: no.
 * Entry: the actor's record. Exit: $FFFF, the script goes on with its next command.
 */
u16 ActorScriptFirstTargetHeroWithin32(u16 actor)
{
    return take_target(actor, ActorFindHeroWithin32);
}

/*
 * @routine C1:138B ActorScriptFirstTargetHeroWithin48
 * WHAT IT DOES: Script command $B4. Makes the first hero found within 48 pixels the actor's
 * first target.
 * HOW: The place says nobody while the search runs, and still does if nothing is found. The
 * search takes the lowest number, not the nearest.
 * WAITS: no.
 * Entry: the actor's record. Exit: $FFFF, the script goes on with its next command.
 */
u16 ActorScriptFirstTargetHeroWithin48(u16 actor)
{
    return take_target(actor, ActorFindHeroWithin48);
}

/*
 * @routine C1:139D ActorScriptFirstTargetHeroWithin64
 * WHAT IT DOES: Script command $B7. Makes the first hero found within 64 pixels the actor's
 * first target.
 * HOW: The place says nobody while the search runs, and still does if nothing is found. The
 * search takes the lowest number, not the nearest.
 * WAITS: no.
 * Entry: the actor's record. Exit: $FFFF, the script goes on with its next command.
 */
u16 ActorScriptFirstTargetHeroWithin64(u16 actor)
{
    return take_target(actor, ActorFindHeroWithin64);
}

/*
 * @routine C1:13AF ActorScriptFirstTargetEnemyAt16
 * WHAT IT DOES: Script command $A6. Makes the first enemy found up to 16 pixels away the
 * actor's first target.
 * HOW: The place says nobody while the search runs, and still does if nothing is found. The
 * search takes the lowest number, not the nearest.
 * WAITS: no.
 * Entry: the actor's record. Exit: $FFFF, the script goes on with its next command.
 */
u16 ActorScriptFirstTargetEnemyAt16(u16 actor)
{
    return take_target(actor, ActorFindMonsterAt16);
}

/*
 * @routine C1:13C1 ActorScriptFirstTargetEnemyAt32
 * WHAT IT DOES: Script command $A9. Makes the first enemy found 17 to 32 pixels away the
 * actor's first target.
 * HOW: The place says nobody while the search runs, and still does if nothing is found. The
 * search takes the lowest number, not the nearest.
 * WAITS: no.
 * Entry: the actor's record. Exit: $FFFF, the script goes on with its next command.
 */
u16 ActorScriptFirstTargetEnemyAt32(u16 actor)
{
    return take_target(actor, ActorFindMonsterAt32);
}

/*
 * @routine C1:13D3 ActorScriptFirstTargetEnemyAt48
 * WHAT IT DOES: Script command $AC. Makes the first enemy found 33 to 48 pixels away the
 * actor's first target.
 * HOW: The place says nobody while the search runs, and still does if nothing is found. The
 * search takes the lowest number, not the nearest.
 * WAITS: no.
 * Entry: the actor's record. Exit: $FFFF, the script goes on with its next command.
 */
u16 ActorScriptFirstTargetEnemyAt48(u16 actor)
{
    return take_target(actor, ActorFindMonsterAt48);
}

/*
 * @routine C1:13E5 ActorScriptFirstTargetEnemyAt64
 * WHAT IT DOES: Script command $AF. Makes the first enemy found 49 to 64 pixels away the
 * actor's first target.
 * HOW: The place says nobody while the search runs, and still does if nothing is found. The
 * search takes the lowest number, not the nearest.
 * WAITS: no.
 * Entry: the actor's record. Exit: $FFFF, the script goes on with its next command.
 */
u16 ActorScriptFirstTargetEnemyAt64(u16 actor)
{
    return take_target(actor, ActorFindMonsterAt64);
}

/*
 * @routine C1:13F7 ActorScriptFirstTargetEnemyWithin32
 * WHAT IT DOES: Script command $B2. Makes the first enemy found within 32 pixels the
 * actor's first target.
 * HOW: The place says nobody while the search runs, and still does if nothing is found. The
 * search takes the lowest number, not the nearest.
 * WAITS: no.
 * Entry: the actor's record. Exit: $FFFF, the script goes on with its next command.
 */
u16 ActorScriptFirstTargetEnemyWithin32(u16 actor)
{
    return take_target(actor, ActorFindMonsterWithin32);
}

/*
 * @routine C1:1409 ActorScriptFirstTargetEnemyWithin48
 * WHAT IT DOES: Script command $B5. Makes the first enemy found within 48 pixels the
 * actor's first target.
 * HOW: The place says nobody while the search runs, and still does if nothing is found. The
 * search takes the lowest number, not the nearest.
 * WAITS: no.
 * Entry: the actor's record. Exit: $FFFF, the script goes on with its next command.
 */
u16 ActorScriptFirstTargetEnemyWithin48(u16 actor)
{
    return take_target(actor, ActorFindMonsterWithin48);
}

/*
 * @routine C1:141B ActorScriptFirstTargetEnemyWithin64
 * WHAT IT DOES: Script command $B8. Makes the first enemy found within 64 pixels the
 * actor's first target.
 * HOW: The place says nobody while the search runs, and still does if nothing is found. The
 * search takes the lowest number, not the nearest.
 * WAITS: no.
 * Entry: the actor's record. Exit: $FFFF, the script goes on with its next command.
 */
u16 ActorScriptFirstTargetEnemyWithin64(u16 actor)
{
    return take_target(actor, ActorFindMonsterWithin64);
}

/*
 * @routine C1:142D ActorScriptFirstTargetPersonAt16
 * WHAT IT DOES: Script command $A7. Makes the first person found up to 16 pixels away the
 * actor's first target.
 * HOW: The place says nobody while the search runs, and still does if nothing is found. The
 * search takes the lowest number, not the nearest.
 * WAITS: no.
 * Entry: the actor's record. Exit: $FFFF, the script goes on with its next command.
 */
u16 ActorScriptFirstTargetPersonAt16(u16 actor)
{
    return take_target(actor, ActorFindBystanderAt16);
}

/*
 * @routine C1:143F ActorScriptFirstTargetPersonAt32
 * WHAT IT DOES: Script command $AA. Makes the first person found 17 to 32 pixels away the
 * actor's first target.
 * HOW: The place says nobody while the search runs, and still does if nothing is found. The
 * search takes the lowest number, not the nearest.
 * WAITS: no.
 * Entry: the actor's record. Exit: $FFFF, the script goes on with its next command.
 */
u16 ActorScriptFirstTargetPersonAt32(u16 actor)
{
    return take_target(actor, ActorFindBystanderAt32);
}

/*
 * @routine C1:1451 ActorScriptFirstTargetPersonAt48
 * WHAT IT DOES: Script command $AD. Makes the first person found 33 to 48 pixels away the
 * actor's first target.
 * HOW: The place says nobody while the search runs, and still does if nothing is found. The
 * search takes the lowest number, not the nearest.
 * WAITS: no.
 * Entry: the actor's record. Exit: $FFFF, the script goes on with its next command.
 */
u16 ActorScriptFirstTargetPersonAt48(u16 actor)
{
    return take_target(actor, ActorFindBystanderAt48);
}

/*
 * @routine C1:1463 ActorScriptFirstTargetPersonAt64
 * WHAT IT DOES: Script command $B0. Makes the first person found 49 to 64 pixels away the
 * actor's first target.
 * HOW: The place says nobody while the search runs, and still does if nothing is found. The
 * search takes the lowest number, not the nearest.
 * WAITS: no.
 * Entry: the actor's record. Exit: $FFFF, the script goes on with its next command.
 */
u16 ActorScriptFirstTargetPersonAt64(u16 actor)
{
    return take_target(actor, ActorScriptFindPersonAt64);
}

/*
 * @routine C1:1475 ActorScriptFirstTargetPersonWithin32
 * WHAT IT DOES: Script command $B3. Makes the first person found within 32 pixels the
 * actor's first target.
 * HOW: The place says nobody while the search runs, and still does if nothing is found. The
 * search takes the lowest number, not the nearest.
 * WAITS: no.
 * Entry: the actor's record. Exit: $FFFF, the script goes on with its next command.
 */
u16 ActorScriptFirstTargetPersonWithin32(u16 actor)
{
    return take_target(actor, ActorScriptFindPersonWithin32);
}

/*
 * @routine C1:1487 ActorScriptFirstTargetPersonWithin48
 * WHAT IT DOES: Script command $B6. Makes the first person found within 48 pixels the
 * actor's first target.
 * HOW: The place says nobody while the search runs, and still does if nothing is found. The
 * search takes the lowest number, not the nearest.
 * WAITS: no.
 * Entry: the actor's record. Exit: $FFFF, the script goes on with its next command.
 */
u16 ActorScriptFirstTargetPersonWithin48(u16 actor)
{
    return take_target(actor, ActorScriptFindPersonWithin48);
}

/*
 * @routine C1:1499 ActorScriptFirstTargetPersonWithin64
 * WHAT IT DOES: Script command $B9. Makes the first person found within 64 pixels the
 * actor's first target.
 * HOW: The place says nobody while the search runs, and still does if nothing is found. The
 * search takes the lowest number, not the nearest.
 * WAITS: no.
 * Entry: the actor's record. Exit: $FFFF, the script goes on with its next command.
 */
u16 ActorScriptFirstTargetPersonWithin64(u16 actor)
{
    return take_target(actor, ActorScriptFindPersonWithin64);
}

/*
 * @routine C1:14AB ActorScriptFirstTargetSelf
 * WHAT IT DOES: Script command $A4. Makes the actor its own first target.
 * HOW: An actor's number is its place among the records, which are $200 bytes each from
 * $E000 on.
 * WAITS: no.
 * Entry: the actor's record. Exit: $FFFF, the script goes on with its next command.
 */
u16 ActorScriptFirstTargetSelf(u16 actor)
{
    u8 number = (u8)(HI((u16)(actor - RECORDS)) >> 1);

    wr8(actor_first_target + actor, number);
    return ActorScriptAdvance1(actor);
}

/*
 * @routine C1:14BC ActorScriptFirstTargetCopy
 * WHAT IT DOES: Script command $A1. Makes the second target the first target too.
 * HOW: Copies the number.
 * WAITS: no.
 * Entry: the actor's record. Exit: $FFFF, the script goes on with its next command.
 */
u16 ActorScriptFirstTargetCopy(u16 actor)
{
    wr8(actor_first_target + actor, rd8(actor_second_target + actor));
    return ActorScriptAdvance1(actor);
}

/*
 * @routine C1:14C5 ActorScriptFirstTargetNone
 * WHAT IT DOES: Script command $A0. Forgets the first target.
 * HOW: The number $FF stands for nobody.
 * WAITS: no.
 * Entry: the actor's record. Exit: $FFFF, the script goes on with its next command.
 */
u16 ActorScriptFirstTargetNone(u16 actor)
{
    wr8(actor_first_target + actor, NOBODY);
    return ActorScriptAdvance1(actor);
}
