/* arms_states.c: the arms of the boss with two arms on chains: what an arm does, one routine for each order and state. */
#include "actor/arms_boss.h"

#include "actor/actor_math.h"
#include "audio/orders.h"
#include "data/tables.h"

enum {
    PIECES = 6,
    LINK_LOOK = 0x1AAA, FOLD_LOOK = 0x1AA4,     /* a folded piece, and the first picture of the burst that folds it */
    TILE = 0x01FF,
    AWAY_FIRST_FORM = 0xFFFF, AWAY_SECOND_FORM = 0x40,      /* frames */
    FULL_LENGTH = 56 * 256
};

/* A state in which the arm's movement does everything. */
static bool goes_on(Actor *a)
{
    (void)a;
    return false;
}

/*
 * @routine C2:59F7 EnemyChainArmGrow
 * WHAT IT DOES: Start of an arm: at rest, with no memory of where its links were.
 */
bool EnemyChainArmGrow(Actor *a)
{
    ChainArmOwn *own = chain_arm_own(a);

    a->boss.animation_runs = 0;
    own->folded = false;
    own->speed_x = 0;
    own->speed_y = 0;
    a->strike_box = (Box){ 0, 0, 0, 0 };
    own->tip_x = 0;
    own->tip_y = 0;
    own->history_frame = 0;
    a->state = 1;
    a->effect_done = 0;
    a->boss.routine = EnemyChainArmHang;
    EnemyChainArmForgetLinks(a);
    EnemyChainArmPicture(a);
    return false;
}

/*
 * @routine C2:5ACF EnemyChainArmAway
 * WHAT IT DOES: The folded arm is not there; when its time is up it grows anew, and the body's limit for the next folding is
 * worked out anew.
 * HOW: Of the body's orders only the one to end counts meanwhile. In the last frame the original looks for them in the body's
 * record by mistake, so one given then stays, and is taken up once the arm hangs.
 */
static bool is_away(Actor *a)
{
    ChainArmOwn *own = chain_arm_own(a);

    a->boss.pieces.count = 0;
    if (--own->time == 0) {
        a->boss.routine = EnemyChainArmGrow;
        own->folded = false;
        EnemyChainArmsBodySetLimit(a->boss.owner);
        return false;
    }
    if (own->order == ARM_END)
        EnemyChainArmTakeOrder(a);
    own->order = ARM_NO_ORDER;
    return false;
}

/*
 * @routine C2:5A66 EnemyChainArmFoldStep
 * WHAT IT DOES: A frame of the folding: a burst runs along the six pieces from the tip up. When it has reached them all the
 * arm is away. Of the body's orders only the one to end counts.
 */
static bool folds(Actor *a)
{
    ChainArmOwn *own = chain_arm_own(a);
    u16 look = (u16)(FOLD_LOOK + own->fold_step);
    int i;

    for (i = PIECES - 1; i >= 0; i--) {
        a->boss.pieces.piece[i].look = (look & TILE) < (LINK_LOOK & TILE) ? look : LINK_LOOK;
        look = (u16)(look - 2);
        if ((look & TILE) < (FOLD_LOOK & TILE))
            break;
    }
    if (i < 0)
        a->boss.routine = is_away;
    own->fold_step = (u16)(own->fold_step + 2);
    SoundPlayEffect(0x15, true, 0);
    if (own->order == ARM_END)
        EnemyChainArmTakeOrder(a);
    own->order = ARM_NO_ORDER;
    return false;
}

/*
 * @routine C2:5A41 EnemyChainArmFold
 * WHAT IT DOES: The arm folds up and is out of the fight: for 18 minutes with the first form of the boss, for 64 frames with
 * the second.
 */
bool EnemyChainArmFold(Actor *a)
{
    ChainArmOwn *own = chain_arm_own(a);

    own->folded = true;
    a->boss.move_routine = NULL;
    own->fold_step = 0;
    a->boss.routine = folds;
    own->time = a->boss.owner->boss.variant == 0 ? AWAY_FIRST_FORM : AWAY_SECOND_FORM;
    return folds(a);
}

/*
 * @routine C2:5B10 EnemyChainArmWaveMove
 * WHAT IT DOES: Movement each frame while the arm waves, and the decision when to stop: after 64 frames, or as soon as the body
 * is up again. Then the arm strikes if the body has rested for more than half its pause, else it hangs. The tip turns round.
 */
static void wave_moves(Actor *a)
{
    ChainArmOwn *own = chain_arm_own(a);
    const Actor *body = a->boss.owner;

    if (a->boss.frames == 64 || !(body->condition & AILMENTS_DOWN))
        a->boss.routine = body->boss.pause >> 1 >= body->boss.rested ? EnemyChainArmHang : EnemyChainArmStrike;
    if (own->wave_count % 32 == 0) {
        EnemyChainArmChooseSway(a);
        own->speed_x = own->wanted_x;
        own->speed_y = own->wanted_y;
    }
    own->wave_count++;
    own->tip_look = data.arm_tip_tiles[(own->wave_count >> 2) & 7];
    EnemyChainArmMoveTip(a);
    EnemyChainArmCarryOn(a);
    EnemyChainArmTipOpen(a);
}

/*
 * @routine C2:5AFC EnemyChainArmWave
 * @routine C2:5B0E EnemyChainArmWaveWait
 * WHAT IT DOES: The arm waves about after the body was hit.
 */
bool EnemyChainArmWave(Actor *a)
{
    a->boss.move_routine = wave_moves;
    chain_arm_own(a)->wave_count = 0;
    a->boss.routine = goes_on;
    a->boss.frames = 0;
    return false;
}

/*
 * @routine C2:5B74 EnemyChainArmEnd
 * WHAT IT DOES: The arm stays still until the beaten body bursts, then goes.
 */
bool EnemyChainArmEnd(Actor *a)
{
    a->boss.move_routine = NULL;
    return a->boss.owner->boss.state == 2;
}

/*
 * @routine C2:5C0B EnemyChainArmStrikeMove
 * WHAT IT DOES: Movement each frame of the strike: flies out, hits, and turns back when the arm is at full length along
 * either axis. An order of the body is taken up at any time.
 * HOW: An original mistake: when an order is taken up at full length, a word of low memory is cleared. With the orders to come
 * back and to fold up these are the buttons the players have just pressed.
 */
static void strike_moves(Actor *a)
{
    ChainArmOwn *own = chain_arm_own(a);

    own->history_frame = (own->history_frame + 1) & 15;
    EnemyChainArmFollowBody(a);
    EnemyChainArmTrailLinks(a);
    EnemyChainArmPicture(a);
    EnemyChainArmTipOpen(a);
    EnemyChainArmHitHeroes(a);
    EnemyChainArmGainSpeed(a);
    if (own->tip_x < FULL_LENGTH && own->tip_x > -FULL_LENGTH && own->tip_y < FULL_LENGTH && own->tip_y > -FULL_LENGTH) {
        EnemyChainArmTakeOrder(a);
        return;
    }
    EnemyChainArmTipClosed(a);
    own->wanted_x = 0;
    own->wanted_y = 0;
    own->speed_x = 0;
    own->speed_y = 0;
    a->boss.routine = EnemyChainArmReturn;
    a->strike_box.w = 0;
    a->strike_box.h = 0;
    switch (EnemyChainArmTakeOrder(a)) {
    case ARM_RETURN:
        g.pads_pressed[0] = 0;
        g.pads_pressed[1] = 0;
        break;
    case ARM_FOLD:
        g.pads_pressed[2] = 0;
        break;
    default:
        break;
    }
}

/*
 * @routine C2:5C06 EnemyChainArmStrikeUpdate
 * WHAT IT DOES: A frame of the strike: the tip turns to the nearest character. The movement does the rest.
 */
static bool strikes(Actor *a)
{
    EnemyChainArmTipLook(a);
    return false;
}

/*
 * @routine C2:5B86 EnemyChainArmStrike
 * WHAT IT DOES: The arm strikes at the character it was given. It starts the other way with half the speed it works up to, so
 * that it draws back first.
 */
bool EnemyChainArmStrike(Actor *a)
{
    ChainArmOwn *own = chain_arm_own(a);
    const Actor *hero = &g.actors[a->boss.nearest_hero];
    int angle = ActorDirectionOf256((s16)(whole(a->boss.place_x) + (own->tip_x >> 8)),
                                    (s16)(whole(a->boss.place_y) + (own->tip_y >> 8)), hero->x, hero->y) * 4;
    int across = ActorCosine(angle);
    int down = ActorSine(angle);

    own->wanted_x = (s16)(across * 8);
    own->speed_x = (s16)(-across * 4);
    own->wanted_y = (s16)(down * 8);
    own->speed_y = (s16)(-down * 4);
    a->boss.move_routine = strike_moves;
    a->boss.routine = strikes;
    a->boss.frames = 0;
    return strikes(a);
}

/*
 * @routine C2:5C80 EnemyChainArmReturnMove
 * WHAT IT DOES: Movement each frame while the arm comes back to its place of rest: a sixteenth of the way still to go.
 */
static void return_moves(Actor *a)
{
    ChainArmOwn *own = chain_arm_own(a);
    const s16le *rest = &data.arm_rest_places[own->number * 2];

    EnemyChainArmCarryOn(a);
    own->speed_x = (s16)((s16)(rest[0] - own->tip_x) >> 4);
    own->speed_y = (s16)((s16)(rest[1] - own->tip_y) >> 4);
    EnemyChainArmMoveTip(a);
    own->left_over = (u16)rest[0];
}

/*
 * @routine C2:5C70 EnemyChainArmReturnWait
 * WHAT IT DOES: After 16 frames of coming back the arm hangs again.
 */
static bool returns(Actor *a)
{
    if (a->boss.frames >= 16)
        a->boss.routine = EnemyChainArmHang;
    return false;
}

/*
 * @routine C2:5C61 EnemyChainArmReturn
 * WHAT IT DOES: The arm comes back, by an order or at the end of a strike.
 */
bool EnemyChainArmReturn(Actor *a)
{
    a->boss.move_routine = return_moves;
    a->boss.routine = returns;
    a->boss.frames = 0;
    return returns(a);
}

/*
 * @routine C2:5CD9 EnemyChainArmHangMove
 * WHAT IT DOES: Movement each frame while the arm hangs: it sways and its tip watches the characters.
 */
static void hang_moves(Actor *a)
{
    ChainArmOwn *own = chain_arm_own(a);

    own->time--;
    if (own->time % 32 == 0)
        EnemyChainArmChooseSway(a);
    EnemyChainArmTipLook(a);
    EnemyChainArmCarryOn(a);
    EnemyChainArmGainSpeed(a);
}

/*
 * @routine C2:5CC8 EnemyChainArmHang
 * @routine C2:5CD7 EnemyChainArmHangWait
 * WHAT IT DOES: The state of rest: the arm hangs and sways.
 */
bool EnemyChainArmHang(Actor *a)
{
    chain_arm_own(a)->tip_x++;
    a->boss.move_routine = hang_moves;
    a->boss.routine = goes_on;
    return false;
}
