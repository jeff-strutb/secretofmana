/* A boss that comes down from above: its start, its choice of moves and attacks, its flight. */
#include "som.h"

enum { HERO_RECORDS = 0xE000, FIELD_34_HIGH = 0x00F0 };

/* Where a character's record of $200 bytes stands. */
static u16 hero_record(u16 hero)
{
    u16 swapped = (u16)(hero << 8 | hero >> 8);

    return (u16)((u16)(swapped << 1) + HERO_RECORDS);
}

/* Word number `n` of a table. */
static u16 word_of(u32 table, u16 n)
{
    return rd16(table + (u16)(n << 1));
}

/* One of a table's scripts by chance: `last` is the highest number that may come up. */
static struct r_a16_c random_script(u32 table, u8 last)
{
    u16 pick = ActorRandom(last).a;

    return (struct r_a16_c){ word_of(table, pick), false };
}

/* Clears bits 4 to 7 of field $34. */
static void clear_field_34_high(void)
{
    clear16(actor_struck_marks + rd16(actor_now), FIELD_34_HIGH);
}

/* True when the character is under 3 steps of 16 away and in one of the directions 0, 1, 2 and 7. */
static bool hero_in_reach(void)
{
    u16 self = rd16(actor_now);
    u16 direction;

    if (ActorDistanceSteps((u8)rd16(actor_nearest_hero + self)).a >= 3) {
        return false;
    }
    self = rd16(actor_now);
    direction = ActorHeroDirection8((u8)rd16(actor_nearest_hero + self)).a;
    return direction < 3 || direction >= 7;
}

/* The choice both forms of the boss make, each with its own scripts. */
static struct r_a16_c choose_attack(u32 seldom, u32 usual, u32 again, u16 at_last)
{
    u16 self = rd16(actor_now);

    if (rd16(actor_mode + self) == 0) {
        if (ActorRandom(3).a == 0) {
            clear_field_34_high();
            return random_script(seldom, 1);
        }
        if (hero_in_reach()) {
            return (struct r_a16_c){ VER(0xDB26, 0xDB4A), false };
        }
        return random_script(usual, 1);
    }
    if (ActorRandom(2).a != 0) {
        self = rd16(actor_now);
        if ((rd16(actor_struck_marks + self) & 0x0060) == 0) {
            return random_script(again, 2);
        }
    }
    clear_field_34_high();
    return (struct r_a16_c){ at_last, false };
}

#if !JP
/*
 * @routine C2:53F1 EnemyFallerStartMarked
 * WHAT IT DOES: Start of the boss in the US version.
 * HOW: Writes $C7 to field $A2, then goes on as the Japanese version does.
 * WAITS: no.
 * Entry: self, the actor's record. Exit: nothing.
 */
void EnemyFallerStartMarked(u16 self)
{
    ActorSetPictureC7(self);
    EnemyFallerStart(self);
}
#endif

/*
 * @routine C2:53F4 EnemyFallerStart
 * WHAT IT DOES: Start of the boss: puts it high up, with nothing done yet.
 * HOW: Clears $7E and $BE, height $400, field $A7 at 5. The form ($42) is looked at but makes no
 * difference.
 * WAITS: no.
 * Entry: self, the actor's record. Exit: nothing.
 */
void EnemyFallerStart(u16 self)
{
    wr16(actor_mode + self, 0);
    wr16(actor_struck_script + self, 0);
    wr16(actor_altitude + self, 0x0400);
    wr16(actor_shadow_size + self, 5);
    (void)rd16(actor_variant + self);
}

/*
 * @routine C2:540C EnemyFallerChooseMove
 * WHAT IT DOES: Picks the boss's next move by the nearest character's distance and direction.
 * HOW: One table of four scripts for under 3 steps of 16 away, one for farther off.
 * WAITS: no.
 * Entry: nothing. Exit: the address of the move's script.
 */
u16 EnemyFallerChooseMove(void)
{
    u16 self = ActorLookAtNearestFour();
    struct r_a16_x16 far = ActorDistanceSteps((u8)rd16(actor_nearest_hero + self));
    u16 direction = rd16(actor_hero_direction + far.x);

    return word_of(far.a < 3 ? faller_near_moves : faller_far_moves, direction);
}

/*
 * @routine C2:542E EnemyFallerChooseAttack
 * WHAT IT DOES: Picks the boss's next attack.
 * HOW: Turns to the nearest character; then the form in the record ($42) picks one of two routines.
 * WAITS: no.
 * Entry: nothing. Exit: the address of the attack's script, and false.
 */
struct r_a16_c EnemyFallerChooseAttack(void)
{
    u16 self = ActorLookAtNearestFour();

    return EnemyFallerAttackTable((u16)(rd16(actor_variant + self) << 1));
}

/*
 * @routine C2:543D EnemyFallerAttackFirst
 * WHAT IT DOES: The first form's choice of attack.
 * HOW: With $7E at 0: one time in four a script of the seldom pair, else the close attack if the character
 * is near and well placed, else one of the usual pair. With $7E set: two times in three one of three
 * scripts as long as bits 5 and 6 of $34 are off, else a last script. The seldom and the last one clear
 * bits 4 to 7 of $34.
 * WAITS: no.
 * Entry: nothing. Exit: the address of the attack's script, and false.
 */
struct r_a16_c EnemyFallerAttackFirst(void)
{
    return choose_attack(faller_seldom_attacks, faller_usual_attacks, faller_second_attacks, VER(0xDB29, 0xDB4D));
}

/*
 * @routine C2:54C7 EnemyFallerAttackSecond
 * WHAT IT DOES: The second form's choice of attack.
 * HOW: Once, as long as $BE is 0 and the hit points count as 3 quarters or more, a script of its own. After
 * that as the first form, with other scripts.
 * WAITS: no.
 * Entry: nothing. Exit: the address of the attack's script, and false.
 */
struct r_a16_c EnemyFallerAttackSecond(void)
{
    u16 self = rd16(actor_now);

    if (rd16(actor_struck_script + self) == 0) {
        u16 quarters = ActorOwnLoss().a;

        self = rd16(actor_now);
        if (quarters >= 3) {
            wr16(actor_struck_script + self, 1);
            return (struct r_a16_c){ VER(0xDB38, 0xDB5C), false };
        }
    }
    return choose_attack(faller_form2_seldom_attacks, faller_form2_usual_attacks, faller_form2_second_attacks, VER(0xDB48, 0xDB6C));
}

/*
 * @routine C2:556D EnemyFallerHurtScript
 * WHAT IT DOES: Names the script to go on with when the boss is hit.
 * HOW: It is always the same one.
 * WAITS: no.
 * Entry: nothing. Exit: the script's address.
 */
u16 EnemyFallerHurtScript(void)
{
    return VER(0xDB08, 0xDB2C);
}

/*
 * @routine C2:5571 EnemyFallerNothing
 * WHAT IT DOES: Nothing: the boss has no work of its own here.
 * HOW: An empty routine.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EnemyFallerNothing(void)
{
}

/*
 * @routine C2:5572 EnemyFallerDie
 * WHAT IT DOES: Script order: starts the common end of a boss.
 * HOW: A call.
 * WAITS: no.
 * Entry: self, the actor's record. Exit: nothing.
 */
void EnemyFallerDie(u16 self)
{
    (void)EnemyDefeatFlash(self);
}

/*
 * @routine C2:5576 EnemyFallerDeathFlash
 * WHAT IT DOES: A frame of the boss's end: bursts and turning colours.
 * HOW: A burst every fourth frame, by the count in $96; the colours turn every frame.
 * WAITS: no.
 * Entry: self, the actor's record. Exit: nothing.
 */
void EnemyFallerDeathFlash(u16 self)
{
    if ((rd16(actor_frames + self) & 3) == 0) {
        EnemyDefeatMakeFlash();
    }
    ActorTurnRowColours();
}

/*
 * @routine C2:5586 EnemyFallerWake
 * WHAT IT DOES: Script order: ends the boss's condition in $60 and puts its colours right.
 * HOW: Clears $60, asks for message $8A00, loads colour set $2F into rows 13 and 14.
 * WAITS: no.
 * Entry: self, the actor's record. Exit: nothing.
 */
void EnemyFallerWake(u16 self)
{
    enum { COLOURS = 0x002F };

    wr16(actor_effect + self, 0);
    (void)ActorAskForMessage(0x8A00);
    (void)EffectColorsSet(COLOURS, 0x000D);
    (void)EffectColorsSet(COLOURS, 0x000E);
}

/*
 * @routine C2:55A2 EnemyFallerCatch
 * WHAT IT DOES: Catches the character the boss is after and draws him to it.
 * HOW: Only if none of the bits $C568 of his $190 is on and his $60 is 0. He gets animation 7, bit 0 of
 * $190 and 32 in $1B4, and is put 16 dots right of the boss and 1 in front.
 * WAITS: no.
 * Entry: self, the actor's record. Exit: nothing.
 */
void EnemyFallerCatch(u16 self)
{
    u16 hero = hero_record(rd16(actor_nearest_hero + self));

    if ((rd16(actor_conditions + hero) & 0xC568) == 0 && rd8(actor_effect + hero) == 0) {
        wr8(actor_act_wanted + hero, 0x07);
        set8(actor_conditions + hero, 0x01);
        wr8(actor_held_time + hero, 0x20);
        wr16(hero_x + hero, (u16)(rd16(actor_map_x + self) + 0x0010));
        wr16(hero_y + hero, (u16)(rd16(actor_map_y + self) + 1));
    }
}

/*
 * @routine C2:55E3 EnemyFallerThrow
 * WHAT IT DOES: Lets go of the character the boss had caught.
 * HOW: He comes 2 dots forward, gets animation $0E unless his $60 is in use, and his $1B4 becomes 1.
 * WAITS: no.
 * Entry: self, the actor's record. Exit: nothing.
 */
void EnemyFallerThrow(u16 self)
{
    u16 hero = hero_record(rd16(actor_nearest_hero + self));

    wr16(hero_y + hero, (u16)(rd16(hero_y + hero) + 2));
    if (rd8(actor_effect + hero) == 0) {
        wr8(actor_act_wanted + hero, 0x0E);
    }
    wr8(actor_held_time + hero, 1);
}

/*
 * @routine C2:560B EnemyFallerAim
 * WHAT IT DOES: Script order: sets the speed so that the boss is at the character's place soon.
 * HOW: Hands 12 to the common routine that shares the way out among so many steps.
 * WAITS: no.
 * Entry: self, the actor's record. Exit: nothing.
 */
void EnemyFallerAim(u16 self)
{
    ActorSpeedStraightAtHero(0x000C, self);
}

/* True when the actor stands in a wall or on a character. */
static bool blocked(u16 *self)
{
    struct r_x16_c hit = ActorTouchesWall(*self);

    if (!hit.c) {
        hit = ActorTouchesHero(hit.x);
    }
    *self = hit.x;
    return hit.c;
}

/* One axis of the bounce: goes on, and if that is blocked goes back and turns the speed about. */
static u16 bounce_along(u16 self, u32 place, u32 speed)
{
    u16 at = rd16(place + self);

    wr16(place + self, (u16)(at + rd16(speed + self)));
    if (blocked(&self)) {
        at = rd16(place + self);
        wr16(place + self, (u16)(at - rd16(speed + self)));
        wr16(speed + self, (u16)-rd16(speed + self));
    }
    return self;
}

/*
 * @routine C2:5612 EnemyFallerBounce
 * WHAT IT DOES: Movement each frame: a straight flight that bounces off walls and characters.
 * HOW: Across first, then up and down; a blocked axis goes back and its speed changes sign.
 * WAITS: no.
 * Entry: self, the actor's record. Exit: nothing.
 */
void EnemyFallerBounce(u16 self)
{
    self = bounce_along(self, actor_map_x, actor_speed_x);
    (void)bounce_along(self, actor_map_y, actor_speed_y);
}

/*
 * @routine C2:5663 EnemyFallerChase
 * WHAT IT DOES: Movement each frame: straight after the character the boss is after.
 * HOW: The direction to him, one of 8, picks a speed of 2 dots a frame from a table; the common movement
 * routine does the rest.
 * WAITS: no.
 * Entry: self, the actor's record. Exit: nothing.
 */
void EnemyFallerChase(u16 self)
{
    u16 hero = hero_record(rd16(actor_nearest_hero + self));
    u16 entry;

    wr16(multiply_a, rd16(hero_x + hero));
    wr16(multiply_b, rd16(hero_y + hero));
    wr16(product_low, rd16(actor_map_x + self));
    wr16(remainder, rd16(actor_map_y + self));
    entry = (u16)(ActorDirectionOf8() << 2);
    wr16(actor_scratch_1, rd16(faller_chase_speeds + entry));
    wr16(actor_scratch_2, rd16(faller_chase_speeds + 2 + entry));
    self = rd16(actor_now);
    wr16(actor_speed_x + self, rd16(actor_scratch_1));
    wr16(actor_speed_y + self, rd16(actor_scratch_2));
    ActorMoveWhole(self);
}

/*
 * @routine C2:56C3 EnemyFallerLanded
 * WHAT IT DOES: Tells whether the boss is down, and if so puts it on the ground.
 * HOW: From a height of 32 or less the height becomes 0 and the movement routine is taken off.
 * WAITS: no.
 * Entry: self, the actor's record. Exit: true when it is down.
 */
bool EnemyFallerLanded(u16 self)
{
    u16 above = (u16)(rd16(actor_altitude + self) - 0x0020);

    if (above != 0 && (above & 0x8000) == 0) {
        return false;
    }
    wr16(actor_altitude_part + self, 0);
    wr16(actor_altitude + self, 0);
    wr16(actor_move_routine + self, 0);
    return true;
}
