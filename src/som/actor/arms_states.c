/* The arms of the boss with two arms on chains: what an arm does, one routine for each order and state. */
#include "som.h"

enum { HERO_RECORDS = 0xE000, ARMS_END = 4, LINK_TILE = 0x1AAA, FOLD_TILE = 0x1AA4 };

/* The high byte of a place of the tip, which is its whole dots, with its sign. */
static u16 whole_dots(u16 place)
{
    u16 dots = (u16)(place >> 8);

    return (place & 0x8000) ? (u16)(dots | 0xFF00) : dots;
}

/* An arithmetic shift down by four, through the game's own halving. */
static u16 sixteenth(u16 value)
{
    struct r_a16_c half = { value, false };

    for (int i = 0; i < 4; i++) {
        half = EnemyChainArmHalve(half.a, half.c);
    }
    return half.a;
}

/* Which frame of the last 16 the arm is at. */
static void next_history_frame(u16 self)
{
    wr16(actor_move_choice + self, (rd16(actor_move_choice + self) + 1) & 0x000F);
}

/*
 * @routine C2:59F7 EnemyChainArmGrow
 * WHAT IT DOES: Start of an arm: at rest, with no memory of where its links were.
 * HOW: Clears its fields, puts it in play with the hanging state, clears its $100 bytes of history in
 * $7E:F500 ($200 bytes from arm to arm) and makes its picture.
 * WAITS: no.
 * Entry: self, the arm's record. Exit: false, the actor stays.
 */
bool EnemyChainArmGrow(u16 self)
{
    u16 arm, history;

    wr16(actor_animation_runs + self, 0);
    wr16(actor_mood + 1 + self, 0);
    wr16(actor_first_script + self, 0);
    wr16(actor_struck_script + self, 0);
    wr16(actor_strike_box + self, 0);
    wr16(actor_strike_box + 2 + self, 0);
    wr16(actor_attack_choice + self, 0);
    wr16(actor_struck_choice + self, 0);
    wr16(actor_move_choice + self, 0);
    wr16(actor_in_use + self, 1);
    wr16(actor_routine + self, at_EnemyChainArmHang);

    arm = rd16(actor_step + self);
    history = (u16)((u16)(arm << 8 | arm >> 8) << 1);
    for (int words = 0x80; words != 0; words--) {
        wr16(arm_link_history + history, 0);
        history = (u16)(history + 2);
    }
    EnemyChainArmPicture();
    return false;
}

/*
 * @routine C2:5A41 EnemyChainArmFold
 * WHAT IT DOES: Order 6: the arm folds up and is out of the fight for a while.
 * HOW: $83 becomes $FFFF, which marks it as folded, the movement stops. How long it stays away depends on
 * the body's form: $FFFF frames for the first, 64 for the second. The first step of folding comes at once.
 * WAITS: no.
 * Entry: self, the arm's record. Exit: false, the actor stays.
 */
bool EnemyChainArmFold(u16 self)
{
    u16 body;

    dec16(actor_mood + 1 + self);
    wr16(actor_move_routine + self, 0);
    wr16(actor_step_routine + 1 + self, 0);
    wr16(actor_routine + self, at_EnemyChainArmFoldStep);
    body = rd16(actor_owner + self);
    wr16(actor_step_time + 1 + self, rd16(actor_variant + body) == 0 ? 0xFFFF : 0x0040);
    return EnemyChainArmFoldStep(self);
}

/*
 * @routine C2:5A66 EnemyChainArmFoldStep
 * WHAT IT DOES: A frame of the folding: a burst runs along the six pieces from the tip up.
 * HOW: The step count in $49 grows by 2 a frame. The tip shows tile $1A4 plus the count, each piece before
 * it two less; from $AA on the tile stays at $AA, below $A4 the piece and those before it are not reached
 * yet. When all six were, the arm goes to the state in which it is away. Sound $15 each frame. Order 4 of
 * the body is taken up here; the clearing of $81 after that uses the register the order routine leaves, 8,
 * and so writes to $7E:0089, a slip in the original without effect on the order.
 * WAITS: no.
 * Entry: self, the arm's record. Exit: false, the actor stays.
 */
bool EnemyChainArmFoldStep(u16 self)
{
    u16 piece, tile;
    int left = 6;

    wr16(boss_scratch_1, (u16)(FOLD_TILE + rd16(actor_step_routine + 1 + self)));
    piece = (u16)(rd16(actor_pieces_now) + 0x0014);
    do {
        tile = rd16(boss_scratch_1) & 0x01FF;
        wr16(hero_x + 1 + piece, tile < 0x00AA ? rd16(boss_scratch_1) : LINK_TILE);
        tile = (u16)(rd16(boss_scratch_1) - 2);
        wr16(boss_scratch_1, tile);
        if ((tile & 0x01FF) < 0x00A4) {
            break;
        }
        piece = (u16)(piece - 4);
        left--;
    } while (left != 0);
    if (left == 0) {
        self = rd16(actor_now);
        wr16(actor_routine + self, at_EnemyChainArmAway);
    }

    self = rd16(actor_now);
    inc16(actor_step_routine + 1 + self);
    inc16(actor_step_routine + 1 + self);
    SoundActorEffect(0x15, 0x000F);
    self = rd16(actor_now);
    if (rd16(actor_spell_waits + 1 + self) == ARMS_END) {
        self = EnemyChainArmTakeOrder(self);
    }
    wr16(actor_spell_waits + 1 + self, 0);
    return false;
}

/*
 * @routine C2:5ACF EnemyChainArmAway
 * WHAT IT DOES: The folded arm is not there; when its time is up it grows anew.
 * HOW: A piece count of 0 shows nothing. When $15 has run down the arm goes back to its start and the
 * body's limit for the next folding is worked out anew. In that one frame the rest of the routine works on
 * the body's record in place of the arm's, a slip in the original.
 * WAITS: no.
 * Entry: self, the arm's record. Exit: false, the actor stays.
 */
bool EnemyChainArmAway(u16 self)
{
    wr16(actor_in_use + rd16(actor_pieces_now), 0);
    if (dec16(actor_step_time + 1 + self) == 0) {
        wr16(actor_routine + self, at_EnemyChainArmGrow);
        wr16(actor_mood + 1 + self, 0);
        self = rd16(actor_owner + self);
        EnemyChainArmsBodySetLimit(self);
    }
    if (rd16(actor_spell_waits + 1 + self) == ARMS_END) {
        self = EnemyChainArmTakeOrder(self);
    }
    wr16(actor_spell_waits + 1 + self, 0);
    return false;
}

/*
 * @routine C2:5AFC EnemyChainArmWave
 * WHAT IT DOES: Order 2: the arm waves about after the body was hit.
 * HOW: Sets the movement and the waiting state, both counts at 0.
 * WAITS: no.
 * Entry: self, the arm's record. Exit: false, the actor stays.
 */
bool EnemyChainArmWave(u16 self)
{
    wr16(actor_move_routine + self, at_EnemyChainArmWaveMove);
    wr16(actor_step_routine + 1 + self, 0);
    wr16(actor_routine + self, at_EnemyChainArmWaveWait);
    wr16(actor_frames + self, 0);
    return EnemyChainArmWaveWait();
}

/*
 * @routine C2:5B0E EnemyChainArmWaveWait
 * WHAT IT DOES: Nothing while the arm waves: the movement routine does it all.
 * HOW: Only hands back that the actor stays.
 * WAITS: no.
 * Entry: nothing. Exit: false.
 */
bool EnemyChainArmWaveWait(void)
{
    return false;
}

/*
 * @routine C2:5B10 EnemyChainArmWaveMove
 * WHAT IT DOES: Movement each frame while the arm waves, and the decision when to stop.
 * HOW: At 64 frames, or as soon as the low two bits of the body's $190 are off, it ends: with a strike if
 * the body's attack count is past half its time, else hanging again. Every 32 frames a new random push is
 * taken at full strength. The tip turns through eight pictures, two frames each.
 * WAITS: no.
 * Entry: self, the arm's record. Exit: nothing.
 */
void EnemyChainArmWaveMove(u16 self)
{
    u16 body, step, tile;
    bool ends = rd16(actor_frames + self) == 0x0040;

    if (!ends) {
        body = rd16(actor_owner + self);
        ends = (rd16(actor_conditions + body) & 3) == 0;
    }
    if (ends) {
        u16 half;

        body = rd16(actor_owner + self);
        half = (u16)(rd16(actor_pause + body) >> 1);
        wr16(actor_routine + self, half >= rd16(actor_rested + body) ? at_EnemyChainArmHang : at_EnemyChainArmStrike);
    }
    if ((rd16(actor_step_routine + 1 + self) & 0x001F) == 0) {
        self = EnemyChainArmChooseSway();
        wr16(actor_first_script + self, rd16(actor_step_table + self));
        wr16(actor_struck_script + self, rd16(actor_vanish_routine + self));
    }
    step = (u16)(rd16(actor_step_routine + 1 + self) + 1);
    wr16(actor_step_routine + 1 + self, step);
    tile = rd16(arm_tip_tiles + ((step >> 1) & 0x000E));
    self = rd16(actor_now);
    wr16(actor_start_routine + self, tile);
    (void)EnemyChainArmMoveTip();
    EnemyChainArmCarryOn();
    EnemyChainArmTipOpen();
}

/*
 * @routine C2:5B74 EnemyChainArmEnd
 * WHAT IT DOES: Order 4: the arm stays still until the beaten body bursts, then goes.
 * HOW: Movement off; done when the body's state is 2.
 * WAITS: no.
 * Entry: self, the arm's record. Exit: true when the arm is to go.
 */
bool EnemyChainArmEnd(u16 self)
{
    u16 body;

    wr16(actor_move_routine + self, 0);
    body = rd16(actor_owner + self);
    return rd16(actor_state + body) == 2;
}

/*
 * @routine C2:5B86 EnemyChainArmStrike
 * WHAT IT DOES: Order 3: the arm strikes at the character it was given.
 * HOW: The angle from the tip to him, times 4, goes through the cosine and sine. Eight times each is the
 * speed the arm works up to ($76, $78), four times each the other way the speed it starts with ($BC, $BE),
 * so that it draws back first.
 * WAITS: no.
 * Entry: self, the arm's record. Exit: false, the actor stays.
 */
bool EnemyChainArmStrike(u16 self)
{
    u16 number = rd16(actor_nearest_hero + self);
    u16 doubled = (u16)(number << 1);
    u16 hero = (u16)((u16)(doubled << 8 | doubled >> 8) + HERO_RECORDS);
    u16 place, angle;

    wr16(multiply_a, rd16(hero_x + hero));
    wr16(multiply_b, rd16(hero_y + hero));
    place = whole_dots(rd16(actor_attack_choice + self));
    wr16(product_low, (u16)(place + rd16(actor_map_x + self)));
    place = whole_dots(rd16(actor_struck_choice + self));
    wr16(remainder, (u16)(place + rd16(actor_map_y + self)));

    angle = (u16)(ActorDirectionOf256() << 2);
    wr16(boss_scratch_2, angle);
    u16 cosine = ActorCosine(angle).a;
    self = rd16(actor_now);
    wr16(actor_step_table + self, (u16)(cosine << 3));
    wr16(actor_first_script + self, (u16)((u16)-cosine << 2));
    u16 sine = ActorSine(rd16(boss_scratch_2)).a;
    self = rd16(actor_now);
    wr16(actor_vanish_routine + self, (u16)(sine << 3));
    wr16(actor_struck_script + self, (u16)((u16)-sine << 2));

    wr16(actor_move_routine + self, at_EnemyChainArmStrikeMove);
    wr16(actor_routine + self, at_EnemyChainArmStrikeUpdate);
    wr16(actor_frames + self, 0);
    return EnemyChainArmStrikeUpdate();
}

/*
 * @routine C2:5C06 EnemyChainArmStrikeUpdate
 * WHAT IT DOES: A frame of the strike: the tip turns to the nearest character.
 * HOW: The movement routine does the rest.
 * WAITS: no.
 * Entry: nothing. Exit: false, the actor stays.
 */
bool EnemyChainArmStrikeUpdate(void)
{
    EnemyChainArmTipLook();
    return false;
}

/*
 * @routine C2:5C0B EnemyChainArmStrikeMove
 * WHAT IT DOES: Movement each frame of the strike: flies out, hits, and ends when the arm is at full
 * length.
 * HOW: The full length is $38 dots along either axis. Until then only an order of the body can end it. At
 * full length the speeds are cleared and the arm goes over to coming back; an order that waits is taken up
 * even so. The clearing of $C2 that follows uses the register the order routine leaves, so with an order it
 * goes to low memory, a slip in the original.
 * WAITS: no.
 * Entry: self, the arm's record. Exit: nothing.
 */
void EnemyChainArmStrikeMove(u16 self)
{
    enum { FULL_LENGTH = 0x3800 };
    u16 axis;

    next_history_frame(self);
    EnemyChainArmFollowBody();
    EnemyChainArmTrailLinks();
    EnemyChainArmPicture();
    EnemyChainArmTipOpen();
    EnemyChainArmHitHeroes();
    axis = EnemyChainArmGainSpeed();
    for (int i = 0; i < 2; i++) {
        u16 length = rd16(actor_attack_choice + axis);

        if (length & 0x8000) {
            length = (u16)-length;
        }
        if (length >= FULL_LENGTH) {
            self = rd16(actor_now);
            EnemyChainArmTipClosed();
            wr16(actor_vanish_routine + self, 0);
            wr16(actor_step_table + self, 0);
            wr16(actor_first_script + self, 0);
            wr16(actor_struck_script + self, 0);
            wr16(actor_routine + self, at_EnemyChainArmReturn);
            self = EnemyChainArmTakeOrder(self);
            wr16(actor_strike_box + 2 + self, 0);
            return;
        }
        axis = (u16)(axis + 2);
    }
    (void)EnemyChainArmTakeOrder(rd16(actor_now));
}

/*
 * @routine C2:5C61 EnemyChainArmReturn
 * WHAT IT DOES: Order 5, and the end of a strike: the arm comes back.
 * HOW: Sets the movement and the waiting state, the count at 0.
 * WAITS: no.
 * Entry: self, the arm's record. Exit: false, the actor stays.
 */
bool EnemyChainArmReturn(u16 self)
{
    wr16(actor_move_routine + self, at_EnemyChainArmReturnMove);
    wr16(actor_routine + self, at_EnemyChainArmReturnWait);
    wr16(actor_frames + self, 0);
    return EnemyChainArmReturnWait(self);
}

/*
 * @routine C2:5C70 EnemyChainArmReturnWait
 * WHAT IT DOES: After 16 frames of coming back the arm hangs again.
 * HOW: Watches the frame count in $96.
 * WAITS: no.
 * Entry: self, the arm's record. Exit: false, the actor stays.
 */
bool EnemyChainArmReturnWait(u16 self)
{
    if (rd16(actor_frames + self) >= 0x0010) {
        wr16(actor_routine + self, at_EnemyChainArmHang);
    }
    return false;
}

/*
 * @routine C2:5C80 EnemyChainArmReturnMove
 * WHAT IT DOES: Movement each frame while the arm comes back to its place of rest.
 * HOW: The speed is a sixteenth of the way still to go. The places of rest are in a table, 4 dots to either
 * side and 24 up.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EnemyChainArmReturnMove(void)
{
    u16 self, entry, way;

    EnemyChainArmCarryOn();
    self = rd16(actor_now);
    entry = (u16)(rd16(actor_step + self) << 2);
    wr16(boss_scratch_2, rd16(arm_rest_places + entry));
    wr16(boss_scratch_1, rd16(arm_rest_places + 2 + entry));
    self = rd16(actor_now);
    way = rd16(boss_scratch_2);
    way = (u16)(way - rd16(actor_attack_choice + self));
    wr16(actor_first_script + self, sixteenth(way));
    way = rd16(boss_scratch_1);
    way = (u16)(way - rd16(actor_struck_choice + self));
    wr16(actor_struck_script + self, sixteenth(way));
    (void)EnemyChainArmMoveTip();
}

/*
 * @routine C2:5CC8 EnemyChainArmHang
 * WHAT IT DOES: The state of rest: the arm hangs and sways.
 * HOW: Sets the movement and the waiting state, and moves the tip by one 256th of a dot.
 * WAITS: no.
 * Entry: self, the arm's record. Exit: false, the actor stays.
 */
bool EnemyChainArmHang(u16 self)
{
    inc16(actor_attack_choice + self);
    wr16(actor_move_routine + self, at_EnemyChainArmHangMove);
    wr16(actor_routine + self, at_EnemyChainArmHangWait);
    return EnemyChainArmHangWait();
}

/*
 * @routine C2:5CD7 EnemyChainArmHangWait
 * WHAT IT DOES: Nothing while the arm hangs: the movement routine does it all.
 * HOW: Only hands back that the actor stays.
 * WAITS: no.
 * Entry: nothing. Exit: false.
 */
bool EnemyChainArmHangWait(void)
{
    return false;
}

/*
 * @routine C2:5CD9 EnemyChainArmHangMove
 * WHAT IT DOES: Movement each frame while the arm hangs: it sways and its tip watches the characters.
 * HOW: Every 32 frames, by the count in $15, the speed it works up to is chosen anew.
 * WAITS: no.
 * Entry: self, the arm's record. Exit: nothing.
 */
void EnemyChainArmHangMove(u16 self)
{
    dec16(actor_step_time + 1 + self);
    if ((rd16(actor_step_time + 1 + self) & 0x001F) == 0) {
        (void)EnemyChainArmChooseSway();
    }
    EnemyChainArmTipLook();
    EnemyChainArmCarryOn();
    (void)EnemyChainArmGainSpeed();
}
