/* What one actor can tell about another: where it is, how far, which way, and
 * whether it can be a target at all.
 *
 * Actor records lie at $7E:E000, $200 bytes apart: first three for the heroes,
 * then those of the others. A direction is a set of bits as on the control
 * pad: 1 right, 2 left, 4 down, 8 up.
 */
#include "som.h"

enum {
    RIGHT = 1, LEFT = 2, DOWN = 4, UP = 8,
    ACROSS = RIGHT | LEFT, ALONG = DOWN | UP,
    RECORDS = 0xE000,
    IN_USE = 1,
    SCREEN_WIDTH = 0x100, SCREEN_HEIGHT = 0xE0,
    NOBODY = 0xFF
};

/* The line on the ground picture where an actor is seen: its place less its height. */
static u16 seen_line(u16 actor)
{
    u16 height = rd16(actor_height + actor) & 0x00FF;
    u16 line = rd16(actor_y + actor);

    return (u16)(line - height);
}

static u16 gap(u16 one, u16 two)
{
    return (u16)(one >= two ? one - two : two - one);
}

static u16 square(u8 side)
{
    wr16(WRMPYA, W(side, side));
    return rd16(RDMPYL);
}

/* How far `to` is from `from` on a round of 256, the shorter way about. `flip` is
   changed in the direction when that way leads back. */
static u16 round_gap(u16 to, u16 from, u8 flip, u8 *direction)
{
    u16 far = gap(to, from);

    if (to < from) {
        *direction ^= flip;
    }
    if (far & 0xFF00) {
        far = (u16)(0x100 - LO(far));
        *direction ^= flip;
    }
    return far;
}

/*
 * @routine C1:032E ActorSeenLineSelf
 * WHAT IT DOES: The line where an actor is seen on the map.
 * HOW: The vertical place less the byte at $45, the height above the ground. A copy of the
 * next routine for the other index register.
 * WAITS: no.
 * Entry: the actor. Exit: the line.
 */
u16 ActorSeenLineSelf(u16 actor)
{
    return seen_line(actor);
}

/*
 * @routine C1:0343 ActorSeenLineOther
 * WHAT IT DOES: The line where an actor is seen on the map.
 * HOW: The vertical place less the byte at $45, the height above the ground.
 * WAITS: no.
 * Entry: the actor. Exit: the line.
 */
u16 ActorSeenLineOther(u16 actor)
{
    return seen_line(actor);
}

/*
 * @routine C1:0358 ActorRangeTo
 * WHAT IT DOES: Says in a few steps how far apart two actors are.
 * HOW: The sum of the squares of both gaps, by the multiplier, against the squares of 16,
 * 32, 48, 64 and 96. Two original oddities: actors 256 or more apart in one direction get
 * the step for 64 instead of the last, and the sum is kept in 16 bits, so that some far
 * ones come out near.
 * WAITS: no.
 * Entry: the other actor, the actor itself. Exit: 1, 2, 4, 8 or $10 for within 16, 32, 48,
 * 64 or 96 dots, $30 for farther.
 */
u8 ActorRangeTo(u16 other, u16 self)
{
    enum {
        WITHIN_16 = 0x01, WITHIN_32 = 0x02, WITHIN_48 = 0x04, WITHIN_64 = 0x08, WITHIN_96 = 0x10,
        FAR = 0x30
    };
    u16 other_x = rd16(actor_x + other);
    u16 self_x = rd16(actor_x + self);
    u16 apart = gap(other_x, self_x);
    u16 squares;
    u16 self_line;
    u16 other_line;

    if (apart & 0xFF00) {
        return WITHIN_64;
    }
    squares = square(LO(apart));
    self_line = ActorSeenLineSelf(self);
    other_line = ActorSeenLineOther(other);
    apart = gap(other_line, self_line);
    if (apart & 0xFF00) {
        return WITHIN_64;
    }
    squares = (u16)(square(LO(apart)) + squares);
    if (squares > 96 * 96) {
        return FAR;
    }
    if (squares > 64 * 64) {
        return WITHIN_96;
    }
    if (squares > 48 * 48) {
        return WITHIN_64;
    }
    if (squares > 32 * 32) {
        return WITHIN_48;
    }
    if (squares > 16 * 16) {
        return WITHIN_32;
    }
    return WITHIN_16;
}

/*
 * @routine C1:0404 ActorDirectionTo
 * WHAT IT DOES: Says which way another actor lies.
 * HOW: Each gap is measured the shorter way about on a round of 256 dots. The larger gap
 * gives the main direction; when three quarters of the difference of the two are less than
 * the smaller gap, the direction counts as slanting and has both bits.
 * WAITS: no.
 * Entry: the other actor, the actor itself. Exit: four half bytes from the top: the smaller
 * gap in steps of 16 dots, the main direction alone, both directions, the direction with
 * the smaller one left out unless it is slanting.
 */
u16 ActorDirectionTo(u16 other, u16 self)
{
    u8 direction = RIGHT | DOWN;
    u16 other_x = rd16(actor_x + other);
    u16 self_x = rd16(actor_x + self);
    u16 across = round_gap(other_x, self_x, ACROSS, &direction);
    u16 self_line = ActorSeenLineSelf(self);
    u16 other_line = ActorSeenLineOther(other);
    u16 along = round_gap(other_line, self_line, ALONG, &direction);
    u16 larger = across;
    u16 smaller = along;
    u8 main_way = ACROSS;
    u8 ways;
    u16 more;

    if (along > across) {
        larger = along;
        smaller = across;
        main_way = ALONG;
    }
    more = (u16)(larger - smaller);
    ways = (u16)((more >> 2) + (more >> 1)) >= smaller ? main_way : ACROSS | ALONG;
    return W((smaller & 0xF0) | (direction & main_way), direction << 4 | (direction & ways));
}

/*
 * @routine C1:04D3 ActorOfPlayer
 * WHAT IT DOES: Finds the hero that a player controls.
 * HOW: The player's byte at $D9 has a bit set for the hero; the highest one counts.
 * WAITS: no.
 * Entry: the player's number. Exit: the hero's record, 0 when the player has none, and a
 * word that is the record too, or $00FF for none.
 */
struct r_a16_x16 ActorOfPlayer(u8 player)
{
    u16 heroes = rd16(player_hero_bits + (player & 3u)) & 7;
    u16 hero = SpriteHighestBit(heroes);
    struct r_a16_x16 out = { hero, 0 };

    if (LO(hero) != NOBODY) {
        out.x = (u16)(RECORDS + ((hero & 3) << 9));
        out.a = out.x;
    }
    return out;
}

/*
 * @routine C1:0502 ActorFacingDirection
 * WHAT IT DOES: The way an actor faces, as control pad bits.
 * HOW: The facing at $10 is 0 up, 1 down, 2 right, and left for the rest.
 * WAITS: no.
 * Entry: the actor. Exit: 8 up, 4 down, 2 left, 1 right.
 */
u8 ActorFacingDirection(u16 actor)
{
    switch (rd8(actor_facing + actor)) {
    case 0:
        return UP;
    case 1:
        return DOWN;
    case 2:
        return RIGHT;
    default:
        return LEFT;
    }
}

/*
 * @routine C1:0526 ActorIsOnScreen
 * WHAT IT DOES: Whether a record holds an actor that is within the screen.
 * HOW: The record is in use, the actor is less than 256 dots across and is seen less than
 * 224 lines down.
 * WAITS: no.
 * Entry: the actor. Exit: true when it is there.
 */
bool ActorIsOnScreen(u16 actor)
{
    if (rd8(record_head + actor) != IN_USE) {
        return false;
    }
    if (rd16(actor_x + actor) >= SCREEN_WIDTH) {
        return false;
    }
    return ActorSeenLineOther(actor) < SCREEN_HEIGHT;
}

/*
 * @routine C1:054A ActorIsTarget
 * WHAT IT DOES: Whether another actor is one that an actor can turn to.
 * HOW: It is in use, not the actor itself, within the screen and has none of the conditions
 * $8460 at $0190.
 * WAITS: no.
 * Entry: the other actor, the actor itself. Exit: true when it can be a target.
 */
bool ActorIsTarget(u16 other, u16 self)
{
    enum { OUT_OF_REACH = 0x8460 };

    if (rd8(record_head + other) != IN_USE) {
        return false;
    }
    if (self == other) {
        return false;
    }
    if (rd16(actor_x + other) >= SCREEN_WIDTH) {
        return false;
    }
    if (ActorSeenLineOther(other) >= SCREEN_HEIGHT) {
        return false;
    }
    return !(rd16(actor_condition + other) & OUT_OF_REACH);
}

/*
 * @routine C1:057E ActorSpareIsMonster
 * WHAT IT DOES: Whether an actor on the screen is a monster; nothing calls it.
 * HOW: Kinds below $80 are monsters. The answer was in the carry flag.
 * WAITS: no.
 * Entry: the actor. Exit: nothing anybody takes.
 */
void ActorSpareIsMonster(u16 actor)
{
    if (ActorIsOnScreen(actor)) {
        (void)rd8(actor_kind + actor);
    }
}

/*
 * @routine C1:058B ActorIsNoMonsterTarget
 * WHAT IT DOES: Whether another actor is to be passed over in a search for monsters.
 * HOW: It is no target at all, or its kind is not below $80.
 * WAITS: no.
 * Entry: the other actor, the actor itself. Exit: true to pass it over.
 */
bool ActorIsNoMonsterTarget(u16 other, u16 self)
{
    if (!ActorIsTarget(other, self)) {
        return true;
    }
    return rd8(actor_kind + other) >= 0x80;
}

/*
 * @routine C1:0598 ActorIsBystanderTarget
 * WHAT IT DOES: Whether another actor is a target that is neither monster nor hero.
 * HOW: Kinds from $83 up; $80 to $82 are the three heroes.
 * WAITS: no.
 * Entry: the other actor, the actor itself. Exit: true when it is one.
 */
bool ActorIsBystanderTarget(u16 other, u16 self)
{
    if (!ActorIsTarget(other, self)) {
        return false;
    }
    return rd8(actor_kind + other) >= 0x83;
}

/* The record of a remembered actor, with whether it is still there to be seen. */
static struct r_x16_z remembered(u8 number, u16 otherwise)
{
    struct r_x16_z out = { otherwise, false };

    if (number != NOBODY) {
        out.x = W((u8)(number << 1) + 0xE0, 0);
        out.z = ActorIsOnScreen(out.x);
    }
    return out;
}

/*
 * @routine C1:05A5 ActorTargetFirst
 * WHAT IT DOES: The first of the two actors that an actor's script remembers.
 * HOW: The number at $01AC, $FF for none, made into a record.
 * WAITS: no.
 * Entry: a word to hand back when there is none, the actor. Exit: the other actor's record,
 * and true when it is on the screen.
 */
struct r_x16_z ActorTargetFirst(u16 otherwise, u16 self)
{
    return remembered(rd8(actor_first_target + self), otherwise);
}

/*
 * @routine C1:05BA ActorTargetSecond
 * WHAT IT DOES: The second of the two actors that an actor's script remembers.
 * HOW: The number at $01AD, $FF for none, made into a record.
 * WAITS: no.
 * Entry: a word to hand back when there is none, the actor. Exit: the other actor's record,
 * and true when it is on the screen.
 */
struct r_x16_z ActorTargetSecond(u16 otherwise, u16 self)
{
    return remembered(rd8(actor_second_target + self), otherwise);
}

/*
 * @routine C1:05CF ActorNumber
 * WHAT IT DOES: An actor's number from its record.
 * HOW: Records are $200 bytes apart from $E000, so the high byte tells it.
 * WAITS: no.
 * Entry: the actor. Exit: 0 for the first record, and so on.
 */
u8 ActorNumber(u16 actor)
{
    return (u8)(HI(actor) - 0xE0) >> 1;
}
