/*
 * script_commands.c: the 256 commands of the actors' scripts, and those about counters, targets and distances.
 * Many are in no script of either version; they are families, and each line of the table is one of a family.
 */
#include "sprite/script_commands.h"

#include "engine/objects.h"
#include "sprite/random_and_bits.h"

/* ---- counters: each 0 to 15. Tests compare with the whole byte in the script, though a counter never comes above 15. ---- */

/*
 * @routine C1:015B ActorScriptCounter1
 * @routine C1:0169 ActorScriptCounter2
 * @routine C1:0179 ActorScriptCounter3
 * @routine C1:0187 ActorScriptCounter4
 * WHAT IT DOES: The counter a command names.
 */
static u8 counter_of(const Actor *a, const ScriptStep *step)
{
    return a->script_counters[step->command->which];
}

/*
 * @routine C1:0197 ActorScriptSetCounter1
 * @routine C1:01AE ActorScriptSetCounter2
 * @routine C1:01C7 ActorScriptSetCounter3
 * @routine C1:01DE ActorScriptSetCounter4
 * WHAT IT DOES: Sets a counter; only the low four bits count.
 */
static void set_counter(Actor *a, int which, int value)
{
    a->script_counters[which] = value & 0x0F;
}

/*
 * @routine C1:0685 ActorScriptJumpCounter1Zero
 * @routine C1:0695 ActorScriptJumpCounter2Zero
 * @routine C1:06A5 ActorScriptJumpCounter3Zero
 * @routine C1:06B5 ActorScriptJumpCounter4Zero
 * WHAT IT DOES: Commands 6 to 9: jump when a counter is 0.
 */
static bool counter_is_set(Actor *a, const ScriptStep *step)
{
    return counter_of(a, step) != 0;
}

/*
 * @routine C1:0645 ActorScriptJumpCounter1Set
 * @routine C1:0655 ActorScriptJumpCounter2Set
 * @routine C1:0665 ActorScriptJumpCounter3Set
 * @routine C1:0675 ActorScriptJumpCounter4Set
 * WHAT IT DOES: Commands 2 to 5: jump when a counter is not 0.
 */
static bool counter_is_zero(Actor *a, const ScriptStep *step)
{
    return counter_of(a, step) == 0;
}

/*
 * @routine C1:1741 ActorScriptIfFirstCounterIs
 * @routine C1:1756 ActorScriptIfSecondCounterIs
 * @routine C1:176B ActorScriptIfThirdCounterIs
 * @routine C1:1780 ActorScriptIfFourthCounterIs
 * WHAT IT DOES: Commands 0x0A to 0x0D: a counter is the number in the script.
 */
static bool counter_is(Actor *a, const ScriptStep *step)
{
    return counter_of(a, step) == step->own[0];
}

/*
 * @routine C1:1795 ActorScriptIfFirstCounterIsNot
 * @routine C1:17AA ActorScriptIfSecondCounterIsNot
 * @routine C1:17BF ActorScriptIfThirdCounterIsNot
 * @routine C1:17D4 ActorScriptIfFourthCounterIsNot
 * WHAT IT DOES: Commands 0x0E to 0x11: it is not.
 */
static bool counter_is_not(Actor *a, const ScriptStep *step)
{
    return counter_of(a, step) != step->own[0];
}

/*
 * @routine C1:17E9 ActorScriptIfFirstCounterAtMost
 * @routine C1:1800 ActorScriptIfSecondCounterAtMost
 * @routine C1:1817 ActorScriptIfThirdCounterAtMost
 * @routine C1:182E ActorScriptIfFourthCounterAtMost
 * WHAT IT DOES: Commands 0x12 to 0x15: it is not above that number.
 */
static bool counter_at_most(Actor *a, const ScriptStep *step)
{
    return counter_of(a, step) <= step->own[0];
}

/*
 * @routine C1:1845 ActorScriptIfFirstCounterAtLeast
 * @routine C1:185A ActorScriptIfSecondCounterAtLeast
 * @routine C1:186F ActorScriptIfThirdCounterAtLeast
 * @routine C1:1884 ActorScriptIfFourthCounterAtLeast
 * WHAT IT DOES: Commands 0x16 to 0x19: it is not below.
 */
static bool counter_at_least(Actor *a, const ScriptStep *step)
{
    return counter_of(a, step) >= step->own[0];
}

/*
 * @routine C1:05DA ActorScriptCounter1Up
 * @routine C1:05E4 ActorScriptCounter2Up
 * @routine C1:05EE ActorScriptCounter3Up
 * @routine C1:05F8 ActorScriptCounter4Up
 * WHAT IT DOES: Commands 0x1A to 0x1D: counts up, after 15 comes 0.
 */
static ScriptEnd count_up(Actor *a, const ScriptStep *step)
{
    set_counter(a, step->command->which, counter_of(a, step) + 1);
    return GO_ON;
}

/*
 * @routine C1:0602 ActorScriptCounter1Down
 * @routine C1:060C ActorScriptCounter2Down
 * @routine C1:0616 ActorScriptCounter3Down
 * @routine C1:0620 ActorScriptCounter4Down
 * WHAT IT DOES: Commands 0x1E to 0x21: counts down, after 0 comes 15.
 */
static ScriptEnd count_down(Actor *a, const ScriptStep *step)
{
    set_counter(a, step->command->which, counter_of(a, step) - 1);
    return GO_ON;
}

/*
 * @routine C1:062A ActorScriptCounter1To2
 * @routine C1:0633 ActorScriptCounter1To3
 * @routine C1:063C ActorScriptCounter1To4
 * WHAT IT DOES: Commands 0x22 to 0x24: gives another counter the value of the first.
 */
static ScriptEnd copy_first_counter(Actor *a, const ScriptStep *step)
{
    set_counter(a, step->command->which, a->script_counters[0]);
    return GO_ON;
}

/*
 * @routine C1:16B8 ActorScriptSetFirstCounter
 * @routine C1:16C7 ActorScriptSetSecondCounter
 * @routine C1:16D6 ActorScriptSetThirdCounter
 * @routine C1:16E5 ActorScriptSetFourthCounter
 * WHAT IT DOES: Commands 0x25 to 0x28: gives a counter the low half of the byte in the script.
 */
static ScriptEnd give_counter(Actor *a, const ScriptStep *step)
{
    set_counter(a, step->command->which, step->own[0]);
    return GO_ON;
}

/*
 * @routine C1:16F4 ActorScriptRollCounter
 * @routine C1:171D ActorScriptRollFirstCounter
 * @routine C1:1726 ActorScriptRollSecondCounter
 * @routine C1:172F ActorScriptRollThirdCounter
 * @routine C1:1738 ActorScriptRollFourthCounter
 * WHAT IT DOES: Commands 0x29 to 0x2C: gives a counter a random number from 0 up to a limit, the limit included.
 * HOW: Rolls 0 to 15 until the number is not above it. A limit of 0 needs no roll.
 */
static ScriptEnd roll_counter(Actor *a, const ScriptStep *step)
{
    u8 limit = step->own[0] & 0x0F;
    u8 roll = 0;

    if (limit != 0) {
        do {
            roll = SpriteRandom() & 0x0F;
        } while (roll > limit);
    }
    set_counter(a, step->command->which, roll);
    return GO_ON;
}

/* ---- where a target is, if it is on the screen; if not, no test holds ---- */

static const Actor *target_of(const Actor *a, const ScriptStep *step)
{
    return step->command->which == 0 ? ActorTargetFirst(a) : ActorTargetSecond(a);
}

/*
 * @routine C1:1195 ActorScriptIfFirstAt16
 * @routine C1:11AA ActorScriptIfFirstAt32
 * @routine C1:11BF ActorScriptIfFirstAt48
 * @routine C1:11D4 ActorScriptIfFirstAt64
 * @routine C1:11E9 ActorScriptIfFirstWithin32
 * @routine C1:1200 ActorScriptIfFirstWithin48
 * @routine C1:1217 ActorScriptIfFirstWithin64
 * @routine C1:122E ActorScriptIfFirstAnywhere
 * @routine C1:1245 ActorScriptIfFirstBeyond64
 * @routine C1:125A ActorScriptIfSecondAnywhere
 * @routine C1:1271 ActorScriptIfSecondBeyond64
 * @routine C1:1286 ActorScriptIfSecondAt16
 * @routine C1:129B ActorScriptIfSecondAt32
 * @routine C1:12B0 ActorScriptIfSecondAt48
 * @routine C1:12C5 ActorScriptIfSecondAt64
 * @routine C1:12DA ActorScriptIfSecondWithin32
 * @routine C1:12F1 ActorScriptIfSecondWithin48
 * @routine C1:1308 ActorScriptIfSecondWithin64
 * WHAT IT DOES: A target is in one of the rings that count.
 */
static bool target_in_range(Actor *a, const ScriptStep *step)
{
    const Actor *target = target_of(a, step);
    ActorRange range;

    if (target == NULL)
        return false;
    range = ActorRangeTo(target, a);
    return range >= step->command->low && range <= step->command->high;
}

enum { LINE_ALONG, LINE_ACROSS };   /* a line up and down, one from side to side */

/*
 * @routine C1:0F71 ActorScriptIfFirstInColumnWithin64
 * @routine C1:0F90 ActorScriptIfFirstInColumnWithin48
 * @routine C1:0FAF ActorScriptIfFirstInColumnAnywhere
 * @routine C1:0FCE ActorScriptIfFirstInRowWithin64
 * @routine C1:0FED ActorScriptIfFirstInRowWithin48
 * @routine C1:100C ActorScriptIfFirstInRowAnywhere
 * @routine C1:102B ActorScriptIfSecondInColumnWithin64
 * @routine C1:104A ActorScriptIfSecondInColumnWithin48
 * @routine C1:1069 ActorScriptIfSecondInColumnAnywhere
 * @routine C1:1088 ActorScriptIfSecondInRowWithin64
 * @routine C1:10A7 ActorScriptIfSecondInRowWithin48
 * @routine C1:10C6 ActorScriptIfSecondInRowAnywhere
 * WHAT IT DOES: Commands 0x66 to 0x6B and 0x6F to 0x74: a target is straight above or below the actor, or straight to its left
 * or right, less than 16 dots off the line, and not farther than the ring that counts.
 */
static bool target_in_line(Actor *a, const ScriptStep *step)
{
    const u8 line = step->command->low == LINE_ALONG ? SIDE_DOWN | SIDE_UP : SIDE_RIGHT | SIDE_LEFT;
    const Actor *target = target_of(a, step);
    ActorDirection direction;

    if (target == NULL)
        return false;
    direction = ActorDirectionTo(target, a);
    return direction.aside == 0 && (direction.main_side & line) != 0 && ActorRangeTo(target, a) <= step->command->high;
}

/*
 * @routine C1:10E5 ActorScriptIfFirstAbove
 * @routine C1:10FB ActorScriptIfFirstBelow
 * @routine C1:1111 ActorScriptIfFirstLeft
 * @routine C1:1127 ActorScriptIfFirstRight
 * @routine C1:113D ActorScriptIfSecondAbove
 * @routine C1:1153 ActorScriptIfSecondBelow
 * @routine C1:1169 ActorScriptIfSecondLeft
 * @routine C1:117F ActorScriptIfSecondRight
 * WHAT IT DOES: Commands 0x75 to 0x7C: a target is mainly to one side of the actor.
 * HOW: The four about the second target all ask whether it is to the left or right, an original mistake.
 */
static bool target_on_side(Actor *a, const ScriptStep *step)
{
    const Actor *target = target_of(a, step);

    return target != NULL && (ActorDirectionTo(target, a).main_side & step->command->low) != 0;
}

/*
 * @routine C1:1899 ActorScriptIfNamedAt16
 * @routine C1:18C4 ActorScriptIfNamedAt32
 * @routine C1:18EF ActorScriptIfNamedAt48
 * @routine C1:191A ActorScriptIfNamedAt64
 * WHAT IT DOES: Commands 0x36, 0x3C, 0x42 and 0x48: the actor whose number is in the script is in play and in one ring.
 */
static bool named_in_range(Actor *a, const ScriptStep *step)
{
    const Actor *other = script_actor(step->own[0]);

    return other->state == ACTOR_IN_PLAY && ActorRangeTo(other, a) == step->command->low;
}

/* ---- searches ---- */

static Actor *search(const Actor *a, const ScriptStep *step)
{
    return ActorFind(a, (ActorGroup)step->command->which, (ActorRange)step->command->low, (ActorRange)step->command->high);
}

/*
 * @routine C1:08AC ActorScriptIfHeroAt16
 * @routine C1:08F3 ActorScriptIfHeroAt32
 * @routine C1:093A ActorScriptIfHeroAt48
 * @routine C1:0981 ActorScriptIfHeroAt64
 * @routine C1:0A01 ActorScriptIfHeroWithin32
 * @routine C1:0A4A ActorScriptIfHeroWithin48
 * @routine C1:0A93 ActorScriptIfHeroWithin64
 * @routine C1:0ADC ActorScriptIfHeroAnywhere
 * @routine C1:0B23 ActorScriptIfMonsterAt16
 * @routine C1:0B6A ActorScriptIfMonsterAt32
 * @routine C1:0BB1 ActorScriptIfMonsterAt48
 * @routine C1:0BF8 ActorScriptIfMonsterAt64
 * @routine C1:0C41 ActorScriptIfMonsterWithin32
 * @routine C1:0C8A ActorScriptIfMonsterWithin48
 * @routine C1:0CD3 ActorScriptIfMonsterWithin64
 * @routine C1:0DB1 ActorScriptIfBystanderAt16
 * @routine C1:0DF8 ActorScriptIfBystanderAt32
 * @routine C1:0E3F ActorScriptIfPersonAt48
 * @routine C1:0E86 ActorScriptIfPersonAt64
 * @routine C1:0ECF ActorScriptIfPersonWithin32
 * @routine C1:0F18 ActorScriptIfPersonWithin48
 * @routine C1:0F61 ActorScriptIfPersonWithin64
 * @routine C1:0E4F ActorScriptFindPersonAt64
 * @routine C1:0E96 ActorScriptFindPersonWithin32
 * @routine C1:0EDF ActorScriptFindPersonWithin48
 * @routine C1:0F28 ActorScriptFindPersonWithin64
 * WHAT IT DOES: There is a hero, a monster or somebody else in one of the rings that count.
 */
static bool somebody_in_range(Actor *a, const ScriptStep *step)
{
    return search(a, step) != NULL;
}

/*
 * @routine C1:06FD ActorScriptIfHeroAlong
 * @routine C1:0745 ActorScriptIfHeroAcross
 * @routine C1:078D ActorScriptIfMonsterAlong
 * @routine C1:07D5 ActorScriptIfMonsterAcross
 * @routine C1:081D ActorScriptIfBystanderAlong
 * @routine C1:0865 ActorScriptIfBystanderAcross
 * WHAT IT DOES: Commands 0x63 to 0x65 and 0x6C to 0x6E: there is one straight above or below, or straight to the left or right.
 */
static bool somebody_in_line(Actor *a, const ScriptStep *step)
{
    return ActorFindInLine(a, (ActorGroup)step->command->which, step->command->low == LINE_ACROSS) != NULL;
}

/*
 * @routine C1:0D63 ActorScriptIfFewMonsters
 * WHAT IT DOES: Command 0xF5: no more monsters are on the screen than the script says.
 */
static bool few_monsters(Actor *a, const ScriptStep *step)
{
    (void)a;
    return ActorCountMonsters() <= step->own[0];
}

static bool enemy_near_by(const Actor *a)
{
    for (int i = HEROES; i < HEROES + ENEMIES; i++) {
        if (ActorIsMonsterTarget(&g.actors[i], a))
            return true;
    }
    return false;
}

/* Whether one of the players' heroes is more than 96 dots away from an actor, or whether one is not. */
static bool player_in_reach(const Actor *a, bool far)
{
    enum { PLAYERS = 3 };

    for (int player = 0; player < PLAYERS; player++) {
        const Actor *hero = ActorOfPlayer(player);

        if (hero != NULL && (ActorRangeTo(hero, a) == RANGE_FAR) == far)
            return true;
    }
    return false;
}

/*
 * @routine C1:1CB0 ActorScriptIfPlayerFarOrCalm
 * WHAT IT DOES: Command 0x62: there is no enemy, or the hero of a player is more than 96 dots away.
 */
static bool player_far_or_calm(Actor *a, const ScriptStep *step)
{
    (void)step;
    return !enemy_near_by(a) || player_in_reach(a, true);
}

/*
 * @routine C1:1CFF ActorScriptIfPlayerNearInFight
 * WHAT IT DOES: Command 0xF6: there is an enemy, and the hero of a player is 96 dots away or less.
 */
static bool player_near_in_fight(Actor *a, const ScriptStep *step)
{
    (void)step;
    return enemy_near_by(a) && player_in_reach(a, false);
}

/* ---- choosing the two targets ---- */

static ScriptEnd take_target(Actor *a, int which, const Actor *found)
{
    a->turn_targets[which] = found != NULL ? (u8)actor_number(found) : ACTOR_NOBODY;
    return GO_ON;
}

/*
 * @routine C1:131F ActorScriptFirstTargetHeroAt16
 * @routine C1:1331 ActorScriptFirstTargetHeroAt32
 * @routine C1:1343 ActorScriptFirstTargetHeroAt48
 * @routine C1:1355 ActorScriptFirstTargetHeroAt64
 * @routine C1:1367 ActorScriptFirstTargetHeroBeyond64
 * @routine C1:1379 ActorScriptFirstTargetHeroWithin32
 * @routine C1:138B ActorScriptFirstTargetHeroWithin48
 * @routine C1:139D ActorScriptFirstTargetHeroWithin64
 * @routine C1:13AF ActorScriptFirstTargetEnemyAt16
 * @routine C1:13C1 ActorScriptFirstTargetEnemyAt32
 * @routine C1:13D3 ActorScriptFirstTargetEnemyAt48
 * @routine C1:13E5 ActorScriptFirstTargetEnemyAt64
 * @routine C1:13F7 ActorScriptFirstTargetEnemyWithin32
 * @routine C1:1409 ActorScriptFirstTargetEnemyWithin48
 * @routine C1:141B ActorScriptFirstTargetEnemyWithin64
 * @routine C1:142D ActorScriptFirstTargetPersonAt16
 * @routine C1:143F ActorScriptFirstTargetPersonAt32
 * @routine C1:1451 ActorScriptFirstTargetPersonAt48
 * @routine C1:1463 ActorScriptFirstTargetPersonAt64
 * @routine C1:1475 ActorScriptFirstTargetPersonWithin32
 * @routine C1:1487 ActorScriptFirstTargetPersonWithin48
 * @routine C1:1499 ActorScriptFirstTargetPersonWithin64
 * WHAT IT DOES: Makes the first hero, enemy or person in the rings that count the first target; without one it is nobody.
 */
static ScriptEnd take_first(Actor *a, const ScriptStep *step)
{
    return take_target(a, 0, search(a, step));
}

/* ---- commands of our own, for "New Game +" ---- */

/* 0x7D: the nearest enemy becomes the first target. */
static ScriptEnd target_nearest(Actor *a, const ScriptStep *step)
{
    Actor *nearest = NULL;

    (void)step;
    for (int i = HEROES; i < HEROES + ENEMIES; i++) {
        Actor *enemy = &g.actors[i];

        if (ActorIsMonsterTarget(enemy, a) && (nearest == NULL || ActorRangeTo(enemy, a) < ActorRangeTo(nearest, a)))
            nearest = enemy;
    }
    return take_target(a, 0, nearest);
}

/* 0x7E: the first target is striking or casts a spell. */
static bool target_strikes(Actor *a, const ScriptStep *step)
{
    enum { STRIKES = 0xB0 };
    const Actor *target = ActorTargetFirst(a);

    (void)step;
    return target != NULL && (target->deed & STRIKES);
}

/* 0x7F: it is no farther away than the ring in the script. */
static bool target_within(Actor *a, const ScriptStep *step)
{
    const Actor *target = ActorTargetFirst(a);

    return target != NULL && ActorRangeTo(target, a) <= (ActorRange)step->own[0];
}

/* 0x80: it lies straight to one side, not on a slant. */
static bool target_in_a_line(Actor *a, const ScriptStep *step)
{
    const Actor *target = ActorTargetFirst(a);
    int sides = target != NULL ? ActorDirectionTo(target, a).sides : 0;

    (void)step;
    return sides != 0 && (sides & (sides - 1)) == 0;
}

/*
 * @routine C1:14CD ActorScriptSecondTargetHeroAt16
 * @routine C1:14DF ActorScriptSecondTargetHeroAt32
 * @routine C1:14F1 ActorScriptSecondTargetHeroAt48
 * @routine C1:1503 ActorScriptSecondTargetHeroAt64
 * @routine C1:1515 ActorScriptSecondTargetHeroBeyond64
 * @routine C1:1527 ActorScriptSecondTargetHeroWithin32
 * @routine C1:1539 ActorScriptSecondTargetHeroWithin48
 * @routine C1:154B ActorScriptSecondTargetHeroWithin64
 * @routine C1:155D ActorScriptSecondTargetEnemyAt16
 * @routine C1:156F ActorScriptSecondTargetEnemyAt32
 * @routine C1:1581 ActorScriptSecondTargetEnemyAt48
 * @routine C1:1593 ActorScriptSecondTargetEnemyAt64
 * @routine C1:15A5 ActorScriptSecondTargetEnemyWithin32
 * @routine C1:15B7 ActorScriptSecondTargetEnemyWithin48
 * @routine C1:15C9 ActorScriptSecondTargetEnemyWithin64
 * @routine C1:15DB ActorScriptSecondTargetPersonAt16
 * @routine C1:15ED ActorScriptSecondTargetPersonAt32
 * @routine C1:15FF ActorScriptSecondTargetPersonAt48
 * @routine C1:1611 ActorScriptSecondTargetPersonAt64
 * @routine C1:1623 ActorScriptSecondTargetPersonWithin32
 * WHAT IT DOES: The same for the second target.
 */
static ScriptEnd take_second(Actor *a, const ScriptStep *step)
{
    return take_target(a, 1, search(a, step));
}

/*
 * @routine C1:14AB ActorScriptFirstTargetSelf
 * @routine C1:1635 ActorScriptSecondTargetSelf
 * WHAT IT DOES: Commands 0xA4 and 0xC4: makes the actor its own target.
 */
static ScriptEnd target_self(Actor *a, const ScriptStep *step)
{
    return take_target(a, step->command->which, a);
}

/*
 * @routine C1:14C5 ActorScriptFirstTargetNone
 * @routine C1:164F ActorScriptSecondTargetNone
 * WHAT IT DOES: Commands 0xA0 and 0xC0: forgets a target.
 */
static ScriptEnd target_none(Actor *a, const ScriptStep *step)
{
    return take_target(a, step->command->which, NULL);
}

/*
 * @routine C1:14BC ActorScriptFirstTargetCopy
 * @routine C1:1646 ActorScriptSecondTargetCopy
 * WHAT IT DOES: Commands 0xA1 and 0xC1: makes the other target this one too.
 */
static ScriptEnd target_copy(Actor *a, const ScriptStep *step)
{
    int which = step->command->which;

    a->turn_targets[which] = a->turn_targets[1 - which];
    return GO_ON;
}

/*
 * @routine C1:1FD1 ActorScriptNameFirstTarget
 * @routine C1:1FDE ActorScriptNameSecondTarget
 * WHAT IT DOES: Commands 0xF0 and 0xF1: makes the actor with the number in the script a target.
 */
static ScriptEnd target_named(Actor *a, const ScriptStep *step)
{
    a->turn_targets[step->command->which] = step->own[0];
    return GO_ON;
}

/*
 * @routine C1:0D20 ActorScriptTargetMonster
 * WHAT IT DOES: Command 0xD6: makes a monster 96 dots away or less the first target. Without one the target stays, and the script
 * jumps.
 */
static bool target_monster(Actor *a, const ScriptStep *step)
{
    const Actor *found = ActorFindMonsterWithin96(a, step->call.nobody_on_screen);

    if (found == NULL)
        return false;
    take_target(a, 0, found);
    return true;
}

/* Command 1, which only jumps: a test that never holds. */
static bool never(Actor *a, const ScriptStep *step)
{
    (void)a;
    (void)step;
    return false;
}

/* ---- the table ---- */

enum { FIRST, SECOND };             /* a target */

#define COUNTER(test_, bytes, number) { .test = test_, .own_bytes = bytes, .which = number }
#define COUNTER_DEED(deed_, bytes, number) { .deed = deed_, .own_bytes = bytes, .which = number }
#define VALUE(test_, bytes) { .test = test_, .own_bytes = bytes }
#define DEED(deed_, bytes) { .deed = deed_, .own_bytes = bytes }
#define ORDER(order_, bytes) { .deed = script_order_plain, .own_bytes = bytes, .which = order_ }

/* What counts: one ring, all rings up to one, those behind 64 dots, or all. */
#define AT(ring) .low = RANGE_##ring, .high = RANGE_##ring
#define WITHIN(ring) .low = RANGE_16, .high = RANGE_##ring
#define BEYOND_64 .low = RANGE_96, .high = RANGE_FAR
#define ANYWHERE .low = RANGE_16, .high = RANGE_FAR

#define TARGET(number, ...) { .test = target_in_range, .which = number, __VA_ARGS__ }
#define SOMEBODY(group, ...) { .test = somebody_in_range, .which = GROUP_##group, __VA_ARGS__ }
#define NAMED(ring) { .test = named_in_range, .own_bytes = 1, AT(ring) }
#define IN_LINE(number, line, ring) { .test = target_in_line, .which = number, .low = LINE_##line, .high = RANGE_##ring }
#define ON_SIDE(number, sides) { .test = target_on_side, .which = number, .low = sides }
#define GROUP_IN_LINE(group, line) { .test = somebody_in_line, .which = GROUP_##group, .low = LINE_##line }
#define TAKE_FIRST(group, ...) { .deed = take_first, .which = GROUP_##group, __VA_ARGS__ }
#define TAKE_SECOND(group, ...) { .deed = take_second, .which = GROUP_##group, __VA_ARGS__ }
#define WALK(deed_, number, way) { .deed = deed_, .own_bytes = 2, .which = number, .low = way }

const ScriptCommand script_commands[256] = {
    [0x00] = DEED(ActorScriptReturn, 0),
    [0x01] = VALUE(never, 0),
    [0x02] = COUNTER(counter_is_zero, 0, 0),
    [0x03] = COUNTER(counter_is_zero, 0, 1),
    [0x04] = COUNTER(counter_is_zero, 0, 2),
    [0x05] = COUNTER(counter_is_zero, 0, 3),
    [0x06] = COUNTER(counter_is_set, 0, 0),
    [0x07] = COUNTER(counter_is_set, 0, 1),
    [0x08] = COUNTER(counter_is_set, 0, 2),
    [0x09] = COUNTER(counter_is_set, 0, 3),
    [0x0A] = COUNTER(counter_is, 1, 0),
    [0x0B] = COUNTER(counter_is, 1, 1),
    [0x0C] = COUNTER(counter_is, 1, 2),
    [0x0D] = COUNTER(counter_is, 1, 3),
    [0x0E] = COUNTER(counter_is_not, 1, 0),
    [0x0F] = COUNTER(counter_is_not, 1, 1),
    [0x10] = COUNTER(counter_is_not, 1, 2),
    [0x11] = COUNTER(counter_is_not, 1, 3),
    [0x12] = COUNTER(counter_at_most, 1, 0),
    [0x13] = COUNTER(counter_at_most, 1, 1),
    [0x14] = COUNTER(counter_at_most, 1, 2),
    [0x15] = COUNTER(counter_at_most, 1, 3),
    [0x16] = COUNTER(counter_at_least, 1, 0),
    [0x17] = COUNTER(counter_at_least, 1, 1),
    [0x18] = COUNTER(counter_at_least, 1, 2),
    [0x19] = COUNTER(counter_at_least, 1, 3),
    [0x1A] = COUNTER_DEED(count_up, 0, 0),
    [0x1B] = COUNTER_DEED(count_up, 0, 1),
    [0x1C] = COUNTER_DEED(count_up, 0, 2),
    [0x1D] = COUNTER_DEED(count_up, 0, 3),
    [0x1E] = COUNTER_DEED(count_down, 0, 0),
    [0x1F] = COUNTER_DEED(count_down, 0, 1),
    [0x20] = COUNTER_DEED(count_down, 0, 2),
    [0x21] = COUNTER_DEED(count_down, 0, 3),
    [0x22] = COUNTER_DEED(copy_first_counter, 0, 1),
    [0x23] = COUNTER_DEED(copy_first_counter, 0, 2),
    [0x24] = COUNTER_DEED(copy_first_counter, 0, 3),
    [0x25] = COUNTER_DEED(give_counter, 1, 0),
    [0x26] = COUNTER_DEED(give_counter, 1, 1),
    [0x27] = COUNTER_DEED(give_counter, 1, 2),
    [0x28] = COUNTER_DEED(give_counter, 1, 3),
    [0x29] = COUNTER_DEED(roll_counter, 1, 0),
    [0x2A] = COUNTER_DEED(roll_counter, 1, 1),
    [0x2B] = COUNTER_DEED(roll_counter, 1, 2),
    [0x2C] = COUNTER_DEED(roll_counter, 1, 3),
    [0x2D] = VALUE(script_if_bits_clear, 3),
    [0x2E] = VALUE(script_if_bits_set, 3),
    [0x2F] = VALUE(script_if_at_least, 3),
    [0x30] = VALUE(script_if_at_most, 3),
    [0x31] = SOMEBODY(HEROES, AT(16)),
    [0x32] = SOMEBODY(MONSTERS, AT(16)),
    [0x33] = SOMEBODY(BYSTANDERS, AT(16)),
    [0x34] = TARGET(FIRST, AT(16)),
    [0x35] = TARGET(SECOND, AT(16)),
    [0x36] = NAMED(16),
    [0x37] = SOMEBODY(HEROES, AT(32)),
    [0x38] = SOMEBODY(MONSTERS, AT(32)),
    [0x39] = SOMEBODY(BYSTANDERS, AT(32)),
    [0x3A] = TARGET(FIRST, AT(32)),
    [0x3B] = TARGET(SECOND, AT(32)),
    [0x3C] = NAMED(32),
    [0x3D] = SOMEBODY(HEROES, AT(48)),
    [0x3E] = SOMEBODY(MONSTERS, AT(48)),
    [0x3F] = SOMEBODY(BYSTANDERS, AT(48)),
    [0x40] = TARGET(FIRST, AT(48)),
    [0x41] = TARGET(SECOND, AT(48)),
    [0x42] = NAMED(48),
    [0x43] = SOMEBODY(HEROES, AT(64)),
    [0x44] = SOMEBODY(MONSTERS, AT(64)),
    [0x45] = SOMEBODY(BYSTANDERS, AT(64)),
    [0x46] = TARGET(FIRST, AT(64)),
    [0x47] = TARGET(SECOND, AT(64)),
    [0x48] = NAMED(64),
    [0x49] = SOMEBODY(HEROES, WITHIN(32)),
    [0x4A] = SOMEBODY(MONSTERS, WITHIN(32)),
    [0x4B] = SOMEBODY(BYSTANDERS, WITHIN(32)),
    [0x4C] = TARGET(FIRST, WITHIN(32)),
    [0x4D] = TARGET(SECOND, WITHIN(32)),
    [0x4E] = SOMEBODY(HEROES, WITHIN(48)),
    [0x4F] = SOMEBODY(MONSTERS, WITHIN(48)),
    [0x50] = SOMEBODY(BYSTANDERS, WITHIN(48)),
    [0x51] = TARGET(FIRST, WITHIN(48)),
    [0x52] = TARGET(SECOND, WITHIN(48)),
    [0x53] = SOMEBODY(HEROES, WITHIN(64)),
    [0x54] = SOMEBODY(MONSTERS, WITHIN(64)),
    [0x55] = SOMEBODY(BYSTANDERS, WITHIN(64)),
    [0x56] = TARGET(FIRST, WITHIN(64)),
    [0x57] = TARGET(SECOND, WITHIN(64)),
    [0x58] = SOMEBODY(HEROES, ANYWHERE),
    [0x59] = TARGET(FIRST, ANYWHERE),
    [0x5A] = TARGET(FIRST, BEYOND_64),
    [0x5B] = TARGET(SECOND, ANYWHERE),
    [0x5C] = TARGET(SECOND, BEYOND_64),
    [0x5D] = TAKE_FIRST(HEROES, BEYOND_64),
    [0x5E] = TAKE_SECOND(HEROES, BEYOND_64),
    [0x5F] = VALUE(script_if_on_screen, 1),
    [0x60] = VALUE(script_if_off_screen, 1),
    [0x61] = DEED(script_chest_spring, 0),
    [0x62] = VALUE(player_far_or_calm, 0),
    [0x63] = GROUP_IN_LINE(HEROES, ALONG),
    [0x64] = GROUP_IN_LINE(MONSTERS, ALONG),
    [0x65] = GROUP_IN_LINE(BYSTANDERS, ALONG),
    [0x66] = IN_LINE(FIRST, ALONG, 64),
    [0x67] = IN_LINE(SECOND, ALONG, 64),
    [0x68] = IN_LINE(FIRST, ALONG, 48),
    [0x69] = IN_LINE(SECOND, ALONG, 48),
    [0x6A] = IN_LINE(FIRST, ALONG, FAR),
    [0x6B] = IN_LINE(SECOND, ALONG, FAR),
    [0x6C] = GROUP_IN_LINE(HEROES, ACROSS),
    [0x6D] = GROUP_IN_LINE(MONSTERS, ACROSS),
    [0x6E] = GROUP_IN_LINE(BYSTANDERS, ACROSS),
    [0x6F] = IN_LINE(FIRST, ACROSS, 64),
    [0x70] = IN_LINE(SECOND, ACROSS, 64),
    [0x71] = IN_LINE(FIRST, ACROSS, 48),
    [0x72] = IN_LINE(SECOND, ACROSS, 48),
    [0x73] = IN_LINE(FIRST, ACROSS, FAR),
    [0x74] = IN_LINE(SECOND, ACROSS, FAR),
    [0x75] = ON_SIDE(FIRST, SIDE_UP),
    [0x76] = ON_SIDE(SECOND, SIDE_LEFT | SIDE_RIGHT),
    [0x77] = ON_SIDE(FIRST, SIDE_DOWN),
    [0x78] = ON_SIDE(SECOND, SIDE_LEFT | SIDE_RIGHT),
    [0x79] = ON_SIDE(FIRST, SIDE_LEFT),
    [0x7A] = ON_SIDE(SECOND, SIDE_LEFT | SIDE_RIGHT),
    [0x7B] = ON_SIDE(FIRST, SIDE_RIGHT),
    [0x7C] = ON_SIDE(SECOND, SIDE_LEFT | SIDE_RIGHT),
    /* for the companions' own script in a "New Game +"; the game's scripts have no command from 0x7D to 0x9C */
    [0x7D] = DEED(target_nearest, 0),
    [0x7E] = VALUE(target_strikes, 0),
    [0x7F] = VALUE(target_within, 1),
    [0x80] = VALUE(target_in_a_line, 0),
    [0x81 ... 0x9C] = DEED(ActorScriptRestart, 0),
    [0x9D] = VALUE(script_if_moved, 0),
    [0x9E] = VALUE(script_if_not_moved, 0),
    [0x9F] = DEED(script_keep_place, 0),
    [0xA0] = { .deed = target_none, .which = FIRST },
    [0xA1] = { .deed = target_copy, .which = FIRST },
    [0xA2 ... 0xA3] = DEED(ActorScriptRestart, 0),
    [0xA4] = { .deed = target_self, .which = FIRST },
    [0xA5] = TAKE_FIRST(HEROES, AT(16)),
    [0xA6] = TAKE_FIRST(MONSTERS, AT(16)),
    [0xA7] = TAKE_FIRST(BYSTANDERS, AT(16)),
    [0xA8] = TAKE_FIRST(HEROES, AT(32)),
    [0xA9] = TAKE_FIRST(MONSTERS, AT(32)),
    [0xAA] = TAKE_FIRST(BYSTANDERS, AT(32)),
    [0xAB] = TAKE_FIRST(HEROES, AT(48)),
    [0xAC] = TAKE_FIRST(MONSTERS, AT(48)),
    [0xAD] = TAKE_FIRST(BYSTANDERS, AT(48)),
    [0xAE] = TAKE_FIRST(HEROES, AT(64)),
    [0xAF] = TAKE_FIRST(MONSTERS, AT(64)),
    [0xB0] = TAKE_FIRST(BYSTANDERS, AT(64)),
    [0xB1] = TAKE_FIRST(HEROES, WITHIN(32)),
    [0xB2] = TAKE_FIRST(MONSTERS, WITHIN(32)),
    [0xB3] = TAKE_FIRST(BYSTANDERS, WITHIN(32)),
    [0xB4] = TAKE_FIRST(HEROES, WITHIN(48)),
    [0xB5] = TAKE_FIRST(MONSTERS, WITHIN(48)),
    [0xB6] = TAKE_FIRST(BYSTANDERS, WITHIN(48)),
    [0xB7] = TAKE_FIRST(HEROES, WITHIN(64)),
    [0xB8] = TAKE_FIRST(MONSTERS, WITHIN(64)),
    [0xB9] = TAKE_FIRST(BYSTANDERS, WITHIN(64)),
    [0xBA] = VALUE(script_if_word_bits_clear, 4),
    [0xBB] = VALUE(script_if_word_bits_set, 4),
    [0xBC] = VALUE(script_if_word_at_least, 4),
    [0xBD] = VALUE(script_if_word_at_most, 4),
    [0xBE] = WALK(script_walk_to, FIRST, WAY_STRAIGHT),
    [0xBF] = WALK(script_walk_from, FIRST, WAY_STRAIGHT),
    [0xC0] = { .deed = target_none, .which = SECOND },
    [0xC1] = { .deed = target_copy, .which = SECOND },
    [0xC2 ... 0xC3] = DEED(ActorScriptRestart, 0),
    [0xC4] = { .deed = target_self, .which = SECOND },
    [0xC5] = TAKE_SECOND(HEROES, AT(16)),
    [0xC6] = TAKE_SECOND(MONSTERS, AT(16)),
    [0xC7] = TAKE_SECOND(BYSTANDERS, AT(16)),
    [0xC8] = TAKE_SECOND(HEROES, AT(32)),
    [0xC9] = TAKE_SECOND(MONSTERS, AT(32)),
    [0xCA] = TAKE_SECOND(BYSTANDERS, AT(32)),
    [0xCB] = TAKE_SECOND(HEROES, AT(48)),
    [0xCC] = TAKE_SECOND(MONSTERS, AT(48)),
    [0xCD] = TAKE_SECOND(BYSTANDERS, AT(48)),
    [0xCE] = TAKE_SECOND(HEROES, AT(64)),
    [0xCF] = TAKE_SECOND(MONSTERS, AT(64)),
    [0xD0] = TAKE_SECOND(BYSTANDERS, AT(64)),
    [0xD1] = TAKE_SECOND(HEROES, WITHIN(32)),
    [0xD2] = TAKE_SECOND(MONSTERS, WITHIN(32)),
    [0xD3] = TAKE_SECOND(BYSTANDERS, WITHIN(32)),
    [0xD4] = TAKE_SECOND(HEROES, WITHIN(48)),
    [0xD5] = TAKE_SECOND(MONSTERS, WITHIN(48)),
    [0xD6] = VALUE(target_monster, 0),
    [0xD7] = TAKE_SECOND(HEROES, WITHIN(64)),
    [0xD8] = TAKE_SECOND(MONSTERS, WITHIN(64)),
    [0xD9] = DEED(ActorScriptRestart, 0),
    [0xDA] = DEED(script_set_bits, 3),
    [0xDB] = DEED(script_keep_bits, 3),
    [0xDC] = DEED(script_set_value, 3),
    [0xDD ... 0xDE] = DEED(ActorScriptRestart, 0),
    [0xDF] = DEED(script_strike_plain, 0),
    [0xE0] = DEED(script_walk, 3),
    [0xE1] = ORDER(ORDER_STAND, 0),
    [0xE2] = ORDER(ORDER_POSE, 1),
    [0xE3] = DEED(script_walk_on, 2),
    [0xE4] = WALK(script_walk_to, FIRST, WAY_OF_EIGHT),
    [0xE5] = WALK(script_walk_to, SECOND, WAY_OF_EIGHT),
    [0xE6] = WALK(script_walk_from, FIRST, WAY_OF_EIGHT),
    [0xE7] = WALK(script_walk_from, SECOND, WAY_OF_EIGHT),
    [0xE8] = DEED(script_strike, 0),
    [0xE9] = DEED(script_cast_on_second, 2),
    [0xEA] = DEED(script_cast_on_side, 2),
    [0xEB] = DEED(script_order_sound, 2),
    [0xEC] = ORDER(ORDER_CHARGE_TOO, 0),
    [0xED] = ORDER(ORDER_CALL, 1),
    [0xEE] = ORDER(ORDER_VANISH, 0),
    [0xEF] = ORDER(ORDER_TURN_INTO, 2),
    [0xF0] = { .deed = target_named, .own_bytes = 1, .which = FIRST },
    [0xF1] = { .deed = target_named, .own_bytes = 1, .which = SECOND },
    [0xF2] = VALUE(script_if_charge_wanted, 1),
    [0xF3] = DEED(script_order_charge, 0),
    [0xF4] = DEED(script_end_charge, 0),
    [0xF5] = VALUE(few_monsters, 1),
    [0xF6] = VALUE(player_near_in_fight, 0),
    [0xF7] = ORDER(ORDER_NOTHING, 2),
    [0xF8] = DEED(ActorScriptRestart, 0),
    [0xF9] = DEED(script_set_charge, 1),
    [0xFA] = DEED(script_strike_with, 1),
    [0xFB] = DEED(script_charge_from_counter, 0),
    [0xFC] = DEED(script_swap_weapon, 0),
    [0xFD] = WALK(script_walk_to, FIRST, WAY_SLANTING),
    [0xFE] = WALK(script_walk_from, FIRST, WAY_SLANTING),
    [0xFF] = DEED(ActorScriptCall, 2),
};
