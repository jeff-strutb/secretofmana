/* actor_strikes.c: who hits whom among the characters and the actors with programs of their own. */
#include "actor/actor_strikes.h"

#include "audio/orders.h"
#include "engine/object_tiles.h"
#include "engine/objects.h"
#include "sprite/script_run.h"

/* A box of an actor laid out on the map. In these tests the box's two sizes count as half the width and half the height,
   and with a sign. */
typedef struct Laid {
    u16 x, y;                           /* the middle */
    s8 half_w, half_h;
} Laid;

/* What is compared of the two in a blow. */
typedef struct Struck {
    Laid body, guard;
    u16 height;
} Struck;
typedef struct Blow {
    Laid box;
    u16 height;                         /* a character's is doubled, to be on the scale of an actor's */
} Blow;

static bool has_size(Box box)
{
    return (box.w | box.h) != 0;
}

static Laid lay_out(Box box, u16 x, u16 y)
{
    return (Laid){ (u16)(x + box.x), (u16)(y + box.y), (s8)box.w, (s8)box.h };
}

/* An enemy's place down with half its height taken off. */
static u16 enemy_line(const Actor *a)
{
    return (u16)(whole(a->boss.place_y) - ((u16)whole(a->boss.altitude) >> 1));
}

static u16 hero_height(const Actor *hero)
{
    return (u16)(hero->lift << 1);
}

/* The bit an actor behind the characters has in hit_by and has_hit. */
static u8 enemy_bit(const Actor *a)
{
    return (u8)(1 << (actor_number(a) - HEROES));
}

/* For the walking scripts, which can test what these places leave behind. */
static void mark_blow(Laid blow)
{
    walk_on_mark_low(blow.x);
    walk_on_marks[MARK_PRODUCT_MIDDLE] = (u8)(blow.y >> 8);
    walk_on_marks[MARK_PRODUCT_HIGH] = blow.half_w < 0 ? 0xFF : 0;
}
static void mark_guard(Laid guard)
{
    walk_on_marks[MARK_GUARD_HEIGHT] = guard.half_h < 0 ? 0xFF : 0;
}

/* Along one way: whether two middles are no further apart than the two halves together. Halves below 0 together make a very
   large number, so that they always reach. */
static bool reaches(u16 middle, u16 other, s8 half, s8 other_half)
{
    u16 apart = (u16)(middle - other);

    if (apart & 0x8000)
        apart = (u16)-apart;
    return (u16)(half + other_half) >= apart;
}

/*
 * @routine C2:05F8 ActorBlowMeetsBody
 * @routine C2:0690 ActorBlowMeetsGuard
 * WHAT IT DOES: Tells whether the box that strikes and a body or a guard meet. One without a size is never met.
 */
static bool blow_meets(const Laid *box, const Laid *blow)
{
    if ((box->half_w | box->half_h) == 0)
        return false;
    return reaches(box->x, blow->x, box->half_w, blow->half_w) && reaches(box->y, blow->y, box->half_h, blow->half_h);
}

/*
 * @routine C2:06C5 ActorHeroOutOfHeight
 * @routine C2:06EF ActorHeightsApart
 * WHAT IT DOES: Tells whether an actor and a character are too far apart in height for a blow, and how far they are.
 * HOW: Their heights may differ by 0x80 at most. If one of the two is on plane 1 and the other on plane 2, the answer is
 * turned round.
 */
static bool out_of_height(const Actor *a, const Actor *hero, u16 struck, u16 striker, u16 *apart)
{
    *apart = (u16)(struck - striker);
    if (*apart & 0x8000)
        *apart = (u16)-*apart;
    return (*apart > 0x80) != (((a->plane | hero->plane) & PLANE_LEVEL) == PLANE_LEVEL);
}

/*
 * @routine C2:06FE EnemyLayOutBody
 * WHAT IT DOES: Lays out the body and the guard of an enemy. False if neither has a size.
 */
static bool lay_out_enemy_body(const Actor *a, Struck *struck)
{
    if (!has_size(a->body_box) && !has_size(a->guard_box))
        return false;
    struck->body = lay_out(a->body_box, (u16)whole(a->boss.place_x), enemy_line(a));
    struck->guard = lay_out(a->guard_box, (u16)whole(a->boss.place_x), enemy_line(a));
    struck->height = (u16)whole(a->boss.altitude);
    mark_guard(struck->guard);
    return true;
}

/*
 * @routine C2:0779 EnemyLayOutBlow
 * WHAT IT DOES: Lays out the box an enemy strikes with. False if it has no size.
 */
static bool lay_out_enemy_blow(const Actor *a, Blow *blow)
{
    if (!has_size(a->strike_box))
        return false;
    blow->box = lay_out(a->strike_box, (u16)whole(a->boss.place_x), enemy_line(a));
    blow->height = (u16)whole(a->boss.altitude);
    mark_blow(blow->box);
    return true;
}

/*
 * @routine C2:07C7 ActorLayOutHeroBody
 * WHAT IT DOES: Lays out the body and the guard of a character an actor may strike. False if he does not count: he is not in
 * play, or the actor has hit him with this blow already.
 */
static bool lay_out_hero_body(const Actor *a, const Actor *hero, Struck *struck)
{
    if (hero->state != ACTOR_IN_PLAY || (a->has_hit & hero_bit(hero)))
        return false;
    struck->body = lay_out(hero->body_box, (u16)hero->x, (u16)hero->y);
    struck->guard = lay_out(hero->guard_box, (u16)hero->x, (u16)hero->y);
    struck->height = hero_height(hero);
    mark_guard(struck->guard);
    return true;
}

/*
 * @routine C2:0855 ActorLayOutHeroBlow
 * WHAT IT DOES: Lays out the box a character strikes with. False if he does not count: he is not in play, does not strike, or
 * has hit this actor with the blow already.
 */
static bool lay_out_hero_blow(const Actor *a, const Actor *hero, Blow *blow)
{
    if (hero->state != ACTOR_IN_PLAY || (hero->has_hit & enemy_bit(a)) || !has_size(hero->strike_box))
        return false;
    blow->box = lay_out(hero->strike_box, (u16)hero->x, (u16)hero->y);
    blow->height = hero_height(hero);
    mark_blow(blow->box);
    return true;
}

/*
 * The byte in which the original notes that a guard has stopped a blow. It means the character's has_hit, but takes the
 * difference of the two heights for his number: at 0 it is the boy's whoever strikes, at 1 the girl's, at 2 the sprite child's,
 * at 3 to 11 that of an actor behind them. Above that it is a byte 512 further on in memory for each dot: these are the
 * ones that are something in this game too, of which the tiles of what the six foremost objects hold matter most, as they
 * go from 32 to 79. NULL: the rest was scratch, another screen's, or in a form of its own; it counts as unmarked and stays so.
 * From 128 dots on, which only two on different planes reach, the bytes come round again from the boy's.
 */
static u8 *guard_marks(u16 apart)
{
    enum { FIRST_TILES = 32, PAST_TILES = 80, PARTS_AN_OBJECT = 8, ONCE_ROUND = 128 };

    if (apart >= ONCE_ROUND && apart < 2 * ONCE_ROUND)
        apart -= ONCE_ROUND;
    if (apart < ACTORS)
        return &g.actors[apart].has_hit;
    if (apart >= FIRST_TILES && apart < PAST_TILES) {
        int part = apart - FIRST_TILES;

        return (u8 *)ObjectTile(&g.actors[part / PARTS_AN_OBJECT], part % PARTS_AN_OBJECT * 16 + 2) + 26;
    }
    switch (apart) {
    case 12:
    case 13:
    case 14:
        return (u8 *)&g.actors[HEROES + 4 * (apart - 12)].boss.pieces.piece[22].x;
    case 19:
        return (u8 *)&g.screen_palettes[45];
    case 20:
        return (u8 *)&g.sprites[22].look;
    case 24:
        return &g.colour_end_count;
    case 94:
        return (u8 *)&g.window_map[45];
    case 95:
        return (u8 *)&g.window_map[301];
    case 96:
        return (u8 *)&g.window_map[557];
    case 97:
        return (u8 *)&g.saved_map;
    case 111:
        return (u8 *)&g.moved_palettes[45];
    case 127:
        return (u8 *)&g.map_colours[45];
    }
    return NULL;
}

/*
 * @routine C2:062D EnemyGuardStopsBlow
 * WHAT IT DOES: Tells whether an enemy's guard stops the blow of a character, and lets it ring once.
 * HOW: The mark is kept in the wrong place, see guard_marks. The player notices: while an enemy is as high as the characters
 * and the boy's blow has hit it, the blows of the other two do not count.
 */
static bool guard_stops(const Actor *a, const Struck *struck, const Blow *blow, u16 apart)
{
    u8 *marks = guard_marks(apart);

    if (marks != NULL && (*marks & enemy_bit(a)))
        return true;
    if (!blow_meets(&struck->guard, &blow->box))
        return false;
    if (marks != NULL)
        *marks |= enemy_bit(a);
    SoundPlayEffect(0, false, 0);
    return true;
}

/*
 * @routine C2:055E EnemyFindStriker
 * WHAT IT DOES: Looks for a character whose blow lands on an enemy: the first who strikes, is near in height, and gets past
 * the guard to the body.
 */
static Actor *find_striker(const Actor *a)
{
    Struck struck;

    if (!lay_out_enemy_body(a, &struck))
        return NULL;
    for (int i = 0; i < HEROES; i++) {
        Actor *hero = &g.actors[i];
        Blow blow;
        u16 apart;

        if (lay_out_hero_blow(a, hero, &blow) && !out_of_height(a, hero, struck.height, blow.height, &apart)
            && !guard_stops(a, &struck, &blow, apart) && blow_meets(&struck.body, &blow.box))
            return hero;
    }
    return NULL;
}

/*
 * @routine C2:052E EnemyCheckStruck
 * WHAT IT DOES: Finds whether a character strikes the actor and notes it with both.
 */
void EnemyCheckStruck(Actor *a)
{
    Actor *hero = find_striker(a);

    if (hero == NULL)
        return;
    hero->has_hit |= enemy_bit(a);
    a->hit_by |= hero_bit(hero);
}

/*
 * @routine C2:05BF EnemyFindStruckHero
 * WHAT IT DOES: Looks for a character on whom the actor's blow lands: the first who is near in height and whose guard does
 * not stop it.
 */
int EnemyFindStruckHero(Actor *a)
{
    Blow blow;

    if (!lay_out_enemy_blow(a, &blow))
        return -1;
    for (int i = 0; i < HEROES; i++) {
        const Actor *hero = &g.actors[i];
        Struck struck;
        u16 apart;

        if (lay_out_hero_body(a, hero, &struck) && !out_of_height(a, hero, struck.height, blow.height, &apart)
            && !blow_meets(&struck.guard, &blow.box) && blow_meets(&struck.body, &blow.box))
            return i;
    }
    return -1;
}

/*
 * @routine C2:058F EnemyCheckStrikes
 * WHAT IT DOES: Finds whether the actor strikes a character and notes it with both.
 */
void EnemyCheckStrikes(Actor *a)
{
    int hero = EnemyFindStruckHero(a);

    if (hero < 0)
        return;
    g.actors[hero].hit_by |= enemy_bit(a);
    a->has_hit |= hero_bit(&g.actors[hero]);
}
