/* A great enemy that comes in two forms, throws a missile that steers itself, and has a thing standing by. */
#include "som.h"

enum { HERO_RECORDS = 0xE000 };

/* A script by the direction the character is in. */
static u16 script_by_direction(u32 scripts)
{
    u16 self = rd16(actor_now);

    return rd16(scripts + (u16)(rd16(actor_hero_direction + self) << 1));
}

/* One of two scripts by chance. */
static u16 script_by_chance(u32 scripts)
{
    u16 pick = ActorRandom(1).a;

    return rd16(scripts + (u16)(pick << 1));
}

/* An attack was found. */
static struct r_a16_c attack(u16 script)
{
    return (struct r_a16_c){ script, false };
}

#if !JP
/*
 * @routine C2:3D48 EnemyThrowerStartFirstLook
 * WHAT IT DOES: Start of this enemy in the US version.
 * HOW: Sets the byte $C7 in the record ($A2), which the Japanese version does not do, then starts as there.
 * WAITS: no.
 * Entry: self, the enemy's record. Exit: nothing.
 */
void EnemyThrowerStartFirstLook(u16 self)
{
    ActorSetPictureC7(self);
    EnemyThrowerStart(self);
}
#endif

/*
 * @routine C2:3D4B EnemyThrowerStart
 * WHAT IT DOES: Start of this enemy: its first form brings an actor of its own along.
 * HOW: Only form 0 ($42) makes it.
 * WAITS: no.
 * Entry: self, the enemy's record. Exit: nothing.
 */
void EnemyThrowerStart(u16 self)
{
    if (rd16(actor_variant + self) == 0) {
        (void)ActorMake(at_EnemyThrowerStandbyUpdate, 0x2901);
    }
}

/*
 * @routine C2:3D5A EnemyThrowerChooseMove
 * WHAT IT DOES: Picks the enemy's next move.
 * HOW: With the nearest character close by, one of two scripts now and then (one chance in three, then one in
 * three for the second of them); else the script for the character's direction.
 * WAITS: no.
 * Entry: nothing. Exit: the address of the move's script.
 */
u16 EnemyThrowerChooseMove(void)
{
    u16 self = ActorLookAtNearestEight().x;

    if (ActorNearnessOfHero((u8)rd16(actor_nearest_hero + self)).a < 2 && ActorRandom(2).z) {
        return ActorRandom(2).z ? 0xD09E : 0xD0AA;
    }
    return script_by_direction(thrower_moves);
}

/*
 * @routine C2:3D8C EnemyThrowerChooseAttack
 * WHAT IT DOES: Picks the enemy's attack.
 * HOW: The form in the record ($42) picks one of two routines.
 * WAITS: no.
 * Entry: self, the enemy's record. Exit: the script's address, and true if there is no attack now.
 */
struct r_a16_c EnemyThrowerChooseAttack(u16 self)
{
    return EnemyThrowerAttackTable((u16)(rd16(actor_variant + self) << 1));
}

/*
 * @routine C2:3D98 EnemyThrowerAttackFirst
 * WHAT IT DOES: The first form's attack.
 * HOW: None if the character is in direction 6. Far away one of two scripts, one of them at one chance in
 * three; at middle distance always the same; near by the script for the character's direction.
 * WAITS: no.
 * Entry: nothing. Exit: the script's address, and true if there is no attack now.
 */
struct r_a16_c EnemyThrowerAttackFirst(void)
{
    u16 self = ActorLookAtNearestEight().x;
    u16 direction = rd16(actor_hero_direction + self);
    u16 far;

    if (direction == 6) {
        return (struct r_a16_c){ direction, true };
    }
    far = ActorNearnessOfHero((u8)rd16(actor_nearest_hero + self)).a;
    if (far >= 4) {
        return attack(ActorRandom(2).z ? 0xD0BD : 0xD0BA);
    }
    if (far >= 3) {
        return attack(0xD0BF);
    }
    return attack(script_by_direction(thrower_near_attacks));
}

/*
 * @routine C2:3DDB EnemyThrowerAttackSecond
 * WHAT IT DOES: The second form's attack.
 * HOW: Far away one script at two chances in three, else one of two from a list; at middle distance one of
 * two from another list; near by the script for the character's direction.
 * WAITS: no.
 * Entry: nothing. Exit: the script's address, and false, there is always an attack.
 */
struct r_a16_c EnemyThrowerAttackSecond(void)
{
    u16 self = ActorLookAtNearestEight().x;
    u16 far = ActorNearnessOfHero((u8)rd16(actor_nearest_hero + self)).a;

    if (far >= 3) {
        return attack(ActorRandom(2).z ? script_by_chance(thrower_far_attacks) : 0xD0BA);
    }
    if (far >= 2) {
        return attack(script_by_chance(thrower_middle_attacks));
    }
    return attack(script_by_direction(thrower_near_attacks));
}

/*
 * @routine C2:3E27 EnemyThrowerStandbyUpdate
 * WHAT IT DOES: The state routine of the actor the first form brings along.
 * HOW: The state in $94 picks one of four routines.
 * WAITS: no.
 * Entry: self, the actor's record. Exit: true when it is over, which it never is.
 */
bool EnemyThrowerStandbyUpdate(u16 self)
{
    return EnemyThrowerStandbyStateTable((u16)(rd16(actor_state + self) << 1));
}

/*
 * @routine C2:3E37 EnemyThrowerStandbyStart
 * WHAT IT DOES: First frame of the actor that stands by: its fixed place, its picture and a small shadow.
 * HOW: Animation $E7 at 334 across, 318 down.
 * WAITS: no.
 * Entry: nothing. Exit: false, it goes on.
 */
bool EnemyThrowerStandbyStart(void)
{
    u16 self = rd16(actor_now);

    wr16(actor_map_x + self, 334);
    wr16(actor_map_y + self, 318);
    (void)inc16(actor_state + self);
    wr16(actor_in_use + self, 1);
    ActorSetAnimation(0x00E7, self);
    ActorMakeShadow(1, self);
    return EnemyThrowerStandbyWait();
}

/*
 * @routine C2:3E5A EnemyThrowerStandbyWait
 * WHAT IT DOES: Lets 16 frames go by.
 * HOW: Goes on to the next state after them.
 * WAITS: no.
 * Entry: nothing. Exit: false, it goes on.
 */
bool EnemyThrowerStandbyWait(void)
{
    u16 self = rd16(actor_now);

    if (rd16(actor_frames + self) >= 16) {
        (void)inc16(actor_state + self);
    }
    return false;
}

/*
 * @routine C2:3E69 EnemyThrowerStandbyWatch
 * WHAT IT DOES: Changes the picture once a sign is taken away.
 * HOW: While bit 0 of the word at $7E:CFFF is set nothing happens; then comes animation $E6 and the last
 * state.
 * WAITS: no.
 * Entry: nothing. Exit: false, it goes on.
 */
bool EnemyThrowerStandbyWatch(void)
{
    u16 self = rd16(actor_now);

    if (!(rd16(actors_halted) & 0x0001)) {
        (void)inc16(actor_state + self);
        ActorSetAnimation(0x00E6, self);
    }
    return EnemyThrowerStandbyStay();
}

/*
 * @routine C2:3E7D EnemyThrowerStandbyStay
 * WHAT IT DOES: Nothing more: the actor stays as it is.
 * HOW: A return with the carry clear.
 * WAITS: no.
 * Entry: nothing. Exit: false, it goes on.
 */
bool EnemyThrowerStandbyStay(void)
{
    return false;
}

/*
 * @routine C2:3E7F EnemyThrowerThrow
 * WHAT IT DOES: Throws the missile that steers itself.
 * HOW: A new actor 12 dots to the left of the enemy and 4 below, with its first speed by the character's
 * direction from a table. It keeps the character's number and the enemy's record. With no free actor nothing
 * is thrown.
 * WAITS: no.
 * Entry: self, the enemy's record. Exit: nothing.
 */
void EnemyThrowerThrow(u16 self)
{
    struct r_x16_c made;
    u16 at;

    wr16(actor_scratch_1, rd16(actor_map_x + self));
    wr16(actor_scratch_2, rd16(actor_map_y + self));
    wr16(actor_scratch_5, rd16(actor_nearest_hero + self));
    wr16(actor_scratch_6, self);
    at = (u16)(rd16(actor_hero_direction + self) << 2);
    wr16(actor_scratch_3, rd16(thrown_first_speeds + at));
    wr16(actor_scratch_4, rd16(thrown_first_speeds + 2 + at));
    made = ActorMake(at_EnemyThrownUpdate, 0x2801);
    if (made.c) {
        return;
    }
    wr16(actor_map_x + made.x, (u16)(rd16(actor_scratch_1) - 12));
    wr16(actor_map_y + made.x, (u16)(rd16(actor_scratch_2) + 4));
    wr16(actor_speed_x + made.x, rd16(actor_scratch_3));
    wr16(actor_speed_y + made.x, rd16(actor_scratch_4));
    wr16(actor_nearest_hero + made.x, rd16(actor_scratch_5));
    wr16(actor_owner + made.x, rd16(actor_scratch_6));
}

/*
 * @routine C2:3ED6 EnemyThrownUpdate
 * WHAT IT DOES: The state routine of the missile.
 * HOW: The state in $94 picks one of two routines.
 * WAITS: no.
 * Entry: nothing. Exit: true when it is over.
 */
bool EnemyThrownUpdate(void)
{
    u16 self = rd16(actor_now);

    return EnemyThrownStateTable((u16)(rd16(actor_state + self) << 1));
}

/*
 * @routine C2:3EE4 EnemyThrownStart
 * WHAT IT DOES: First frame of the missile.
 * HOW: Animation $17, on the same layer as the character it is after ($0B), with the routine that moves it
 * through everything. Then it steers for the first time.
 * WAITS: no.
 * Entry: nothing. Exit: true when it is over.
 */
bool EnemyThrownStart(void)
{
    u16 self = rd16(actor_now);
    u16 hero;

    (void)inc16(actor_state + self);
    ActorSetAnimation(0x0017, self);
    wr16(actor_script_place + self, 0);
    wr16(actor_in_use + self, 1);
    hero = rd16(actor_nearest_hero + self);
    hero = (u16)((u16)((u16)(hero << 8 | hero >> 8) << 1) + HERO_RECORDS);
    wr8(actor_plane + self, rd8(actor_plane + hero));
    wr16(actor_move_routine + self, at_ActorMoveFree);
    return EnemyThrownSteer();
}

/*
 * @routine C2:3F12 EnemyThrownSteer
 * WHAT IT DOES: Turns the missile towards its character each frame, and ends it when it hits.
 * HOW: The direction picks a push from the table at DC:E048; the speed stays within 4 dots a frame each way.
 * The count in $B2 looks meant to leave frames out, but the test lets every count below 3 through and the
 * count goes back to 0 each time, so it steers in every frame.
 * WAITS: no.
 * Entry: nothing. Exit: true when it is over.
 */
bool EnemyThrownSteer(void)
{
    u16 self = rd16(actor_now);

    (void)inc16(actor_script_place + self);
    if (rd16(actor_script_place + self) < 3) {
        u16 direction;

        wr16(actor_script_place + self, 0);
        direction = ActorHeroDirection8((u8)rd16(actor_nearest_hero + self)).a;
        self = rd16(actor_now);
        wr16(actor_hero_direction + self, direction);
        wr16(setup_progress, 4);
        wr16(actor_scratch_pointer + 1, 0xDC00);
        wr16(actor_scratch_pointer, 0xE048);
        ActorSpeedUpTowards(self);
    }
    wr16(actor_screen_y + self, rd16(actor_map_y + self));
    return ActorMissileIsOver(self).c;
}
