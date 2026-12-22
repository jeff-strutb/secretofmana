/* Actor scripts: is a hero at some distance? */
#include "som.h"

enum { HEROES = 0xE000, HERO_COUNT = 3, RECORD_SIZE = 0x200, NOBODY = 0xFF };

/* The steps in which ActorRangeTo gives a distance, by its greatest number of dots. */
enum {
    ANY_NEARER = 0x00, UP_TO_16 = 0x01, UP_TO_32 = 0x02, UP_TO_48 = 0x04, UP_TO_64 = 0x08,
    FARTHEST = 0x30
};

/* The number of the first hero whose distance lies between two steps. */
static u8 hero_at_range(u16 self, u8 nearest, u8 farthest)
{
    u16 other = HEROES;

    for (int left = HERO_COUNT; left > 0; left--) {
        if (ActorIsTarget(other, self)) {
            u8 range = ActorRangeTo(other, self);

            if (range >= nearest && range <= farthest) {
                return ActorNumber(other);
            }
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
 * @routine C1:0875 ActorFindHeroAt16
 * WHAT IT DOES: Looks for a hero 16 dots away or less.
 * HOW: The first of the three who can be a target and is at that step of distance.
 * WAITS: no.
 * Entry: the actor. Exit: the hero's number, $FF for nobody.
 */
u8 ActorFindHeroAt16(u16 self)
{
    return hero_at_range(self, UP_TO_16, UP_TO_16);
}

/*
 * @routine C1:08AC ActorScriptIfHeroAt16
 * WHAT IT DOES: Script order 49: goes on when a hero is 16 dots away or less.
 * HOW: Jumps by the distance behind the order when nobody is.
 * WAITS: no.
 * Entry: the actor. Exit: $FFFF, go on.
 */
u16 ActorScriptIfHeroAt16(u16 self)
{
    return jump_if_nobody(self, ActorFindHeroAt16(self));
}

/*
 * @routine C1:08BC ActorFindHeroAt32
 * WHAT IT DOES: Looks for a hero more than 16 and up to 32 dots away.
 * HOW: The first of the three who can be a target and is at that step of distance.
 * WAITS: no.
 * Entry: the actor. Exit: the hero's number, $FF for nobody.
 */
u8 ActorFindHeroAt32(u16 self)
{
    return hero_at_range(self, UP_TO_32, UP_TO_32);
}

/*
 * @routine C1:08F3 ActorScriptIfHeroAt32
 * WHAT IT DOES: Script order 55: goes on when a hero is more than 16 and up to 32 dots away.
 * HOW: Jumps by the distance behind the order when nobody is.
 * WAITS: no.
 * Entry: the actor. Exit: $FFFF, go on.
 */
u16 ActorScriptIfHeroAt32(u16 self)
{
    return jump_if_nobody(self, ActorFindHeroAt32(self));
}

/*
 * @routine C1:0903 ActorFindHeroAt48
 * WHAT IT DOES: Looks for a hero more than 32 and up to 48 dots away.
 * HOW: The first of the three who can be a target and is at that step of distance.
 * WAITS: no.
 * Entry: the actor. Exit: the hero's number, $FF for nobody.
 */
u8 ActorFindHeroAt48(u16 self)
{
    return hero_at_range(self, UP_TO_48, UP_TO_48);
}

/*
 * @routine C1:093A ActorScriptIfHeroAt48
 * WHAT IT DOES: Script order 61: goes on when a hero is more than 32 and up to 48 dots away.
 * HOW: Jumps by the distance behind the order when nobody is.
 * WAITS: no.
 * Entry: the actor. Exit: $FFFF, go on.
 */
u16 ActorScriptIfHeroAt48(u16 self)
{
    return jump_if_nobody(self, ActorFindHeroAt48(self));
}

/*
 * @routine C1:094A ActorFindHeroAt64
 * WHAT IT DOES: Looks for a hero more than 48 and up to 64 dots away.
 * HOW: The first of the three who can be a target and is at that step of distance.
 * WAITS: no.
 * Entry: the actor. Exit: the hero's number, $FF for nobody.
 */
u8 ActorFindHeroAt64(u16 self)
{
    return hero_at_range(self, UP_TO_64, UP_TO_64);
}

/*
 * @routine C1:0981 ActorScriptIfHeroAt64
 * WHAT IT DOES: Script order 67: goes on when a hero is more than 48 and up to 64 dots away.
 * HOW: Jumps by the distance behind the order when nobody is.
 * WAITS: no.
 * Entry: the actor. Exit: $FFFF, go on.
 */
u16 ActorScriptIfHeroAt64(u16 self)
{
    return jump_if_nobody(self, ActorFindHeroAt64(self));
}

/*
 * @routine C1:0991 ActorFindHeroBeyond64
 * WHAT IT DOES: Looks for a hero more than 64 dots away.
 * HOW: The first of the three who can be a target and whose distance has the bit $10, which
 * both the step up to 96 and the last one have.
 * WAITS: no.
 * Entry: the actor. Exit: the hero's number, $FF for nobody.
 */
u8 ActorFindHeroBeyond64(u16 self)
{
    enum { BEYOND_64 = 0x10 };
    u16 other = HEROES;

    for (int left = HERO_COUNT; left > 0; left--) {
        if (ActorIsTarget(other, self) && (ActorRangeTo(other, self) & BEYOND_64)) {
            return ActorNumber(other);
        }
        other = (u16)(other + RECORD_SIZE);
    }
    return NOBODY;
}

/*
 * @routine C1:09C8 ActorFindHeroWithin32
 * WHAT IT DOES: Looks for a hero 32 dots away or less.
 * HOW: The first of the three who can be a target and is at that step of distance or a
 * nearer one.
 * WAITS: no.
 * Entry: the actor. Exit: the hero's number, $FF for nobody.
 */
u8 ActorFindHeroWithin32(u16 self)
{
    return hero_at_range(self, ANY_NEARER, UP_TO_32);
}

/*
 * @routine C1:0A01 ActorScriptIfHeroWithin32
 * WHAT IT DOES: Script order 73: goes on when a hero is 32 dots away or less.
 * HOW: Jumps by the distance behind the order when nobody is.
 * WAITS: no.
 * Entry: the actor. Exit: $FFFF, go on.
 */
u16 ActorScriptIfHeroWithin32(u16 self)
{
    return jump_if_nobody(self, ActorFindHeroWithin32(self));
}

/*
 * @routine C1:0A11 ActorFindHeroWithin48
 * WHAT IT DOES: Looks for a hero 48 dots away or less.
 * HOW: The first of the three who can be a target and is at that step of distance or a
 * nearer one.
 * WAITS: no.
 * Entry: the actor. Exit: the hero's number, $FF for nobody.
 */
u8 ActorFindHeroWithin48(u16 self)
{
    return hero_at_range(self, ANY_NEARER, UP_TO_48);
}

/*
 * @routine C1:0A4A ActorScriptIfHeroWithin48
 * WHAT IT DOES: Script order 78: goes on when a hero is 48 dots away or less.
 * HOW: Jumps by the distance behind the order when nobody is.
 * WAITS: no.
 * Entry: the actor. Exit: $FFFF, go on.
 */
u16 ActorScriptIfHeroWithin48(u16 self)
{
    return jump_if_nobody(self, ActorFindHeroWithin48(self));
}

/*
 * @routine C1:0A5A ActorFindHeroWithin64
 * WHAT IT DOES: Looks for a hero 64 dots away or less.
 * HOW: The first of the three who can be a target and is at that step of distance or a
 * nearer one.
 * WAITS: no.
 * Entry: the actor. Exit: the hero's number, $FF for nobody.
 */
u8 ActorFindHeroWithin64(u16 self)
{
    return hero_at_range(self, ANY_NEARER, UP_TO_64);
}

/*
 * @routine C1:0A93 ActorScriptIfHeroWithin64
 * WHAT IT DOES: Script order 83: goes on when a hero is 64 dots away or less.
 * HOW: Jumps by the distance behind the order when nobody is.
 * WAITS: no.
 * Entry: the actor. Exit: $FFFF, go on.
 */
u16 ActorScriptIfHeroWithin64(u16 self)
{
    return jump_if_nobody(self, ActorFindHeroWithin64(self));
}

/*
 * @routine C1:0AA3 ActorFindHeroAnywhere
 * WHAT IT DOES: Looks for a hero at any distance on the screen.
 * HOW: The first of the three who can be a target; the last step of distance lets all pass.
 * WAITS: no.
 * Entry: the actor. Exit: the hero's number, $FF for nobody.
 */
u8 ActorFindHeroAnywhere(u16 self)
{
    return hero_at_range(self, ANY_NEARER, FARTHEST);
}

/*
 * @routine C1:0ADC ActorScriptIfHeroAnywhere
 * WHAT IT DOES: Script order 88: goes on when there is a hero to turn to.
 * HOW: Jumps by the distance behind the order when there is none.
 * WAITS: no.
 * Entry: the actor. Exit: $FFFF, go on.
 */
u16 ActorScriptIfHeroAnywhere(u16 self)
{
    return jump_if_nobody(self, ActorFindHeroAnywhere(self));
}
