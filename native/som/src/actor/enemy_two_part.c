/* enemy_two_part.c: a great enemy with a second part that is an actor of its own: its moves, its anger, the part's picture. */
#include "actor/enemy_two_part.h"

#include "actor/actor.h"
#include "actor/actor_aim.h"
#include "actor/boss_scripts.h"
#include "actor/rider_boss.h"
#include "plus/art.h"

enum { MIRRORED = LOOK_MIRROR_ACROSS | LOOK_MIRROR_DOWN };
enum { PART_START, PART_FOLLOWS };
enum { OWNER_GONE = 6 };        /* its state from when it bursts on */
enum { WAYS = 4, FAR_STEPS = 4 };

/*
 * @routine C2:3F78 EnemyTwoPartStartFirstLook
 * @routine C2:3F7B EnemyTwoPartStart
 * WHAT IT DOES: Start of this enemy: a height of 16, not angry, and the second part.
 * HOW: The first of the two, only in the US version, just named the bank of its pictures. For the part an actor is always
 * free: this enemy has its map to itself, and at the start there are besides it its shadow and two that move colours.
 */
void EnemyTwoPartStart(Actor *a)
{
    set_whole(&a->boss.altitude, 16);
    a->boss.mode = 0;
    ActorMake(EnemySecondPartUpdate, 0x3801)->boss.owner = a;
}

/*
 * @routine C2:3FB5 EnemyTwoPartGetAngry
 * WHAT IT DOES: Makes the enemy angry once it has lost half its hit points; it then stands higher.
 * HOW: The second form stands higher still, as in Japan, where it swings a chainsaw; the American version, which took that away,
 * has 32 for both. Without the Japanese cartridge's pictures it stays at that.
 */
bool EnemyTwoPartGetAngry(Actor *a)
{
    if (a->hit_points_most / 2 < a->hit_points)
        return false;
    a->boss.mode = ENEMY_ANGRY;
    set_whole(&a->boss.altitude, a->boss.variant != 0 && plus_next_run("UNCENSORED", NULL) != NULL ? 40 : 32);
    return true;
}

/* Notes the nearest character. A slip of the original: it takes the record its search ends with for the enemy's own, and
   that is the third character's if he is not in play or has fallen. The enemy then stays after whom it was after, though it
   moves by the nearest one's direction, and the number spoils the seventh piece of the third character's body, until he
   gets a new picture. */
static void note_nearest(Actor *a, int nearest)
{
    Actor *third = &g.actors[HEROES - 1];

    if (third->state == 1 && !(third->condition & AILMENT_DEAD)) {
        a->boss.nearest_hero = (u16)nearest;
        return;
    }
    third->body_list_made[6].y = (s8)nearest;
    third->body_list_made[6].tile = 0;
}

/*
 * @routine C2:3F93 EnemyTwoPartChooseMove
 * WHAT IT DOES: Picks the enemy's next move by the direction of the nearest character, out of four; the angry enemy has four
 * moves of its own. While it is calm it looks first whether it gets angry.
 */
const u8 *EnemyTwoPartChooseMove(Actor *a)
{
    int nearest = ActorFindNearestHero(a);

    note_nearest(a, nearest);
    a->boss.hero_direction = (u16)ActorHeroDirection4(a, nearest);
    if (a->boss.mode == 0)
        EnemyTwoPartGetAngry(a);
    return boss_script(data.two_part_moves, a->boss.hero_direction + (a->boss.mode != 0 ? WAYS : 0));
}

/* The attacks of one of its two moods. */
typedef struct Attacks {
    int far;                    /* TWO_PART_ script */
    const u16le *near[3];       /* by the character's direction */
} Attacks;

/* An attack for the nearest character: if he is too far away, one script one time in 256, else none; near by one of three
   lists by chance, and in it the script for his direction. */
static const u8 *choose_attack(Actor *a, Attacks attacks)
{
    ActorLookAtNearestFour(a);
    if (ActorDistanceSteps(a, a->boss.nearest_hero) >= FAR_STEPS)
        return ActorRandom(0) == 0 ? boss_script(data.two_part_scripts, attacks.far) : NULL;
    return boss_script_by_direction(attacks.near[ActorRandom(2)], a);
}

/*
 * @routine C2:3FD9 EnemyTwoPartChooseAttack
 * WHAT IT DOES: Picks the enemy's attack, with scripts of its own for when it is or now gets angry.
 */
const u8 *EnemyTwoPartChooseAttack(Actor *a)
{
    if (a->boss.mode == 0 && !EnemyTwoPartGetAngry(a))
        return choose_attack(a, (Attacks){ TWO_PART_FAR,
            { data.two_part_attacks_first, data.two_part_attacks_second, data.two_part_attacks_third } });
    return choose_attack(a, (Attacks){ TWO_PART_ANGRY_FAR,
        { data.two_part_angry_first, data.two_part_angry_second, data.two_part_angry_third } });
}

/*
 * @routine C2:4083 EnemyTwoPartLookUpStruck
 * WHAT IT DOES: Looks up the script for the enemy when it is struck.
 */
const u8 *EnemyTwoPartLookUpStruck(Actor *a)
{
    return boss_script(data.two_part_scripts, a->boss.mode == 0 ? TWO_PART_STRUCK : TWO_PART_ANGRY_STRUCK);
}

/*
 * @routine C2:409D EnemySecondPartStart
 * WHAT IT DOES: First frame of the second part: on the ground, moved with its enemy.
 */
static void EnemySecondPartStart(Actor *a)
{
    EnemySecondPartOwn *own = second_part_own(a);

    set_whole(&a->boss.altitude, 0);
    ActorSetAnimation(a, 0x34);
    boss_show(a, true);
    a->boss.state = PART_FOLLOWS;
    own->step_seen = 0;
    own->direction_seen = 0;
    a->boss.move_routine = EnemyRiderPartFollow;
}

/*
 * @routine C2:40C3 EnemySecondPartWatch
 * WHAT IT DOES: Gives the second part the picture that goes with what its enemy is doing, whenever the enemy's step or the
 * direction it looks in has changed. True once the enemy bursts.
 * HOW: The step picks an animation from the list for the enemy's form: 0 leaves the picture as it is, 0xFF hides the
 * part. A third list says how it is mirrored.
 */
static bool EnemySecondPartWatch(Actor *a)
{
    enum { AS_IT_IS = 0, HIDDEN = 0xFF };
    const Boss *owner = &a->boss.owner->boss;
    EnemySecondPartOwn *own = second_part_own(a);
    u8 animation;

    if (owner->state >= OWNER_GONE)
        return true;
    if (owner->step == own->step_seen && owner->hero_direction == own->direction_seen)
        return false;
    own->step_seen = owner->step;
    own->direction_seen = owner->hero_direction;
    animation = (owner->variant == 0 ? data.second_part_animations : data.second_part_animations_other)[owner->step];
    if (animation == AS_IT_IS)
        return false;
    if (animation == HIDDEN) {
        boss_show(a, false);
        return false;
    }
    ActorSetAnimation(a, animation);
    a->boss.look = (u16)((a->boss.look & ~MIRRORED) | (data.second_part_mirrors[owner->step] & MIRRORED));
    boss_show(a, true);
    return false;
}

/*
 * @routine C2:4091 EnemySecondPartUpdate
 * WHAT IT DOES: The state routine of the second part.
 */
bool EnemySecondPartUpdate(Actor *a)
{
    if (a->boss.state == PART_START)
        EnemySecondPartStart(a);
    return EnemySecondPartWatch(a);
}
