/* The end of the flying boss, and the numbers its turning picture is drawn with. */
#include "som.h"

enum { SHRINK = 16 };

/* What `factor` comes to at the size `size`: the product without its low byte. */
static u16 scaled(u32 factor, u32 size)
{
    wr16(multiply_a, rd16(factor));
    wr16(multiply_b, rd16(size));
    ActorMultiplySignedWords();
    return rd16(product_low + 1);
}

/* The same with the factor's sign turned round. */
static u16 scaled_negative(u32 factor, u32 size)
{
    u16 value = rd16(factor);

    wr16(multiply_a, (u16)((value ^ rd16(word_ones)) + 1));
    wr16(multiply_b, rd16(size));
    ActorMultiplySignedWords();
    return rd16(product_low + 1);
}

/* Starts the event that goes with the boss's end. */
static void start_end_event(u16 event)
{
#if JP
    (void)EventDoorStart(event, 0);
#else
    EnemyStartEvent(event);
#endif
}

/*
 * @routine C2:95A0 FlyerPictureLoad
 * WHAT IT DOES: Asks for the next block of the boss's new picture to be copied to the screen's memory.
 * HOW: Sets the request flag and works out both addresses from the frame count: $800 bytes a block, from
 * $4000 up in bank $7F to the same offset from 0 in video memory. The copy is made in the vertical blank.
 * WAITS: no.
 * Entry: self, the actor's record, with 1 for the first block in $96. Exit: nothing.
 */
void FlyerPictureLoad(u16 self)
{
    u16 block, offset;

    wr16(picture_copy_wanted, 0x0001);
    block = (u16)(rd16(actor_frames + self) - 1);
    offset = (u16)((u16)(block << 8 | block >> 8) << 3);
    wr16(actor_scratch_1, offset);
    wr16(picture_copy_from, (u16)(offset + 0x4000));
    wr16(picture_copy_to, rd16(actor_scratch_1));
}

/*
 * @routine C2:95BD FlyerShrinkAway
 * WHAT IT DOES: State 16: the beaten boss's picture spins faster and faster, is drawn out and vanishes.
 * HOW: The spin ($BC) grows by 3 a frame up to 32 and turns the angle ($B4). First the size across ($B0)
 * falls to 0 while the size down ($B2) grows ever faster to $1000 and is set to $8000; then the size across
 * grows the same way. At its end the closing event starts and the actor is done.
 * WAITS: no.
 * Entry: nothing. Exit: true when the boss is gone.
 */
bool FlyerShrinkAway(void)
{
    u16 self = rd16(actor_now);
    u16 spin = (u16)(3 + rd16(actor_first_script + self));
    u16 now;

    if (spin >= 0x0020) {
        spin = 0x0020;
    }
    wr16(actor_first_script + self, spin);
    now = rd16(actor_start_routine + self);
    wr16(actor_start_routine + self, (u16)(now + rd16(actor_first_script + self)));

    if (rd16(actor_move_choice + self) == 0) {
        wr16(actor_attack_choice + self, 0x0001);
        now = rd16(actor_owner + self);
        now = (u16)(now - rd16(actor_attack_choice + self));
        if (now & 0x8000) {
            now = rd16(word_zero);
        }
        wr16(actor_owner + self, now);
        wr16(actor_struck_choice + self, (u16)(3 + rd16(actor_struck_choice + self)));
        now = rd16(actor_script_place + self);
        now = (u16)(now + rd16(actor_struck_choice + self));
        wr16(actor_script_place + self, now);
        if (now >= 0x1000) {
            wr16(actor_move_choice + self, rd16(word_ones));
            wr16(actor_attack_choice + self, 0);
            wr16(actor_script_place + self, 0x8000);
        }
    } else {
        now = (u16)(3 + rd16(actor_attack_choice + self));
        wr16(actor_attack_choice + self, now);
        now = (u16)(now + rd16(actor_owner + self));
        if (now >= 0x1000) {
            wr16(actor_owner + self, 0x8000);
            start_end_event(rd16(actor_end_event + self));
            FlyerPictureStretch();
            return true;
        }
        wr16(actor_owner + self, now);
    }
    FlyerPictureStretch();
    return false;
}

/*
 * @routine C2:96A5 FlyerDeathWait
 * WHAT IT DOES: State 18: waits until the boss is free of what it was doing, then starts its end.
 * HOW: Byte $60 of the record must be 0. Then the next state, the flash and sound command $F0.
 * WAITS: no.
 * Entry: nothing. Exit: false, the boss stays.
 */
bool FlyerDeathWait(void)
{
    u16 self = rd16(actor_now);

    if ((rd16(actor_effect + self) & 0x00FF) == 0) {
        inc16(actor_state + self);
        FlyerDeathStart(self);
        SoundActorOrderEighty(0xF0);
    }
    return false;
}

/*
 * @routine C2:96BD FlyerDeathStart
 * WHAT IT DOES: Prepares the boss's end: its colours, the pictures of the blasts and the screen.
 * HOW: Marks the record as ending ($60 = $20), loads palette $87 into each of up to four colour sets listed
 * from $18 on, makes packed picture 39 ready and gives the routine at C1:CB12 the order $8B00.
 * WAITS: no.
 * Entry: self, the actor's record. Exit: nothing.
 */
void FlyerDeathStart(u16 self)
{
    wr8(actor_effect + self, 0x20);
    wr16(actor_frames + self, 0);
    for (u16 i = 0; i < 4; i++) {
        u16 set = rd16(actor_palettes + (u16)(self + i)) & 0x00FF;

        if (set == 0) {
            break;
        }
        (void)EffectColorsSet(0x0087, set);
    }
    (void)ActorUnpackToRam(0x0027);
    (void)ActorAskForMessage(0x8B00);
    EnemyDefeatNothing();
}

/*
 * @routine C2:96F8 FlyerDeathBlasts
 * WHAT IT DOES: State 19: blasts all over the boss while its colours run, then the start of its vanishing.
 * HOW: Until frame $34 a new blast every fourth frame; on frame $18 the routine at C0:4177 is called, which
 * clears the characters' hit marks. Then all numbers for the vanishing are set, colour sets 4 to 7 fade to
 * palette $86, the routine at C1:CB12 gets the order $8A00 and state 16 follows.
 * WAITS: no.
 * Entry: nothing. Exit: false, the boss stays.
 */
bool FlyerDeathBlasts(void)
{
    u16 self = rd16(actor_now);
    u16 frame = rd16(actor_frames + self);

    if (frame == 0x0018) {
        self = rd16(actor_now);
        StatusDoorActorEnd(self);
        self = rd16(actor_now);
        frame = rd16(actor_frames + self);
    }
    if (frame < 0x0034) {
        if ((frame & 0x0003) == 0) {
            EnemyDefeatMakeFlash();
        }
        ActorTurnRowColours();
        return false;
    }
    wr16(actor_shadow_size + self, 0);
    wr16(actor_state + self, SHRINK);
    wr16(actor_frames + self, 0);
    wr16(actor_owner + self, 0x0080);
    wr16(actor_script_place + self, 0x0080);
    wr16(actor_start_routine + self, 0);
    wr16(actor_move_choice + self, 0);
    wr16(actor_attack_choice + self, 0);
    wr16(actor_struck_choice + self, 0);
    wr16(actor_first_script + self, 0);
    for (u16 set = 4; set < 8; set++) {
        (void)EffectFadeStart(0x01E0, 0x0086, set);
    }
    (void)ActorAskForMessage(0x8A00);
    return false;
}

/*
 * @routine C2:977B FlyerEventEnd
 * WHAT IT DOES: State 20: when nothing else is going on, starts the closing event and ends the boss.
 * HOW: The top bits of the three bytes at $D9 and bit 5 of $1D04 must be clear. The number of the event is in
 * $72 of the record, 0 for none.
 * WAITS: no.
 * Entry: nothing. Exit: true when the boss is gone.
 */
bool FlyerEventEnd(void)
{
    u16 busy = rd16(player_hero_bits);
    u16 event;

    busy |= rd16(player_hero_bits + 1);
    busy |= rd16(player_hero_bits + 2);
    if (busy & 0x0080) {
        return false;
    }
    if (rd16(text_status) & 0x0020) {
        return false;
    }
    event = rd16(actor_end_event + rd16(actor_now));
    if (event != 0) {
        start_end_event(event);
    }
    return true;
}

/*
 * @routine C2:979F FlyerPictureTurn
 * WHAT IT DOES: Works out how the turning layer shows the boss, from one size and one angle.
 * HOW: Sine and cosine of the angle ($B2) times the size ($B0) give the four numbers of the matrix; they
 * are left where the vertical blank takes them from.
 * WAITS: no.
 * Entry: nothing. Exit: what the cosine routine left in its index register.
 */
u16 FlyerPictureTurn(void)
{
    u16 self = rd16(actor_now);
    struct r_a16_x16 wave;
    u16 left_over;

    wr16(actor_scratch_1, rd16(actor_owner + self));
    wave = ActorSine(rd16(actor_script_place + self));
    wr16(actor_scratch_2, wave.a);
    self = rd16(actor_now);
    wave = ActorCosine(rd16(actor_script_place + self));
    left_over = wave.x;
    wr16(actor_scratch_3, wave.a);

    wr16(actor_scratch_4, scaled(actor_scratch_3, actor_scratch_1));
    wr16(actor_scratch_5, scaled(actor_scratch_2, actor_scratch_1));
    wr16(actor_scratch_6, scaled_negative(actor_scratch_2, actor_scratch_1));

    wr16(turn_matrix_a, rd16(actor_scratch_4));
    wr16(turn_matrix_b, rd16(actor_scratch_5));
    wr16(turn_matrix_c, rd16(actor_scratch_6));
    wr16(turn_matrix_d, rd16(actor_scratch_4));
    return left_over;
}

/*
 * @routine C2:97FD FlyerPictureStretch
 * WHAT IT DOES: Works out how the turning layer shows the boss, with a size of its own for each axis.
 * HOW: As the plain one, but the first two numbers of the matrix use the size in $B0 and the other two the
 * size in $B2; the angle is $B4.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FlyerPictureStretch(void)
{
    u16 self = rd16(actor_now);

    wr16(actor_scratch_1, rd16(actor_owner + self));
    wr16(actor_scratch_2, rd16(actor_script_place + self));
    wr16(actor_scratch_3, ActorSine(rd16(actor_start_routine + self)).a);
    self = rd16(actor_now);
    wr16(actor_scratch_4, ActorCosine(rd16(actor_start_routine + self)).a);

    wr16(actor_scratch_5, scaled(actor_scratch_4, actor_scratch_1));
    wr16(actor_scratch_6, scaled(actor_scratch_3, actor_scratch_1));
    wr16(actor_scratch_7, scaled_negative(actor_scratch_3, actor_scratch_2));
    wr16(actor_scratch_8, scaled(actor_scratch_4, actor_scratch_2));

    wr16(turn_matrix_a, rd16(actor_scratch_5));
    wr16(turn_matrix_b, rd16(actor_scratch_6));
    wr16(turn_matrix_c, rd16(actor_scratch_7));
    wr16(turn_matrix_d, rd16(actor_scratch_8));
}
