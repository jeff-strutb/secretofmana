/* Actor scripts: is somebody straight ahead, behind or beside? */
#include "som.h"

enum {
    HEROES = 0xE000, HERO_COUNT = 3,
    MONSTERS_AMISS = 0xE006, MONSTER_COUNT = 3,
    ALL_ACTORS = 0xE000, ACTOR_COUNT = 12,
    RECORD_SIZE = 0x200,
    NOBODY = 0xFF
};

/* What the high byte of a direction must not have: 16 dots or more off the line, or a main
   direction of the other sort. */
enum { NOT_ALONG = 0xF3, NOT_ACROSS = 0xFC };

static bool in_line(u16 other, u16 self, u8 off_line)
{
    return (HI(ActorDirectionTo(other, self)) & off_line) == 0;
}

static u8 hero_in_line(u16 self, u8 off_line)
{
    u16 other = HEROES;

    for (int left = HERO_COUNT; left > 0; left--) {
        if (ActorIsTarget(other, self) && in_line(other, self, off_line)) {
            return ActorNumber(other);
        }
        other = (u16)(other + RECORD_SIZE);
    }
    return NOBODY;
}

static u8 monster_in_line(u16 self, u8 off_line)
{
    u16 other = MONSTERS_AMISS;

    for (int left = MONSTER_COUNT; left > 0; left--) {
        if (!ActorIsNoMonsterTarget(other, self) && in_line(other, self, off_line)) {
            return ActorNumber(other);
        }
        other = (u16)(other + RECORD_SIZE);
    }
    return NOBODY;
}

static u8 bystander_in_line(u16 self, u8 off_line)
{
    u16 other = ALL_ACTORS;

    for (int left = ACTOR_COUNT; left > 0; left--) {
        if (ActorIsBystanderTarget(other, self) && in_line(other, self, off_line)) {
            return ActorNumber(other);
        }
        other = (u16)(other + RECORD_SIZE);
    }
    return NOBODY;
}

/* Jumps when nobody was found, goes on behind the order when somebody was. */
static u16 jump_if_nobody(u16 self, u8 found)
{
    if (found == NOBODY) {
        return ActorScriptJumpAt1(self);
    }
    return ActorScriptSkipJumpAt1(self);
}

/*
 * @routine C1:06C5 ActorFindHeroAlong
 * WHAT IT DOES: Looks for a hero straight above or below an actor.
 * HOW: The first of the three whose main direction is up or down and who is less than 16
 * dots off to the side.
 * WAITS: no.
 * Entry: the actor. Exit: the hero's number, $FF for nobody.
 */
u8 ActorFindHeroAlong(u16 self)
{
    return hero_in_line(self, NOT_ALONG);
}

/*
 * @routine C1:06FD ActorScriptIfHeroAlong
 * WHAT IT DOES: Script order 99: goes on when a hero is straight above or below.
 * HOW: Jumps by the distance behind the order when nobody is.
 * WAITS: no.
 * Entry: the actor. Exit: $FFFF, go on.
 */
u16 ActorScriptIfHeroAlong(u16 self)
{
    return jump_if_nobody(self, ActorFindHeroAlong(self));
}

/*
 * @routine C1:070D ActorFindHeroAcross
 * WHAT IT DOES: Looks for a hero straight to the left or right of an actor.
 * HOW: The first of the three whose main direction is left or right and who is less than 16
 * dots off up or down.
 * WAITS: no.
 * Entry: the actor. Exit: the hero's number, $FF for nobody.
 */
u8 ActorFindHeroAcross(u16 self)
{
    return hero_in_line(self, NOT_ACROSS);
}

/*
 * @routine C1:0745 ActorScriptIfHeroAcross
 * WHAT IT DOES: Script order 108: goes on when a hero is straight to the left or right.
 * HOW: Jumps by the distance behind the order when nobody is.
 * WAITS: no.
 * Entry: the actor. Exit: $FFFF, go on.
 */
u16 ActorScriptIfHeroAcross(u16 self)
{
    return jump_if_nobody(self, ActorFindHeroAcross(self));
}

/*
 * @routine C1:0755 ActorFindMonsterAlong
 * WHAT IT DOES: Is meant to look for a monster straight above or below an actor.
 * HOW: As the search for heroes, but it looks at $E006 and on, where the monsters' records
 * start at $E600: an original slip. It reads every place six bytes off, in the heroes'
 * records.
 * WAITS: no.
 * Entry: the actor. Exit: the number found, $FF for nobody.
 */
u8 ActorFindMonsterAlong(u16 self)
{
    return monster_in_line(self, NOT_ALONG);
}

/*
 * @routine C1:078D ActorScriptIfMonsterAlong
 * WHAT IT DOES: Script order 100: goes on when a monster is straight above or below.
 * HOW: Jumps by the distance behind the order when the search, which is amiss, finds nobody.
 * WAITS: no.
 * Entry: the actor. Exit: $FFFF, go on.
 */
u16 ActorScriptIfMonsterAlong(u16 self)
{
    return jump_if_nobody(self, ActorFindMonsterAlong(self));
}

/*
 * @routine C1:079D ActorFindMonsterAcross
 * WHAT IT DOES: Is meant to look for a monster straight to the left or right of an actor.
 * HOW: Has the same original slip as the search up and down: it looks at $E006 for $E600.
 * WAITS: no.
 * Entry: the actor. Exit: the number found, $FF for nobody.
 */
u8 ActorFindMonsterAcross(u16 self)
{
    return monster_in_line(self, NOT_ACROSS);
}

/*
 * @routine C1:07D5 ActorScriptIfMonsterAcross
 * WHAT IT DOES: Script order 109: goes on when a monster is straight to the left or right.
 * HOW: Jumps by the distance behind the order when the search, which is amiss, finds nobody.
 * WAITS: no.
 * Entry: the actor. Exit: $FFFF, go on.
 */
u16 ActorScriptIfMonsterAcross(u16 self)
{
    return jump_if_nobody(self, ActorFindMonsterAcross(self));
}

/*
 * @routine C1:07E5 ActorFindBystanderAlong
 * WHAT IT DOES: Looks for somebody neither hero nor monster straight above or below an actor.
 * HOW: Goes through all twelve records, as the search for heroes does through three.
 * WAITS: no.
 * Entry: the actor. Exit: the number found, $FF for nobody.
 */
u8 ActorFindBystanderAlong(u16 self)
{
    return bystander_in_line(self, NOT_ALONG);
}

/*
 * @routine C1:081D ActorScriptIfBystanderAlong
 * WHAT IT DOES: Script order 101: goes on when a bystander is straight above or below.
 * HOW: Jumps by the distance behind the order when nobody is.
 * WAITS: no.
 * Entry: the actor. Exit: $FFFF, go on.
 */
u16 ActorScriptIfBystanderAlong(u16 self)
{
    return jump_if_nobody(self, ActorFindBystanderAlong(self));
}

/*
 * @routine C1:082D ActorFindBystanderAcross
 * WHAT IT DOES: Looks for somebody neither hero nor monster straight to the left or right of
 * an actor.
 * HOW: Goes through all twelve records, as the search for heroes does through three.
 * WAITS: no.
 * Entry: the actor. Exit: the number found, $FF for nobody.
 */
u8 ActorFindBystanderAcross(u16 self)
{
    return bystander_in_line(self, NOT_ACROSS);
}

/*
 * @routine C1:0865 ActorScriptIfBystanderAcross
 * WHAT IT DOES: Script order 110: goes on when a bystander is straight to the left or right.
 * HOW: Jumps by the distance behind the order when nobody is.
 * WAITS: no.
 * Entry: the actor. Exit: $FFFF, go on.
 */
u16 ActorScriptIfBystanderAcross(u16 self)
{
    return jump_if_nobody(self, ActorFindBystanderAcross(self));
}
