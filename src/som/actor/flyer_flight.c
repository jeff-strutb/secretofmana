/* The flying boss drawn on the turning layer: its flights past, over and at the characters. */
#include "som.h"

enum { FLYING_BY = 0x00D6 };

/* The states, by their number in $94 of the record. */
enum {
    SOAR_AWAY = 1, CHARGE = 5, SINK_IN = 6, SWOOP = 7, ENTER = 8, FADE_OUT = 9, FIGHT = 11, RISE_IN = 13,
    LAND_PREPARE = 14, SWOOP_PREPARE = 15, ENTER_AGAIN = 17
};

/* The point of the picture that it turns round. */
static void set_centre(u16 across, u16 down)
{
    wr16(turn_centre_x, across);
    wr16(turn_centre_y, down);
}

/* The speed: a fraction and a whole number for each axis. */
static void set_speed(u16 self, u16 across_part, u16 across, u16 down_part, u16 down)
{
    wr16(actor_speed_x_part + self, across_part);
    wr16(actor_speed_x + self, across);
    wr16(actor_speed_y_part + self, down_part);
    wr16(actor_speed_y + self, down);
}

/* Adds a speed to a place, both of them a fraction word and a whole word. */
static void add_speed(u32 place_part, u32 place, u32 speed_part, u32 speed)
{
    bool carry = false;
    u16 now = rd16(place_part);

    wr16(place_part, add16(now, rd16(speed_part), &carry));
    now = rd16(place);
    wr16(place, add16(now, rd16(speed), &carry));
}

/* Takes 1/256 of a dot a frame from the speed down. */
static void pull_up(u16 self)
{
    bool no_borrow = true;

    wr16(actor_speed_y_part + self, sub16(rd16(actor_speed_y_part + self), 0x0100, &no_borrow));
    wr16(actor_speed_y + self, sub16(rd16(actor_speed_y + self), 0x0000, &no_borrow));
}

/*
 * @routine C2:8F33 FlyerUpdate
 * WHAT IT DOES: Runs the flying boss's state for this frame.
 * HOW: Each frame sets the two bytes at $186 to $63, the turning layer to leave what lies outside the
 * picture clear, and the request for the new matrix; then the state number ($94) picks the routine.
 * WAITS: no.
 * Entry: self, the actor's record. Exit: true when the boss is gone.
 */
bool FlyerUpdate(u16 self)
{
    wr16(actor_magic_points + self, 0x6363);
    wr8(M7SEL, 0xC0);
    wr16(actor_layer_wanted, 0x0002);
    return FlyerStateTable((u16)(rd16(actor_state + self) << 1));
}

/*
 * @routine C2:8F7B FlyerStart
 * WHAT IT DOES: State 0: brings the boss into play and makes its two helpers.
 * HOW: Goes to state 8, works out the first matrix, and makes the actor that runs the colours and the one
 * of C2:3D34. The US version first sets the byte $A2 that its animations use.
 * WAITS: no.
 * Entry: nothing. Exit: false, the boss stays.
 */
bool FlyerStart(void)
{
    u16 self = rd16(actor_now);

#if !JP
    ActorSetPictureC7(self);
#endif
    wr16(actor_in_use + self, 0x0001);
    wr16(actor_state + self, ENTER);
    wr16(actor_plane + self, 0x0002);
    wr8(M7SEL, 0xC0);
    (void)FlyerPictureTurn();
    (void)ActorMake(at_EffectColourRunUpdate, 0x3921);
    (void)ActorMake(at_ActorHelperFarUpdate, 0x2A20);
    return false;
}

/*
 * @routine C2:8FB3 FlyerSoarAway
 * WHAT IT DOES: State 1: the boss flies off into the distance.
 * HOW: The size number ($B0) grows by 32 a frame, which draws the picture smaller, up to $800. Then the
 * actor stops moving and being shown, and animation $111 starts at size $200.
 * WAITS: no.
 * Entry: nothing. Exit: false, the boss stays.
 */
bool FlyerSoarAway(void)
{
    u16 self = rd16(actor_now);
    u16 size = (u16)(rd16(actor_owner + self) + 0x0020);

    wr16(actor_owner + self, size);
    if (size >= 0x0800) {
        inc16(actor_state + self);
        wr16(actor_in_use + self, 0);
        wr16(actor_frames + self, 0);
        wr16(actor_move_routine + self, 0);
        wr16(actor_owner + self, 0x0200);
        ActorSetAnimation(0x0111, self);
        set_centre(0x000E, 0x000A);
    }
    (void)FlyerPictureTurn();
    return false;
}

/*
 * @routine C2:8FED FlyerMoveCurve
 * WHAT IT DOES: Movement each frame on a curve that bends upward.
 * HOW: Adds the speed to the place on both axes with fractions, then takes 1/256 from the speed down.
 * WAITS: no.
 * Entry: self, the actor's record. Exit: nothing.
 */
void FlyerMoveCurve(u16 self)
{
    add_speed(actor_x_part + self, actor_map_x + self, actor_speed_x_part + self, actor_speed_x + self);
    add_speed(actor_y_part + self, actor_map_y + self, actor_speed_y_part + self, actor_speed_y + self);
    pull_up(self);
}

/*
 * @routine C2:9027 FlyerTurnFar
 * WHAT IT DOES: State 2: the boss turns round far away.
 * HOW: Waits for the animation to end, then starts animation $112 with its own centre.
 * WAITS: no.
 * Entry: nothing. Exit: false, the boss stays.
 */
bool FlyerTurnFar(void)
{
    u16 self = rd16(actor_now);

    if (rd16(actor_animation_runs + self) == 0) {
        wr16(actor_frames + self, 0);
        inc16(actor_state + self);
        wr16(actor_frames + self, 0);
        ActorSetAnimation(0x0112, self);
        set_centre(0x000C, 0x0006);
    }
    (void)FlyerPictureTurn();
    return false;
}

/*
 * @routine C2:904E FlyerSpinStart
 * WHAT IT DOES: State 3: after a second the boss begins its spinning attack.
 * HOW: On frame 60: size $300, animation $116, palettes $62 to $65 into colour sets 4 to 7 and sound $D6.
 * WAITS: no.
 * Entry: nothing. Exit: false, the boss stays.
 */
bool FlyerSpinStart(void)
{
    u16 self = rd16(actor_now);

    if (rd16(actor_frames + self) == 0x003C) {
        wr16(actor_frames + self, 0);
        inc16(actor_state + self);
        wr16(actor_frames + self, 0);
        wr16(actor_owner + self, 0x0300);
        ActorSetAnimation(0x0116, self);
        set_centre(0x0018, 0x0018);
        for (u16 i = 0; i < 4; i++) {
            (void)EffectColorsCopy((u16)(0x0062 + i), (u8)(4 + i));
        }
        self = rd16(actor_now);
        SoundActorEffect(FLYING_BY, self);
    }
    (void)FlyerPictureTurn();
    return false;
}

/*
 * @routine C2:90AC FlyerSpinStrike
 * WHAT IT DOES: State 4: the boss comes spinning at the viewer and hits all characters.
 * HOW: The angle goes on by 128 of 1024 a frame, the size number falls by 24. Below 16 the attack $72 is
 * made ready, all characters are marked as hit, and state 9 follows.
 * WAITS: no.
 * Entry: nothing. Exit: false, the boss stays.
 */
bool FlyerSpinStrike(void)
{
    u16 self = rd16(actor_now);
    u16 size;

    wr16(actor_script_place + self, (u16)(rd16(actor_script_place + self) + 0x0080));
    size = (u16)(rd16(actor_owner + self) - 0x0018);
    wr16(actor_owner + self, size);
    if (size < 0x0010) {
        wr16(actor_state + self, FADE_OUT);
        wr16(actor_frames + self, 0);
        wr16(actor_owner + self, 0);
        StatusDoorActorSetKind(0x72, self);
        FlyerHitAll();
    }
    (void)FlyerPictureTurn();
    return false;
}

/*
 * @routine C2:90E4 FlyerHitAll
 * WHAT IT DOES: Marks all three characters as hit by the boss, and the boss as having hit all three.
 * HOW: The boss's bit goes into $59 of each character's record; $5A of the boss's gets the bits of all three.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FlyerHitAll(void)
{
    u16 number = rd16(actor_now_number);
    u16 self;

    wr8(actor_scratch_1, rd8(bit_of_number + number));
    set8(object_hit_by, rd8(actor_scratch_1));
    set8(girl_hit_by, rd8(actor_scratch_1));
    set8(sprite_child_hit_by, rd8(actor_scratch_1));
    self = rd16(actor_now);
    wr8(actor_has_hit + self, 0x07);
}

/*
 * @routine C2:910E FlyerCharge
 * WHAT IT DOES: State 5: the boss flies straight at the viewer and hits all characters.
 * HOW: The size number falls by 64 a frame. Once below 0 the boss is put away, packed picture 31 is made
 * ready for loading, attack $71 is made and state 14 follows. The 1 meant for $B6 of the record goes to
 * the offset the unpacker left behind, an original bug.
 * WAITS: no.
 * Entry: nothing. Exit: false, the boss stays.
 */
bool FlyerCharge(void)
{
    u16 self = rd16(actor_now);
    u16 size = (u16)(rd16(actor_owner + self) - 0x0040);

    wr16(actor_owner + self, size);
    if (size & 0x8000) {
        u16 left_over;

        wr16(actor_frames + self, 0);
        ActorSetAnimation(0x0117, self);
        wr16(actor_owner + self, 0x0080);
        wr16(actor_move_routine + self, 0);
        wr16(actor_map_x + self, 0);
        wr16(actor_state + self, LAND_PREPARE);
        left_over = ActorUnpackToRam(0x001F);
        wr16(actor_move_choice + left_over, 0x0001);
        self = rd16(actor_now);
        StatusDoorActorSetKind(0x71, self);
        FlyerHitAll();
    }
    (void)FlyerPictureTurn();
    return false;
}

/*
 * @routine C2:9158 FlyerMoveClimb
 * WHAT IT DOES: Movement each frame up and down only, bending upward.
 * HOW: Adds the speed to the place with its fraction, then takes 1/256 from the speed.
 * WAITS: no.
 * Entry: self, the actor's record. Exit: nothing.
 */
void FlyerMoveClimb(u16 self)
{
    add_speed(actor_y_part + self, actor_map_y + self, actor_speed_y_part + self, actor_speed_y + self);
    pull_up(self);
}

/*
 * @routine C2:917F FlyerSinkIn
 * WHAT IT DOES: State 6: the boss comes down from above to its fighting place.
 * HOW: Two dots down a frame until it is past $160; then state 11.
 * WAITS: no.
 * Entry: nothing. Exit: false, the boss stays.
 */
bool FlyerSinkIn(void)
{
    u16 self = rd16(actor_now);

    wr16(actor_map_y + self, (u16)(rd16(actor_map_y + self) + 2));
    if (rd16(actor_map_y + self) > 0x0160) {
        wr16(actor_frames + self, 0);
        wr16(actor_state + self, FIGHT);
        wr16(actor_frames + self, 0);
    }
    (void)FlyerPictureTurn();
    return false;
}

/*
 * @routine C2:91A4 FlyerSwoop
 * WHAT IT DOES: State 7: the boss flies across from right to left and hits all characters on the way.
 * HOW: When it first is left of $128 every character is marked as hit and attack $6F is made; $B4 remembers
 * that. At $28 or less state 17 follows. The mark used is bit 0, whatever the boss's own number.
 * WAITS: no.
 * Entry: nothing. Exit: false, the boss stays.
 */
bool FlyerSwoop(void)
{
    u16 self = rd16(actor_now);

    if (rd16(actor_start_routine + self) == 0) {
        if (rd16(actor_map_x + self) < 0x0128) {
            wr16(actor_start_routine + self, rd16(word_ones));
            wr8(object_hit_by, 0x01);
            wr8(girl_hit_by, 0x01);
            wr8(sprite_child_hit_by, 0x01);
            StatusDoorActorSetKind(0x6F, self);
            self = rd16(actor_now);
        }
    }
    if (rd16(actor_map_x + self) <= 0x0028) {
        wr16(actor_frames + self, 0);
        wr16(actor_state + self, ENTER_AGAIN);
        wr16(actor_move_routine + self, 0);
        wr16(actor_owner + self, 0x0080);
    }
    (void)FlyerPictureTurn();
    return false;
}

/*
 * @routine C2:91F3 FlyerColoursAway
 * WHAT IT DOES: Starts the slow change of the boss's four colour sets to the far look.
 * HOW: Sets 4 to 7 each go to palette $66 over the same number of steps, $BB.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FlyerColoursAway(void)
{
    for (u16 set = 4; set < 8; set++) {
        (void)EffectFadeStart(0x00BB, 0x0066, set);
    }
}

/*
 * @routine C2:9224 FlyerMoveStraight
 * WHAT IT DOES: Movement each frame in a straight line.
 * HOW: Adds the speed to the place on both axes, with fractions.
 * WAITS: no.
 * Entry: self, the actor's record. Exit: nothing.
 */
void FlyerMoveStraight(u16 self)
{
    add_speed(actor_x_part + self, actor_map_x + self, actor_speed_x_part + self, actor_speed_x + self);
    add_speed(actor_y_part + self, actor_map_y + self, actor_speed_y_part + self, actor_speed_y + self);
}

/*
 * @routine C2:924B FlyerEnter
 * WHAT IT DOES: State 8: a second after its start the boss flies in close and begins to soar away.
 * HOW: Place $108, $160, angle and size 0, animation $114, a speed with the bend upward, the colours on
 * their way to the far look, sound $D6; then state 1. The second number of the sound is what the matrix
 * routine left in its index register.
 * WAITS: no.
 * Entry: nothing. Exit: false, the boss stays.
 */
bool FlyerEnter(void)
{
    u16 self = rd16(actor_now);

    if (rd16(actor_frames + self) >= 0x003C) {
        wr16(actor_map_x + self, 0x0108);
        wr16(actor_map_y + self, 0x0160);
        wr16(actor_script_place + self, 0);
        wr16(actor_move_choice + self, 0);
        ActorSetAnimation(0x0114, self);
        wr16(actor_owner + self, 0);
        wr16(actor_state + self, SOAR_AWAY);
        set_speed(self, 0x3000, 0, 0x8000, 0);
        wr16(actor_move_routine + self, at_FlyerMoveCurve);
        set_centre(0x0030, 0x0018);
        FlyerColoursAway();
        SoundActorEffect(FLYING_BY, FlyerPictureTurn());
    }
    return false;
}

/*
 * @routine C2:92A8 FlyerFadeOut
 * WHAT IT DOES: State 9: shortly after the spinning attack the boss is far away again.
 * HOW: From frame 12 on: size $200, animation $112 and palette $66 straight into colour sets 4 to 7.
 * WAITS: no.
 * Entry: nothing. Exit: false, the boss stays.
 */
bool FlyerFadeOut(void)
{
    u16 self = rd16(actor_now);

    if (rd16(actor_frames + self) >= 0x000C) {
        wr16(actor_frames + self, 0);
        inc16(actor_state + self);
        wr16(actor_owner + self, 0x0200);
        ActorSetAnimation(0x0112, self);
        set_centre(0x000C, 0x0006);
        for (u8 set = 4; set < 8; set++) {
            (void)EffectColorsCopy(0x0066, set);
        }
    }
    return false;
}

/*
 * @routine C2:92F6 FlyerChargeStart
 * WHAT IT DOES: State 10: a second later the boss sets out on its straight attack.
 * HOW: On frame 60: shown again, size $800, angle 0, animation $113, a climbing movement, the four colour
 * sets on their way to palettes $62 to $65, sound $D6; then state 5.
 * WAITS: no.
 * Entry: nothing. Exit: false, the boss stays.
 */
bool FlyerChargeStart(void)
{
    u16 self = rd16(actor_now);

    if (rd16(actor_frames + self) == 0x003C) {
        wr16(actor_frames + self, 0);
        wr16(actor_state + self, CHARGE);
        wr16(actor_in_use + self, 0x0001);
        wr16(actor_frames + self, 0);
        wr16(actor_owner + self, 0x0800);
        wr16(actor_script_place + self, 0);
        ActorSetAnimation(0x0113, self);
        set_speed(self, 0, 0, 0xC000, 0);
        wr16(actor_move_routine + self, at_FlyerMoveClimb);
        set_centre(0x0030, 0x0020);
        for (u16 i = 0; i < 4; i++) {
            (void)EffectFadeStart(0x005D, (u16)(0x0062 + i), (u16)(4 + i));
        }
        self = rd16(actor_now);
        SoundActorEffect(FLYING_BY, self);
    }
    (void)FlyerPictureTurn();
    return false;
}

/*
 * @routine C2:9463 FlyerLeave
 * WHAT IT DOES: State 12: the fight over for now, the boss comes at the viewer and out of the picture.
 * HOW: The size number falls by 8 a frame. Once below 0 packed picture 32 is made ready for loading and
 * state 15 follows. The 0 meant for $B6 of the record goes to the offset the unpacker left behind, an
 * original bug.
 * WAITS: no.
 * Entry: nothing. Exit: false, the boss stays.
 */
bool FlyerLeave(void)
{
    u16 self = rd16(actor_now);
    u16 size = (u16)(rd16(actor_owner + self) - 0x0008);

    wr16(actor_owner + self, size);
    if (size & 0x8000) {
        u16 left_over;

        wr16(actor_frames + self, 0);
        wr16(actor_owner + self, 0x0080);
        wr16(actor_map_x + self, 0);
        ActorSetAnimation(0x0117, self);
        wr16(actor_state + self, SWOOP_PREPARE);
        left_over = ActorUnpackToRam(0x0020);
        wr16(actor_move_choice + left_over, 0);
    }
    (void)FlyerPictureTurn();
    return false;
}

/*
 * @routine C2:9499 FlyerRiseIn
 * WHAT IT DOES: State 13: the boss comes up from below to its fighting place.
 * HOW: Two dots up a frame until it is at $160; then state 11.
 * WAITS: no.
 * Entry: nothing. Exit: false, the boss stays.
 */
bool FlyerRiseIn(void)
{
    u16 self = rd16(actor_now);

    wr16(actor_map_y + self, (u16)(rd16(actor_map_y + self) - 2));
    if (rd16(actor_map_y + self) <= 0x0160) {
        wr16(actor_frames + self, 0);
        wr16(actor_state + self, FIGHT);
        wr16(actor_frames + self, 0);
    }
    (void)FlyerPictureTurn();
    return false;
}

/*
 * @routine C2:94BE FlyerLandPrepare
 * WHAT IT DOES: State 14: loads the picture of the boss from the front and sends it in from above or below.
 * HOW: Eight frames each ask for one block of the picture. Then animation $110; seven times in seventeen or
 * so it comes from above (state 6), else from below (state 13). If the flag $0364 is set, packed picture 31
 * is unpacked again first.
 * WAITS: no.
 * Entry: nothing. Exit: false, the boss stays.
 */
bool FlyerLandPrepare(void)
{
    u16 self;

    if (rd16(big_enemy_brought_back) != 0) {
        (void)ActorUnpackToRam(0x001F);
        wr16(big_enemy_brought_back, 0);
    }
    self = rd16(actor_now);
    if (rd16(actor_frames + self) < 9) {
        FlyerPictureLoad(self);
        return false;
    }
    wr16(actor_frames + self, 0);
    wr16(actor_owner + self, 0x0080);
    ActorSetAnimation(0x0110, self);
    wr16(actor_plane + self, 0x0002);
    wr16(actor_move_choice + self, 0x0001);
    set_centre(0x0040, 0x0040);
    if (ActorRandom(0x10).a < 7) {
        self = rd16(actor_now);
        wr16(actor_state + self, SINK_IN);
        wr16(actor_map_x + self, 0x0128);
        wr16(actor_map_y + self, 0x0070);
    } else {
        self = rd16(actor_now);
        wr16(actor_state + self, RISE_IN);
        wr16(actor_map_x + self, 0x0128);
        wr16(actor_map_y + self, 0x0250);
    }
    return false;
}

/*
 * @routine C2:9539 FlyerSwoopPrepare
 * WHAT IT DOES: State 15: loads the picture of the boss from the side and sends it across.
 * HOW: Eight frames each ask for one block of the picture. Then it starts at $228 with 8 dots a frame to
 * the left, animation $115 and sound $D6, and state 7 follows. If the flag $0364 is set, packed picture 32
 * is unpacked again first.
 * WAITS: no.
 * Entry: nothing. Exit: false, the boss stays.
 */
bool FlyerSwoopPrepare(void)
{
    u16 self;

    if (rd16(big_enemy_brought_back) != 0) {
        (void)ActorUnpackToRam(0x0020);
        wr16(big_enemy_brought_back, 0);
    }
    self = rd16(actor_now);
    if (rd16(actor_frames + self) < 9) {
        FlyerPictureLoad(self);
        return false;
    }
    wr16(actor_frames + self, 0);
    wr16(actor_move_routine + self, at_FlyerMoveStraight);
    wr16(actor_owner + self, 0x0080);
    ActorSetAnimation(0x0115, self);
    wr16(actor_move_choice + self, 0);
    wr16(actor_start_routine + self, 0);
    wr16(actor_state + self, SWOOP);
    wr16(actor_map_x + self, 0x0228);
    wr16(actor_speed_x + self, 0xFFF8);
    wr16(actor_speed_x_part + self, 0);
    wr16(actor_speed_y + self, 0);
    wr16(actor_speed_y_part + self, 0);
    set_centre(0x0038, 0x0020);
    SoundActorEffect(FLYING_BY, self);
    return false;
}

/*
 * @routine C2:964B FlyerEnterAgain
 * WHAT IT DOES: State 17: shortly after its flight across the boss flies in close and soars away once more.
 * HOW: As state 8, from frame 12 on, with the frame count set back and the angle left as it is. The second
 * number of the sound is what the matrix routine left in its index register.
 * WAITS: no.
 * Entry: nothing. Exit: false, the boss stays.
 */
bool FlyerEnterAgain(void)
{
    u16 self = rd16(actor_now);

    if (rd16(actor_frames + self) >= 0x000C) {
        wr16(actor_state + self, SOAR_AWAY);
        wr16(actor_frames + self, 0);
        wr16(actor_owner + self, 0);
        ActorSetAnimation(0x0114, self);
        wr16(actor_map_x + self, 0x0108);
        wr16(actor_map_y + self, 0x0160);
        set_speed(self, 0x3000, 0, 0x8000, 0);
        wr16(actor_move_routine + self, at_FlyerMoveCurve);
        FlyerColoursAway();
        set_centre(0x0030, 0x0018);
        SoundActorEffect(FLYING_BY, FlyerPictureTurn());
    }
    return false;
}
