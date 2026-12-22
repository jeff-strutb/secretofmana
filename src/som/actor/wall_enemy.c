/* The wall that comes down on the characters: the wall itself, its turns with the two eyes and its fall. */
#include "som.h"

enum {
    HERO_RECORDS = 0xE000,
    BOSS_RECORDS = 0xE600,
    DIRECT_PAGE = 0x0200,
    SPELL_RESTORE = 0x21,       /* what the wall casts on a beaten eye to bring it back */
    LEFT_EYE = 5,               /* spell targets: an actor's number plus 1 */
    RIGHT_EYE = 6,
    DOWN = 0x8000               /* in $190 of a record: the actor is beaten */
};

/* Where record `number` of a group stands; each has $200 bytes. */
static u16 record_of(u16 number, u16 first)
{
    u16 swapped = (u16)(number << 8 | number >> 8);

    return (u16)((u16)(swapped << 1) + first);
}

/* Bit 7 of $0380 is cleared, one read and one write. */
static void clear_hold(void)
{
    clear8(rules_flags, 0x80);
}

/* One time in three the wall casts on an eye that is down. */
static void maybe_restore(u16 eye, u8 spare)
{
    if (ActorRandom(2).a == 0) {
        wr16(actor_scratch_1, eye);
        EnemyWallCastOnEye(spare);
    }
}

/* With one eye down, perhaps bring it back. */
static void look_after_eyes(u8 spare)
{
    if (rd16(second_enemy_conditions) & DOWN) {
        maybe_restore(LEFT_EYE, spare);
    } else if (rd16(third_enemy_conditions) & DOWN) {
        maybe_restore(RIGHT_EYE, spare);
    }
}

/* Whether both eyes are down. */
static bool both_eyes_down(void)
{
    u16 eyes = rd16(second_enemy_conditions);

    eyes &= rd16(third_enemy_conditions);
    return (eyes & DOWN) != 0;
}

/* Sends out the thing `kind` from the actor to the character in $A9, with its sound. */
static void send_out(u16 from, u16 kind)
{
    u16 hero;

    wr16(actor_scratch_1, 0);
    wr16(actor_scratch_2, 0);
    hero = rd16(actor_nearest_hero + from);
    (void)EnemyMakeSpellActor(kind, from, hero);
    StatusDoorActorSetKind(0x2E, rd16(actor_now));
}

/* A new eye: whom it belongs to, the wall's form, one hit point until its own values are loaded. */
static struct r_x16_c make_eye(u16 update)
{
    struct r_x16_c eye = ActorMake(update, 0x1801);

    wr16(actor_owner + eye.x, rd16(actor_now));
    wr16(actor_variant + eye.x, rd16(actor_scratch_3));
    wr16(actor_hit_points + eye.x, 1);
    return eye;
}

/* The picture that goes with an eye. */
static void make_lid(u16 update, u32 eye)
{
    struct r_x16_c lid = ActorMake(update, 0x2A29);

    wr16(actor_owner + lid.x, rd16(eye));
    wr16(actor_variant + lid.x, rd16(actor_scratch_3));
    wr16(actor_script_place + lid.x, rd16(actor_now));
}

/*
 * @routine C2:7AF4 EnemyWallUpdate
 * WHAT IT DOES: Runs the wall for this frame: its fall, then its state.
 * HOW: The state number ($94) picks the routine: start, wait, next turn, act, two steps of the end, gone.
 * WAITS: no.
 * Entry: self, the actor's record. Exit: true when the wall is done.
 */
bool EnemyWallUpdate(u16 self)
{
    EnemyWallFall(self);
    self = rd16(actor_now);
    return EnemyWallStateTable((u16)(rd16(actor_state + self) << 1));
}

/*
 * @routine C2:7B0F EnemyWallStart
 * WHAT IT DOES: State 0: brings the wall into play and makes its two eyes and the two pictures over them.
 * HOW: Animation $121, everything it counts at 0, no speed, size number 6, the nearest character as target.
 * The eyes keep the wall's record in $B0; the pictures keep their eye there and the wall in $B2. All get the
 * wall's form ($42). If no actor is free the maker hands back 9 in place of a record and the words go to
 * $7E:00B9 and its like. Then state 1 at once.
 * WAITS: no.
 * Entry: nothing. Exit: false, the wall stays.
 */
bool EnemyWallStart(void)
{
    u16 self = rd16(actor_now);
    u16 hero;

#if !JP
    ActorSetPictureC7(self);
#endif
    inc16(actor_state + self);
    ActorSetAnimation(0x0121, self);
    wr16(actor_owner + self, 0);
    wr16(actor_script_place + self, 0);
    wr16(actor_start_routine + self, 0);
    wr16(actor_move_choice + self, 0);
    wr16(actor_attack_choice + self, 0);
    wr16(actor_speed_x + self, 0);
    wr16(actor_speed_y + self, 0);
    wr16(actor_body_size + self, 6);
    hero = ActorFindNearestHero().a;
    self = rd16(actor_now);
    wr16(actor_nearest_hero + self, hero);
    ActorSetAttackWait(self);
    wr16(actor_scratch_3, rd16(actor_variant + self));

    wr16(actor_scratch_1, make_eye(at_EnemyWallLeftEyeUpdate).x);
    wr16(actor_scratch_2, make_eye(at_EnemyWallRightEyeUpdate).x);
    make_lid(at_EnemyWallLeftLidUpdate, actor_scratch_1);
    make_lid(at_EnemyWallRightLidUpdate, actor_scratch_2);
    return EnemyWallWait();
}

/*
 * @routine C2:7BAE EnemyWallWait
 * WHAT IT DOES: State 1: waits 60 frames before the wall begins.
 * HOW: The frame count is $96 of the record; it starts over for the next state.
 * WAITS: no.
 * Entry: nothing. Exit: false, the wall stays.
 */
bool EnemyWallWait(void)
{
    u16 self = rd16(actor_now);

    if (rd16(actor_frames + self) >= 0x003C) {
        inc16(actor_state + self);
        wr16(actor_frames + self, 0);
    }
    return false;
}

/*
 * @routine C2:7BC0 EnemyWallWatch
 * WHAT IT DOES: State 2: the wall watches its character until it is time for the next turn.
 * HOW: The direction to him, in 256 steps, goes to $AB each frame. When the count $AD is up to the actor's
 * own waiting time ($2D) the waiting time is worked out anew, the nearest character becomes the target and
 * state 3 follows. A beaten wall stops and goes to state 4. $B6 is read and compared with 0 to no end.
 * WAITS: no.
 * Entry: nothing. Exit: false, the wall stays.
 */
bool EnemyWallWatch(void)
{
    u16 self, direction, hero;

    clear_hold();
    self = rd16(actor_now);
    if (rd16(actor_conditions + self) & DOWN) {
        wr16(actor_state + self, 4);
        wr16(actor_speed_y_part + self, 0);
        wr16(actor_speed_y + self, 0);
        return false;
    }
    direction = ActorHeroDirection256((u8)rd16(actor_nearest_hero + self));
    self = rd16(actor_now);
    wr16(actor_hero_direction + self, direction);
    u16 waited = rd16(actor_rested + self);
    if (waited >= rd16(actor_pause + self)) {
        inc16(actor_state + self);
        wr16(actor_rested + self, 0);
        ActorSetAttackWait(self);
        (void)rd16(actor_move_choice + self);
        hero = ActorFindNearestHero().a;
        self = rd16(actor_now);
        wr16(actor_nearest_hero + self, hero);
    }
    return false;
}

/*
 * @routine C2:7C0C EnemyWallAct
 * WHAT IT DOES: State 3: the wall or one of its eyes takes its turn, then the watching goes on.
 * HOW: Back to state 2 after the turn.
 * WAITS: no.
 * Entry: nothing. Exit: false, the wall stays.
 */
bool EnemyWallAct(void)
{
    u16 self;

    clear_hold();
    self = EnemyWallNextTurn(rd16(actor_now));
    dec16(actor_state + self);
    return false;
}

/*
 * @routine C2:7C22 EnemyWallEnd
 * WHAT IT DOES: State 6: the last of the wall's end, and the event that follows the fight.
 * HOW: Goes on with the end every boss has; when that is done it starts the event in $72, if there is one.
 * WAITS: no.
 * Entry: nothing. Exit: true when the wall is done.
 */
bool EnemyWallEnd(void)
{
    u16 self = rd16(actor_now);
    u16 event;

    wr16(actor_speed_y_part + self, 0);
    if (!EnemyDefeatVanish()) {
        return false;
    }
    self = rd16(actor_now);
    event = rd16(actor_end_event + self);
    if (event != 0) {
#if JP
        (void)EventDoorStart(event, 0);
#else
        EnemyStartEvent(event);
#endif
    }
    return true;
}

/*
 * @routine C2:7C38 EnemyWallNextTurn
 * WHAT IT DOES: Gives the turn to the next of the three, the wall, its left eye and its right eye.
 * HOW: $B0 goes round 0, 1, 2; one that is beaten is passed over. A beaten wall does nothing. The records
 * looked at are the first three from $E600 on, so the wall must be the first boss.
 * WAITS: no.
 * Entry: self, the wall's record. Exit: the wall's record.
 */
u16 EnemyWallNextTurn(u16 self)
{
    u16 part;

    if (rd16(actor_conditions + self) & DOWN) {
        return self;
    }
    do {
        inc16(actor_owner + self);
        if (rd16(actor_owner + self) >= 3) {
            wr16(actor_owner + self, 0);
        }
        part = record_of(rd16(actor_owner + self), BOSS_RECORDS);
    } while (rd16(actor_conditions + part) & DOWN);
    return EnemyWallTakeTurn(self, (u8)part);
}

/*
 * @routine C2:7C5F EnemyWallTakeTurn
 * WHAT IT DOES: Runs the turn of the one whose turn it is.
 * HOW: $B0 picks the routine: the wall, the left eye, the right eye.
 * WAITS: no.
 * Entry: self, the wall's record; spare, a byte only passed on. Exit: the wall's record.
 */
u16 EnemyWallTakeTurn(u16 self, u8 spare)
{
    return EnemyWallTurnTable((u16)(rd16(actor_owner + self) << 1), spare);
}

/*
 * @routine C2:7C6D EnemyWallTurnLeft
 * WHAT IT DOES: Tells the left eye to act.
 * HOW: One of three acts by chance goes to $B4 with bit 15, which the left eye waits for. The wall starts
 * animation $12F.
 * WAITS: no.
 * Entry: nothing. Exit: the wall's record.
 */
u16 EnemyWallTurnLeft(void)
{
    u16 order = (u16)(ActorRandom(2).a | 0x8000);
    u16 self = rd16(actor_now);

    wr16(actor_start_routine + self, order);
    ActorSetAnimation(0x012F, self);
    wr16(actor_script_place + self, 0);
    return self;
}

/*
 * @routine C2:7C85 EnemyWallTurnRight
 * WHAT IT DOES: Tells the right eye to act.
 * HOW: One of two acts by chance goes to $B4 with bit 14, which the right eye waits for. The wall starts
 * animation $12F.
 * WAITS: no.
 * Entry: nothing. Exit: the wall's record.
 */
u16 EnemyWallTurnRight(void)
{
    u16 order = (u16)(ActorRandom(1).a | 0x4000);
    u16 self = rd16(actor_now);

    wr16(actor_start_routine + self, order);
    ActorSetAnimation(0x012F, self);
    wr16(actor_script_place + self, 0);
    return self;
}

/*
 * @routine C2:7C9D EnemyWallTurnOwn
 * WHAT IT DOES: The wall's own turn.
 * HOW: The form ($42) picks one of two routines.
 * WAITS: no.
 * Entry: spare, a byte only passed on. Exit: the wall's record.
 */
u16 EnemyWallTurnOwn(u8 spare)
{
    u16 self = rd16(actor_now);

    return EnemyWallTurnFormTable((u16)(rd16(actor_variant + self) << 1), spare);
}

/*
 * @routine C2:7CAB EnemyWallTurnFirstForm
 * WHAT IT DOES: The first form's own turn: looks after its eyes, and starts to fall once it has none.
 * HOW: With one eye down, one time in three it casts spell $21 on it. With both down it counts its turns in
 * $B2; at the third animation $120 starts and the speed downwards becomes half a dot a frame.
 * WAITS: no.
 * Entry: spare, only passed on to the spell. Exit: the wall's record.
 */
u16 EnemyWallTurnFirstForm(u8 spare)
{
    u16 self = rd16(actor_now);

    if (!both_eyes_down()) {
        look_after_eyes(spare);
        self = rd16(actor_now);
        ActorSetAnimation(0x012F, self);
        return self;
    }
    if (rd16(actor_script_place + self) == 0) {
        inc16(actor_script_place + self);
        return self;
    }
    inc16(actor_script_place + self);
    if (rd16(actor_script_place + self) == 3) {
        ActorSetAnimation(0x0120, self);
        wr16(actor_speed_y_part + self, 0x8000);
    }
    return self;
}

/*
 * @routine C2:7D0B EnemyWallTurnSecondForm
 * WHAT IT DOES: The second form's own turn: looks after its eyes, and attacks by itself once it has none.
 * HOW: With one eye down, one time in three it casts spell $21 on it. With both down $B6 is marked with $FFFF
 * and one of two attacks follows. This form never falls.
 * WAITS: no.
 * Entry: spare, only passed on to the spell. Exit: the wall's record.
 */
u16 EnemyWallTurnSecondForm(u8 spare)
{
    u16 self = rd16(actor_now);

    if (!both_eyes_down()) {
        look_after_eyes(spare);
        self = rd16(actor_now);
        ActorSetAnimation(0x012F, self);
        return self;
    }
    self = rd16(actor_now);
    wr16(actor_move_choice + self, rd16(word_ones));
    ActorSetAnimation(0x012F, self);
    return EnemyWallAttack();
}

/*
 * @routine C2:7D5B EnemyWallAttack
 * WHAT IT DOES: Sends something at a character: the farthest or the nearest, by chance.
 * HOW: One time in two the farthest character is the target; nearer than 8 steps of 16 the thing of kind $1C
 * goes at him, and bit 0 of $B8 changes over either way. Else the nearest is the target and kind $1E goes.
 * WAITS: no.
 * Entry: nothing. Exit: the wall's record.
 */
u16 EnemyWallAttack(void)
{
    u16 self, hero, side;
    struct r_a16_x16 far;

    if (ActorRandom(1).a != 0) {
        send_out(ActorLookAtNearestEight().x, 0x001E);
        return rd16(actor_now);
    }
    hero = ActorFindFarthestHero().a;
    self = rd16(actor_now);
    wr16(actor_nearest_hero + self, hero);
    far = ActorDistanceSteps((u8)hero);
    if (far.a < 8) {
        send_out(far.x, 0x001C);
    }
    self = rd16(actor_now);
    side = (u16)(1 ^ rd16(actor_attack_choice + self));
    wr16(actor_attack_choice + self, side);
    return self;
}

/*
 * @routine C2:7DB5 EnemyWallCastOnEye
 * WHAT IT DOES: The wall casts spell $21, which brings one back, on one target.
 * HOW: Fills in the spell, one target and its number, and asks for the cast. If the answer's low byte is 0
 * the battle program is told about it with the actor's offset.
 * WAITS: no.
 * Entry: spare, only passed on; the target's number plus 1 is at $0295. Exit: nothing.
 */
void EnemyWallCastOnEye(u16 spare)
{
    u16 self = rd16(actor_now);
    struct r_a16_x8_y8 answer;

    wr8(actor_spell + self, SPELL_RESTORE);
    wr8(actor_target_count + self, 1);
    wr8(cast_spell_spirit + self, 0);
    wr8(actor_targets + self, rd8(actor_scratch_1));
    wr8(actor_targets + 1 + self, 0);
    wr8(actor_targets + 2 + self, 0);
    answer = StatusDoorPairHit(self, spare, DIRECT_PAGE);
    if (LO(answer.a) == 0) {
        (void)EffectDoorCastSpell(rd16(actor_now) & 0x1FFF, answer.y);
    }
}

/*
 * @routine C2:7DE7 EnemyWallFall
 * WHAT IT DOES: Moves the falling wall, and crushes all three characters when it is down.
 * HOW: Only with a speed in $3E. At place $118 or lower, unless the wall is beaten, the hit points of all
 * three records are set to 0.
 * WAITS: no.
 * Entry: self, the wall's record. Exit: nothing.
 */
void EnemyWallFall(u16 self)
{
    if (rd16(actor_speed_y_part + self) == 0) {
        return;
    }
    EnemyWallMoveDown(self);
    self = rd16(actor_now);
    if (rd16(actor_map_y + self) >= 0x0118 && !(rd16(actor_conditions + self) & DOWN)) {
        wr16(object_hit_points, 0);
        wr16(girl_hit_points, 0);
        wr16(sprite_child_hit_points, 0);
    }
}

/*
 * @routine C2:7E08 EnemyWallMoveDown
 * WHAT IT DOES: Moves the wall by its speed, unless the ground or a character is in the way.
 * HOW: Place and speed are 32 bits, the low word a fraction: $30/$32 and $3E/$40. If the new place is taken
 * the same sum is taken off again.
 * WAITS: no.
 * Entry: self, the wall's record. Exit: nothing.
 */
void EnemyWallMoveDown(u16 self)
{
    struct r_x16_c blocked;
    bool carry = false;
    u16 sum = rd16(actor_y_part + self);

    sum = add16(sum, rd16(actor_speed_y_part + self), &carry);
    wr16(actor_y_part + self, sum);
    sum = rd16(actor_map_y + self);
    sum = add16(sum, rd16(actor_speed_y + self), &carry);
    wr16(actor_map_y + self, sum);

    blocked = ActorTouchesWall(self);
    if (!blocked.c) {
        blocked = EnemyWallTouchHeroes(blocked.x);
        if (!blocked.c) {
            return;
        }
    }
    self = blocked.x;
    carry = true;
    sum = rd16(actor_y_part + self);
    sum = sub16(sum, rd16(actor_speed_y_part + self), &carry);
    wr16(actor_y_part + self, sum);
    sum = rd16(actor_map_y + self);
    sum = sub16(sum, rd16(actor_speed_y + self), &carry);
    wr16(actor_map_y + self, sum);
}

/*
 * @routine C2:7E39 EnemyWallTouchHeroes
 * WHAT IT DOES: Finds out whether the wall stands on a character, and pushes each such character.
 * HOW: Compares the wall's middle and size with each character in play. The half sizes come from a table,
 * the wall's by $1E, a character's by the low bits of $89 plus 1. A character touched gets 5 in $07 and $0A
 * of his record. The mark at $0264 is the record's high byte with a 5 under it.
 * WAITS: no.
 * Entry: self, the wall's record. Exit: the wall's record, and true if any character was touched.
 */
struct r_x16_c EnemyWallTouchHeroes(u16 self)
{
    u16 down, size, number;

    wr16(strike_height, 0);
    wr16(multiply_a, rd16(actor_map_x + self));
    down = rd16(actor_map_y + self);
    down = (u16)(down + rd16(actor_feet + self));
    wr16(multiply_b, down);
    size = (u16)(rd16(actor_body_size + self) << 1);
    wr16(multiply_a_high, rd16(actor_half_sizes + size) & 0x00FF);
    wr16(multiply_b_high, rd16(actor_half_sizes + 1 + size) & 0x00FF);

    for (number = 0; number != 3; number++) {
        u16 hero = record_of(number, HERO_RECORDS);

        if (rd16(actor_in_use + hero) != 1) {
            continue;
        }
        wr16(product_low, rd16(hero_x + hero));
        wr16(remainder, rd16(hero_y + hero));
        size = (u16)(((rd16(actor_picture_shift + 1 + hero) & 3) + 1) << 1);
        wr16(product_word_1, rd16(actor_half_sizes + size) & 0x00FF);
        wr16(remainder_high, rd16(actor_half_sizes + 1 + size) & 0x00FF);
        if (ActorMeetsHero(size, number).c) {
            wr8(hero_speed_y + hero, 5);
            wr8(hero_stun + hero, 5);
            wr16(strike_height, W(HI(hero), 5));
        }
    }
    self = rd16(actor_now);
    return (struct r_x16_c){ self, rd16(strike_height) != 0 };
}
