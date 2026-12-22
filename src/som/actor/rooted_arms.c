/* The arms of the boss that comes out of the ground: they grow piece by piece towards a character. */
#include "som.h"

/*
 * The arm's sprite list: the number of pieces, then four bytes a piece: place across, place down, tile,
 * attributes. $B8 of the record is the address of the tile of the last piece.
 */
enum {
    HERO_RECORDS = 0xE000,
    PIECE_SIZE = 4,
    LONGEST = 12,
    TURN_ACROSS = 0x4000,
    TURN_DOWN = 0x8000,
    ALL_AROUND = 8,
    BOSS_ENDS = 15
};

/* The states of the arm. */
enum {
    COMING_UP = 1, GOING_UNDER = 2, UNDER_GROUND = 3, GROWING = 4, STRETCHED = 5, SHRINKING = 6, HURT = 7,
    WAITING = 8, FALLING_APART = 9
};

/* Two bytes changed over. */
static u16 swap(u16 v)
{
    return (u16)(v << 8 | v >> 8);
}

/* Counts a frame in $BC of the boss: one of its arms was busy. */
static u16 tell_boss(void)
{
    u16 self = rd16(actor_now);
    u16 boss = rd16(actor_owner + self);

    (void)inc16(actor_first_script + boss);
    return boss;
}

/* The place of the arm's sprite list, counted from the first list. */
static u16 own_list(void)
{
    return swap(rd16(actor_now_number)) >> 1;
}

/* A signed number with its sign turned. */
static void turn_sign(u32 place)
{
    wr16(place, (u16)((rd16(place) ^ 0xFFFF) + 1));
}

/*
 * @routine C2:4AFB EnemyArmUpdate
 * WHAT IT DOES: Runs one of the boss's two arms.
 * HOW: Counts the frame in $BA of the boss. The state picks one of ten routines, which also get the place of
 * the arm's sprite list.
 * WAITS: no.
 * Entry: self, the arm's record. Exit: true when the actor is to go.
 */
bool EnemyArmUpdate(u16 self)
{
    u16 pieces;

    (void)inc16(actor_struck_choice + rd16(actor_owner + self));
    pieces = (u16)(rd16(actor_pieces_now) - 0xF800);
    self = rd16(actor_now);
    return EnemyArmStateTable((u16)(rd16(actor_state + self) << 1), pieces);
}

/*
 * @routine C2:4B27 EnemyArmStart
 * WHAT IT DOES: First frame of an arm: puts its record in order; it is still under the ground.
 * HOW: The status program gives it the values of kind $67 and the colours of kind $1E.
 * WAITS: no.
 * Entry: nothing. Exit: false, the actor stays.
 */
bool EnemyArmStart(void)
{
    u16 self = rd16(actor_now);

    wr16(actor_in_use + self, 1);
    wr16(actor_feet + self, 0);
    wr16(actor_screen_y + self, rd16(actor_map_y + self));
    wr16(actor_state + self, UNDER_GROUND);
    ActorSetAnimation(0, self);
    wr16(actor_body_size + self, 2);
    wr16(actor_first_piece_look + self, 0x3000);
    wr16(actor_altitude + self, 0);
    wr16(actor_speed_x + self, 0);
    wr16(actor_speed_y + self, 0);
    wr8(actor_height + 1 + self, 0);
    wr8(actor_colour_pace + self, 0);
    wr8(actor_object_height + self, 0);
    wr8(actor_facing + self, 1);
    EnemyDoorLoadValues(0x67, self);
    StatusDoorActorSetKind(0x1E, rd16(actor_now));
    return false;
}

/*
 * @routine C2:4B7F EnemyArmComeUp
 * WHAT IT DOES: When the arm's tip has come out of the ground, picks a character and begins to grow.
 * HOW: The length is 0, the last piece the first of the list, the direction 6 of 8.
 * WAITS: no.
 * Entry: pieces, the place of the sprite list. Exit: false, the actor stays.
 */
bool EnemyArmComeUp(u16 pieces)
{
    u16 self, hero;

    (void)tell_boss();
    self = rd16(actor_now);
    if (rd16(actor_animation_runs + self) != 0) {
        return false;
    }
    wr16(actor_state + self, GROWING);
    wr16(actor_body_size + self, 2);
    wr16(actor_frames + self, 0);
    wr16(actor_script_place + self, 0);
    wr16(actor_start_routine + self, 0);
    wr16(actor_move_choice + self, 0);
    wr16(actor_attack_choice + self, (u16)(pieces + 0xF803));
    wr16(actor_struck_choice + self, 6);
    wr16(actor_first_script + self, 0);
    hero = EnemyArmPickHero();
    self = rd16(actor_now);
    wr16(actor_nearest_hero + self, hero);
    wr16(actor_hit_by + self, 0);
    return false;
}

/*
 * @routine C2:4BC5 EnemyArmGoUnder
 * WHAT IT DOES: Waits until the arm is back in the ground.
 * HOW: When the animation is over the next state comes, with animation 0.
 * WAITS: no.
 * Entry: nothing. Exit: false, the actor stays.
 */
bool EnemyArmGoUnder(void)
{
    u16 self;

    (void)tell_boss();
    self = rd16(actor_now);
    if (rd16(actor_animation_runs + self) == 0) {
        (void)inc16(actor_state + self);
        wr16(actor_frames + self, 0);
        wr16(actor_speed_x + self, 0);
        wr16(actor_speed_y + self, 0);
        ActorSetAnimation(0, self);
        wr16(actor_body_size + self, 0);
    }
    return false;
}

/*
 * @routine C2:4BEC EnemyArmPickHero
 * WHAT IT DOES: Finds the character nearest to the arm.
 * HOW: The common search.
 * WAITS: no.
 * Entry: nothing. Exit: the character's number.
 */
u16 EnemyArmPickHero(void)
{
    return ActorFindNearestHero().a;
}

/*
 * @routine C2:4BF0 EnemyArmUnderGround
 * WHAT IT DOES: Keeps the arm under the ground for 36 frames, then lets it come up.
 * HOW: Animation $77.
 * WAITS: no.
 * Entry: nothing. Exit: false, the actor stays.
 */
bool EnemyArmUnderGround(void)
{
    u16 self = rd16(actor_now);

    if (rd16(actor_frames + self) >= 0x0024) {
        wr16(actor_state + self, COMING_UP);
        ActorSetAnimation(0x0077, self);
        wr16(actor_frames + self, 0);
    }
    return false;
}

/*
 * @routine C2:4C0D EnemyArmGrow
 * WHAT IT DOES: Adds a piece to the arm every four frames, up to 12.
 * HOW: At full length the box of the tip is switched off by a height of 0.
 * WAITS: no.
 * Entry: nothing. Exit: false, the actor stays.
 */
bool EnemyArmGrow(void)
{
    struct r_x16_c hit;
    u16 self;

    (void)tell_boss();
    hit = EnemyArmCheckHit(rd16(actor_now));
    self = hit.x;
    if (hit.c || rd16(actor_frames + self) != 4) {
        return false;
    }
    if (rd16(actor_script_place + self) >= LONGEST) {
        wr16(actor_strike_box + 2 + self, 0);
        wr16(actor_state + self, STRETCHED);
        wr16(actor_frames + self, 0);
        return false;
    }
    wr16(actor_frames + self, 0);
    EnemyArmAddPiece(self);
    return false;
}

/*
 * @routine C2:4C43 EnemyArmStretched
 * WHAT IT DOES: Holds the arm at full length for six frames, then lets it shrink.
 * HOW: The address of the last piece's tile is worked out anew from the length.
 * WAITS: no.
 * Entry: nothing. Exit: false, the actor stays.
 */
bool EnemyArmStretched(void)
{
    struct r_x16_c hit;
    u16 self, last;
    bool carry = false;

    (void)tell_boss();
    hit = EnemyArmCheckHit(rd16(actor_now));
    self = hit.x;
    if (hit.c || rd16(actor_frames + self) != 6) {
        return false;
    }
    wr16(actor_frames + self, 0);
    wr16(actor_state + self, SHRINKING);
    last = add16((u16)(rd16(actor_script_place + self) << 2), 3, &carry);
    wr16(actor_attack_choice + self, add16(last, rd16(actor_pieces_now), &carry));
    return false;
}

/*
 * @routine C2:4C74 EnemyArmShrink
 * WHAT IT DOES: Takes a piece off the arm every four frames.
 * HOW: The piece before gets the picture of a tip in place of a joint, unless its tile ends in 2 already. The
 * first piece is mirrored each time, which makes the arm wriggle. When nothing is left the arm goes into the
 * ground if it was hurt ($BC), else it waits for the next try.
 * WAITS: no.
 * Entry: pieces, the place of the sprite list. Exit: false, the actor stays.
 */
bool EnemyArmShrink(u16 pieces)
{
    struct r_x16_c hit;
    u16 self, last, tile;

    (void)tell_boss();
    hit = EnemyArmCheckHit(rd16(actor_now));
    self = hit.x;
    if (hit.c) {
        return false;
    }
    if (rd16(actor_script_place + self) == 0) {
        if (rd16(actor_first_script + self) != 0) {
            ActorSetAnimation(0x0078, self);
            wr16(actor_state + self, GOING_UNDER);
        } else {
            wr16(actor_state + self, WAITING);
            wr16(actor_frames + self, 0);
        }
        return false;
    }
    if (rd16(actor_frames + self) != 4) {
        return false;
    }
    wr8(actor_piece_lists + 4 + pieces, rd8(actor_piece_lists + 4 + pieces) ^ 0x40);
    last = (u16)(rd16(actor_attack_choice + self) - PIECE_SIZE);
    wr16(actor_attack_choice + self, last);
    tile = rd16(actor_in_use + last) & 0x000F;
    if (tile != 2) {
        wr8(actor_in_use + last, rd8(arm_shrunk_tiles + (tile >> 1)));
    }
    self = rd16(actor_now);
    (void)dec16(actor_script_place + self);
    wr16(actor_frames + self, 0);
    (void)dec16(actor_piece_lists + own_list());
    return false;
}

/*
 * @routine C2:4CEF EnemyArmHurt
 * WHAT IT DOES: Waits until a hit is over, then lets the arm shrink; if it was beaten, or its boss ends, it
 * falls apart.
 * HOW: $BC is set, so that a shrunken arm goes into the ground.
 * WAITS: no.
 * Entry: nothing. Exit: false, the actor stays.
 */
bool EnemyArmHurt(void)
{
    u16 self = rd16(actor_now);

    if (!EnemyMayGoOn(self)) {
        return false;
    }
    wr16(actor_state + self, SHRINKING);
    wr16(actor_first_script + self, SHRINKING);
    wr16(actor_frames + self, 0);
    if (!EnemyHasFallen(self) && rd16(actor_state + rd16(actor_owner + self)) != BOSS_ENDS) {
        return false;
    }
    self = rd16(actor_now);
    wr16(actor_frames + self, 0);
    wr16(actor_state + self, FALLING_APART);
    return false;
}

/*
 * @routine C2:4D20 EnemyArmWait
 * WHAT IT DOES: Lets the shrunken arm wait 32 frames, then turns it to the nearest character again.
 * HOW: Original bug: the look for a hit is given the boss's record, not the arm's, so it is a hit on the boss
 * that is seen and cleared here.
 * WAITS: no.
 * Entry: nothing. Exit: false, the actor stays.
 */
bool EnemyArmWait(void)
{
    u16 boss = tell_boss();
    u16 self, frames, hero;

    if (EnemyArmCheckHit(boss).c) {
        return false;
    }
    wr16(actor_scratch_1, 0x0020);
    self = rd16(actor_now);
    frames = rd16(actor_frames + self);
    if (frames < rd16(actor_scratch_1)) {
        return false;
    }
    hero = EnemyArmPickHero();
    self = rd16(actor_now);
    wr16(actor_nearest_hero + self, hero);
    wr16(actor_state + self, COMING_UP);
    return false;
}

/*
 * @routine C2:4D4C EnemyArmFallApart
 * WHAT IT DOES: Turns all pieces of a beaten arm into the same shrinking puff, then takes the arm away.
 * HOW: For seven frames each piece gets the picture of the frame from a table; its tile is loaded and comes
 * back as sprite tile $0A with the table's attributes. Then the record is free and bit 7 of $0380 is cleared.
 * WAITS: no.
 * Entry: nothing. Exit: true when the actor is to go.
 */
bool EnemyArmFallApart(void)
{
    u16 self = rd16(actor_now);
    u16 frame = rd16(actor_frames + self);
    u16 piece, count, picture;

    if (frame >= 7) {
        wr16(actor_in_use + self, 0);
        clear8(rules_flags, 0x80);
        return true;
    }
    piece = rd16(actor_pieces_now);
    count = rd16(actor_in_use + piece) & 0x00FF;
    if (count == 0) {
        return false;
    }
    wr16(actor_scratch_1, count);
    piece = (u16)(piece + 3);
    picture = rd16(arm_puff_pictures + (u16)(frame << 1));
    wr16(actor_scratch_2, picture);
    (void)ActorAskBlockFirst(picture & 0x01FF);
    wr16(actor_scratch_2, (rd16(actor_scratch_2) & 0xFE00) | 0x000A);
    count = rd16(word_zero);
    do {
        wr16(actor_in_use + piece, rd16(actor_scratch_2));
        piece = (u16)(piece + PIECE_SIZE);
        count++;
    } while (count < rd16(actor_scratch_1));
    return false;
}

/*
 * @routine C2:4DB9 EnemyArmCheckHit
 * WHAT IT DOES: Goes to the state for a hit when the arm was hit, or when its boss ends.
 * HOW: The first of two signals of a hit is only cleared, the second decides; the boss ends in its state 15.
 * WAITS: no.
 * Entry: actor, the record that is looked at. Exit: the running actor's record; true if it was so.
 */
struct r_x16_c EnemyArmCheckHit(u16 actor)
{
    u16 self;

    (void)ActorTakeSecondMark(actor);
    if (!ActorWasStruck(actor) && rd16(actor_state + rd16(actor_owner + actor)) != BOSS_ENDS) {
        return (struct r_x16_c){ rd16(actor_now), false };
    }
    self = rd16(actor_now);
    wr16(actor_state + self, HURT);
    wr16(actor_frames + self, 0);
    return (struct r_x16_c){ self, true };
}

/*
 * @routine C2:4DDE EnemyArmAddPiece
 * WHAT IT DOES: Adds one piece at the tip, one step nearer to the character.
 * HOW: The old tip becomes a joint, the place of the tip goes on, and the new piece's place, tile and
 * attributes are worked out in $0295 to $0299 and put at the end of the list. The first piece is mirrored
 * each time. $C0 to $C3 is the box of the tip that hits: across, down, width 2, height 2.
 * WAITS: no.
 * Entry: self, the arm's record. Exit: nothing.
 */
void EnemyArmAddPiece(u16 self)
{
    u16 last = rd16(actor_attack_choice + self);
    u16 list;

    EnemyArmTipToJoint(self, last);
    EnemyArmAimPiece(EnemyArmStepOn(last));
    list = own_list();
    (void)inc16(actor_piece_lists + list);
    wr8(actor_piece_lists + 4 + list, rd8(actor_piece_lists + 4 + list) ^ 0x40);
    wr8(hero_x + last, rd8(actor_scratch_2));
    wr8(hero_x + 1 + last, rd8(actor_scratch_3));

    self = rd16(actor_now);
    wr8(actor_strike_box + self, (u8)(rd8(actor_scratch_2) + 8));
    wr8(actor_strike_box + 1 + self, (u8)(rd8(actor_scratch_3) + 8));
    wr8(actor_strike_box + 2 + self, 2);
    wr8(actor_strike_box + 3 + self, 2);
    wr16(hero_y + last, rd16(actor_scratch_1));
    wr16(actor_attack_choice + self, (u16)(last + PIECE_SIZE));
    (void)inc16(actor_script_place + self);
}

/*
 * @routine C2:4E35 EnemyArmTipToJoint
 * WHAT IT DOES: Gives the old tip the picture of a joint, unless it is the first piece.
 * HOW: Half the low digit of its tile picks the new tile from a table. The high byte of the length goes along
 * into the index; it is 0, as the length is at most 12.
 * WAITS: no.
 * Entry: self, the arm's record; last, the address of the last piece's tile. Exit: nothing.
 */
void EnemyArmTipToJoint(u16 self, u16 last)
{
    u16 length = rd16(actor_script_place + self);

    if (length != 0) {
        u8 shape = (rd8(actor_in_use + last) & 0x0F) >> 1;

        wr8(actor_in_use + last, rd8(arm_joint_tiles + W(HI(length), shape)));
    }
}

/*
 * @routine C2:4E4F EnemyArmStepOn
 * WHAT IT DOES: Moves the arm's end on by the length of the last piece.
 * HOW: The low digit of its tile picks a step across and down from a table; the mirror bits of the attributes
 * turn the signs. The sums are in $B4 and $B6.
 * WAITS: no.
 * Entry: last, the address of the last piece's tile. Exit: the actor's record.
 */
u16 EnemyArmStepOn(u16 last)
{
    u16 entry = (u16)((rd16(actor_in_use + last) & 0x000F) << 1);
    u16 self, end;

    wr16(actor_scratch_1, rd16(arm_steps + entry));
    wr16(actor_scratch_2, rd16(arm_steps + 2 + entry));
    if (rd16(actor_in_use + last) & TURN_ACROSS) {
        turn_sign(actor_scratch_1);
    }
    if (rd16(actor_in_use + last) & TURN_DOWN) {
        turn_sign(actor_scratch_2);
    }
    self = rd16(actor_now);
    end = rd16(actor_start_routine + self);
    wr16(actor_start_routine + self, (u16)(end + rd16(actor_scratch_1)));
    end = rd16(actor_move_choice + self);
    wr16(actor_move_choice + self, (u16)(end + rd16(actor_scratch_2)));
    return self;
}

/*
 * @routine C2:4E98 EnemyArmAimPiece
 * WHAT IT DOES: Works out the new piece: turned at most one eighth towards the character.
 * HOW: The direction from the arm's end to the character, 0 to 7, goes through EnemyArmTurn. Tables
 * give the tile, the mirror bits and the corner of the piece; for a mirrored piece it is -16 less the corner.
 * Tile and attributes are left in $0295, the place in $0297 and $0299. The high byte of the new direction, 0
 * for a real one, stays in the index into the table of corners.
 * WAITS: no.
 * Entry: self, the arm's record. Exit: nothing.
 */
void EnemyArmAimPiece(u16 self)
{
    struct r_a16_x16 turn;
    u16 place, hero, corner;

    place = rd16(actor_map_x + self);
    wr16(product_low, (u16)(place + rd16(actor_start_routine + self)));
    place = rd16(actor_map_y + self);
    wr16(remainder, (u16)(place + rd16(actor_move_choice + self)));
    hero = (u16)((u16)(swap(rd16(actor_nearest_hero + self)) << 1) + HERO_RECORDS);
    wr16(multiply_a, rd16(hero_x + hero));
    wr16(multiply_b, rd16(hero_y + hero));
    turn = EnemyArmTurn(ActorDirectionOf8());
    wr16(actor_struck_choice + turn.x, turn.a);

    wr8(actor_scratch_1, rd8(arm_tip_tile_numbers + turn.a));
    wr8(actor_scratch_1 + 1, rd8(arm_tip_mirrors + turn.a));
    corner = (u16)((turn.a & 0xFF00) | (rd8(actor_scratch_1) & 0x0F) << 1);
    wr16(actor_scratch_2, rd16(arm_corners + corner));
    wr16(actor_scratch_3, rd16(arm_corners + 2 + corner));
    if (rd16(actor_scratch_1) & TURN_ACROSS) {
        wr16(actor_scratch_2, (u16)(0xFFF0 - rd16(actor_scratch_2)));
    }
    if (rd16(actor_scratch_1) & TURN_DOWN) {
        wr16(actor_scratch_3, (u16)(0xFFF0 - rd16(actor_scratch_3)));
    }
    set16(actor_scratch_1, 0x1C00);

    self = rd16(actor_now);
    place = rd16(actor_scratch_2);
    wr16(actor_scratch_2, (u16)(place + rd16(actor_start_routine + self)));
    place = rd16(actor_scratch_3);
    wr16(actor_scratch_3, (u16)(place + rd16(actor_move_choice + self)));
}

/*
 * @routine C2:4F22 EnemyArmTurn
 * WHAT IT DOES: Turns the arm's direction by one eighth, the shorter way round, towards the wanted one.
 * HOW: The smaller number gets 8 added when they are more than half a turn apart. Exactly half a turn apart
 * it goes either way by chance.
 * WAITS: no.
 * Entry: wanted, the direction of the character, 0 to 7. Exit: the new direction and the arm's record.
 */
struct r_a16_x16 EnemyArmTurn(u16 wanted)
{
    enum { HALF_TURN = 4 };
    u16 self = rd16(actor_now);
    u16 apart;
    bool backwards;

    wr16(actor_scratch_1, wanted);
    wr16(actor_scratch_2, rd16(actor_struck_choice + self));
    apart = rd16(actor_scratch_1);
    apart = (u16)(apart - rd16(actor_scratch_2));
    if (apart == 0) {
        return (struct r_a16_x16){ rd16(actor_struck_choice + self), self };
    }
    if (apart == HALF_TURN || apart == (u16)-HALF_TURN) {
        backwards = ActorRandom(1).a != 0;
    } else {
        if (apart & 0x8000) {
            if (apart < (u16)-HALF_TURN) {
                wr16(actor_scratch_1, (u16)(rd16(actor_scratch_1) + ALL_AROUND));
            }
        } else if (apart > HALF_TURN) {
            wr16(actor_scratch_2, (u16)(rd16(actor_scratch_2) + ALL_AROUND));
        }
        apart = rd16(actor_scratch_1);
        apart = (u16)(apart - rd16(actor_scratch_2));
        backwards = (apart & 0x8000) != 0;
    }
    self = rd16(actor_now);
    apart = rd16(actor_struck_choice + self);
    return (struct r_a16_x16){ (u16)(backwards ? apart - 1 : apart + 1) & 7, self };
}
