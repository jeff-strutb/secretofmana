/* What one actor can tell about another: how far it is, which way, whether it can be a target; and the search for one. */
#include "sprite/actor_sight.h"

#include "engine/objects.h"
#include "sprite/random_and_bits.h"
#include "sprite/script_run.h"

enum { SCREEN_WIDTH = 256, SCREEN_HEIGHT = 224 };
enum { SIDES_ACROSS = SIDE_RIGHT | SIDE_LEFT, SIDES_ALONG = SIDE_DOWN | SIDE_UP };
enum { ROUND = 256 };                               /* gaps are taken on a round of so many dots */
/* Nobody turns to one with any of these. */
enum { OUT_OF_REACH = AILMENT_DEAD | AILMENT_BARREL | AILMENT_PETRIFIED | AILMENT_FROZEN };
enum { FIRST_NO_MONSTER = 0x80, FIRST_BYSTANDER = 0x83 };       /* kinds; between them the three heroes */

/* A place on the screen, down less the height over the ground. */
typedef struct Seen { s16 x, line; } Seen;

/*
 * @routine C1:032E ActorSeenLineSelf
 * @routine C1:0343 ActorSeenLineOther
 * WHAT IT DOES: The line of the screen where an actor is seen: its place less its height over the ground.
 * HOW: 256 dots of height and more do not count.
 */
int ActorSeenLine(const Actor *a)
{
    return (s16)(a->screen_y - (u8)a->lift);
}

static Seen place_of(const Actor *a)
{
    return (Seen){ a->screen_x, (s16)ActorSeenLine(a) };
}

/* ---- how far, and which way ---- */

/* The gap between two numbers without sign: one left of the screen or above it counts as far to the right or below. */
static int gap(s16 one, s16 two)
{
    int difference = (u16)one - (u16)two;

    return difference < 0 ? -difference : difference;
}

/*
 * @routine C1:0358 ActorRangeTo
 * WHAT IT DOES: Says in a few steps how far apart two actors are.
 * HOW: By the sum of the squares of both gaps. Two original oddities: actors 256 or more apart in one direction get the
 * step for 64 instead of the last, and the sum is kept in 16 bits, so that some far ones come out near.
 */
ActorRange ActorRangeTo(const Actor *other, const Actor *self)
{
    static const u16 most[] = { 16 * 16, 32 * 32, 48 * 48, 64 * 64, 96 * 96 };
    int across = gap(other->screen_x, self->screen_x);
    int along = gap((s16)ActorSeenLine(other), (s16)ActorSeenLine(self));
    u16 squares;
    int range = RANGE_16;

    if (across >= 256 || along >= 256)
        return RANGE_64;
    squares = (u16)(across * across + along * along);
    while (range < RANGE_FAR && squares > most[range])
        range++;
    return (ActorRange)range;
}

/* The gap from one place to another on a round of 256 dots, the shorter way about; whether that way leads back. */
static int round_gap(s16 to, s16 from, bool *back)
{
    int far = gap(to, from);

    *back = (u16)to < (u16)from;
    if (far >= ROUND) {
        far = ROUND - far % ROUND;
        *back = !*back;
    }
    return far;
}

static ActorDirection direction(Seen other, Seen self)
{
    bool left, up;
    int across = round_gap(other.x, self.x, &left);
    int along = round_gap(other.line, self.line, &up);
    int larger = along > across ? along : across;
    int smaller = along > across ? across : along;
    u8 side_across = left ? SIDE_LEFT : SIDE_RIGHT;
    u8 side_along = up ? SIDE_UP : SIDE_DOWN;
    ActorDirection found;

    found.aside = (u8)(smaller % 256 / 16);
    found.main_side = along > across ? side_along : side_across;
    found.both_sides = side_across | side_along;
    found.sides = (larger - smaller) / 4 + (larger - smaller) / 2 >= smaller ? found.main_side : found.both_sides;
    return found;
}

/*
 * @routine C1:0404 ActorDirectionTo
 * WHAT IT DOES: Says which way another actor lies.
 * HOW: Each gap is measured the shorter way about on a round of 256 dots. The larger gap gives the main side; when three
 * quarters of the difference of the two are less than the smaller gap, the direction counts as slanting and has both sides.
 */
ActorDirection ActorDirectionTo(const Actor *other, const Actor *self)
{
    return direction(place_of(other), place_of(self));
}

/*
 * @routine C1:0502 ActorFacingDirection
 * WHAT IT DOES: The way an actor faces.
 */
u8 ActorFacingDirection(const Actor *a)
{
    switch (a->facing) {
    case FACING_UP:
        return SIDE_UP;
    case FACING_DOWN:
        return SIDE_DOWN;
    case FACING_RIGHT:
        return SIDE_RIGHT;
    default:
        return SIDE_LEFT;
    }
}

/* ---- who can be a target ---- */

static bool on_screen(Seen at)
{
    return at.x >= 0 && at.x < SCREEN_WIDTH && at.line >= 0 && at.line < SCREEN_HEIGHT;
}

/*
 * @routine C1:0526 ActorIsOnScreen
 * WHAT IT DOES: Whether a record holds an actor that is within the screen.
 */
bool ActorIsOnScreen(const Actor *a)
{
    return a->state == ACTOR_IN_PLAY && on_screen(place_of(a));
}

/*
 * @routine C1:054A ActorIsTarget
 * WHAT IT DOES: Whether another actor is one that an actor can turn to.
 */
bool ActorIsTarget(const Actor *other, const Actor *self)
{
    return other != self && ActorIsOnScreen(other) && !(other->condition & OUT_OF_REACH);
}

/*
 * @routine C1:058B ActorIsNoMonsterTarget
 * WHAT IT DOES: Whether another actor is one that a search for monsters can find.
 */
bool ActorIsMonsterTarget(const Actor *other, const Actor *self)
{
    return ActorIsTarget(other, self) && other->kind < FIRST_NO_MONSTER;
}

/*
 * @routine C1:0598 ActorIsBystanderTarget
 * WHAT IT DOES: Whether another actor is a target that is neither monster nor hero.
 */
bool ActorIsBystanderTarget(const Actor *other, const Actor *self)
{
    return ActorIsTarget(other, self) && other->kind >= FIRST_BYSTANDER;
}

/* ---- finding one ---- */

/* The actors a group is looked for among, and the test for belonging to it. */
typedef struct GroupPlace {
    int first, count;
    bool (*belongs)(const Actor *other, const Actor *self);
} GroupPlace;
static const GroupPlace groups[] = {
    [GROUP_HEROES] = { 0, HEROES, ActorIsTarget },
    [GROUP_MONSTERS] = { HEROES, ENEMIES, ActorIsMonsterTarget },
    [GROUP_BYSTANDERS] = { 0, ACTORS, ActorIsBystanderTarget }
};

/*
 * @routine C1:0875 ActorFindHeroAt16
 * @routine C1:08BC ActorFindHeroAt32
 * @routine C1:0903 ActorFindHeroAt48
 * @routine C1:094A ActorFindHeroAt64
 * @routine C1:0991 ActorFindHeroBeyond64
 * @routine C1:09C8 ActorFindHeroWithin32
 * @routine C1:0A11 ActorFindHeroWithin48
 * @routine C1:0A5A ActorFindHeroWithin64
 * @routine C1:0AA3 ActorFindHeroAnywhere
 * @routine C1:0AEC ActorFindMonsterAt16
 * @routine C1:0B33 ActorFindMonsterAt32
 * @routine C1:0B7A ActorFindMonsterAt48
 * @routine C1:0BC1 ActorFindMonsterAt64
 * @routine C1:0C08 ActorFindMonsterWithin32
 * @routine C1:0C51 ActorFindMonsterWithin48
 * @routine C1:0C9A ActorFindMonsterWithin64
 * @routine C1:0D7A ActorFindBystanderAt16
 * @routine C1:0DC1 ActorFindBystanderAt32
 * @routine C1:0E08 ActorFindBystanderAt48
 * WHAT IT DOES: Finds the first of a group whose distance lies between two steps. "At 32" is more than 16 and up to 32
 * dots away, "within 32" up to 32, "beyond 64" more than 64.
 */
Actor *ActorFind(const Actor *self, ActorGroup group, ActorRange nearest, ActorRange farthest)
{
    const GroupPlace *place = &groups[group];

    for (int i = 0; i < place->count; i++) {
        Actor *other = &g.actors[place->first + i];

        if (place->belongs(other, self)) {
            ActorRange range = ActorRangeTo(other, self);

            if (range >= nearest && range <= farthest)
                return other;
        }
    }
    return NULL;
}

static bool in_line(ActorDirection way, bool across)
{
    return way.aside == 0 && (way.main_side & (across ? SIDES_ACROSS : SIDES_ALONG)) != 0;
}

/*
 * What the search for monsters in line takes a hero for: a record that begins six bytes into his own. There his speed
 * across stands where the state is, the double of his frame's number for the place across, two bytes of flags for the
 * line, the tile he has stepped on for the height, the chance of a critical hit and of a hit for the ailments, and his
 * magic points for the kind.
 */
static bool taken_for_monster_in_line(const Actor *hero, const Actor *self, bool across)
{
    Seen seen = { (s16)(hero->frame * 2), (s16)((hero->flags | hero->met_flags << 8) - hero->tile_new) };
    int ailments = hero->critical | hero->hit_percent << 8;

    return hero->speed_x == ACTOR_IN_PLAY && on_screen(seen) && !(ailments & OUT_OF_REACH) &&
           hero->magic_points < FIRST_NO_MONSTER && in_line(direction(seen, place_of(self)), across);
}

/*
 * @routine C1:06C5 ActorFindHeroAlong
 * @routine C1:070D ActorFindHeroAcross
 * @routine C1:0755 ActorFindMonsterAlong
 * @routine C1:079D ActorFindMonsterAcross
 * @routine C1:07E5 ActorFindBystanderAlong
 * @routine C1:082D ActorFindBystanderAcross
 * WHAT IT DOES: Finds the first of a group who is less than 16 dots aside: straight to the left or right (across), or
 * straight above or below (along).
 */
Actor *ActorFindInLine(const Actor *self, ActorGroup group, bool across)
{
    const GroupPlace *place = &groups[group];

    if (group == GROUP_MONSTERS) {
        for (int i = 0; i < ENEMIES; i++) {
            if (taken_for_monster_in_line(&g.actors[i], self, across))
                return &g.actors[i];
        }
        return NULL;
    }
    for (int i = 0; i < place->count; i++) {
        Actor *other = &g.actors[place->first + i];

        if (place->belongs(other, self) && in_line(ActorDirectionTo(other, self), across))
            return other;
    }
    return NULL;
}

/*
 * @routine C1:0CE3 ActorFindMonsterWithin96
 * WHAT IT DOES: Looks for a monster 96 dots away or less.
 * HOW: The original's comparison looks at the overflow flag, which it does not set. So the first actor of the group is
 * judged by whatever the flag was before, and when it was set by the opposite of what is meant. Going on to the next one
 * clears it.
 */
Actor *ActorFindMonsterWithin96(const Actor *self, bool first_reversed)
{
    bool reversed = first_reversed;

    for (int i = HEROES; i < HEROES + ENEMIES; i++) {
        Actor *other = &g.actors[i];

        if (ActorIsMonsterTarget(other, self) && (ActorRangeTo(other, self) != RANGE_FAR) != reversed)
            return other;
        reversed = false;
    }
    return NULL;
}

/*
 * @routine C1:0D33 ActorCountMonsters
 * WHAT IT DOES: Counts the enemies on the screen.
 */
int ActorCountMonsters(void)
{
    int count = 0;

    for (int i = HEROES; i < HEROES + ENEMIES; i++) {
        if (ActorIsOnScreen(&g.actors[i]))
            count++;
    }
    return count;
}

static Actor *remembered(u8 number)
{
    if (number == ACTOR_NOBODY || !ActorIsOnScreen(&g.actors[number]))
        return NULL;
    return &g.actors[number];
}

/*
 * @routine C1:05A5 ActorTargetFirst
 * WHAT IT DOES: The first of the two actors that an actor's script remembers, if it is on the screen.
 */
Actor *ActorTargetFirst(const Actor *self)
{
    return remembered(self->turn_targets[0]);
}

/*
 * @routine C1:05BA ActorTargetSecond
 * WHAT IT DOES: The second of them.
 */
Actor *ActorTargetSecond(const Actor *self)
{
    return remembered(self->turn_targets[1]);
}

/*
 * @routine C1:04D3 ActorOfPlayer
 * WHAT IT DOES: Finds the hero that a player controls.
 * HOW: The player has a bit set for the hero; the highest one counts.
 */
Actor *ActorOfPlayer(int player)
{
    enum { HERO_BITS = 7 };
    int hero = SpriteHighestBit(g.player_hero_bits[player] & HERO_BITS);

    return hero < 0 ? NULL : &g.actors[hero];
}
