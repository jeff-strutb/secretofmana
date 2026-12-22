/* flyer_flight.c: the flying boss drawn on the turning layer: its flights past, over and at the characters. */
#include "actor/flyer_parts.h"

#include "actor/actor.h"
#include "actor/actor_colours.h"
#include "actor/actor_companions.h"
#include "actor/actor_math.h"
#include "actor/actor_vblank.h"
#include "actor/color_sets.h"
#include "audio/sound.h"
#include "data/data.h"
#include "menu/actor_values.h"
#include "menu/battle_messages.h"
#include "video/video.h"

enum { SOUND_FLYING_BY = 0xD6 };
enum { COLOURS_NEAR = 0x62, COLOURS_FAR = 0x66 };       /* the first of four lists, and one for all four sets */
enum { FIRST_SET = 4, SETS = 4 };                       /* the sets of colours it is painted with */
enum { SPEED_PULL = 0x100 };                            /* 1/256 of a dot a frame, upwards */
enum { OUTSIDE_IS_TILE_0 = 2 };                         /* picture.ground.outside */
enum { SECOND = 60 };

/* Its two pictures, numbers in data.actor_tile_loads; they come in by eight blocks, one a frame. */
enum { PICTURE_FRONT = 31, PICTURE_SIDE = 32, BLOCKS = 8, BLOCK_TILES = 32, PIECES_A_TILE = 2, PIECE_BYTES = 32 };

/* The point of the picture that it turns round. */
static void set_centre(s16 across, s16 down)
{
    g.turn.centre_x = across;
    g.turn.centre_y = down;
}

static void set_place(Actor *a, s16 across, s16 down)
{
    set_whole(&a->boss.place_x, across);
    set_whole(&a->boss.place_y, down);
}

static void set_in_play(Actor *a, bool in_play)
{
    a->state = in_play;
    a->effect_done = 0;
}

static void go_to(Actor *a, int state)
{
    a->boss.state = (u16)state;
    a->boss.frames = 0;
}

/* The sound's side was given no thought: the original hands on the place of the boss's record. It is heard on the right. */
static void sound_from_record(const Actor *a)
{
    sound_send(0x02, SOUND_FLYING_BY, 0, (u8)(0xE0 + 2 * actor_number(a)));
}

/* Here it hands on a place in the table of the cosine, which always is the same as the angle is 0. Heard from the middle. */
static void sound_from_angle(void)
{
    sound_send(0x02, SOUND_FLYING_BY, 0, 0x01);
}

/* ---- movements ---- */

static void add_speed(s32 *place, s32 speed)
{
    *place = (s32)((u32)*place + (u32)speed);
}

/*
 * @routine C2:9224 FlyerMoveStraight
 * WHAT IT DOES: Movement in each frame in a straight line.
 */
static void move_straight(Actor *a)
{
    add_speed(&a->boss.place_x, a->boss.speed_x);
    add_speed(&a->boss.place_y, a->boss.speed_y);
}

/*
 * @routine C2:8FED FlyerMoveCurve
 * WHAT IT DOES: Movement in each frame on a curve that bends upwards.
 */
static void move_curve(Actor *a)
{
    move_straight(a);
    a->boss.speed_y -= SPEED_PULL;
}

/*
 * @routine C2:9158 FlyerMoveClimb
 * WHAT IT DOES: The same up and down only.
 */
static void move_climb(Actor *a)
{
    add_speed(&a->boss.place_y, a->boss.speed_y);
    a->boss.speed_y -= SPEED_PULL;
}

/* ---- far away ---- */

/*
 * @routine C2:8F7B FlyerStart
 * WHAT IT DOES: Brings the boss into play and makes its two helpers: one that runs its colours, one that sets up the place
 * of the text.
 */
static void start(Actor *a)
{
    *flyer_own(a) = (FlyerOwn){ 0 };
    set_in_play(a, true);
    a->boss.state = FLYER_ENTERS;
    a->plane = 2;
    a->new_frame = 0;
    FlyerPictureTurn(a);
    ActorMake(EffectColourRunUpdate, 0x3921);
    ActorMake(ActorHelperFarUpdate, 0x2A20);
}

/*
 * @routine C2:91F3 FlyerColoursAway
 * WHAT IT DOES: Starts the slow change of the boss's four sets of colours to the far look.
 */
static void colours_away(void)
{
    for (int set = FIRST_SET; set < FIRST_SET + SETS; set++)
        EffectFadeStart(0xBB, COLOURS_FAR, set);
}

/* Close before the characters, from where it soars away on a curve. */
static void begin_soaring(Actor *a)
{
    set_place(a, 0x108, 0x160);
    ActorSetAnimation(a, 0x114);
    flyer_own(a)->size = 0;
    a->boss.state = FLYER_SOARS_AWAY;
    a->boss.speed_x = 0x3000;
    a->boss.speed_y = 0x8000;
    a->boss.move_routine = move_curve;
    set_centre(48, 24);
    colours_away();
    FlyerPictureTurn(a);
    sound_from_angle();
}

/*
 * @routine C2:924B FlyerEnter
 * WHAT IT DOES: A second after its start the boss flies in close and begins to soar away.
 */
static void enter(Actor *a)
{
    if (a->boss.frames < SECOND)
        return;
    flyer_own(a)->angle = 0;
    flyer_own(a)->from_front = false;
    begin_soaring(a);
}

/*
 * @routine C2:964B FlyerEnterAgain
 * WHAT IT DOES: Shortly after its flight across the boss flies in close and soars away once more.
 */
static void enter_again(Actor *a)
{
    if (a->boss.frames < 12)
        return;
    a->boss.frames = 0;
    begin_soaring(a);
}

/*
 * @routine C2:8FB3 FlyerSoarAway
 * WHAT IT DOES: The boss flies off into the distance, drawn smaller and smaller, until it is not to be seen; then it shows
 * a far picture.
 */
static void soar_away(Actor *a)
{
    FlyerOwn *own = flyer_own(a);

    own->size += 32;
    if (own->size >= 0x800) {
        go_to(a, FLYER_TURNS_FAR);
        set_in_play(a, false);
        a->boss.move_routine = NULL;
        own->size = 0x200;
        ActorSetAnimation(a, 0x111);
        set_centre(14, 10);
    }
    FlyerPictureTurn(a);
}

/*
 * @routine C2:9027 FlyerTurnFar
 * WHAT IT DOES: The boss turns round far away; when that animation is over the next begins.
 */
static void turn_far(Actor *a)
{
    if (a->boss.animation_runs == 0) {
        go_to(a, FLYER_STARTS_SPIN);
        ActorSetAnimation(a, 0x112);
        set_centre(12, 6);
    }
    FlyerPictureTurn(a);
}

/* ---- its attacks from afar ---- */

/*
 * @routine C2:90E4 FlyerHitAll
 * WHAT IT DOES: Marks all three characters as struck by the boss, and the boss as having struck all three.
 */
static void hit_all(Actor *a)
{
    for (int i = 0; i < HEROES; i++)
        g.actors[i].hit_by |= data.bit_of_number[actor_number(a) - HEROES];
    a->has_hit = 0x07;
}

/*
 * @routine C2:904E FlyerSpinStart
 * WHAT IT DOES: After a second the boss begins its spinning attack, in its near colours.
 */
static void spin_start(Actor *a)
{
    if (a->boss.frames == SECOND) {
        go_to(a, FLYER_SPINS);
        flyer_own(a)->size = 0x300;
        ActorSetAnimation(a, 0x116);
        set_centre(24, 24);
        for (int i = 0; i < SETS; i++)
            EffectColorsCopy(COLOURS_NEAR + i, FIRST_SET + i);
        sound_from_record(a);
    }
    FlyerPictureTurn(a);
}

/*
 * @routine C2:90AC FlyerSpinStrike
 * WHAT IT DOES: The boss comes spinning at the viewer, an eighth of a turn a frame, and strikes all characters.
 */
static void spin_strike(Actor *a)
{
    FlyerOwn *own = flyer_own(a);

    own->angle += 128;
    own->size -= 24;
    if (own->size < 16) {
        go_to(a, FLYER_FADES_OUT);
        own->size = 0;
        StatusActorSetWeapon(a, 0x72);
        hit_all(a);
    }
    FlyerPictureTurn(a);
}

/*
 * @routine C2:92A8 FlyerFadeOut
 * WHAT IT DOES: Shortly after the spinning attack the boss is far away again, in its far colours.
 */
static void fade_out(Actor *a)
{
    if (a->boss.frames < 12)
        return;
    go_to(a, FLYER_STARTS_CHARGE);
    flyer_own(a)->size = 0x200;
    ActorSetAnimation(a, 0x112);
    set_centre(12, 6);
    for (int set = FIRST_SET; set < FIRST_SET + SETS; set++)
        EffectColorsCopy(COLOURS_FAR, set);
}

/*
 * @routine C2:92F6 FlyerChargeStart
 * WHAT IT DOES: A second later the boss sets out on its straight attack, while its near colours come back.
 */
static void charge_start(Actor *a)
{
    if (a->boss.frames == SECOND) {
        go_to(a, FLYER_CHARGES);
        set_in_play(a, true);
        flyer_own(a)->size = 0x800;
        flyer_own(a)->angle = 0;
        ActorSetAnimation(a, 0x113);
        a->boss.speed_x = 0;
        a->boss.speed_y = 0xC000;
        a->boss.move_routine = move_climb;
        set_centre(48, 32);
        for (int i = 0; i < SETS; i++)
            EffectFadeStart(0x5D, COLOURS_NEAR + i, FIRST_SET + i);
        sound_from_record(a);
    }
    FlyerPictureTurn(a);
}

/*
 * @routine C2:910E FlyerCharge
 * WHAT IT DOES: The boss flies straight at the viewer and strikes all characters; then it is put away and its picture from
 * the front is brought in.
 * HOW: The original means to note here already that the picture is the one from the front, but the note goes astray. It is
 * made when the picture is all there; if the fight comes back from another screen before that, the one from the side is
 * loaded.
 */
static void charge(Actor *a)
{
    FlyerOwn *own = flyer_own(a);

    own->size -= 64;
    if (own->size < 0) {
        go_to(a, FLYER_LAND_PREPARES);
        ActorSetAnimation(a, 0x117);
        own->size = 0x80;
        a->boss.move_routine = NULL;
        set_whole(&a->boss.place_x, 0);
        TextTilesUnpacked(PICTURE_FRONT);
        StatusActorSetWeapon(a, 0x71);
        hit_all(a);
    }
    FlyerPictureTurn(a);
}

/* ---- to its fighting place and away again ---- */

/* After another screen the original unpacks the picture once more, for the blocks still to come. Here they are at hand; what
   is left to do is the mark, and what unpacking leaves behind. */
static void unpack_again(int picture_number)
{
    if (!g.big_enemy_brought_back)
        return;
    TextTilesUnpacked(picture_number);
    g.big_enemy_brought_back = false;
}

/* True in the frames in which a block of its new picture comes in. */
static bool is_loading(const Actor *a)
{
    return (a->boss.state == FLYER_LAND_PREPARES || a->boss.state == FLYER_SWOOP_PREPARES)
        && a->boss.frames >= 1 && a->boss.frames <= BLOCKS;
}

/*
 * @routine C2:95A0 FlyerPictureLoad
 * WHAT IT DOES: Sends the next block of the boss's new picture, the first in the first frame of the state.
 */
static void picture_load(const Actor *a)
{
    int picture_number = a->boss.state == FLYER_LAND_PREPARES ? PICTURE_FRONT : PICTURE_SIDE;
    int first = (a->boss.frames - 1) * BLOCK_TILES;
    u32 piece = data.actor_tile_loads[picture_number].first + (u32)first * PIECES_A_TILE;

    ActorSendTurnTiles(first, data_item(SET_ACTOR_TILES, piece, PIECE_BYTES), BLOCK_TILES);
}

/*
 * @routine C2:94BE FlyerLandPrepare
 * WHAT IT DOES: Waits until the picture of the boss from the front is there and sends it in, seven times in seventeen from
 * above, else from below.
 */
static void land_prepare(Actor *a)
{
    unpack_again(PICTURE_FRONT);
    if (a->boss.frames <= BLOCKS)
        return;
    flyer_own(a)->size = 0x80;
    ActorSetAnimation(a, 0x110);
    a->plane = 2;
    a->new_frame = 0;
    flyer_own(a)->from_front = true;
    set_centre(64, 64);
    if (ActorRandom(16) < 7) {
        go_to(a, FLYER_SINKS_IN);
        set_place(a, 0x128, 0x70);
    } else {
        go_to(a, FLYER_RISES_IN);
        set_place(a, 0x128, 0x250);
    }
}

/* Moves it up or down on its way in. */
static void move_down(Actor *a, int dots)
{
    set_whole(&a->boss.place_y, (s16)(whole(a->boss.place_y) + dots));
}

/*
 * @routine C2:917F FlyerSinkIn
 * WHAT IT DOES: The boss comes down from above to its fighting place, two dots a frame.
 */
static void sink_in(Actor *a)
{
    move_down(a, 2);
    if (whole(a->boss.place_y) > 0x160)
        go_to(a, FLYER_FIGHTS);
    FlyerPictureTurn(a);
}

/*
 * @routine C2:9499 FlyerRiseIn
 * WHAT IT DOES: The boss comes up from below to its fighting place, two dots a frame.
 */
static void rise_in(Actor *a)
{
    move_down(a, -2);
    if (whole(a->boss.place_y) <= 0x160)
        go_to(a, FLYER_FIGHTS);
    FlyerPictureTurn(a);
}

/*
 * @routine C2:9463 FlyerLeave
 * WHAT IT DOES: The fight over for now, the boss comes at the viewer and out of the picture; then its picture from the side
 * is brought in.
 * HOW: The note that it is the one from the side goes astray, as in FlyerCharge.
 */
static void leave(Actor *a)
{
    FlyerOwn *own = flyer_own(a);

    own->size -= 8;
    if (own->size < 0) {
        go_to(a, FLYER_SWOOP_PREPARES);
        own->size = 0x80;
        set_whole(&a->boss.place_x, 0);
        ActorSetAnimation(a, 0x117);
        TextTilesUnpacked(PICTURE_SIDE);
    }
    FlyerPictureTurn(a);
}

/* ---- across ---- */

/*
 * @routine C2:9539 FlyerSwoopPrepare
 * WHAT IT DOES: Waits until the picture of the boss from the side is there and sends it across, 8 dots a frame to the left.
 */
static void swoop_prepare(Actor *a)
{
    unpack_again(PICTURE_SIDE);
    if (a->boss.frames <= BLOCKS)
        return;
    go_to(a, FLYER_SWOOPS);
    a->boss.move_routine = move_straight;
    flyer_own(a)->size = 0x80;
    ActorSetAnimation(a, 0x115);
    flyer_own(a)->from_front = false;
    flyer_own(a)->swoop_struck = false;
    set_whole(&a->boss.place_x, 0x228);
    a->boss.speed_x = -8 * 0x10000;
    a->boss.speed_y = 0;
    set_centre(56, 32);
    sound_from_record(a);
}

/*
 * @routine C2:91A4 FlyerSwoop
 * WHAT IT DOES: The boss flies across from right to left and strikes all characters on the way.
 * HOW: Their marks of who has struck them are not added to but replaced, by that of the first big enemy, whatever its own
 * number is.
 */
static void swoop(Actor *a)
{
    FlyerOwn *own = flyer_own(a);

    if (!own->swoop_struck && whole(a->boss.place_x) < 0x128) {
        own->swoop_struck = true;
        for (int i = 0; i < HEROES; i++)
            g.actors[i].hit_by = 0x01;
        StatusActorSetWeapon(a, 0x6F);
    }
    if (whole(a->boss.place_x) <= 0x28) {
        go_to(a, FLYER_ENTERS_AGAIN);
        a->boss.move_routine = NULL;
        own->size = 0x80;
    }
    FlyerPictureTurn(a);
}

/* ---- */

/* Runs its state for this frame; true when the boss is gone. */
static bool run_state(Actor *a)
{
    static void (*const states[])(Actor *a) = {
        [FLYER_STARTS] = start, [FLYER_SOARS_AWAY] = soar_away, [FLYER_TURNS_FAR] = turn_far,
        [FLYER_STARTS_SPIN] = spin_start, [FLYER_SPINS] = spin_strike, [FLYER_CHARGES] = charge,
        [FLYER_SINKS_IN] = sink_in, [FLYER_SWOOPS] = swoop, [FLYER_ENTERS] = enter, [FLYER_FADES_OUT] = fade_out,
        [FLYER_STARTS_CHARGE] = charge_start, [FLYER_FIGHTS] = FlyerFight, [FLYER_LEAVES] = leave,
        [FLYER_RISES_IN] = rise_in, [FLYER_LAND_PREPARES] = land_prepare, [FLYER_SWOOP_PREPARES] = swoop_prepare,
        [FLYER_ENTERS_AGAIN] = enter_again, [FLYER_DEATH_WAITS] = FlyerDeathWait, [FLYER_DEATH_BLASTS] = FlyerDeathBlasts
    };

    if (a->boss.state == FLYER_SHRINKS_AWAY)
        return FlyerShrinkAway(a);
    states[a->boss.state](a);
    return false;
}

/*
 * @routine C2:8F33 FlyerUpdate
 * WHAT IT DOES: Runs the flying boss's state for this frame, keeps its magic full, and shows the turning layer anew. A block
 * of a new picture goes after the layer, as the original sends them (actor/actor_vblank.h).
 */
bool FlyerUpdate(Actor *a)
{
    bool gone;

    a->magic_points = 99;
    a->magic_points_most = 99;
    picture.ground.outside = OUTSIDE_IS_TILE_0;
    picture.ground.flip_x = false;
    picture.ground.flip_y = false;
    gone = run_state(a);
    ScreenSendTurnLayer();
    if (is_loading(a))
        picture_load(a);
    return gone;
}
