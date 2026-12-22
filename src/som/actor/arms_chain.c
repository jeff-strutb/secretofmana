/* The arms of the boss with two arms on chains: speed, the links that trail after the tip, the picture. */
#include "som.h"

enum { LINKS = 4, LINK_LOOK = 0x1AA0 };

/* A number with its two bytes changed over. */
static u16 swapped(u16 value)
{
    return (u16)(value << 8 | value >> 8);
}

/* The first number and two from memory, with the carry of the first sum going into the second. */
static u16 sum_of_three(u16 value, u32 second, u32 third)
{
    bool carry = false;

    value = add16(value, rd16(second), &carry);
    return add16(value, rd16(third), &carry);
}

/* A link's part of a place in the history: 16 frames of 4 bytes for each link. */
static u16 link_offset(u16 link)
{
    return (u16)(swapped(link) >> 2);
}

/* An arithmetic shift down by one, through the game's own routine. */
static u16 halved(u16 value)
{
    return EnemyChainArmHalve(value, false).a;
}

/* The low byte of a place in the look of the tip or a link, made the corner of a picture. */
static void put_corner(u16 piece, u32 across, u32 down, u8 half_size)
{
    wr8(actor_in_use + piece, (u8)(rd8(across) - half_size));
    wr8(actor_in_use + 1 + piece, (u8)(rd8(down) - half_size));
}

/*
 * @routine C2:5CF1 EnemyChainArmMoveTip
 * WHAT IT DOES: Moves the arm's tip on by its speed.
 * HOW: Not while the body's $60 has one of its top three bits on, except $40 alone. Place and speed are in
 * 256ths of a dot from the shoulder ($B8, $BA and $BC, $BE); a step that would lead $50 dots away or more
 * is left out for that axis.
 * WAITS: no.
 * Entry: nothing. Exit: the arm's record.
 */
u16 EnemyChainArmMoveTip(void)
{
    enum { LONGEST = 0x5000 };
    u16 self = rd16(actor_now);
    u16 body = rd16(actor_owner + self);
    u16 condition = rd16(actor_effect + body) & 0x00FF;
    u16 axis;

    if (condition != 0x0040 && (condition & 0x00E0) != 0) {
        return self;
    }
    axis = rd16(actor_now);
    for (int i = 0; i < 2; i++) {
        u16 place = rd16(actor_first_script + axis);

        place = (u16)(place + rd16(actor_attack_choice + axis));
        wr16(boss_scratch_1, place);
        if (place & 0x8000) {
            place = (u16)-place;
        }
        if (place < LONGEST) {
            wr16(actor_attack_choice + axis, rd16(boss_scratch_1));
        }
        axis = (u16)(axis + 2);
    }
    return rd16(actor_now);
}

/*
 * @routine C2:5D2D EnemyChainArmGainSpeed
 * WHAT IT DOES: Brings the arm's speed nearer to the one it works up to, then moves the tip.
 * HOW: For each axis a 32nd of the difference between $76, $78 and $BC, $BE.
 * WAITS: no.
 * Entry: nothing. Exit: the arm's record.
 */
u16 EnemyChainArmGainSpeed(void)
{
    u16 axis = rd16(actor_now);

    for (int i = 0; i < 2; i++) {
        u16 missing = rd16(actor_step_table + axis);
        u16 speed;

        missing = (u16)(missing - rd16(actor_first_script + axis));
        for (int halvings = 0; halvings < 5; halvings++) {
            missing = halved(missing);
        }
        wr16(boss_scratch_1, missing);
        speed = rd16(actor_first_script + axis);
        wr16(actor_first_script + axis, (u16)(speed + rd16(boss_scratch_1)));
        axis = (u16)(axis + 2);
    }
    return EnemyChainArmMoveTip();
}

/*
 * @routine C2:5D5C EnemyChainArmFollowBody
 * WHAT IT DOES: Puts the arm's shoulder where the body is.
 * HOW: Arm 0 is 6 dots to the left, arm 1 as much to the right, both 32 up.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EnemyChainArmFollowBody(void)
{
    u16 self = rd16(actor_now);
    u16 body = rd16(actor_owner + self);
    u16 side = rd16(actor_step + self) == 0 ? (u16)-6 : 6;

    wr16(actor_map_x + self, (u16)(rd16(actor_map_x + body) + side));
    wr16(actor_map_y + self, (u16)(rd16(actor_map_y + body) - 0x0020));
}

/* Moves the actor along one axis by the whole dots of its tip. */
static void add_whole_dots(u32 place, u32 tip)
{
    u16 dots = rd16(tip);

    dots = (u16)((dots >> 8) | ((dots & 0x8000) ? 0xFF00 : 0));
    wr16(place, (u16)(dots + rd16(place)));
}

/*
 * @routine C2:5D87 EnemyChainArmTipLook
 * WHAT IT DOES: Turns the arm's tip to the nearest character.
 * HOW: The record's place is set to the tip's for as long as the character and his direction are looked
 * for, then put back. The direction, one of 8, picks the tip's tile word.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EnemyChainArmTipLook(void)
{
    u16 self = rd16(actor_now);
    u16 shoulder_x = rd16(actor_map_x + self);
    u16 shoulder_y = rd16(actor_map_y + self);
    u16 hero, direction, tile;

    add_whole_dots(actor_map_x + self, actor_attack_choice + self);
    add_whole_dots(actor_map_y + self, actor_struck_choice + self);
    hero = ActorFindNearestHero().a;
    self = rd16(actor_now);
    wr16(actor_nearest_hero + self, hero);
    direction = ActorHeroDirection8((u8)hero).a;
    self = rd16(actor_now);
    wr16(actor_hero_direction + self, direction);
    tile = rd16(arm_tip_tiles + (u16)(direction << 1));
    self = rd16(actor_now);
    wr16(actor_start_routine + self, tile);
    wr16(actor_map_y + self, shoulder_y);
    wr16(actor_map_x + self, shoulder_x);
}

#if JP
/*
 * @routine_jp C2:5DF7 EnemyChainArmTipTilesAsCode
 * WHAT IT DOES: Nothing the game ever does: these 16 bytes are the table of the tip's tile words.
 * HOW: Read as instructions the words make two calls, which jump through $0233 and unpack a picture, and
 * run on into the routine after the table. The registers and flags they would pull were never pushed, so
 * running them would wreck the stack.
 * WAITS: no.
 * Entry: value, whatever the accumulator holds. Exit: nothing.
 */
void EnemyChainArmTipTilesAsCode(u16 value)
{
    (void)rd16(unread_code_operand);
    ActorSetupJump((u16)(value - 1));
    (void)rd16(actor_source + 1);
    EffectUnpackPiece();
    (void)EnemyChainArmChooseSway();
}
#endif

/*
 * @routine C2:5DEF EnemyChainArmChooseSway
 * WHAT IT DOES: Chooses the speed the arm works up to while it sways: roughly toward its place of rest.
 * HOW: The angle from the tip to the place of rest, times 4, with a random part of $40 either way. The
 * cosine twice over goes to $76, the sine plus a random 0 to $7F to $78.
 * WAITS: no.
 * Entry: nothing. Exit: the arm's record.
 */
u16 EnemyChainArmChooseSway(void)
{
    u16 self, entry, angle, wave;

    wr16(boss_scratch_1, (u16)(ActorRandom(0x7F).a - 0x0040));
    self = rd16(actor_now);
    entry = (u16)(rd16(actor_step + self) << 2);
    wr16(multiply_a, rd16(arm_rest_places + entry));
    wr16(multiply_b, rd16(arm_rest_places + 2 + entry));
    wr16(product_low, rd16(actor_attack_choice + self));
    wr16(remainder, rd16(actor_struck_choice + self));
    angle = (u16)(ActorDirectionOf256() << 2);
    angle = (u16)(angle + rd16(boss_scratch_1));
    wr16(boss_scratch_1, angle);
    wave = ActorCosine(angle).a;
    self = rd16(actor_now);
    wr16(actor_step_table + self, (u16)(wave << 1));
    wave = ActorSine(rd16(boss_scratch_1)).a;
    wr16(boss_scratch_1, wave);
    wave = ActorRandom(0x7F).a;
    wave = (u16)(wave + rd16(boss_scratch_1));
    self = rd16(actor_now);
    wr16(actor_vanish_routine + self, wave);
    return self;
}

/*
 * @routine C2:5E44 EnemyChainArmCarryOn
 * WHAT IT DOES: What every movement but the strike has in common: orders, shoulder, links, picture.
 * HOW: The history goes on to its next frame of 16, then the four steps in turn.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EnemyChainArmCarryOn(void)
{
    u16 self = rd16(actor_now);

    wr16(actor_move_choice + self, (rd16(actor_move_choice + self) + 1) & 0x000F);
    (void)EnemyChainArmTakeOrder(self);
    EnemyChainArmFollowBody();
    EnemyChainArmTrailLinks();
    EnemyChainArmPicture();
}

/*
 * @routine C2:5E5D EnemyChainArmHitHeroes
 * WHAT IT DOES: Lets the arm's tip hit a character.
 * HOW: The hit box is 16 by 16 at the tip's whole dots; the common routine marks who was hit.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EnemyChainArmHitHeroes(void)
{
    u16 self = rd16(actor_now);

    wr8(actor_strike_box + self, rd8(actor_attack_choice + 1 + self));
    wr8(actor_strike_box + 1 + self, rd8(actor_struck_choice + 1 + self));
    wr8(actor_strike_box + 2 + self, 0x10);
    wr8(actor_strike_box + 3 + self, 0x10);
    (void)ActorOwnerHitsHero();
}

/*
 * @routine C2:5E7B EnemyChainArmTipOpen
 * WHAT IT DOES: Shows the tip in its other picture, for a strike or a wave.
 * HOW: Sets bit 6 of the tile word of the sixth piece.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EnemyChainArmTipOpen(void)
{
    u16 tip = (u16)(rd16(actor_pieces_now) + 0x0015);

    set16(hero_x + tip, 0x0040);
}

/*
 * @routine C2:5E8C EnemyChainArmTipClosed
 * WHAT IT DOES: Shows the tip in its usual picture again.
 * HOW: Clears bit 6 of the tile word of the sixth piece.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EnemyChainArmTipClosed(void)
{
    u16 tip = (u16)(rd16(actor_pieces_now) + 0x0015);

    clear16(hero_x + tip, 0x0040);
}

/*
 * @routine C2:5E9D EnemyChainArmTakeOrder
 * WHAT IT DOES: Takes up an order the body has put into the arm's $81.
 * HOW: The hit box and the movement go off, the order is cleared, and its number picks the arm's new
 * routine, which is written to $94 as well. The tip closes.
 * WAITS: no.
 * Entry: self, the arm's record. Exit: self if there was no order, else the order's number times 2, which
 * is what the original has left in the register.
 */
u16 EnemyChainArmTakeOrder(u16 self)
{
    u16 arm = rd16(actor_now);
    u16 order = rd16(actor_spell_waits + 1 + arm);
    u16 routine;

    if (order == 0) {
        return self;
    }
    wr16(actor_strike_box + 2 + self, 0);
    wr16(actor_move_routine + self, 0);
    order = (u16)(order << 1);
    wr16(actor_spell_waits + 1 + arm, 0);
    routine = rd16(arm_order_routines + order);
    wr16(actor_routine + arm, routine);
    wr16(actor_state + arm, routine);
    EnemyChainArmTipClosed();
    return order;
}

/*
 * @routine C2:5EC3 EnemyChainArmHalve
 * WHAT IT DOES: Halves a number with a sign.
 * HOW: Rotates the sign into the carry and back in from above. The carry it is entered with goes round once
 * and has no effect.
 * WAITS: no.
 * Entry: value. Exit: half of it, rounded down, and the bit that fell out.
 */
struct r_a16_c EnemyChainArmHalve(u16 value, bool carry)
{
    (void)carry;
    return (struct r_a16_c){ (u16)(value >> 1 | (value & 0x8000)), (value & 1) != 0 };
}

/*
 * @routine C2:5EC9 EnemyChainArmTrailLinks
 * WHAT IT DOES: Works out where the arm's four links are in this frame, so that they trail after the tip.
 * HOW: Each link goes halfway between two places of the frame before: that of its neighbour toward the tip
 * (for the first link the tip as it is now) and that of its neighbour toward the shoulder. For the last one
 * the second place is the shoulder itself, 0. The history at $7E:F500 has $200 bytes an arm, $40 a link, 4
 * a frame: across and down in 256ths of a dot.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EnemyChainArmTrailLinks(void)
{
    u16 self = rd16(actor_now);
    u16 before, place;

    wr16(arm_history_start, (u16)(swapped(rd16(actor_step + self)) << 1));
    before = (u16)(rd16(actor_move_choice + self) - 1);
    if (before & 0x8000) {
        before = 0x000F;
    }
    wr16(arm_history_scratch, (u16)(before << 2));
    wr16(boss_scratch_1, rd16(actor_attack_choice + self));
    wr16(boss_scratch_2, rd16(actor_struck_choice + self));
    wr16(arm_link_now, 0);
    for (;;) {
        u16 next = (u16)(rd16(arm_link_now) + 1);

        if (next == LINKS) {
            wr16(boss_scratch_1, halved(rd16(boss_scratch_1)));
            wr16(boss_scratch_2, halved(rd16(boss_scratch_2)));
        } else {
            u16 sum;

            place = sum_of_three(link_offset(next), arm_history_start, arm_history_scratch);
            sum = rd16(arm_link_history + place);
            wr16(boss_scratch_1, halved((u16)(sum + rd16(boss_scratch_1))));
            sum = rd16(arm_link_history + 2 + place);
            wr16(boss_scratch_2, halved((u16)(sum + rd16(boss_scratch_2))));
        }

        wr16(arm_history_part, link_offset(rd16(arm_link_now)));
        place = sum_of_three((u16)(rd16(actor_move_choice + self) << 2), arm_history_part, arm_history_start);
        wr16(arm_link_history + place, rd16(boss_scratch_1));
        wr16(arm_link_history + 2 + place, rd16(boss_scratch_2));

        inc16(arm_link_now);
        next = rd16(arm_link_now);
        if (next == LINKS) {
            return;
        }
        place = sum_of_three(link_offset((u16)(next - 1)), arm_history_start, arm_history_scratch);
        wr16(boss_scratch_1, rd16(arm_link_history + place));
        wr16(boss_scratch_2, rd16(arm_link_history + 2 + place));
    }
}

/*
 * @routine C2:5F60 EnemyChainArmPicture
 * WHAT IT DOES: Makes the arm's picture: shoulder, four links, tip.
 * HOW: The list at the address in $0289 starts with the number of pieces, 6, in one byte; four bytes a
 * piece follow: across, down, tile word. The shoulder is 8 dots up and left, the links come from the
 * history, the one nearest the shoulder first, the tip is twice as big and has its tile word in $B4.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EnemyChainArmPicture(void)
{
    enum { PIECES = 6, SHOULDER_CORNER = 0xF7F8 };
    u16 self = rd16(actor_now);
    u16 piece;

    wr16(arm_history_start, (u16)(swapped(rd16(actor_step + self)) << 1));
    piece = rd16(actor_pieces_now);
    wr16(actor_in_use + piece, PIECES);
    piece = (u16)(piece + 1);
    wr16(actor_in_use + piece, SHOULDER_CORNER);
    wr16(hero_x + piece, LINK_LOOK);
    piece = (u16)(piece + 4);

    wr16(arm_history_scratch, LINKS - 1);
    do {
        u16 place;

        self = rd16(actor_now);
        wr16(arm_history_part, (u16)(rd16(actor_move_choice + self) << 2));
        place = sum_of_three(link_offset(rd16(arm_history_scratch)), arm_history_part, arm_history_start);
        put_corner(piece, arm_link_history + 1 + place, arm_link_history + 3 + place, 8);
        wr16(hero_x + piece, LINK_LOOK);
        piece = (u16)(piece + 4);
    } while ((dec16(arm_history_scratch) & 0x8000) == 0);

    self = rd16(actor_now);
    put_corner(piece, actor_attack_choice + 1 + self, actor_struck_choice + 1 + self, 16);
    wr16(hero_x + piece, rd16(actor_start_routine + self));
}
