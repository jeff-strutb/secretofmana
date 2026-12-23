/* Whom an actor attacks, and with which of his attacks. */
#include "engine/attack_choice.h"

#include "engine/objects.h"

enum { CLASSES = 4 };                   /* of distance: 16 dots each, the last for all that is farther */

/* The two ways off, of which the greater one counts. */
static u8 farther(HeroGap gap)
{
    return gap.across > gap.down ? gap.across : gap.down;
}

/*
 * The nearest of the three enemies for a hero, and how far off he is. With a great enemy on the map only the first counts.
 * Those who are not there count as the farthest, in their order; so with nobody there it is the first.
 *
 * A slip of the original is kept: when the third is nearest, the distance is that of the nearer of the other two.
 */
static Actor *nearest_enemy(const Actor *hero, u8 *distance)
{
    Actor *enemies = &g.actors[HEROES];
    u8 to[ENEMIES] = { 0xFD, 0xFE, 0xFF };
    int hero_number = actor_number(hero);

    for (int i = 0; i < ENEMIES; i++)
        if (actor_in_play(&enemies[i]) && (i == 0 || !g.boss_in_play))
            to[i] = farther(enemies[i].gaps[hero_number]);

    int nearest = to[0] < to[1] ? 0 : 1;

    *distance = to[nearest];
    return &enemies[to[nearest] < to[2] ? nearest : 2];
}

/*
 * How far off the one is whom his script has chosen, for a hero or an enemy. The ways between a hero and an enemy are kept
 * with the enemy, one for each hero.
 *
 * The script's target may have died since, and is nobody then. The original looks at a record behind the last actor instead: an
 * enemy still finds his own way to the third hero there; a hero finds the end of a waiting message, which nearly always
 * is empty, so that nobody is near.
 */
static u8 distance_to_chosen(const Actor *a, const Actor *target)
{
    bool is_hero = actor_number(a) < HEROES;
    const Actor *hero = is_hero ? a : target;
    const Actor *enemy = is_hero ? target : a;
    int hero_number = hero != NULL && actor_number(hero) < HEROES ? actor_number(hero) : HEROES - 1;

    return enemy != NULL ? farther(enemy->gaps[hero_number]) : 0;
}

/*
 * @routine C1:E4CC ObjectChooseTarget
 * WHAT IT DOES: Finds the actor to attack, and how far off he is in four classes.
 *
 * Without target_known only heroes come here. The original has the same choice for an enemy too, but enemies strike by
 * their scripts alone, which know the target.
 */
static Actor *ObjectChooseTarget(const Actor *a, bool target_known, int *distance_class)
{
    Actor *target;
    u8 distance;

    if (target_known) {
        target = a->turn_targets[0] == ACTOR_NOBODY ? NULL : &g.actors[a->turn_targets[0]];
        distance = distance_to_chosen(a, target);
    } else {
        target = nearest_enemy(a, &distance);
    }
    *distance_class = distance / 16 < CLASSES ? distance / 16 : CLASSES - 1;
    return target;
}

/* What the target's ailments and shields say, a number below 16. */
static int state_of_target(const Actor *target)
{
    enum { FLINCHES = 4, FALLEN = 8, ASLEEP = 12, OTHER_ATTACKS = 2 };
    int state = 0;

    if (target == NULL || !actor_in_play(target))
        return 0;
    if (target->condition & AILMENT_FLINCHES)
        state = FLINCHES;
    else if (target->condition & AILMENT_FALLEN)
        state = FALLEN;
    else if (target->condition & AILMENT_ASLEEP)
        state = ASLEEP;
    return target->shields & SHIELD_OTHER_ATTACKS ? state + OTHER_ATTACKS : state;
}

/*
 * @routine C1:E40E ObjectChooseAttack
 * WHAT IT DOES: Chooses the animation with which an actor attacks his target.
 * HOW: Distance, charge, the target's state and the lowest bit of the frame counter, which is the chance in it, make a row
 * of a table; it gives a column among the attacks of a hero's shape, or of an enemy's kind and which of his two weapons
 * he holds. A hero in a barrel can only shuffle about.
 */
u8 ObjectChooseAttack(Actor *a, bool target_known)
{
    enum { ROWS_OF_CLASS = 144, ROWS_OF_CHARGE = 16, HERO_ATTACKS = 40, ENEMY_ATTACKS = 32, SECOND_WEAPON = 16 };
    enum { SHUFFLES = 0x8B };
    int distance_class;
    Actor *target = ObjectChooseTarget(a, target_known, &distance_class);
    int row = distance_class * ROWS_OF_CLASS + a->charge * ROWS_OF_CHARGE + state_of_target(target) + (g.frame_counter & 1);

    a->target = target;
    if (actor_number(a) < HEROES && (a->condition & AILMENT_BARREL))
        return SHUFFLES;
    if (actor_number(a) < HEROES)
        return data.hero_attacks[a->shape * HERO_ATTACKS + data.hero_attack_columns[row]];

    int column = data.enemy_attack_columns[row] + (a->second_in_hand ? SECOND_WEAPON : 0);

    return data.enemy_attacks[a->kind * ENEMY_ATTACKS + column];
}
