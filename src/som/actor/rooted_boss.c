/* A boss that comes out of the ground in changing places, grows two arms, throws balls and casts spells. */
#include "som.h"

enum {
    DIRECT_PAGE = 0x0200,
    HERO_RECORDS = 0xE000,
    SPRITE_LISTS = 0xF800,
    MIRRORED = 0x0040,
    BEATEN = 0x8000,
    ACTOR_IN_USE = 0x0001
};

/* The states of the boss. States 14 and 15 belong to the common end of all bosses. */
enum {
    COMING_UP = 1, WAITING = 2, GROWING_ARMS = 3, OPENING = 4, HEAD_FALLS = 5, THROWING = 6, HEAD_SINKS = 7,
    GOING_DOWN = 8, CASTING = 9, HEAD_KNOCKED = 10, UNDER_GROUND = 11, RESTING = 12, THROWN = 13, END = 14
};

/* The head's two pieces, the fourth and fifth of the boss's sprite list: tile numbers of the fifth. */
enum { HEAD_PLAIN = 0x40, HEAD_OPEN = 0x44, HEAD_HURT = 0x80 };

/* The place of the boss's sprite list, counted from the first list. */
static u16 own_pieces(void)
{
    return (u16)(rd16(actor_pieces_now) - SPRITE_LISTS);
}

/* Both pieces of the head to where they rest, with the given picture. */
static void put_head_at_rest(u16 pieces, u8 picture)
{
    wr8(actor_piece_lists + 18 + pieces, 0xC1);
    wr8(actor_piece_lists + 14 + pieces, 0xDE);
    wr8(actor_piece_lists + 19 + pieces, picture);
}

/* One frame of a fall: speeds in $3C and $40, heights of the two pieces in $B4 and $B6, in 1/256 dots. */
static void head_falls(u16 self, u16 pieces, u16 faster_5, u16 faster_4)
{
    wr16(actor_speed_x + self, (u16)(rd16(actor_speed_x + self) + faster_5));
    wr16(actor_speed_y + self, (u16)(rd16(actor_speed_y + self) + faster_4));

    u16 height = rd16(actor_start_routine + self);
    wr16(actor_start_routine + self, (u16)(height + rd16(actor_speed_x + self)));
    height = rd16(actor_move_choice + self);
    wr16(actor_move_choice + self, (u16)(height + rd16(actor_speed_y + self)));

    wr8(actor_piece_lists + 18 + pieces, rd8(actor_start_routine + 1 + self));
    wr8(actor_piece_lists + 14 + pieces, rd8(actor_move_choice + 1 + self));
}

/* The place in the scratch words goes to an actor. */
static void place_actor(u16 actor)
{
    wr16(actor_map_x + actor, rd16(actor_scratch_1));
    wr16(actor_map_y + actor, rd16(actor_scratch_2));
}

/* An angle's sine times a small number, whole dots. */
static u16 sine_times(u16 sine, u16 size)
{
    wr16(multiply_a, sine);
    wr16(multiply_b, size);
    ActorMultiplySignedWords();
    return rd16(product_low + 1);
}

/*
 * @routine C2:44A8 EnemyRootedUpdate
 * WHAT IT DOES: Runs the boss that comes out of the ground.
 * HOW: Its state picks one of 17 routines, which also get the place of its sprite list.
 * WAITS: no.
 * Entry: self, the actor's record. Exit: true when the actor is to go.
 */
bool EnemyRootedUpdate(u16 self)
{
    u16 pieces = own_pieces();

    return EnemyRootedStateTable((u16)(rd16(actor_state + self) << 1), pieces);
}

/*
 * @routine C2:44D9 EnemyRootedStart
 * WHAT IT DOES: First frame of the boss: everything at 0, animation 0, under the ground.
 * HOW: $62 becomes -16 and $45 the same with the sign turned. The colours come from the status program, kind
 * $1C and the variant. The US version sets $A2 to $C7 first.
 * WAITS: no.
 * Entry: nothing. Exit: false, the actor stays.
 */
bool EnemyRootedStart(void)
{
    u16 self = rd16(actor_now);

#if !JP
    ActorSetPictureC7(self);
#endif
    wr16(actor_owner + self, 0);
    wr16(actor_struck_choice + self, 0);
    wr16(actor_first_script + self, 0);
    wr16(actor_struck_script + self, 0);
    wr16(actor_body_size + self, 3);
    ActorSetAnimation(0, self);
    wr16(actor_state + self, UNDER_GROUND);
    wr16(actor_burst_offset + self, 0xFFF0);
    wr16(actor_height + self, (u16)((0xFFF0 ^ rd16(word_ones)) + 1));
    StatusDoorActorSetKind((u8)(0x001C + rd16(actor_variant + self)), self);
    return false;
}

/*
 * @routine C2:4517 EnemyRootedComeUp
 * WHAT IT DOES: Waits until the boss has come out of the ground, then lets it stand a moment.
 * HOW: When the animation is over the waiting state comes, with the arms not yet looked at.
 * WAITS: no.
 * Entry: nothing. Exit: false, the actor stays.
 */
bool EnemyRootedComeUp(void)
{
    u16 self = rd16(actor_now);

    if (rd16(actor_animation_runs + self) == 0) {
        wr16(actor_state + self, WAITING);
        wr16(actor_body_size + self, 3);
        wr16(actor_frames + self, 0);
        wr16(actor_script_place + self, 0);
        wr16(actor_step_table + self, 0);
    }
    return false;
}

/*
 * @routine C2:4535 EnemyRootedMakeGlow
 * WHAT IT DOES: Makes the actor that lets the boss's colours glow. Nothing calls this.
 * HOW: The glow gets the boss's variant and its record. If no actor is free the maker hands back 9 in place
 * of a record, and the words go near the start of work RAM.
 * WAITS: no.
 * Entry: self, the boss's record. Exit: nothing.
 */
void EnemyRootedMakeGlow(u16 self)
{
    struct r_x16_c glow;

    wr16(actor_scratch_1, rd16(actor_variant + self));
    glow = ActorMake(at_EnemyRootedGlowUpdate, 0x2000);
    wr16(actor_variant + glow.x, rd16(actor_scratch_1));
    wr16(actor_start_routine + glow.x, rd16(actor_now));
}

/*
 * @routine C2:454E EnemyRootedWait
 * WHAT IT DOES: Lets the boss stand for 12 frames; then it looks after its arms, or turns to a character.
 * HOW: $B2 tells whether the arms were looked after. If so, the direction of the nearest character says from
 * a table whether the picture is mirrored, and animation $72 begins.
 * WAITS: no.
 * Entry: nothing. Exit: false, the actor stays.
 */
bool EnemyRootedWait(void)
{
    u16 self = rd16(actor_now);
    u16 hero, direction, look;

    if (rd16(actor_frames + self) < 0x000C) {
        return false;
    }
    if (rd16(actor_script_place + self) == 0) {
        wr16(actor_state + self, GROWING_ARMS);
        wr16(actor_struck_choice + self, 0);
        return false;
    }
    hero = ActorFindNearestHero().a;
    self = rd16(actor_now);
    wr16(actor_nearest_hero + self, hero);
    direction = ActorHeroDirection8((u8)hero).a;
    wr16(actor_scratch_1, rd16(rooted_mirrors + (u16)(direction << 1)));
    self = rd16(actor_now);
    look = rd16(actor_look + self) & 0xFF3F;
    wr16(actor_look + self, look | rd16(actor_scratch_1));
    wr16(actor_state + self, OPENING);
    ActorSetAnimation(0x0072, self);
    return false;
}

/*
 * @routine C2:4596 EnemyRootedGrowArms
 * WHAT IT DOES: Makes the arms that are missing.
 * HOW: The arms are always the actors 4 and 5; each is made if its record is free, at a place from a table by
 * variant and side. The first variant makes them only while fewer than two were made; after that $BE is set.
 * Original bug: when the first arm was made the second's place is looked up with 1 in place of the boss's
 * record, so the variant is read from $7E:0043.
 * WAITS: no.
 * Entry: nothing. Exit: false, the actor stays.
 */
bool EnemyRootedGrowArms(void)
{
    u16 self = rd16(actor_now);
    struct r_x16_c arm;

    if (rd16(actor_variant + self) == 0 && rd16(actor_owner + self) >= 2) {
        wr16(actor_struck_script + self, 1);
    } else {
        u16 record = self;

        if ((rd16(second_enemy_in_use) & ACTOR_IN_USE) == 0) {
            record = EnemyRootedArmPlace(0, record);
            (void)inc16(actor_owner + record);
            arm = ActorMake(at_EnemyArmUpdate, 0x1811);
            place_actor(arm.x);
            wr16(actor_nearest_hero + arm.x, 0);
            wr16(actor_owner + arm.x, rd16(actor_now));
            wr16(actor_hit_points + arm.x, 1);
            record = 1;
        }
        if ((rd16(third_enemy_in_use) & ACTOR_IN_USE) == 0) {
            record = EnemyRootedArmPlace(4, record);
            (void)inc16(actor_owner + record);
            arm = ActorMake(at_EnemyArmUpdate, 0x1911);
            place_actor(arm.x);
            wr16(actor_nearest_hero + arm.x, 1);
            wr16(actor_owner + arm.x, rd16(actor_now));
            wr16(actor_hit_points + arm.x, 1);
        }
    }
    self = rd16(actor_now);
    wr16(actor_state + self, WAITING);
    wr16(actor_script_place + self, 1);
    wr16(actor_frames + self, 0);
    return false;
}

/*
 * @routine C2:4628 EnemyRootedArmPlace
 * WHAT IT DOES: Looks up where an arm comes out of the ground.
 * HOW: Two words, across and down, from a table with two places for each variant, left in $0295 and $0297.
 * WAITS: no.
 * Entry: side, 0 or 4 for the first or second arm; self, the boss's record. Exit: the running actor's record.
 */
u16 EnemyRootedArmPlace(u16 side, u16 self)
{
    u16 entry;

    wr16(actor_scratch_1, side);
    entry = (u16)(rd16(actor_variant + self) << 3);
    entry = (u16)(entry + rd16(actor_scratch_1));
    wr16(actor_scratch_1, rd16(rooted_arm_places + entry));
    wr16(actor_scratch_2, rd16(rooted_arm_places + 2 + entry));
    return rd16(actor_now);
}

/*
 * @routine C2:4653 EnemyRootedLiftHead
 * WHAT IT DOES: When the boss has opened, puts its head high up, from where it falls.
 * HOW: The two pieces go to 96 and 48 dots above the middle, at rest.
 * WAITS: no.
 * Entry: pieces, the place of the sprite list. Exit: false, the actor stays.
 */
bool EnemyRootedLiftHead(u16 pieces)
{
    u16 self = rd16(actor_now);

    if (rd16(actor_animation_runs + self) == 0) {
        (void)inc16(actor_state + self);
        wr8(actor_piece_lists + 18 + pieces, 0xA0);
        wr8(actor_piece_lists + 14 + pieces, 0xD0);
        wr16(actor_frames + self, 0);
        wr16(actor_speed_x + self, 0);
        wr16(actor_speed_y + self, 0);
        wr16(actor_start_routine + self, 0xA000);
        wr16(actor_move_choice + self, 0xD000);
    }
    return false;
}

/*
 * @routine C2:4682 EnemyRootedHeadFalls
 * WHAT IT DOES: Lets the head fall into place; then the boss stands and picks its attacks.
 * HOW: Six frames, unless it is hit.
 * WAITS: no.
 * Entry: pieces, the place of the sprite list. Exit: false, the actor stays.
 */
bool EnemyRootedHeadFalls(u16 pieces)
{
    struct r_x16_c hit = EnemyRootedCheckHit(rd16(actor_now), pieces);
    u16 self = hit.x;

    if (hit.c) {
        return false;
    }
    if (rd16(actor_frames + self) == 6) {
        wr16(actor_state + self, RESTING);
        wr16(actor_frames + self, 0);
        put_head_at_rest(pieces, HEAD_PLAIN);
        return false;
    }
    EnemyRootedHeadFallStep(self, pieces);
    return false;
}

/*
 * @routine C2:46B4 EnemyRootedHeadFallStep
 * WHAT IT DOES: One frame of the head's fall from above.
 * HOW: The speeds grow by $02C0 and $0160, in 1/256 dots a frame.
 * WAITS: no.
 * Entry: self, the actor's record; pieces, the place of the sprite list. Exit: nothing.
 */
void EnemyRootedHeadFallStep(u16 self, u16 pieces)
{
    head_falls(self, pieces, 0x02C0, 0x0160);
}

/*
 * @routine C2:46ED EnemyRootedThrow
 * WHAT IT DOES: Throws a ball at the character the boss has picked.
 * HOW: The ball is made in the third frame, at the boss's place, with the character's number and sound $3D.
 * When the animation is over the head goes back to rest; the next state is the choice of an attack, or the
 * wait for the ball if $76 is set. With $BE set nothing else is done in that frame.
 * WAITS: no.
 * Entry: pieces, the place of the sprite list. Exit: false, the actor stays.
 */
bool EnemyRootedThrow(u16 pieces)
{
    struct r_x16_c hit = EnemyRootedCheckBeaten(rd16(actor_now), pieces);
    struct r_x16_c ball;
    u16 self = hit.x;

    if (hit.c) {
        return false;
    }
    if (rd16(actor_animation_runs + self) == 0) {
        if (rd16(actor_struck_script + self) != 0) {
            wr16(actor_state + self, RESTING);
            put_head_at_rest(pieces, HEAD_PLAIN);
            return false;
        }
        wr16(actor_state + self, RESTING);
        if (rd8(actor_step_table + self) != 0) {
            (void)inc8(actor_state + self);
        }
        put_head_at_rest(pieces, HEAD_PLAIN);
    }
    if (rd16(actor_frames + self) != 3) {
        return false;
    }
    self = rd16(actor_now);
    StatusDoorActorSetKind((u8)(0x001C + rd16(actor_variant + self)), self);
    self = rd16(actor_now);
    wr16(actor_scratch_4, rd16(actor_nearest_hero + self));
    wr16(actor_attack_choice + self, 0);
    wr16(actor_scratch_1, rd16(actor_map_x + self));
    wr16(actor_scratch_2, rd16(actor_map_y + self));
    wr16(actor_scratch_3, self);
    ball = ActorMake(at_EnemyBallUpdate, 0xA801);
    if (!ball.c) {
        place_actor(ball.x);
        wr16(actor_owner + ball.x, rd16(actor_scratch_3));
        wr16(actor_nearest_hero + ball.x, rd16(actor_scratch_4));
        SoundActorEffect(0x3D, 0x000F);
    }
    return false;
}

/*
 * @routine C2:478F EnemyRootedHeadSinks
 * WHAT IT DOES: Draws the head in before the boss goes back into the ground.
 * HOW: The two pieces go down by two dots and one dot a frame, until the first is at -40 or lower. Then
 * animation $73 begins.
 * WAITS: no.
 * Entry: pieces, the place of the sprite list. Exit: false, the actor stays.
 */
bool EnemyRootedHeadSinks(u16 pieces)
{
    u16 self = rd16(actor_now);

    wr8(actor_piece_lists + 18 + pieces, (u8)(rd8(actor_piece_lists + 18 + pieces) + 2));
    wr8(actor_piece_lists + 14 + pieces, (u8)(rd8(actor_piece_lists + 14 + pieces) + 1));
    if (rd16(actor_piece_lists + 17 + pieces) >= 0xD800) {
        wr16(actor_state + self, GOING_DOWN);
        ActorSetAnimation(0x0073, self);
    }
    return false;
}

/*
 * @routine C2:47BD EnemyRootedGoDown
 * WHAT IT DOES: Waits until the boss is under the ground.
 * HOW: When the animation is over the state for that comes, and $1E becomes 0.
 * WAITS: no.
 * Entry: nothing. Exit: false, the actor stays.
 */
bool EnemyRootedGoDown(void)
{
    u16 self = rd16(actor_now);

    if (rd16(actor_animation_runs + self) == 0) {
        wr16(actor_state + self, UNDER_GROUND);
        wr16(actor_body_size + self, 0);
        wr16(actor_frames + self, 0);
    }
    return false;
}

/*
 * @routine C2:47D2 EnemyRootedCast
 * WHAT IT DOES: Swings the head round for 24 frames and casts a spell at the end.
 * HOW: Before the swing the head's place across was kept in $7A and $7B; it is put back afterwards.
 * WAITS: no.
 * Entry: pieces, the place of the sprite list. Exit: false, the actor stays.
 */
bool EnemyRootedCast(u16 pieces)
{
    struct r_x16_c hit = EnemyRootedCheckBeaten(rd16(actor_now), pieces);
    u16 self = hit.x;

    if (hit.c) {
        return false;
    }
    if (rd16(actor_frames + self) < 0x0018) {
        EnemyRootedSwingHead(self, pieces);
        return false;
    }
    EnemyRootedPickSpell((u8)pieces);
    self = rd16(actor_now);
    wr16(actor_state + self, RESTING);
    wr16(actor_frames + self, 0);
    pieces = own_pieces();
    wr8(actor_piece_lists + 17 + pieces, rd8(actor_step + self));
    wr8(actor_piece_lists + 13 + pieces, rd8(actor_step + 1 + self));
    wr8(actor_piece_lists + 19 + pieces, HEAD_PLAIN);
    return false;
}

/*
 * @routine C2:4812 EnemyRootedPickSpell
 * WHAT IT DOES: Picks a spell and casts it.
 * HOW: There are three spells. With half the hit points or fewer left it is any of the three. With more it is
 * the first or second by chance if the character has a condition, else the second or third. If the cast's
 * answer has 0 in its low byte the battle program is told, by the offset of the boss's record. The choice of
 * the spell leaves a byte that is only passed on: the low byte of the character's record, or spare.
 * WAITS: no.
 * Entry: spare, only passed on. Exit: nothing.
 */
void EnemyRootedPickSpell(u8 spare)
{
    struct r_a16_x16 life = ActorOwnLoss();
    struct r_x16_y16 order;
    struct r_a16_x8_y8 answer;
    u16 pick;

    if (life.a >= 2) {
        pick = ActorRandom(2).a;
    } else {
        u16 number = rd16(actor_nearest_hero + life.x);
        u16 swapped = (u16)(number << 8 | number >> 8);
        u16 hero = (u16)((u16)(swapped << 1) + HERO_RECORDS);
        bool healthy = rd16(actor_conditions + hero) == 0;

        spare = LO(hero);
        pick = ActorRandom(1).a;
        if (healthy) {
            pick++;
        }
    }
    pick = rd16(rooted_spells + (u16)(pick << 1));
    order = EnemyPrepareSpell(pick, rd16(actor_now), spare);
    answer = StatusDoorPairHit(order.x, order.y, DIRECT_PAGE);
    if (LO(answer.a) == 0) {
        (void)EffectDoorCastSpell(rd16(actor_now) & 0x1FFF, answer.y);
    }
}

/*
 * @routine C2:4865 EnemyRootedSwingHead
 * WHAT IT DOES: One frame of the head's swing while the boss casts.
 * HOW: The angle in $B4 goes on by $40 of $400. The two pieces swing across against each other, by three and
 * two times the sine; the middle of one is 8 to the left, of the other 20, or 12 when the boss is mirrored.
 * The head opens every fourth frame, and again every eighth.
 * WAITS: no.
 * Entry: self, the actor's record; pieces, the place of the sprite list. Exit: nothing.
 */
void EnemyRootedSwingHead(u16 self, u16 pieces)
{
    wr16(actor_scratch_3, 0x0014);
    if (rd16(actor_look + self) & MIRRORED) {
        wr16(actor_scratch_3, 0x000C);
    }
    wr16(actor_scratch_1, ActorSine(rd16(actor_start_routine + self)).a);
    self = rd16(actor_now);
    wr16(actor_scratch_2, ActorSine((u16)(rd16(actor_start_routine + self) + 0x0200)).a);

    wr16(actor_scratch_1, (u16)(sine_times(rd16(actor_scratch_1), 3) - 8));
    u16 swing = sine_times(rd16(actor_scratch_2), 2);
    wr16(actor_scratch_2, (u16)(swing - rd16(actor_scratch_3)));

    self = rd16(actor_now);
    wr16(actor_start_routine + self, (u16)(rd16(actor_start_routine + self) + 0x0040));
    wr8(actor_piece_lists + 17 + pieces, rd8(actor_scratch_2));
    wr8(actor_piece_lists + 13 + pieces, rd8(actor_scratch_1));
    if ((rd16(actor_frames + self) & 3) == 0) {
        wr8(actor_piece_lists + 19 + pieces, HEAD_OPEN);
    }
    if ((rd16(actor_frames + self) & 7) == 0) {
        wr8(actor_piece_lists + 19 + pieces, HEAD_OPEN);
    }
}

/*
 * @routine C2:48F1 EnemyRootedHeadKnocked
 * WHAT IT DOES: The head flies up from a hit and falls back; then the boss goes into the ground, or ends.
 * HOW: Until the upper piece is at -62 or lower. Then the head is drawn in; if the boss is beaten its end
 * begins.
 * WAITS: no.
 * Entry: pieces, the place of the sprite list. Exit: false, the actor stays.
 */
bool EnemyRootedHeadKnocked(u16 pieces)
{
    u16 self = rd16(actor_now);

    if (rd16(actor_piece_lists + 17 + pieces) < 0xC200) {
        EnemyRootedHeadKnockStep(self, pieces);
        return false;
    }
    wr16(actor_state + self, HEAD_SINKS);
    wr16(actor_step_table + self, HEAD_SINKS);
    wr16(actor_frames + self, 0);
    put_head_at_rest(pieces, HEAD_PLAIN);
    if (rd16(actor_conditions + self) & BEATEN) {
        wr16(actor_state + self, END);
    }
    return false;
}

/*
 * @routine C2:492C EnemyRootedHeadKnockStep
 * WHAT IT DOES: One frame of the head's flight after a hit.
 * HOW: As the fall from above, with $0600 and $0400 more speed each frame.
 * WAITS: no.
 * Entry: self, the actor's record; pieces, the place of the sprite list. Exit: nothing.
 */
void EnemyRootedHeadKnockStep(u16 self, u16 pieces)
{
    head_falls(self, pieces, 0x0600, 0x0400);
}

/*
 * @routine C2:4965 EnemyRootedCheckBeaten
 * WHAT IT DOES: Knocks the head up if the boss was beaten during an attack.
 * HOW: Bit 15 of $0190. A plain hit does not stop the attack.
 * WAITS: no.
 * Entry: self, the actor's record; pieces, the place of the sprite list. Exit: the record; true if it was so.
 */
struct r_x16_c EnemyRootedCheckBeaten(u16 self, u16 pieces)
{
    if (rd16(actor_conditions + self) & BEATEN) {
        return EnemyRootedKnockHead(pieces);
    }
    return (struct r_x16_c){ self, false };
}

/*
 * @routine C2:496C EnemyRootedCheckHit
 * WHAT IT DOES: Knocks the head up if the boss was hit or beaten.
 * HOW: The first of two signals of a hit is only cleared, the second decides.
 * WAITS: no.
 * Entry: self, the actor's record; pieces, the place of the sprite list. Exit: the record; true if it was so.
 */
struct r_x16_c EnemyRootedCheckHit(u16 self, u16 pieces)
{
    (void)ActorTakeSecondMark(self);
    if (!ActorWasStruck(self)) {
        EnemyRootedCheckEnd();
        return (struct r_x16_c){ self, false };
    }
    return EnemyRootedKnockHead(pieces);
}

/*
 * @routine C2:4974 EnemyRootedKnockHead
 * WHAT IT DOES: Starts the head's flight upwards.
 * HOW: 21 and 14 dots a frame up from the resting place, with the picture for a hit.
 * WAITS: no.
 * Entry: pieces, the place of the sprite list. Exit: the actor's record, and true.
 */
struct r_x16_c EnemyRootedKnockHead(u16 pieces)
{
    u16 self = rd16(actor_now);

    wr16(actor_state + self, HEAD_KNOCKED);
    wr16(actor_frames + self, 0);
    wr16(actor_animation_runs + self, 0);
    wr16(actor_speed_x + self, 0xEB00);
    wr16(actor_speed_y + self, 0xF200);
    wr16(actor_start_routine + self, 0xC100);
    wr16(actor_move_choice + self, 0xDE00);
    put_head_at_rest(pieces, HEAD_HURT);
    EnemyRootedCheckEnd();
    return (struct r_x16_c){ self, true };
}

/*
 * @routine C2:49AE EnemyRootedCheckEnd
 * WHAT IT DOES: The common end of the looks for a hit.
 * HOW: Returns at once.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EnemyRootedCheckEnd(void)
{
}

/*
 * @routine C2:49AF EnemyRootedNewPlace
 * WHAT IT DOES: After 24 frames under the ground the boss comes up in a place picked by chance.
 * HOW: One of 12 places from a table with 16 for each variant; animation $74.
 * WAITS: no.
 * Entry: nothing. Exit: false, the actor stays.
 */
bool EnemyRootedNewPlace(void)
{
    u16 self = rd16(actor_now);
    u16 variant, entry;

    if (rd16(actor_frames + self) != 0x0018) {
        return false;
    }
    wr16(actor_state + self, COMING_UP);
    ActorSetAnimation(0x0074, self);
    variant = rd16(actor_variant + self);
    wr16(actor_scratch_1, (u16)(variant << 8 | variant >> 8) >> 2);
    entry = (u16)(ActorRandom(11).a << 2);
    entry = (u16)(entry + rd16(actor_scratch_1));
    wr16(actor_scratch_1, rd16(rooted_places + entry));
    wr16(actor_scratch_2, rd16(rooted_places + 2 + entry));
    place_actor(rd16(actor_now));
    return false;
}

/*
 * @routine C2:4A63 EnemyRootedRest
 * WHAT IT DOES: The boss stands until its pause is over, then casts or throws.
 * HOW: The pause goes by the speed of the actor. The second variant, when the nearest character is six steps
 * of 16 away or more, casts one time in three: the head's place across is kept and the head opens. Else a
 * ball is thrown, with animation $76.
 * WAITS: no.
 * Entry: pieces, the place of the sprite list. Exit: false, the actor stays.
 */
bool EnemyRootedRest(u16 pieces)
{
    struct r_x16_c hit = EnemyRootedCheckHit(rd16(actor_now), pieces);
    u16 self = hit.x;
    u16 hero, rested;

    if (hit.c) {
        return false;
    }
    rested = rd16(actor_rested + self);
    if (rested < rd16(actor_pause + self)) {
        return false;
    }
    ActorSetAttackWait(self);
    wr16(actor_rested + self, 0);
    wr16(actor_frames + self, 0);
    hero = ActorFindNearestHero().a;
    self = rd16(actor_now);
    wr16(actor_nearest_hero + self, hero);

    if (rd16(actor_variant + self) != 0
        && ActorDistanceSteps((u8)rd16(actor_nearest_hero + self)).a >= 6
        && ActorRandom(2).a == 0) {
        self = rd16(actor_now);
        wr16(actor_state + self, CASTING);
        wr16(actor_start_routine + self, 0);
        pieces = own_pieces();
        wr8(actor_step + self, rd8(actor_piece_lists + 17 + pieces));
        wr8(actor_step + 1 + self, rd8(actor_piece_lists + 13 + pieces));
        wr8(actor_piece_lists + 19 + pieces, HEAD_OPEN);
        return false;
    }
    self = rd16(actor_now);
    wr16(actor_state + self, THROWING);
    ActorSetAnimation(0x0076, self);
    return false;
}

/*
 * @routine C2:4AD6 EnemyRootedWatchBall
 * WHAT IT DOES: Waits until the ball has burst, then draws the head in.
 * HOW: The ball sets $B8 of its boss at its end.
 * WAITS: no.
 * Entry: pieces, the place of the sprite list. Exit: false, the actor stays.
 */
bool EnemyRootedWatchBall(u16 pieces)
{
    struct r_x16_c hit = EnemyRootedCheckHit(rd16(actor_now), pieces);

    if (!hit.c && rd16(actor_attack_choice + hit.x) != 0) {
        wr16(actor_state + hit.x, HEAD_SINKS);
    }
    return false;
}

/*
 * @routine C2:4AEA EnemyRootedEnd
 * WHAT IT DOES: Shows the boss's end, then starts the event that goes with it.
 * HOW: The common end of all bosses starts the event in $72 already; it is started a second time here, even
 * if its number is 0.
 * WAITS: no.
 * Entry: nothing. Exit: true when the actor is to go.
 */
bool EnemyRootedEnd(void)
{
    u16 event;

    if (!EnemyDefeatVanish()) {
        return false;
    }
    event = rd16(actor_end_event + rd16(actor_now));
#if JP
    (void)EventDoorStart(event, 0);
#else
    EnemyStartEvent(event);
#endif
    return true;
}
