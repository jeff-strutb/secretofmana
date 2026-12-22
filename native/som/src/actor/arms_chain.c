/* arms_chain.c: the arms of the boss with two arms on chains: speed, the links that trail after the tip, the picture. */
#include "actor/arms_boss.h"

#include "actor/actor_aim.h"
#include "actor/actor_math.h"
#include "actor/actor_strikes.h"
#include "data/tables.h"

enum { LINKS = 4, HISTORY = 16 };

/* The pieces of an arm: the shoulder, the links from the shoulder on, the tip. */
enum { PIECE_SHOULDER, PIECE_TIP = LINKS + 1, ARM_PIECES };

enum { LINK_LOOK = 0x1AA0, TIP_OPEN = 0x40 };

/* Where the links of each arm were in the last frames, in 256ths of a dot from the shoulder; the first link is next to the
   tip. */
typedef struct LinkPlace { s16 x, y; } LinkPlace;
static KEEP LinkPlace link_places[CHAIN_ARMS][LINKS][HISTORY];

void EnemyChainArmForgetLinks(Actor *a)
{
    int link, frame;

    for (link = 0; link < LINKS; link++)
        for (frame = 0; frame < HISTORY; frame++)
            link_places[chain_arm_own(a)->number][link][frame] = (LinkPlace){ 0, 0 };
}

/* One axis of the tip goes on by its speed, unless that would lead 80 dots away or more. */
static void move_axis(s16 *place, s16 speed)
{
    s16 next = (s16)(*place + speed);

    if (next < 80 * 256 && next > -80 * 256)
        *place = next;
}

/*
 * @routine C2:5CF1 EnemyChainArmMoveTip
 * WHAT IT DOES: Moves the arm's tip on by its speed, but not while the body is under certain effects.
 */
void EnemyChainArmMoveTip(Actor *a)
{
    ChainArmOwn *own = chain_arm_own(a);
    u8 effect = a->boss.owner->effect;

    if (effect != 0x40 && (effect & 0xE0))
        return;
    move_axis(&own->tip_x, own->speed_x);
    move_axis(&own->tip_y, own->speed_y);
}

/*
 * @routine C2:5D2D EnemyChainArmGainSpeed
 * @routine C2:5EC3 EnemyChainArmHalve
 * WHAT IT DOES: Brings the arm's speed a 32nd nearer to the one it works up to, then moves the tip.
 */
void EnemyChainArmGainSpeed(Actor *a)
{
    ChainArmOwn *own = chain_arm_own(a);

    own->speed_x = (s16)(own->speed_x + ((s16)(own->wanted_x - own->speed_x) >> 5));
    own->speed_y = (s16)(own->speed_y + ((s16)(own->wanted_y - own->speed_y) >> 5));
    EnemyChainArmMoveTip(a);
}

/*
 * @routine C2:5D5C EnemyChainArmFollowBody
 * WHAT IT DOES: Puts the arm's shoulder where the body is: 6 dots to its side, 32 up.
 */
void EnemyChainArmFollowBody(Actor *a)
{
    const Actor *body = a->boss.owner;

    set_whole(&a->boss.place_x, (s16)(whole(body->boss.place_x) + (chain_arm_own(a)->number == 0 ? -6 : 6)));
    set_whole(&a->boss.place_y, (s16)(whole(body->boss.place_y) - 32));
}

/*
 * @routine C2:5D87 EnemyChainArmTipLook
 * WHAT IT DOES: Turns the arm's tip to the character nearest to it.
 * HOW: For the search the arm's place is the tip's.
 */
void EnemyChainArmTipLook(Actor *a)
{
    ChainArmOwn *own = chain_arm_own(a);
    s16 shoulder_x = whole(a->boss.place_x);
    s16 shoulder_y = whole(a->boss.place_y);

    set_whole(&a->boss.place_x, (s16)(shoulder_x + (own->tip_x >> 8)));
    set_whole(&a->boss.place_y, (s16)(shoulder_y + (own->tip_y >> 8)));
    a->boss.nearest_hero = (u16)ActorFindNearestHero(a);
    a->boss.hero_direction = (u16)ActorHeroDirection8(a, a->boss.nearest_hero);
    own->tip_look = data.arm_tip_tiles[a->boss.hero_direction];
    set_whole(&a->boss.place_x, shoulder_x);
    set_whole(&a->boss.place_y, shoulder_y);
}

/*
 * @routine C2:5DEF EnemyChainArmChooseSway
 * WHAT IT DOES: Chooses the speed the arm works up to while it sways: roughly toward its place of rest.
 */
void EnemyChainArmChooseSway(Actor *a)
{
    ChainArmOwn *own = chain_arm_own(a);
    const s16le *rest = &data.arm_rest_places[own->number * 2];
    int aside = ActorRandom(0x7F) - 0x40;
    int angle = ActorDirectionOf256(own->tip_x, own->tip_y, rest[0], rest[1]) * 4 + aside;

    own->wanted_x = (s16)(ActorCosine(angle) * 2);
    own->wanted_y = (s16)(ActorRandom(0x7F) + ActorSine(angle));
}

/*
 * @routine C2:5E44 EnemyChainArmCarryOn
 * WHAT IT DOES: What every movement but the strike has in common: orders, shoulder, links, picture.
 */
void EnemyChainArmCarryOn(Actor *a)
{
    ChainArmOwn *own = chain_arm_own(a);

    own->history_frame = (u8)((own->history_frame + 1) % HISTORY);
    EnemyChainArmTakeOrder(a);
    EnemyChainArmFollowBody(a);
    EnemyChainArmTrailLinks(a);
    EnemyChainArmPicture(a);
}

/*
 * @routine C2:5E5D EnemyChainArmHitHeroes
 * WHAT IT DOES: Lets the arm's tip hit a character, with a box of 16 by 16 dots.
 */
void EnemyChainArmHitHeroes(Actor *a)
{
    ChainArmOwn *own = chain_arm_own(a);

    a->strike_box = (Box){ (s8)(own->tip_x >> 8), (s8)(own->tip_y >> 8), 16, 16 };
    ActorOwnerHitsHero(a);
}

/*
 * @routine C2:5E7B EnemyChainArmTipOpen
 * WHAT IT DOES: Shows the tip in its other picture, for a strike or a wave.
 */
void EnemyChainArmTipOpen(Actor *a)
{
    a->boss.pieces.piece[PIECE_TIP].look |= TIP_OPEN;
}

/*
 * @routine C2:5E8C EnemyChainArmTipClosed
 * WHAT IT DOES: Shows the tip in its usual picture again.
 */
void EnemyChainArmTipClosed(Actor *a)
{
    a->boss.pieces.piece[PIECE_TIP].look &= (u16)~TIP_OPEN;
}

/*
 * @routine C2:5E9D EnemyChainArmTakeOrder
 * WHAT IT DOES: Takes up an order of the body: the arm neither hits nor moves any more, and from the next frame on does what
 * it was told. Hands the order back.
 */
ArmOrder EnemyChainArmTakeOrder(Actor *a)
{
    static const ActorTest routines[ARM_ORDERS] = {
        [ARM_HANG] = EnemyChainArmHang, [ARM_WAVE] = EnemyChainArmWave, [ARM_STRIKE] = EnemyChainArmStrike,
        [ARM_END] = EnemyChainArmEnd, [ARM_RETURN] = EnemyChainArmReturn, [ARM_FOLD] = EnemyChainArmFold
    };
    ArmOrder order = (ArmOrder)chain_arm_own(a)->order;

    if (order == ARM_NO_ORDER)
        return order;
    a->strike_box.w = 0;
    a->strike_box.h = 0;
    a->boss.move_routine = NULL;
    chain_arm_own(a)->order = ARM_NO_ORDER;
    a->boss.routine = routines[order];
    EnemyChainArmTipClosed(a);
    return order;
}

/*
 * @routine C2:5EC9 EnemyChainArmTrailLinks
 * WHAT IT DOES: Works out where the arm's four links are in this frame, so that they trail after the tip.
 * HOW: Each link goes halfway between two places of the frame before: that of its neighbour toward the tip, for the first link
 * the tip as it is now, and that of its neighbour toward the shoulder, for the last one the shoulder itself.
 */
void EnemyChainArmTrailLinks(Actor *a)
{
    ChainArmOwn *own = chain_arm_own(a);
    LinkPlace (*places)[HISTORY] = link_places[own->number];
    int now = own->history_frame;
    int before = (now + HISTORY - 1) % HISTORY;
    LinkPlace towards_tip = { own->tip_x, own->tip_y };
    int link;

    for (link = 0; link < LINKS; link++) {
        LinkPlace towards_shoulder = { 0, 0 };

        if (link + 1 < LINKS)
            towards_shoulder = places[link + 1][before];
        places[link][now].x = (s16)((s16)(towards_tip.x + towards_shoulder.x) >> 1);
        places[link][now].y = (s16)((s16)(towards_tip.y + towards_shoulder.y) >> 1);
        towards_tip = places[link][before];
    }
    own->left_over = (u16)places[LINKS - 1][now].y;
}

/*
 * @routine C2:5F60 EnemyChainArmPicture
 * WHAT IT DOES: Makes the arm's sprites: shoulder, four links, tip.
 */
void EnemyChainArmPicture(Actor *a)
{
    ChainArmOwn *own = chain_arm_own(a);
    PieceList *pieces = &a->boss.pieces;
    int link;

    pieces->count = ARM_PIECES;
    pieces->piece[PIECE_SHOULDER] = (SpritePiece){ -8, -9, LINK_LOOK };
    for (link = 0; link < LINKS; link++) {
        LinkPlace place = link_places[own->number][link][own->history_frame];

        pieces->piece[LINKS - link] = (SpritePiece){ (s8)((place.x >> 8) - 8), (s8)((place.y >> 8) - 8), LINK_LOOK };
    }
    pieces->piece[PIECE_TIP] = (SpritePiece){ (s8)((own->tip_x >> 8) - 16), (s8)((own->tip_y >> 8) - 16), own->tip_look };
}
