/* Actor scripts: choosing the actor's second target. */
#include "som.h"

enum { RECORDS = 0xE000, NOBODY = 0xFF };

/* Forgets the second target and takes the one the search finds, if any. */
static u16 take_target(u16 actor, u8 (*search)(u16 actor))
{
    wr8(actor_second_target + actor, NOBODY);
    u8 found = search(actor);
    if (found != NOBODY) {
        wr8(actor_second_target + actor, found);
    }
    return ActorScriptAdvance1(actor);
}

/*
 * @routine C1:14CD ActorScriptSecondTargetHeroAt16
 * WHAT IT DOES: Script command $C5. Makes the first hero found up to 16 pixels away the
 * actor's second target.
 * HOW: The place says nobody while the search runs, and still does if nothing is found. The
 * search takes the lowest number, not the nearest.
 * WAITS: no.
 * Entry: the actor's record. Exit: $FFFF, the script goes on with its next command.
 */
u16 ActorScriptSecondTargetHeroAt16(u16 actor)
{
    return take_target(actor, ActorFindHeroAt16);
}

/*
 * @routine C1:14DF ActorScriptSecondTargetHeroAt32
 * WHAT IT DOES: Script command $C8. Makes the first hero found 17 to 32 pixels away the
 * actor's second target.
 * HOW: The place says nobody while the search runs, and still does if nothing is found. The
 * search takes the lowest number, not the nearest.
 * WAITS: no.
 * Entry: the actor's record. Exit: $FFFF, the script goes on with its next command.
 */
u16 ActorScriptSecondTargetHeroAt32(u16 actor)
{
    return take_target(actor, ActorFindHeroAt32);
}

/*
 * @routine C1:14F1 ActorScriptSecondTargetHeroAt48
 * WHAT IT DOES: Script command $CB. Makes the first hero found 33 to 48 pixels away the
 * actor's second target.
 * HOW: The place says nobody while the search runs, and still does if nothing is found. The
 * search takes the lowest number, not the nearest.
 * WAITS: no.
 * Entry: the actor's record. Exit: $FFFF, the script goes on with its next command.
 */
u16 ActorScriptSecondTargetHeroAt48(u16 actor)
{
    return take_target(actor, ActorFindHeroAt48);
}

/*
 * @routine C1:1503 ActorScriptSecondTargetHeroAt64
 * WHAT IT DOES: Script command $CE. Makes the first hero found 49 to 64 pixels away the
 * actor's second target.
 * HOW: The place says nobody while the search runs, and still does if nothing is found. The
 * search takes the lowest number, not the nearest.
 * WAITS: no.
 * Entry: the actor's record. Exit: $FFFF, the script goes on with its next command.
 */
u16 ActorScriptSecondTargetHeroAt64(u16 actor)
{
    return take_target(actor, ActorFindHeroAt64);
}

/*
 * @routine C1:1515 ActorScriptSecondTargetHeroBeyond64
 * WHAT IT DOES: Script command $5E. Makes the first hero found more than 64 pixels away the
 * actor's second target.
 * HOW: The place says nobody while the search runs, and still does if nothing is found. The
 * search takes the lowest number, not the nearest.
 * WAITS: no.
 * Entry: the actor's record. Exit: $FFFF, the script goes on with its next command.
 */
u16 ActorScriptSecondTargetHeroBeyond64(u16 actor)
{
    return take_target(actor, ActorFindHeroBeyond64);
}

/*
 * @routine C1:1527 ActorScriptSecondTargetHeroWithin32
 * WHAT IT DOES: Script command $D1. Makes the first hero found within 32 pixels the actor's
 * second target.
 * HOW: The place says nobody while the search runs, and still does if nothing is found. The
 * search takes the lowest number, not the nearest.
 * WAITS: no.
 * Entry: the actor's record. Exit: $FFFF, the script goes on with its next command.
 */
u16 ActorScriptSecondTargetHeroWithin32(u16 actor)
{
    return take_target(actor, ActorFindHeroWithin32);
}

/*
 * @routine C1:1539 ActorScriptSecondTargetHeroWithin48
 * WHAT IT DOES: Script command $D4. Makes the first hero found within 48 pixels the actor's
 * second target.
 * HOW: The place says nobody while the search runs, and still does if nothing is found. The
 * search takes the lowest number, not the nearest.
 * WAITS: no.
 * Entry: the actor's record. Exit: $FFFF, the script goes on with its next command.
 */
u16 ActorScriptSecondTargetHeroWithin48(u16 actor)
{
    return take_target(actor, ActorFindHeroWithin48);
}

/*
 * @routine C1:154B ActorScriptSecondTargetHeroWithin64
 * WHAT IT DOES: Script command $D7. Makes the first hero found within 64 pixels the actor's
 * second target.
 * HOW: The place says nobody while the search runs, and still does if nothing is found. The
 * search takes the lowest number, not the nearest.
 * WAITS: no.
 * Entry: the actor's record. Exit: $FFFF, the script goes on with its next command.
 */
u16 ActorScriptSecondTargetHeroWithin64(u16 actor)
{
    return take_target(actor, ActorFindHeroWithin64);
}

/*
 * @routine C1:155D ActorScriptSecondTargetEnemyAt16
 * WHAT IT DOES: Script command $C6. Makes the first enemy found up to 16 pixels away the
 * actor's second target.
 * HOW: The place says nobody while the search runs, and still does if nothing is found. The
 * search takes the lowest number, not the nearest.
 * WAITS: no.
 * Entry: the actor's record. Exit: $FFFF, the script goes on with its next command.
 */
u16 ActorScriptSecondTargetEnemyAt16(u16 actor)
{
    return take_target(actor, ActorFindMonsterAt16);
}

/*
 * @routine C1:156F ActorScriptSecondTargetEnemyAt32
 * WHAT IT DOES: Script command $C9. Makes the first enemy found 17 to 32 pixels away the
 * actor's second target.
 * HOW: The place says nobody while the search runs, and still does if nothing is found. The
 * search takes the lowest number, not the nearest.
 * WAITS: no.
 * Entry: the actor's record. Exit: $FFFF, the script goes on with its next command.
 */
u16 ActorScriptSecondTargetEnemyAt32(u16 actor)
{
    return take_target(actor, ActorFindMonsterAt32);
}

/*
 * @routine C1:1581 ActorScriptSecondTargetEnemyAt48
 * WHAT IT DOES: Script command $CC. Makes the first enemy found 33 to 48 pixels away the
 * actor's second target.
 * HOW: The place says nobody while the search runs, and still does if nothing is found. The
 * search takes the lowest number, not the nearest.
 * WAITS: no.
 * Entry: the actor's record. Exit: $FFFF, the script goes on with its next command.
 */
u16 ActorScriptSecondTargetEnemyAt48(u16 actor)
{
    return take_target(actor, ActorFindMonsterAt48);
}

/*
 * @routine C1:1593 ActorScriptSecondTargetEnemyAt64
 * WHAT IT DOES: Script command $CF. Makes the first enemy found 49 to 64 pixels away the
 * actor's second target.
 * HOW: The place says nobody while the search runs, and still does if nothing is found. The
 * search takes the lowest number, not the nearest.
 * WAITS: no.
 * Entry: the actor's record. Exit: $FFFF, the script goes on with its next command.
 */
u16 ActorScriptSecondTargetEnemyAt64(u16 actor)
{
    return take_target(actor, ActorFindMonsterAt64);
}

/*
 * @routine C1:15A5 ActorScriptSecondTargetEnemyWithin32
 * WHAT IT DOES: Script command $D2. Makes the first enemy found within 32 pixels the
 * actor's second target.
 * HOW: The place says nobody while the search runs, and still does if nothing is found. The
 * search takes the lowest number, not the nearest.
 * WAITS: no.
 * Entry: the actor's record. Exit: $FFFF, the script goes on with its next command.
 */
u16 ActorScriptSecondTargetEnemyWithin32(u16 actor)
{
    return take_target(actor, ActorFindMonsterWithin32);
}

/*
 * @routine C1:15B7 ActorScriptSecondTargetEnemyWithin48
 * WHAT IT DOES: Script command $D5. Makes the first enemy found within 48 pixels the
 * actor's second target.
 * HOW: The place says nobody while the search runs, and still does if nothing is found. The
 * search takes the lowest number, not the nearest.
 * WAITS: no.
 * Entry: the actor's record. Exit: $FFFF, the script goes on with its next command.
 */
u16 ActorScriptSecondTargetEnemyWithin48(u16 actor)
{
    return take_target(actor, ActorFindMonsterWithin48);
}

/*
 * @routine C1:15C9 ActorScriptSecondTargetEnemyWithin64
 * WHAT IT DOES: Script command $D8. Makes the first enemy found within 64 pixels the
 * actor's second target.
 * HOW: The place says nobody while the search runs, and still does if nothing is found. The
 * search takes the lowest number, not the nearest.
 * WAITS: no.
 * Entry: the actor's record. Exit: $FFFF, the script goes on with its next command.
 */
u16 ActorScriptSecondTargetEnemyWithin64(u16 actor)
{
    return take_target(actor, ActorFindMonsterWithin64);
}

/*
 * @routine C1:15DB ActorScriptSecondTargetPersonAt16
 * WHAT IT DOES: Script command $C7. Makes the first person found up to 16 pixels away the
 * actor's second target.
 * HOW: The place says nobody while the search runs, and still does if nothing is found. The
 * search takes the lowest number, not the nearest.
 * WAITS: no.
 * Entry: the actor's record. Exit: $FFFF, the script goes on with its next command.
 */
u16 ActorScriptSecondTargetPersonAt16(u16 actor)
{
    return take_target(actor, ActorFindBystanderAt16);
}

/*
 * @routine C1:15ED ActorScriptSecondTargetPersonAt32
 * WHAT IT DOES: Script command $CA. Makes the first person found 17 to 32 pixels away the
 * actor's second target.
 * HOW: The place says nobody while the search runs, and still does if nothing is found. The
 * search takes the lowest number, not the nearest.
 * WAITS: no.
 * Entry: the actor's record. Exit: $FFFF, the script goes on with its next command.
 */
u16 ActorScriptSecondTargetPersonAt32(u16 actor)
{
    return take_target(actor, ActorFindBystanderAt32);
}

/*
 * @routine C1:15FF ActorScriptSecondTargetPersonAt48
 * WHAT IT DOES: Script command $CD. Makes the first person found 33 to 48 pixels away the
 * actor's second target.
 * HOW: The place says nobody while the search runs, and still does if nothing is found. The
 * search takes the lowest number, not the nearest.
 * WAITS: no.
 * Entry: the actor's record. Exit: $FFFF, the script goes on with its next command.
 */
u16 ActorScriptSecondTargetPersonAt48(u16 actor)
{
    return take_target(actor, ActorFindBystanderAt48);
}

/*
 * @routine C1:1611 ActorScriptSecondTargetPersonAt64
 * WHAT IT DOES: Script command $D0. Makes the first person found 49 to 64 pixels away the
 * actor's second target.
 * HOW: The place says nobody while the search runs, and still does if nothing is found. The
 * search takes the lowest number, not the nearest.
 * WAITS: no.
 * Entry: the actor's record. Exit: $FFFF, the script goes on with its next command.
 */
u16 ActorScriptSecondTargetPersonAt64(u16 actor)
{
    return take_target(actor, ActorScriptFindPersonAt64);
}

/*
 * @routine C1:1623 ActorScriptSecondTargetPersonWithin32
 * WHAT IT DOES: Script command $D3. Makes the first person found within 32 pixels the
 * actor's second target.
 * HOW: The place says nobody while the search runs, and still does if nothing is found. The
 * search takes the lowest number, not the nearest.
 * WAITS: no.
 * Entry: the actor's record. Exit: $FFFF, the script goes on with its next command.
 */
u16 ActorScriptSecondTargetPersonWithin32(u16 actor)
{
    return take_target(actor, ActorScriptFindPersonWithin32);
}

/*
 * @routine C1:1635 ActorScriptSecondTargetSelf
 * WHAT IT DOES: Script command $C4. Makes the actor its own second target.
 * HOW: An actor's number is its place among the records, which are $200 bytes each from
 * $E000 on.
 * WAITS: no.
 * Entry: the actor's record. Exit: $FFFF, the script goes on with its next command.
 */
u16 ActorScriptSecondTargetSelf(u16 actor)
{
    u8 number = (u8)(HI((u16)(actor - RECORDS)) >> 1);

    wr8(actor_second_target + actor, number);
    return ActorScriptAdvance1(actor);
}

/*
 * @routine C1:1646 ActorScriptSecondTargetCopy
 * WHAT IT DOES: Script command $C1. Makes the first target the second target too.
 * HOW: Copies the number.
 * WAITS: no.
 * Entry: the actor's record. Exit: $FFFF, the script goes on with its next command.
 */
u16 ActorScriptSecondTargetCopy(u16 actor)
{
    wr8(actor_second_target + actor, rd8(actor_first_target + actor));
    return ActorScriptAdvance1(actor);
}

/*
 * @routine C1:164F ActorScriptSecondTargetNone
 * WHAT IT DOES: Script command $C0. Forgets the second target.
 * HOW: The number $FF stands for nobody.
 * WAITS: no.
 * Entry: the actor's record. Exit: $FFFF, the script goes on with its next command.
 */
u16 ActorScriptSecondTargetNone(u16 actor)
{
    wr8(actor_second_target + actor, NOBODY);
    return ActorScriptAdvance1(actor);
}
