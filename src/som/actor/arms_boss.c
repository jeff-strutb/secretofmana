/* A boss with two arms on chains of links: the body, which watches the characters and orders the arms. */
#include "som.h"

enum { HERO_RECORDS = 0xE000, ANIMATION_AHEAD = 0x0018 };

/* What the body writes into an arm's $81. */
enum { ARMS_WAVE = 2, ARM_STRIKE = 3, ARMS_END = 4, ARMS_BACK = 5, ARM_FOLD = 6 };

/* A character's number times $200, as this boss works it out: doubled first, then the bytes change places. */
static u16 hero_offset(u16 hero)
{
    u16 doubled = (u16)(hero << 1);

    return (u16)(doubled << 8 | doubled >> 8);
}

/* The same order to both arms. */
static void order_arms(u16 self, u16 order)
{
    u16 arm = rd16(actor_owner + self);

    wr16(actor_spell_waits + 1 + arm, order);
    arm = rd16(actor_script_place + self);
    wr16(actor_spell_waits + 1 + arm, order);
}

/* Orders one arm to fold up, unless it is folded already. */
static bool fold_arm(u16 arm)
{
    if (rd16(actor_mood + 1 + arm) & 0x8000) {
        return false;
    }
    wr16(actor_spell_waits + 1 + arm, ARM_FOLD);
    return true;
}

#if !JP
/*
 * @routine C2:56DB EnemyChainArmsStartMarked
 * WHAT IT DOES: Start of the boss in the US version.
 * HOW: Writes $C7 to field $A2, then goes on as the Japanese version does.
 * WAITS: no.
 * Entry: self, the actor's record. Exit: false, the actor stays.
 */
bool EnemyChainArmsStartMarked(u16 self)
{
    ActorSetPictureC7(self);
    return EnemyChainArmsStart(self);
}
#endif

/*
 * @routine C2:56DE EnemyChainArmsStart
 * WHAT IT DOES: Start of the boss: its own record, and the three actors that belong to it.
 * HOW: A pause of 32 frames; the second form ($42) gets 2 in the low bits of $98. The first extra actor is
 * one of the common follower, the other two are the arms, made in the order 1, 0; an arm has its number in
 * $7A and the body's record in $B0, and the body keeps the arms' records in $B0 and $B2. If no actor is
 * free the maker hands back 9 in place of a record and the words go to low memory. Ends with animation $18,
 * the routine for each frame, and the attack values of weapon number $60.
 * WAITS: no.
 * Entry: self, the actor's record. Exit: false, the actor stays.
 */
bool EnemyChainArmsStart(u16 self)
{
    struct r_x16_c made;

    wr16(actor_attack_choice + self, 0x0020);
    if (rd16(actor_variant + self) != 0) {
        u16 look = (u16)(rd16(actor_look + self) & 0xFFFC);

        wr16(actor_look + self, look | 0x0002);
    }
    EnemyChainArmsBodySetLimit(self);
    ActorSetAttackWait(self);
    wr16(actor_altitude + self, 0);
    wr16(actor_feet + self, 0);
    wr16(actor_shadow_size + self, 4);
    wr16(actor_body_size + self, 4);
    wr16(actor_in_use + self, 1);

    made = ActorMake(at_ActorShadowUpdate, 0x3801);
    wr16(actor_owner + made.x, rd16(actor_now));
    wr16(actor_shadow_size + made.x, 4);

    wr16(boss_scratch_2, 1);
    do {
        u16 arm, slot;

        arm = ActorMake(at_EnemyChainArmGrow, 0x3821).x;
        wr16(actor_step + arm, rd16(boss_scratch_2));
        wr16(actor_screen_y + arm, 0x07FF);
        wr16(actor_plane + arm, 1);
        wr16(actor_owner + arm, rd16(actor_now));
        slot = (u16)(rd16(boss_scratch_2) << 1);
        slot = (u16)(slot + rd16(actor_now));
        wr16(actor_owner + slot, arm);
    } while ((dec16(boss_scratch_2) & 0x8000) == 0);

    ActorSetAnimation(ANIMATION_AHEAD, rd16(actor_now));
    self = rd16(actor_now);
    wr16(actor_routine + self, at_EnemyChainArmsBodyUpdate);
    inc16(actor_state + self);
    StatusDoorActorSetKind(0x60, self);
    return false;
}

/*
 * @routine C2:5775 EnemyChainArmsBodyUpdate
 * WHAT IT DOES: One frame of the body: look at the characters, attack, see to hits taken.
 * HOW: Each of the three steps is left out while an arm still has an order it has not taken up.
 * WAITS: no.
 * Entry: nothing. Exit: false, the actor stays.
 */
bool EnemyChainArmsBodyUpdate(void)
{
    if (!EnemyChainArmsOrderWaiting(EnemyChainArmsBodyLook()) && !EnemyChainArmsOrderWaiting(EnemyChainArmsBodyAttack())) {
        EnemyChainArmsBodyHurt();
    }
    return false;
}

/*
 * @routine C2:578A EnemyChainArmsOrderWaiting
 * WHAT IT DOES: Tells whether an arm still has an order waiting.
 * HOW: Looks at $81 in the records of both arms.
 * WAITS: no.
 * Entry: self, the body's record. Exit: true if an order waits.
 */
bool EnemyChainArmsOrderWaiting(u16 self)
{
    u16 arm = rd16(actor_owner + self);

    if (rd16(actor_spell_waits + 1 + arm) != 0) {
        return true;
    }
    arm = rd16(actor_script_place + self);
    return rd16(actor_spell_waits + 1 + arm) != 0;
}

/*
 * @routine C2:579E EnemyChainArmsBodyLook
 * WHAT IT DOES: Turns the body to the nearest character.
 * HOW: While its condition ($190, $60) forbids it, while the pause in $B8 runs, or with a speed ($2D) of 0,
 * it looks straight ahead. Else the direction to the character, one of 8, picks a word: the low digit is
 * added to animation $18, bits 14 and 15 say how the picture is turned over (bits 6 and 7 of $98).
 * WAITS: no.
 * Entry: nothing. Exit: the body's record.
 */
u16 EnemyChainArmsBodyLook(void)
{
    u16 hero = ActorFindNearestHero().a;
    u16 self = rd16(actor_now);
    bool free;

    wr16(actor_nearest_hero + self, hero);
    free = (rd16(actor_conditions + self) & 0x8003) == 0 && (rd16(actor_effect + self) & 0x00E0) == 0;
    if (free) {
        if (rd16(actor_attack_choice + self) != 0) {
            dec16(actor_attack_choice + self);
            free = false;
        } else {
            u16 quarter = (u16)(rd16(actor_pause + self) >> 2);

            free = quarter < rd16(actor_pause + self);
        }
    }
    if (!free) {
        if (rd16(actor_animation + self) != ANIMATION_AHEAD) {
            ActorSetAnimation(ANIMATION_AHEAD, self);
        }
        return self;
    }

    u16 direction = ActorHeroDirection8((u8)rd16(actor_nearest_hero + self)).a;
    u16 entry, animation;

    self = rd16(actor_now);
    wr16(actor_hero_direction + self, direction);
    entry = rd16(arms_body_looks + (u16)(direction << 1));
    self = rd16(actor_now);
    wr16(boss_scratch_1, entry);
    animation = (u16)((entry & 0x000F) + ANIMATION_AHEAD);
    if (animation != rd16(actor_animation + self)) {
        u16 flips;

        ActorSetAnimation(animation, self);
        wr16(boss_scratch_2, rd16(actor_look + self) & 0xFF3F);
        flips = rd16(boss_scratch_1 + 1) & 0x00C0;
        wr16(actor_look + self, flips | rd16(boss_scratch_2));
    }
    return self;
}

/*
 * @routine C2:581D EnemyChainArmsBodyAttack
 * WHAT IT DOES: When its time has come, the body attacks: an arm strikes, or it casts a spell.
 * HOW: The time is up when $AD has reached the speed in $2D. With the character under 8 steps of 16 away,
 * seven times in eight the arm on his side ($B2 right, $B0 left) is told to strike at him, with the attack
 * values of one of four weapon numbers, $60 to $63. Else both arms are called back and by chance (two in
 * three) it is a flying spell, number 9 for the first form and 0 or $1B for the second; or one from the
 * common list, $0107 at all characters while it has more than a quarter of its hit points, else $020B on
 * itself.
 * WAITS: no.
 * Entry: nothing. Exit: the body's record.
 */
u16 EnemyChainArmsBodyAttack(void)
{
    enum { AT_ALL_HEROES = 0x0107, ON_ITSELF = 0x020B };
    u16 self = rd16(actor_now);
    u16 speed = rd16(actor_pause + self);
    u16 far, chance, quarter;

    if (speed >= rd16(actor_rested + self)) {
        return self;
    }
    wr16(actor_rested + self, 0);
    far = ActorDistanceSteps((u8)rd16(actor_nearest_hero + self)).a;
    self = rd16(actor_now);
    if (far < 8) {
        chance = ActorRandom(7).a;
        self = rd16(actor_now);
        if (chance != 0) {
            u16 weapon, hero, arm, hero_across;

            wr16(actor_attack_choice + self, 8);
            weapon = (u16)(ActorRandom(3).a + 0x0060);
            StatusDoorActorSetKind((u8)weapon, rd16(actor_now));
            self = rd16(actor_now);
            hero = (u16)(hero_offset(rd16(actor_nearest_hero + self)) + HERO_RECORDS);
            hero_across = rd16(hero_x + hero);
            arm = rd16((hero_across >= rd16(actor_map_x + self) ? actor_script_place : actor_owner) + self);
            wr16(actor_spell_waits + 1 + arm, ARM_STRIKE);
            wr16(actor_nearest_hero + arm, rd16(actor_nearest_hero + self));
            return self;
        }
    }

    wr16(actor_attack_choice + self, 0x0020);
    order_arms(self, ARMS_BACK);
    chance = ActorRandom(2).a;
    wr16(boss_scratch_1, chance);
    self = rd16(actor_now);
    if (chance != 0) {
        wr16(actor_nearest_hero + self, 4);
        if (rd16(actor_variant + self) == 0) {
            return EnemyChainArmsBodyCastFlying(0x0009);
        }
        dec16(boss_scratch_1);
        return EnemyChainArmsBodyCastFlying(rd16(boss_scratch_1) == 0 ? 0x001B : 0x0000);
    }
    quarter = (u16)(rd16(actor_hit_points_full + self) >> 2);
    return EnemyChainArmsBodyCastListed(quarter < rd16(actor_hit_points + self) ? AT_ALL_HEROES : ON_ITSELF).x;
}

/*
 * @routine C2:58EF EnemyChainArmsBodyCastFlying
 * WHAT IT DOES: Sends a flying spell off from the body.
 * HOW: The number is both the weapon number for the attack values and the spell. The spell starts at the
 * body's own place (no shift in $0295 and $0297) for the target in $A9.
 * WAITS: no.
 * Entry: spell, its number. Exit: what the maker of the spell hands back, its record.
 */
u16 EnemyChainArmsBodyCastFlying(u16 spell)
{
    u16 self, target;

    wr16(boss_scratch_1, spell);
    StatusDoorActorSetKind((u8)spell, rd16(actor_now));
    self = rd16(actor_now);
    target = rd16(actor_nearest_hero + self);
    wr16(actor_scratch_1, 0);
    wr16(actor_scratch_2, 0);
    return EnemyMakeSpellActor(rd16(boss_scratch_1), self, target);
}

/*
 * @routine C2:5906 EnemyChainArmsBodyCastListed
 * WHAT IT DOES: Casts a spell from the common list if the body has magic points left.
 * HOW: Hands the spell on, then notes the caster at $0360. Without magic points it pulls the return address
 * and returns for its caller, who had nothing more to do anyway.
 * WAITS: no.
 * Entry: spell, its number, with who it is for in the high byte. Exit: the body's record; drop when it
 * returned for its caller too.
 */
struct r_x16_drop EnemyChainArmsBodyCastListed(u16 spell)
{
    u16 self = rd16(actor_now);
    struct r_x16_y16 cast;

    wr16(boss_scratch_1, spell);
    if (rd8(actor_magic_points + self) == 0) {
        return (struct r_x16_drop){ self, true };
    }
    cast = EnemyPrepareSpell(rd16(boss_scratch_1), self, 0);
    wr16(spell_caster, rd16(actor_now));
    return (struct r_x16_drop){ cast.x, false };
}

/*
 * @routine C2:5920 EnemyChainArmsBodySetLimit
 * WHAT IT DOES: Works out at how many hit points the body next folds an arm.
 * HOW: What it has now less a part of its full number: half for the first form, a sixth for the second; not
 * below 0. The division is done by the hardware. The result goes to $BE.
 * WAITS: no; the six NOPs give the divider its time.
 * Entry: self, the body's record. Exit: nothing.
 */
void EnemyChainArmsBodySetLimit(u16 self)
{
    u16 limit;

    wr16(WRDIVL, rd16(actor_hit_points_full + self));
    wr8(WRDIVB, rd8(actor_variant + self) == 0 ? 2 : 6);
    limit = rd16(actor_hit_points + self);
    limit = (u16)(limit - rd16(RDDIVL));
    if (limit & 0x8000) {
        limit = 0;
    }
    wr16(actor_struck_script + self, limit);
}

/*
 * @routine C2:5951 EnemyChainArmsBodyHurt
 * WHAT IT DOES: Sees to the hits the body has taken: folds an arm, sets the arms waving, or starts its end.
 * HOW: Down to the limit in $BE, the next limit is set and one arm that is not folded folds up: arm 0 is
 * tried first when a comparison meant for the character's place says so, else arm 1, then arm 0. The place
 * looked at is $7E:0002 plus the number times $200, without the $E000 where the records are, so it is not
 * the character's place: a slip in the original. Otherwise a hit since the last frame sets both arms
 * waving. When bit 15 of $190 shows that the body is beaten, both arms end too and the body goes to its
 * last states.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EnemyChainArmsBodyHurt(void)
{
    u16 self = rd16(actor_now);
    u16 limit = rd16(actor_struck_script + self);
    bool folds = false;

    if (limit != 0 && limit >= rd16(actor_hit_points + self)) {
        u16 wrong_x;

        EnemyChainArmsBodySetLimit(self);
        wr16(actor_first_script + self, rd16(actor_struck_choice + self));
        self = rd16(actor_now);
        wrong_x = rd16(hero_x + hero_offset(rd16(actor_nearest_hero + self)));
        if (wrong_x >= rd16(actor_map_x + self)) {
            folds = fold_arm(rd16(actor_owner + self));
        }
        folds = folds || fold_arm(rd16(actor_script_place + self)) || fold_arm(rd16(actor_owner + self));
    }
    if (!folds && ActorWasStruck(self)) {
        order_arms(rd16(actor_now), ARMS_WAVE);
    }

    self = rd16(actor_now);
    if (rd16(actor_conditions + self) & 0x8000) {
        order_arms(self, ARMS_END);
        wr16(actor_routine + self, at_EnemyChainArmsEndUpdate);
        wr16(actor_state + self, 0);
    }
}

/*
 * @routine C2:59DD EnemyChainArmsEndUpdate
 * WHAT IT DOES: One frame of the beaten body.
 * HOW: The state in $94 picks the routine: 0 to 2 are the common end of a boss. The six words after those
 * are the arms' routines, which the arms find through the same table by the number of an order.
 * WAITS: no.
 * Entry: self, the actor's record. Exit: true when the actor is to go.
 */
bool EnemyChainArmsEndUpdate(u16 self)
{
    u16 index = (u16)(rd16(actor_state + self) << 1);

    return EnemyChainArmsEndStateTable(index, index);
}
