/* The pupils of the wall's eyes: they look at the target and do what the wall orders the eye to do. */
#include "som.h"

enum {
    DIRECT_PAGE = 0x0200,
    WALL_GONE = 6,              /* the wall's last state */
    TURNED = 0x0040,
    ORDER_LEFT = 0x8000,        /* in $B4 of the wall: an order for the left eye */
    ORDER_RIGHT = 0x4000        /* and for the right one */
};

/* Puts the numbers of a spell with one target into the caster's record. */
static void spell_begin(u16 caster, u8 spell)
{
    wr8(actor_spell + caster, spell);
    wr8(actor_target_count + caster, 1);
    wr8(cast_spell_spirit + caster, 0);
}

/* The spell's one target, an actor's number plus 1. */
static void spell_aim(u16 caster, u8 target)
{
    wr8(actor_targets + caster, target);
    wr8(actor_targets + 1 + caster, 0);
    wr8(actor_targets + 2 + caster, 0);
}

/* Asks for the cast; if the answer's low byte is 0 the battle program is told with the caster's offset. */
static void spell_cast(u16 caster, u16 spare)
{
    struct r_a16_x8_y8 answer = StatusDoorPairHit(caster, spare, DIRECT_PAGE);

    if (LO(answer.a) == 0) {
        (void)EffectDoorCastSpell(rd16(actor_scratch_1) & 0x1FFF, answer.y);
    }
}

/* State 1 of both pupils: follow the eye and wait for the wall's order. */
static bool pupil_watch(u16 order_bit)
{
    u16 self = EnemyWallPupilPlace(rd16(actor_now));
    u16 wall = rd16(actor_script_place + self);
    u16 order;

    if (rd16(actor_state + wall) == WALL_GONE) {
        return true;
    }
    wall = rd16(actor_script_place + self);
    order = rd16(actor_start_routine + wall);
    if (order & order_bit) {
        wr16(actor_start_routine + self, order & 0x00FF);
        inc16(actor_state + self);
        ActorSetAnimation(0x011C, self);
        wr16(actor_start_routine + wall, 0);
    }
    return false;
}

/* Sends out the thing `kind` from 24 right of the eye. */
static void send_from_side(u16 kind)
{
    wr16(actor_scratch_1, 0x0018);
    wr16(actor_scratch_2, 0);
    EnemyWallEyeSend(kind);
}

/*
 * @routine C2:8138 EnemyWallLeftPupilUpdate
 * WHAT IT DOES: Runs the state of the left eye's pupil.
 * HOW: The state number ($94) picks the routine: start, watch, act.
 * WAITS: no.
 * Entry: self, the actor's record; spare, only passed on. Exit: true when the pupil may go.
 */
bool EnemyWallLeftPupilUpdate(u16 self, u16 spare)
{
    return EnemyWallLeftPupilStateTable((u16)(rd16(actor_state + self) << 1), spare);
}

/*
 * @routine C2:8146 EnemyWallLeftPupilStart
 * WHAT IT DOES: State 0: brings the pupil into play.
 * HOW: Animation $11B, height 0; then state 1 at once.
 * WAITS: no.
 * Entry: nothing. Exit: true when the wall is gone.
 */
bool EnemyWallLeftPupilStart(void)
{
    u16 self = rd16(actor_now);

#if !JP
    ActorSetPictureC7(self);
#endif
    wr16(actor_in_use + self, 1);
    ActorSetAnimation(0x011B, self);
    wr16(actor_altitude + self, 0);
    inc16(actor_state + self);
    return EnemyWallLeftPupilWatch();
}

/*
 * @routine C2:815D EnemyWallLeftPupilWatch
 * WHAT IT DOES: State 1: looks at the target until the wall has an order for the left eye.
 * HOW: An order is $B4 of the wall with bit 15. Its low byte is kept in the pupil's own $B4, the wall's is
 * cleared, animation $11C starts and state 2 follows.
 * WAITS: no.
 * Entry: nothing. Exit: true when the wall is gone.
 */
bool EnemyWallLeftPupilWatch(void)
{
    return pupil_watch(ORDER_LEFT);
}

/*
 * @routine C2:8191 EnemyWallLeftPupilAct
 * WHAT IT DOES: State 2: when the opening animation is over, does what the wall has ordered.
 * HOW: Back to state 1 with animation $11D, then the act.
 * WAITS: no.
 * Entry: spare, only passed on. Exit: false, the pupil stays.
 */
bool EnemyWallLeftPupilAct(u16 spare)
{
    u16 self = rd16(actor_now);

    if (rd16(actor_animation_runs + self) == 0) {
        dec16(actor_state + self);
        ActorSetAnimation(0x011D, self);
        EnemyWallLeftEyeOrder(rd16(actor_start_routine + self), self, spare);
    }
    return false;
}

/*
 * @routine C2:81A9 EnemyWallLeftEyeOrder
 * WHAT IT DOES: Does one of the left eye's three acts.
 * HOW: A table of routines, four for each form of the wall ($42), the fourth never used. First form: the
 * thing of kind $17, that of kind $0A, a spell on the wall; second form: $17, $10, the spell.
 * WAITS: no.
 * Entry: order, 0 to 2; self, the pupil's record; spare, only passed on. Exit: nothing.
 */
void EnemyWallLeftEyeOrder(u16 order, u16 self, u16 spare)
{
    u16 index;

    wr16(actor_scratch_1, (u16)(order << 1));
    index = (u16)(rd16(actor_variant + self) << 3);
    index = (u16)(index + rd16(actor_scratch_1));
    EnemyWallLeftEyeOrderTable(index, (u8)index, spare);
}

/*
 * @routine C2:81B9 EnemyWallEyeSend17
 * WHAT IT DOES: The left eye sends out the thing of kind $17 at the target.
 * HOW: From 24 right of the eye.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EnemyWallEyeSend17(void)
{
    send_from_side(0x0017);
}

/*
 * @routine C2:81C7 EnemyWallEyeSend0A
 * WHAT IT DOES: The left eye sends out the thing of kind $0A at the target.
 * HOW: From 24 right of the eye.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EnemyWallEyeSend0A(void)
{
    send_from_side(0x000A);
}

/*
 * @routine C2:81D5 EnemyWallEyeCastOnWall
 * WHAT IT DOES: The left eye casts spell $0B on the wall.
 * HOW: The target is number 3 of the actors, the first boss. The caster is the eye, not its pupil.
 * WAITS: no.
 * Entry: spare, only passed on. Exit: nothing.
 */
void EnemyWallEyeCastOnWall(u16 spare)
{
    u16 self = rd16(actor_now);
    u16 eye = rd16(actor_owner + self);

    wr16(actor_scratch_1, eye);
    spell_begin(eye, 0x0B);
    spell_aim(eye, 3 + 1);
    spell_cast(eye, spare);
}

/*
 * @routine C2:820D EnemyWallEyeSend10
 * WHAT IT DOES: The left eye sends out the thing of kind $10 at the target.
 * HOW: From 24 right of the eye.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EnemyWallEyeSend10(void)
{
    send_from_side(0x0010);
}

/*
 * @routine C2:821B EnemyWallRightPupilUpdate
 * WHAT IT DOES: Runs the state of the right eye's pupil.
 * HOW: The state number ($94) picks the routine: start, watch, act.
 * WAITS: no.
 * Entry: self, the actor's record; spare, only passed on. Exit: true when the pupil may go.
 */
bool EnemyWallRightPupilUpdate(u16 self, u16 spare)
{
    return EnemyWallRightPupilStateTable((u16)(rd16(actor_state + self) << 1), spare);
}

/*
 * @routine C2:8229 EnemyWallRightPupilStart
 * WHAT IT DOES: State 0: brings the pupil into play.
 * HOW: Animation $11B with the picture turned over, height 0; then state 1 at once.
 * WAITS: no.
 * Entry: nothing. Exit: true when the wall is gone.
 */
bool EnemyWallRightPupilStart(void)
{
    u16 self = rd16(actor_now);

#if !JP
    ActorSetPictureC7(self);
#endif
    wr16(actor_in_use + self, 1);
    ActorSetAnimation(0x011B, self);
    set16(actor_look + self, TURNED);
    wr16(actor_altitude + self, 0);
    inc16(actor_state + self);
    return EnemyWallRightPupilWatch();
}

/*
 * @routine C2:8249 EnemyWallRightPupilWatch
 * WHAT IT DOES: State 1: looks at the target until the wall has an order for the right eye.
 * HOW: As the left one, but the order has bit 14.
 * WAITS: no.
 * Entry: nothing. Exit: true when the wall is gone.
 */
bool EnemyWallRightPupilWatch(void)
{
    return pupil_watch(ORDER_RIGHT);
}

/*
 * @routine C2:827D EnemyWallRightPupilAct
 * WHAT IT DOES: State 2: when the opening animation is over, does what the wall has ordered.
 * HOW: Back to state 1 with animation $11D, then the act.
 * WAITS: no.
 * Entry: spare, only passed on. Exit: false, the pupil stays.
 */
bool EnemyWallRightPupilAct(u16 spare)
{
    u16 self = rd16(actor_now);

    if (rd16(actor_animation_runs + self) == 0) {
        dec16(actor_state + self);
        ActorSetAnimation(0x011D, self);
        EnemyWallRightEyeOrder(rd16(actor_start_routine + self), self, spare);
    }
    return false;
}

/*
 * @routine C2:8295 EnemyWallRightEyeOrder
 * WHAT IT DOES: Does one of the right eye's two acts.
 * HOW: A table of routines, two for each form of the wall ($42), each a spell: $08 or $06, then $13 or $08.
 * WAITS: no.
 * Entry: order, 0 or 1; self, the pupil's record; spare, only passed on. Exit: nothing.
 */
void EnemyWallRightEyeOrder(u16 order, u16 self, u16 spare)
{
    u16 index;

    wr16(actor_scratch_1, (u16)(order << 1));
    index = (u16)(rd16(actor_variant + self) << 2);
    index = (u16)(index + rd16(actor_scratch_1));
    EnemyWallRightEyeOrderTable(index, spare);
}

/*
 * @routine C2:82A4 EnemyWallEyeCast08
 * WHAT IT DOES: The right eye casts spell $08 on the target.
 * HOW: The first form, order 0.
 * WAITS: no.
 * Entry: spare, only passed on. Exit: nothing.
 */
void EnemyWallEyeCast08(u16 spare)
{
    EnemyWallEyeCastOnTarget(0x0008, spare);
}

/*
 * @routine C2:82AB EnemyWallEyeCast06
 * WHAT IT DOES: The right eye casts spell $06 on the target.
 * HOW: The first form, order 1.
 * WAITS: no.
 * Entry: spare, only passed on. Exit: nothing.
 */
void EnemyWallEyeCast06(u16 spare)
{
    EnemyWallEyeCastOnTarget(0x0006, spare);
}

/*
 * @routine C2:82B2 EnemyWallEyeCast13
 * WHAT IT DOES: The right eye casts spell $13 on the target.
 * HOW: The second form, order 0.
 * WAITS: no.
 * Entry: spare, only passed on. Exit: nothing.
 */
void EnemyWallEyeCast13(u16 spare)
{
    EnemyWallEyeCastOnTarget(0x0013, spare);
}

/*
 * @routine C2:82B9 EnemyWallEyeCast08Second
 * WHAT IT DOES: The right eye casts spell $08 on the target.
 * HOW: The second form, order 1.
 * WAITS: no.
 * Entry: spare, only passed on. Exit: nothing.
 */
void EnemyWallEyeCast08Second(u16 spare)
{
    EnemyWallEyeCastOnTarget(0x0008, spare);
}

/*
 * @routine C2:82C0 EnemyWallEyeSend
 * WHAT IT DOES: Sends out a thing from the eye this pupil belongs to at the target.
 * HOW: Clears $5A of the pupil, hands the kind with the eye's record to the main program and then makes the
 * thing with the pupil's target.
 * WAITS: no.
 * Entry: kind, the number of the thing; how far right and below it starts is at $0295 and $0297. Exit:
 * nothing.
 */
void EnemyWallEyeSend(u16 kind)
{
    u16 self, eye, hero;

    wr16(multiply_a, kind);
    self = rd16(actor_now);
    wr8(actor_has_hit + self, 0);
    eye = rd16(actor_owner + self);
    StatusDoorActorSetKind((u8)rd16(multiply_a), eye);
    self = rd16(actor_now);
    hero = rd16(actor_nearest_hero + self);
    eye = rd16(actor_owner + self);
    (void)EnemyMakeSpellActor(rd16(multiply_a), eye, hero);
}

/*
 * @routine C2:82E4 EnemyWallEyeCastOnTarget
 * WHAT IT DOES: The eye this pupil belongs to casts a spell on the eye's target.
 * HOW: Fills in the spell, one target and its number plus 1, and asks for the cast.
 * WAITS: no.
 * Entry: spell, its number; spare, only passed on. Exit: nothing.
 */
void EnemyWallEyeCastOnTarget(u16 spell, u16 spare)
{
    u16 self, eye;

    wr16(actor_scratch_2, spell);
    self = rd16(actor_now);
    eye = rd16(actor_owner + self);
    wr16(actor_scratch_1, eye);
    spell_begin(eye, rd8(actor_scratch_2));
    spell_aim(eye, (u8)(rd8(actor_nearest_hero + eye) + 1));
    spell_cast(rd16(actor_scratch_1), spare);
}

/*
 * @routine C2:8322 EnemyWallPupilPlace
 * WHAT IT DOES: Puts a pupil in its eye, moved to the side the target is on.
 * HOW: 24 right of the eye, or left if the eye is the turned one, and 18 below. Target and direction are
 * copied from the eye. The direction, in 256 steps, gives an angle of $400 steps whose cosine divided by 32
 * moves the pupil left or right by up to 8.
 * WAITS: no.
 * Entry: self, the pupil's record. Exit: the pupil's record.
 */
u16 EnemyWallPupilPlace(u16 self)
{
    enum { ASIDE = 0x0018, BELOW = 0x0012 };
    u16 eye = rd16(actor_owner + self);
    u16 direction, place;

    if (rd16(actor_look + eye) & TURNED) {
        wr16(actor_map_x + self, (u16)(rd16(actor_map_x + eye) - ASIDE));
    } else {
        wr16(actor_map_x + self, (u16)(rd16(actor_map_x + eye) + ASIDE));
    }
    wr16(actor_map_y + self, (u16)(rd16(actor_map_y + eye) + BELOW));
    wr16(actor_nearest_hero + self, rd16(actor_nearest_hero + eye));
    direction = rd16(actor_hero_direction + eye);
    wr16(actor_hero_direction + self, direction);

    wr16(multiply_a, ActorCosine((u16)(direction << 2)).a);
    wr16(multiply_b, 0x0020);
    ActorDivideSignedWords();
    self = rd16(actor_now);
    place = rd16(actor_map_x + self);
    place = (u16)(place + rd16(product_low));
    wr16(actor_map_x + self, place);
    return self;
}
