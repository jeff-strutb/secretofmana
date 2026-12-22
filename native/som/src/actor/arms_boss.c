/* arms_boss.c: the boss with two arms on chains of links: its body, which watches the characters and orders the arms. */
#include "actor/arms_boss.h"

#include "actor/actor.h"
#include "actor/actor_aim.h"
#include "actor/actor_companions.h"
#include "actor/actor_defeat.h"
#include "actor/actor_math.h"
#include "actor/enemy_script.h"
#include "actor/magic_shows.h"
#include "data/tables.h"
#include "menu/actor_values.h"

enum { LEFT, RIGHT };

enum {
    ANIMATION_AHEAD = 0x18,             /* it looks straight ahead; those behind it look elsewhere */
    WEAPON = 0x60,                      /* the attack values of its arms: this and the three behind it */
    LOOK_FLIPS = LOOK_MIRROR_ACROSS | LOOK_MIRROR_DOWN,
    ALL_HEROES = 4                      /* target of a flying spell */
};

/*
 * @routine C2:5920 EnemyChainArmsBodySetLimit
 * WHAT IT DOES: Works out at how many hit points the body next folds an arm: what it has now less a part of its full
 * number, half for the first form, a sixth for the second.
 */
void EnemyChainArmsBodySetLimit(Actor *body)
{
    s16 limit = (s16)(body->hit_points - body->hit_points_most / (body->boss.variant == 0 ? 2 : 6));

    chain_body_own(body)->fold_limit = (u16)(limit < 0 ? 0 : limit);
}

static void order_arms(Actor *a, ArmOrder order)
{
    chain_arm_own(chain_body_own(a)->arms[LEFT])->order = (u8)order;
    chain_arm_own(chain_body_own(a)->arms[RIGHT])->order = (u8)order;
}

/*
 * @routine C2:578A EnemyChainArmsOrderWaiting
 * WHAT IT DOES: Tells whether an arm still has an order it has not taken up.
 */
static bool order_waits(Actor *a)
{
    return chain_arm_own(chain_body_own(a)->arms[LEFT])->order != ARM_NO_ORDER
        || chain_arm_own(chain_body_own(a)->arms[RIGHT])->order != ARM_NO_ORDER;
}

/* Orders one arm to fold up, unless it is folded already. */
static bool fold_arm(Actor *arm)
{
    if (chain_arm_own(arm)->folded)
        return false;
    chain_arm_own(arm)->order = ARM_FOLD;
    return true;
}

/*
 * @routine C2:579E EnemyChainArmsBodyLook
 * WHAT IT DOES: Turns the body to the nearest character. It looks straight ahead while it is struck or something ails it,
 * for some frames after an attack, and always when it has no pause between its attacks. True when it has turned to another
 * picture that looks at him.
 */
static bool looks(Actor *a)
{
    ChainBodyOwn *own = chain_body_own(a);
    bool turns = false;
    u16 entry, animation;

    a->boss.nearest_hero = (u16)ActorFindNearestHero(a);
    if (!(a->condition & (AILMENT_DEAD | AILMENTS_DOWN)) && !(a->effect & 0xE0)) {
        if (own->looks_ahead != 0)
            own->looks_ahead--;
        else
            turns = a->boss.pause != 0;
    }
    if (!turns) {
        if (a->boss.animation != ANIMATION_AHEAD)
            ActorSetAnimation(a, ANIMATION_AHEAD);
        return false;
    }

    a->boss.hero_direction = (u16)ActorHeroDirection8(a, a->boss.nearest_hero);
    entry = data.arms_body_looks[a->boss.hero_direction];
    animation = (u16)((entry & 0x000F) + ANIMATION_AHEAD);
    if (animation == a->boss.animation)
        return false;
    ActorSetAnimation(a, animation);
    a->boss.look = (u16)((a->boss.look & ~LOOK_FLIPS) | (entry >> 8 & LOOK_FLIPS));
    return true;
}

/*
 * @routine C2:58EF EnemyChainArmsBodyCastFlying
 * WHAT IT DOES: Sends a flying spell off from the body, with the attack values of the same number.
 */
static void cast_flying(Actor *a, u8 spell)
{
    StatusActorSetWeapon(a, spell);
    EnemyMakeSpellActor(a, spell, a->boss.nearest_hero, 0, 0);
}

/*
 * @routine C2:5906 EnemyChainArmsBodyCastListed
 * WHAT IT DOES: Casts a spell from the common list if the body has magic points left.
 */
static void cast_listed(Actor *a, int spell, SpellWhom whom)
{
    if (a->magic_points == 0)
        return;
    EnemyPrepareSpell(a, spell, whom);
    g.spell_caster = a;
}

/*
 * @routine C2:581D EnemyChainArmsBodyAttack
 * WHAT IT DOES: When its time has come, the body attacks. With the character under 8 steps of 16 dots away, seven times in
 * eight the arm on his side strikes at him, with one of four sets of attack values. Else both arms are called back, and two
 * times in three a spell flies, another for each form; or one from the common list is cast at all characters, on itself once
 * it has no more than a quarter of its hit points. True when a spell flies.
 */
static bool attacks(Actor *a)
{
    ChainBodyOwn *own = chain_body_own(a);
    int chance;

    if (a->boss.pause >= a->boss.rested)
        return false;
    a->boss.rested = 0;
    if (ActorDistanceSteps(a, a->boss.nearest_hero) < 8 && ActorRandom(7) != 0) {
        Actor *arm;

        own->looks_ahead = 8;
        StatusActorSetWeapon(a, (u8)(WEAPON + ActorRandom(3)));
        arm = own->arms[(u16)g.actors[a->boss.nearest_hero].x >= (u16)whole(a->boss.place_x) ? RIGHT : LEFT];
        chain_arm_own(arm)->order = ARM_STRIKE;
        arm->boss.nearest_hero = a->boss.nearest_hero;
        return false;
    }

    own->looks_ahead = 32;
    order_arms(a, ARM_RETURN);
    chance = ActorRandom(2);
    if (chance != 0) {
        a->boss.nearest_hero = ALL_HEROES;
        cast_flying(a, a->boss.variant == 0 ? 0x09 : chance == 1 ? 0x1B : 0x00);
        return true;
    }
    if (a->hit_points_most >> 2 < a->hit_points)
        cast_listed(a, 0x07, FOR_ALL_HEROES);
    else
        cast_listed(a, 0x0B, FOR_ITSELF);
    return false;
}

/* Whether the left arm is the first to be folded. The original means to compare the character's place with the body's, but
   looks for it in the wrong place of memory, where scratch words of other routines lie. What they hold goes by the
   character's number: for the girl what was worked out last, the turned body's look, always the larger, or else a word of
   the left arm; for the sprite child a word that is always 0, so the right arm comes first; behind the three, after a
   flying spell, the look of a sprite, always the larger. For the boy it is scratch of the engine, mostly the larger. */
static bool left_folds_first(Actor *a, bool has_turned)
{
    switch (a->boss.nearest_hero) {
    case GIRL:
        return has_turned || chain_arm_own(chain_body_own(a)->arms[LEFT])->left_over >= (u16)whole(a->boss.place_x);
    case SPRITE_CHILD:
        return false;
    default:
        return true;
    }
}

/*
 * @routine C2:59DD EnemyChainArmsEndUpdate
 * WHAT IT DOES: One frame of the beaten body: the end all bosses have in common.
 */
static bool ends(Actor *a)
{
    switch (a->boss.state) {
    case 0:     return EnemyDefeatBegin(a);
    case 1:     return EnemyDefeatSparks(a);
    default:    return EnemyDefeatVanish(a);
    }
}

/*
 * @routine C2:5951 EnemyChainArmsBodyHurt
 * WHAT IT DOES: Sees to the hits the body has taken: down to its limit one arm that is not folded folds up, otherwise a hit
 * sets both arms waving. When the body is beaten both arms end too.
 */
static void sees_to_hits(Actor *a, bool has_turned)
{
    ChainBodyOwn *own = chain_body_own(a);
    bool folds = false;

    if (own->fold_limit != 0 && own->fold_limit >= a->hit_points) {
        EnemyChainArmsBodySetLimit(a);
        folds = left_folds_first(a, has_turned) && fold_arm(own->arms[LEFT]);
        folds = folds || fold_arm(own->arms[RIGHT]) || fold_arm(own->arms[LEFT]);
    }
    if (!folds && ActorWasStruck(a))
        order_arms(a, ARM_WAVE);

    if (a->condition & AILMENT_DEAD) {
        order_arms(a, ARM_END);
        a->boss.routine = ends;
        a->boss.state = 0;
    }
}

/*
 * @routine C2:5775 EnemyChainArmsBodyUpdate
 * WHAT IT DOES: One frame of the body: look at the characters, attack, see to hits taken. Each step is left out while an arm
 * still has an order it has not taken up.
 * HOW: An original mistake: after a flying spell the orders are looked for in the wrong records, where none wait, so that the
 * hits are seen to in the same frame, and an order for them takes the place of the one to come back.
 */
static bool body_goes_on(Actor *a)
{
    bool has_turned = looks(a);

    if (!order_waits(a) && (attacks(a) || !order_waits(a)))
        sees_to_hits(a, has_turned);
    return false;
}

/*
 * @routine C2:56DB EnemyChainArmsStartMarked
 * @routine C2:56DE EnemyChainArmsStart
 * WHAT IT DOES: Start of the boss: its own record, and the three actors that belong to it, its shadow and the arms.
 * HOW: It is set up with its map, when there are free actors for all of them.
 */
bool EnemyChainArmsStart(Actor *a)
{
    ChainBodyOwn *own = chain_body_own(a);
    Actor *shadow;
    int side;

    own->looks_ahead = 32;
    if (a->boss.variant != 0)
        a->boss.look = (u16)((a->boss.look & ~LOOK_SCROLLS) | 2);
    EnemyChainArmsBodySetLimit(a);
    ActorSetAttackWait(a);
    set_whole(&a->boss.altitude, 0);
    a->boss.feet = 0;
    a->boss.shadow_size = 4;
    a->boss.body_size = 4;
    a->state = 1;
    a->effect_done = 0;

    shadow = ActorMake(ActorShadowUpdate, LOOK_FIRST_SLOTS | LOOK_HELPER | LOOK_ANIMATED | 1);
    shadow->boss.owner = a;
    shadow->boss.shadow_size = 4;
    for (side = RIGHT; side >= LEFT; side--) {
        Actor *arm = ActorMake(EnemyChainArmGrow, LOOK_FIRST_SLOTS | LOOK_HELPER | LOOK_ANIMATED | LOOK_OWN_LINE | 1);

        *chain_arm_own(arm) = (ChainArmOwn){ .number = (u8)side };
        arm->screen_y = 0x07FF;
        arm->plane = 1;
        arm->boss.owner = a;
        own->arms[side] = arm;
    }

    ActorSetAnimation(a, ANIMATION_AHEAD);
    a->boss.routine = body_goes_on;
    a->boss.state++;
    StatusActorSetWeapon(a, WEAPON);
    return false;
}
