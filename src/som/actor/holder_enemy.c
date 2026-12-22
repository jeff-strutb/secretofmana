/* A boss that catches a character: its choice of moves, the hold, its swaying flight and its end. */
#include "som.h"

enum { HERO_RECORDS = 0xE000, SWAY_STEP = 0x0020, SWAY_WIDTH = 8 };

/* Where a character's record of $200 bytes stands. */
static u16 hero_record(u16 hero)
{
    u16 swapped = (u16)(hero << 8 | hero >> 8);

    return (u16)((u16)(swapped << 1) + HERO_RECORDS);
}

/* The sine of the actor's sway angle, times the width of the sway, left at $0257. */
static void sway_offset(u16 self)
{
    wr16(multiply_a, ActorSine(rd16(actor_mode + self)).a);
    wr16(multiply_b, SWAY_WIDTH);
    ActorMultiplySignedWords();
}

/* What both sways begin with: the middle moves on, the angle turns, the place across is set. */
static u16 sway_across(u16 self)
{
    EnemyHolderMoveMiddle(self);
    wr16(actor_mode + self, (u16)(rd16(actor_mode + self) + SWAY_STEP));
    return EnemyHolderSwayAcross(self);
}

/*
 * @routine C2:7661 EnemyHolderChooseMove
 * WHAT IT DOES: Picks the boss's next move by how far away the nearest character is and which way he stands.
 * HOW: The distance counts in steps of 16. Nearer than 3 steps the move comes from a table by direction,
 * one table for each form of the boss ($42). Farther off the first form takes another table by direction,
 * but from 6 steps on one time in eight a script of its own; the second form takes one of three scripts by
 * chance.
 * WAITS: no.
 * Entry: nothing. Exit: the address of the move's script, and false.
 */
struct r_a16_c EnemyHolderChooseMove(void)
{
    enum { NEAR = 3, FAR = 6 };
    u16 hero = ActorFindNearestHero().a;
    u16 self = rd16(actor_now);
    u16 direction, form;
    struct r_a16_x16 far;

    wr16(actor_nearest_hero + self, hero);
    (void)ActorHeroDirection4((u8)hero);
    direction = rd16(picture_scratch_2);
    self = rd16(actor_now);
    wr16(actor_hero_direction + self, direction);

    form = rd16(actor_variant + self);
    far = ActorDistanceSteps((u8)rd16(actor_nearest_hero + self));
    if (far.a < NEAR) {
        u16 entry = (u16)(rd16(actor_hero_direction + far.x) << 1);

        return (struct r_a16_c){ rd16((form == 0 ? enemy_holder_near_scripts : enemy_holder_near_scripts_2) + entry), false };
    }
    if (form != 0) {
        u16 pick = ActorRandom(2).a;

        return (struct r_a16_c){ rd16(enemy_holder_far_scripts_2 + (u16)(pick << 1)), false };
    }
    if (far.a >= FAR && ActorRandom(7).a == 0) {
        return (struct r_a16_c){ VER(0xED63, 0xED87), false };
    }
    self = rd16(actor_now);
    return (struct r_a16_c){ rd16(enemy_holder_far_scripts + (u16)(rd16(actor_hero_direction + self) << 1)), false };
}

/*
 * @routine C2:76D1 EnemyHolderLookUpTurn
 * WHAT IT DOES: Looks up the script for the direction the character is in.
 * HOW: The direction ($AB) picks the script's address from a table.
 * WAITS: no.
 * Entry: self, the actor's record. Exit: the script's address.
 */
u16 EnemyHolderLookUpTurn(u16 self)
{
    u16 direction = rd16(actor_hero_direction + self);

    return rd16(enemy_holder_turn_scripts + (u16)(direction << 1));
}

/*
 * @routine C2:76E3 EnemyHolderCatch
 * WHAT IT DOES: Catches the character the boss is after, so that he can do nothing.
 * HOW: Only if fields $60 and $0E of his record are both 0. Then animation $24 goes to $1E5, bit 7 is set in
 * $0E, bit 0 in $190, and $1B4 becomes $20.
 * WAITS: no.
 * Entry: self, the actor's record. Exit: nothing.
 */
void EnemyHolderCatch(u16 self)
{
    u16 hero = hero_record(rd16(actor_nearest_hero + self));

    if (rd8(actor_effect + hero) == 0 && rd8(actor_look_marks + hero) == 0) {
        wr8(actor_act_wanted + hero, 0x24);
        set8(actor_look_marks + hero, 0x80);
        set8(actor_conditions + hero, 0x01);
        wr8(actor_held_time + hero, 0x20);
    }
}

/*
 * @routine C2:7716 EnemyHolderSwayDown
 * WHAT IT DOES: Movement each frame: goes on while swaying on a slant, right and down together.
 * HOW: The middle of the sway moves at the actor's speed, the angle turns by $20 of $400, and the same sine
 * is added to the place across and to the place up and down.
 * WAITS: no.
 * Entry: self, the actor's record. Exit: nothing.
 */
void EnemyHolderSwayDown(u16 self)
{
    EnemyHolderSwayWith(sway_across(self));
}

/*
 * @routine C2:772A EnemyHolderSwayUp
 * WHAT IT DOES: Movement each frame: goes on while swaying on the other slant, right and up together.
 * HOW: As the first sway, but the sine is taken from the place up and down.
 * WAITS: no.
 * Entry: self, the actor's record. Exit: nothing.
 */
void EnemyHolderSwayUp(u16 self)
{
    EnemyHolderSwayAgainst(sway_across(self));
}

/*
 * @routine C2:773E EnemyHolderMoveMiddle
 * WHAT IT DOES: Moves the middle of the sway on by the actor's speed.
 * HOW: The middle is $0358 across and $035C down, the speed $3C and $40 of the record.
 * WAITS: no.
 * Entry: self, the actor's record. Exit: nothing.
 */
void EnemyHolderMoveMiddle(u16 self)
{
    u16 middle = rd16(boss_own_word_1);

    middle = (u16)(middle + rd16(actor_speed_x + self));
    wr16(boss_own_word_1, middle);
    middle = rd16(boss_own_word_2);
    middle = (u16)(middle + rd16(actor_speed_y + self));
    wr16(boss_own_word_2, middle);
}

/*
 * @routine C2:7753 EnemyHolderSwayAcross
 * WHAT IT DOES: Sets the place across from the middle and the sway.
 * HOW: Sine of the angle in $7E times 8, plus the middle.
 * WAITS: no.
 * Entry: self, the actor's record. Exit: the actor's record.
 */
u16 EnemyHolderSwayAcross(u16 self)
{
    u16 place;

    sway_offset(self);
    self = rd16(actor_now);
    place = rd16(product_low + 1);
    place = (u16)(place + rd16(boss_own_word_1));
    wr16(actor_map_x + self, place);
    return self;
}

/*
 * @routine C2:776F EnemyHolderSwayWith
 * WHAT IT DOES: Sets the place up and down from the middle and the sway, down when the actor goes right.
 * HOW: The middle plus the sine of the angle in $7E times 8.
 * WAITS: no.
 * Entry: self, the actor's record. Exit: nothing.
 */
void EnemyHolderSwayWith(u16 self)
{
    u16 place;

    sway_offset(self);
    self = rd16(actor_now);
    place = rd16(boss_own_word_2);
    place = (u16)(place + rd16(product_low + 1));
    wr16(actor_map_y + self, place);
}

/*
 * @routine C2:778B EnemyHolderSwayAgainst
 * WHAT IT DOES: Sets the place up and down from the middle and the sway, up when the actor goes right.
 * HOW: The middle less the sine of the angle in $7E times 8.
 * WAITS: no.
 * Entry: self, the actor's record. Exit: nothing.
 */
void EnemyHolderSwayAgainst(u16 self)
{
    u16 place;

    sway_offset(self);
    self = rd16(actor_now);
    place = rd16(boss_own_word_2);
    place = (u16)(place - rd16(product_low + 1));
    wr16(actor_map_y + self, place);
}

/*
 * @routine C2:7A29 EnemyHolderLetGo
 * WHAT IT DOES: Lets the caught character go.
 * HOW: If field $60 of his record is 0 and the boss itself is not beaten (bit 7 of $190) animation $0E goes
 * to $1E5. In any case $1B4 becomes 1 and bit 7 of $0E is cleared.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EnemyHolderLetGo(void)
{
    u16 self = rd16(actor_now);
    u16 hero = hero_record(rd16(actor_nearest_hero + self));

    if (rd8(actor_effect + hero) == 0 && !(rd8(actor_conditions + self) & 0x80)) {
        wr8(actor_act_wanted + hero, 0x0E);
    }
    wr8(actor_held_time + hero, 0x01);
    clear8(actor_look_marks + hero, 0x80);
}

/*
 * @routine C2:7A56 EnemyHolderDeathStart
 * WHAT IT DOES: First step of the boss's end: lets the character go and starts the end every boss has.
 * HOW: Waits until the low byte of field $60 is 0.
 * WAITS: no.
 * Entry: nothing. Exit: false, the boss stays.
 */
bool EnemyHolderDeathStart(void)
{
    u16 self = rd16(actor_now);

    if ((rd16(actor_effect + self) & 0x00FF) == 0) {
        inc16(actor_state + self);
        (void)EnemyDefeatFlash(EnemyHolderRelease());
    }
    return false;
}

/*
 * @routine C2:7A6B EnemyHolderDeathFlash
 * WHAT IT DOES: Second step of the boss's end: its colours run for 24 frames.
 * HOW: Turns its colour sets by one colour a frame; after that $A7 is cleared and the next step follows.
 * WAITS: no.
 * Entry: nothing. Exit: false, the boss stays.
 */
bool EnemyHolderDeathFlash(void)
{
    u16 self = rd16(actor_now);

    if (rd16(actor_frames + self) < 0x0018) {
        ActorTurnRowColours();
        return false;
    }
    wr16(actor_shadow_size + self, 0);
    inc16(actor_state + self);
    return false;
}

/*
 * @routine C2:7A82 EnemyHolderDeathBurst
 * WHAT IT DOES: Third step of the boss's end: it bursts, with a sound and a flash of colour.
 * HOW: Look word $9811, animation $15C, sound order $8A00 and palette $48 into colour set 15.
 * WAITS: no.
 * Entry: nothing. Exit: false, the boss stays.
 */
bool EnemyHolderDeathBurst(void)
{
    u16 self = rd16(actor_now);

    inc16(actor_state + self);
    wr16(actor_look + self, 0x9811);
    ActorSetAnimation(0x015C, self);
    wr16(actor_frames + self, 0);
    EnemyDefeatNothing();
    (void)ActorAskForMessage(0x8A00);
    (void)EffectColorsSet(0x0048, 0x000F);
    return false;
}

/*
 * @routine C2:7AAA EnemyHolderDeathVanish
 * WHAT IT DOES: Fourth step of the boss's end: once the burst is over the boss is no longer drawn.
 * HOW: Waits for the end of the animation ($9E), then clears the use mark and the frame count.
 * WAITS: no.
 * Entry: nothing. the carry, handed back when the burst is over. Exit: false till then.
 */
bool EnemyHolderDeathVanish(bool c)
{
    u16 self = rd16(actor_now);

    if (rd16(actor_animation_runs + self) == 0) {
        wr16(actor_in_use + self, 0);
        wr16(actor_frames + self, 0);
        inc16(actor_state + self);
        return c;
    }
    return false;
}

/*
 * @routine C2:7ABD EnemyHolderDeathReward
 * WHAT IT DOES: Fifth step of the boss's end: after 24 frames hands the actor to the main program's routine
 * for a beaten enemy.
 * HOW: Counts with $96, then goes to the next step.
 * WAITS: no.
 * Entry: nothing. Exit: false, the boss stays.
 */
bool EnemyHolderDeathReward(void)
{
    u16 self = rd16(actor_now);

    if (rd16(actor_frames + self) >= 0x0018) {
        inc16(actor_state + self);
        StatusDoorActorEnd(self);
    }
    return false;
}

/*
 * @routine C2:7AD0 EnemyHolderDeathMessage
 * WHAT IT DOES: Last step of the boss's end: when the characters are free and no window is open, starts the
 * event that follows the fight.
 * HOW: Waits while bit 7 of any of $D9 to $DB or bit 5 of $1D04 is set. The event is $72 of the record; with
 * none the step goes on for good. 
 * WAITS: no.
 * Entry: nothing. Exit: true when the event was started and the boss is done.
 */
bool EnemyHolderDeathMessage(void)
{
    u16 self = rd16(actor_now);
    u16 busy = rd16(player_hero_bits);
    u16 event;

    busy |= rd16(player_hero_bits + 1);
    busy |= rd16(player_hero_bits + 2);
    if ((busy & 0x0080) || (rd16(text_status) & 0x0020)) {
        return false;
    }
    event = rd16(actor_end_event + self);
    if (event != 0) {
#if JP
        (void)EventDoorStart(event, 0);
#else
        EnemyStartEvent(event);
#endif
        return true;
    }
    return false;
}
