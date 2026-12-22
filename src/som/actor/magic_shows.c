/* The states of the actors that show a boss's spells: strike, bolt, shimmer, pull, hold and drop. */
#include "som.h"

enum { ALL_TARGETS = 0x0004, FIRST_HERO = 0xE000, LAST_HERO = 0xE400, RECORD_SIZE = 0x0200 };

/* The next state with its picture on the first target, kept there by the movement routine. */
static void begin_on_target(u16 self)
{
    wr16(actor_move_routine + self, at_MagicMoveOnTarget);
    MagicFirstTarget(self);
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

/* Doubles a number of 32 bits kept in two words. */
static void double_long(u32 low, u32 high)
{
    u16 value = rd16(low);
    u16 carry = value >> 15;

    wr16(low, (u16)(value << 1));
    value = rd16(high);
    wr16(high, (u16)(value << 1 | carry));
}

/*
 * @routine C2:9A3F MagicStrikeBegin
 * WHAT IT DOES: State 1 of the plain and the colour spells: when the sign is over, shows the spell on its
 * target.
 * HOW: Waits for the animation to end, then the next state with its picture and the movement that follows
 * the target.
 * WAITS: no.
 * Entry: nothing. Exit: false, the spell goes on.
 */
bool MagicStrikeBegin(void)
{
    u16 self = rd16(actor_now);

    if (rd16(actor_animation_runs + self) == 0) {
        inc16(actor_state + self);
        begin_on_target(self);
    }
    return false;
}

/*
 * @routine C2:9A54 MagicStrikeShow
 * WHAT IT DOES: State 2 of a plain spell: holds the target until the picture is over, then lets it take
 * effect.
 * HOW: After the effect it goes on to the next target, if there is one.
 * WAITS: no.
 * Entry: nothing. Exit: true when the spell is over.
 */
bool MagicStrikeShow(void)
{
    u16 self = rd16(actor_now);

    MagicTargetHold(self);
    if (rd16(actor_animation_runs + self) != 0) {
        return false;
    }
    MagicTargetHit(self);
    return MagicNextTarget();
}

/*
 * @routine C2:9AE5 MagicBoltBegin
 * WHAT IT DOES: State 1 of a flying spell: when the sign is over, sends the bolt off.
 * HOW: Waits for the animation to end, clears field $0B and aims.
 * WAITS: no.
 * Entry: nothing. Exit: false, the spell goes on.
 */
bool MagicBoltBegin(void)
{
    u16 self = rd16(actor_now);

    if (rd16(actor_animation_runs + self) == 0) {
        inc16(actor_state + self);
        wr16(actor_plane + self, 0);
        MagicBoltAim(self);
    }
    return false;
}

/*
 * @routine C2:9AF7 MagicBoltAim
 * WHAT IT DOES: Aims the bolt at its target: speed, picture and the way the picture is turned.
 * HOW: The angle to the character ($B8) is taken in sixteenths. Three tables give the animation, the two
 * mirror bits of $98 and the speed on both axes with fractions. The numbers pass through work places.
 * WAITS: no.
 * Entry: self, the actor's record. Exit: nothing.
 */
void MagicBoltAim(u16 self)
{
    enum { MIRROR = 0x00C0 };
    u16 direction = ActorHeroDirection256((u8)rd16(actor_attack_choice + self)) >> 4;
    u16 word = (u16)(direction << 1);
    u16 row = (u16)(word << 2);
    u16 flags;

    wr16(actor_scratch_1, direction);
    wr16(actor_scratch_2, rd16(bolt_animations + word));
    wr16(actor_scratch_3, rd16(bolt_mirrors + word));
    wr16(actor_scratch_4, rd16(bolt_speeds + row));
    wr16(actor_scratch_5, rd16(bolt_speeds + 2 + row));
    wr16(actor_scratch_6, rd16(bolt_speeds + 4 + row));
    wr16(actor_scratch_7, rd16(bolt_speeds + 6 + row));

    self = rd16(actor_now);
    wr16(actor_speed_x_part + self, rd16(actor_scratch_4));
    wr16(actor_speed_x + self, rd16(actor_scratch_5));
    wr16(actor_speed_y_part + self, rd16(actor_scratch_6));
    wr16(actor_speed_y + self, rd16(actor_scratch_7));
    flags = (u16)(rd16(actor_look + self) & ~MIRROR);
    wr16(actor_look + self, flags | rd16(actor_scratch_3));
    ActorSetAnimation(rd16(actor_scratch_2), self);
    wr16(actor_move_routine + self, at_MagicBoltMove);
    wr16(actor_frames + self, 0);
    (void)MagicHitSound(self);
}

/*
 * @routine C2:9C20 MagicBoltMove
 * WHAT IT DOES: Movement each frame of the bolt, in a straight line.
 * HOW: Adds the speed to the place on both axes, with fractions.
 * WAITS: no.
 * Entry: self, the actor's record. Exit: nothing.
 */
void MagicBoltMove(u16 self)
{
    add_speed(actor_x_part + self, actor_map_x + self, actor_speed_x_part + self, actor_speed_x + self);
    add_speed(actor_y_part + self, actor_map_y + self, actor_speed_y_part + self, actor_speed_y + self);
}

/*
 * @routine C2:9C47 MagicBoltFly
 * WHAT IT DOES: State 2 of a flying spell: it ends when it touches a character, or after 36 frames.
 * HOW: Tries the touch first, then looks at the frame count.
 * WAITS: no.
 * Entry: nothing. Exit: true when the spell is over.
 */
bool MagicBoltFly(void)
{
    struct r_x16_c touch = ActorOwnerHitsHero();

    if (touch.c) {
        return true;
    }
    return rd16(actor_frames + touch.x) >= 0x0024;
}

/*
 * @routine C2:9C55 MagicShimmerBegin
 * WHAT IT DOES: State 1 of the short spell: shows it on the first target at once.
 * HOW: The colour movement is written to the record first, but the one that follows the target replaces it
 * before it can run.
 * WAITS: no.
 * Entry: nothing. Exit: false, the spell goes on.
 */
bool MagicShimmerBegin(void)
{
    u16 self = rd16(actor_now);

    inc16(actor_state + self);
    wr16(actor_frames + self, 0);
    wr16(actor_move_routine + self, at_MagicShimmerColours);
    wr16(actor_struck_choice + self, 0);
    wr16(actor_screen_y + self, 0);
    begin_on_target(self);
    return false;
}

/*
 * @routine C2:9C74 MagicShimmerShow
 * WHAT IT DOES: State 2 of the short spell: after 12 frames it takes effect and goes on to the next target.
 * HOW: Holds the target meanwhile. From the second target on, the movement is the one that makes the
 * colours run, so the picture stays where it was put.
 * WAITS: no.
 * Entry: nothing. Exit: true when the spell is over.
 */
bool MagicShimmerShow(void)
{
    u16 self = rd16(actor_now);

    MagicTargetHold(self);
    if (rd16(actor_frames + self) < 0x000C) {
        return false;
    }
    MagicTargetHit(self);
    self = rd16(actor_now);
    wr16(actor_move_routine + self, at_MagicShimmerColours);
    wr16(actor_struck_choice + self, 0);
    return MagicNextTarget();
}

/*
 * @routine C2:9C93 MagicShimmerColours
 * WHAT IT DOES: Makes the colours of the spell's set run round, one place every second frame.
 * HOW: In the palette buffer the last colour of the last set is kept aside, colours 1 to 14 move up one from
 * the top down, and the kept one becomes colour 1.
 * WAITS: no.
 * Entry: self, the actor's record, with a frame count in $BA. Exit: nothing.
 */
void MagicShimmerColours(u16 self)
{
    inc16(actor_struck_choice + self);
    if (rd16(actor_struck_choice + self) & 0x0001) {
        return;
    }
    wr16(actor_scratch_1, rd16(sprite_palette_last_row + 30));
    for (u16 i = 0x001C; i != 0; i -= 2) {
        wr16(sprite_palette_last_row + 2 + i, rd16(sprite_palette_last_row + i));
    }
    wr16(sprite_palette_last_row + 2, rd16(actor_scratch_1));
}

/*
 * @routine C2:9CB6 MagicPlainBegin
 * WHAT IT DOES: State 1 of the spell without a picture: when the sign is over, the targets react.
 * HOW: Waits for the animation to end, then starts the empty animation 0.
 * WAITS: no.
 * Entry: nothing. Exit: false, the spell goes on.
 */
bool MagicPlainBegin(void)
{
    u16 self = rd16(actor_now);

    if (rd16(actor_animation_runs + self) == 0) {
        inc16(actor_state + self);
        wr16(actor_frames + self, 0);
        ActorSetAnimation(0x0000, self);
        MagicPlainReact(self);
    }
    return false;
}

/*
 * @routine C2:9CCE MagicPlainReact
 * WHAT IT DOES: Asks the spell's target to react, or all three characters.
 * HOW: Bit 2 of the target number ($B8) says all; then $B2 is pointed at each in turn and stays on the third.
 * WAITS: no.
 * Entry: self, the actor's record. Exit: nothing.
 */
void MagicPlainReact(u16 self)
{
    if ((rd16(actor_attack_choice + self) & ALL_TARGETS) == 0) {
        MagicTargetReact(self);
        return;
    }
    for (u16 hero = FIRST_HERO; hero <= LAST_HERO; hero += RECORD_SIZE) {
        wr16(actor_script_place + self, hero);
        MagicTargetReact(self);
        self = rd16(actor_now);
    }
}

/*
 * @routine C2:9CFA MagicPlainHold
 * WHAT IT DOES: Holds the spell's target, or all three characters.
 * HOW: Bit 2 of the target number ($B8) says all; then $B2 is pointed at each in turn and stays on the third.
 * WAITS: no.
 * Entry: self, the actor's record. Exit: the actor's record.
 */
u16 MagicPlainHold(u16 self)
{
    if ((rd16(actor_attack_choice + self) & ALL_TARGETS) == 0) {
        MagicTargetHold(self);
        return self;
    }
    for (u16 hero = FIRST_HERO; hero <= LAST_HERO; hero += RECORD_SIZE) {
        wr16(actor_script_place + self, hero);
        MagicTargetHold(self);
        self = rd16(actor_now);
    }
    return self;
}

/*
 * @routine C2:9D26 MagicPlainShow
 * WHAT IT DOES: State 2 of the spell without a picture: takes effect after three frames and is over.
 * HOW: Holds the targets meanwhile.
 * WAITS: no.
 * Entry: nothing. Exit: true when the spell is over.
 */
bool MagicPlainShow(void)
{
    u16 self = MagicPlainHold(rd16(actor_now));

    if (rd16(actor_frames + self) < 3) {
        return false;
    }
    MagicPlainHit(self);
    return true;
}

/*
 * @routine C2:9D38 MagicPlainHit
 * WHAT IT DOES: Lets the spell take effect on its target, or on all three characters.
 * HOW: Bit 2 of the target number ($B8) says all; then $B2 is pointed at each in turn and stays on the third.
 * WAITS: no.
 * Entry: self, the actor's record. Exit: nothing.
 */
void MagicPlainHit(u16 self)
{
    if ((rd16(actor_attack_choice + self) & ALL_TARGETS) == 0) {
        MagicTargetHit(self);
        return;
    }
    for (u16 hero = FIRST_HERO; hero <= LAST_HERO; hero += RECORD_SIZE) {
        wr16(actor_script_place + self, hero);
        MagicTargetHit(self);
        self = rd16(actor_now);
    }
}

/*
 * @routine C2:9D64 MagicColourShow
 * WHAT IT DOES: State 2 of the colour spell: changes the palette every frame until the picture is over.
 * HOW: The palette ($BC) goes up by one from the one before the first ($B6 less 1) to the one after it and
 * round again, into colour set 15. When the animation ends the spell takes effect and goes on to the next
 * target.
 * WAITS: no.
 * Entry: nothing. Exit: true when the spell is over.
 */
bool MagicColourShow(void)
{
    u16 self = rd16(actor_now);
    u16 palette;

    MagicTargetHold(self);
    if (rd16(actor_animation_runs + self) == 0) {
        MagicTargetHit(self);
        return MagicNextTarget();
    }
    wr16(actor_scratch_1, (u16)(rd16(actor_move_choice + self) + 2));
    palette = (u16)(rd16(actor_first_script + self) + 1);
    if (palette >= rd16(actor_scratch_1)) {
        palette = (u16)(rd16(actor_move_choice + self) - 1);
    }
    wr16(actor_first_script + self, palette);
    (void)EffectColorsSet(palette, 0x000F);
    return false;
}

/*
 * @routine C2:9D93 MagicPullStart
 * WHAT IT DOES: State 0 of the dragging spell: shows the sign at the caster, without the spell's text.
 * HOW: Keeps the caster's field $B8, which tells the side it drags to, in $BE; then as the common start,
 * with the top bit of $98 cleared.
 * WAITS: no.
 * Entry: nothing. Exit: false, the spell goes on.
 */
bool MagicPullStart(void)
{
    u16 self = rd16(actor_now);
    u16 caster = rd16(actor_owner + self);
    u16 animation;

    wr16(actor_struck_script + self, rd16(actor_attack_choice + caster));
    animation = rd16(magic_sign_animations + (u16)(rd16(actor_start_routine + self) << 1));
    self = rd16(actor_now);
    ActorSetAnimation(animation, self);
    self = MagicCastSound(self);
    inc16(actor_state + self);
    wr16(actor_screen_y + self, 0x07FF);
    clear16(actor_look + self, 0x8000);
    MagicShowPlace(self);
    return false;
}

/*
 * @routine C2:9DC6 MagicPullBegin
 * WHAT IT DOES: State 1 of the dragging spell: shows it on the target at once.
 * HOW: Clears the counts, then the picture and the movement that follows the target.
 * WAITS: no.
 * Entry: nothing. Exit: false, the spell goes on.
 */
bool MagicPullBegin(void)
{
    u16 self = rd16(actor_now);

    inc16(actor_state + self);
    wr16(actor_frames + self, 0);
    wr16(actor_struck_choice + self, 0);
    wr16(actor_screen_y + self, 0);
    begin_on_target(self);
    return false;
}

/*
 * @routine C2:9DDF MagicPullDrag
 * WHAT IT DOES: State 2 of the dragging spell: drags the target until it is beside the caster, or for a
 * second.
 * HOW: Done when the target is less than 40 below the caster, or 80 or more to the side it is dragged to
 * ($BE 0 left, else right), or after 60 frames. Then animation $124, the reaction of the target and the next
 * state.
 * WAITS: no.
 * Entry: nothing. Exit: false, the spell goes on.
 */
bool MagicPullDrag(void)
{
    u16 self = rd16(actor_now);
    bool there = true;

    MagicTargetHold(self);
    self = MagicPullStep();
    if (rd16(actor_frames + self) < 0x003C) {
        bool to_right = rd16(actor_struck_script + self) != 0;
        u16 target = rd16(actor_script_place + self);
        u16 caster = rd16(actor_owner + self);
        u16 place = (u16)(rd16(hero_y + target) - 0x0028);

        if (place >= rd16(actor_map_y + caster)) {
            place = rd16(hero_x + target);
            if (to_right) {
                place = (u16)(place - 0x0050);
                there = place >= rd16(actor_map_x + caster);
            } else {
                place = (u16)(place + 0x0050);
                there = place < rd16(actor_map_x + caster);
            }
        }
    }
    if (there) {
        self = rd16(actor_now);
        ActorSetAnimation(0x0124, self);
        inc16(actor_state + self);
        MagicTargetDragged(self);
    }
    return false;
}

/*
 * @routine C2:9E44 MagicPullEnd
 * WHAT IT DOES: State 3 of the dragging spell: holds the target until the last picture is over, then takes
 * effect.
 * HOW: Waits for the animation to end.
 * WAITS: no.
 * Entry: nothing. Exit: true when the spell is over.
 */
bool MagicPullEnd(void)
{
    u16 self = rd16(actor_now);

    if (rd16(actor_animation_runs + self) == 0) {
        MagicTargetHit(self);
        return true;
    }
    MagicTargetHold(self);
    return false;
}

/*
 * @routine C2:9E6F MagicPullStep
 * WHAT IT DOES: Moves the dragged character one step toward the place beside the caster.
 * HOW: The place is 40 below the caster and 80 to the left of it ($BE 0) or to the right. The line routine
 * gives the step for one dot; it is doubled twice and its whole part added to the character's place.
 * WAITS: no.
 * Entry: nothing. Exit: the actor's record.
 */
u16 MagicPullStep(void)
{
    u16 self = rd16(actor_now);
    u16 target = rd16(actor_script_place + self);
    u16 caster, step;

    wr16(actor_scratch_1, rd16(hero_x + target));
    wr16(actor_scratch_3, rd16(hero_y + target));
    if (rd16(actor_struck_script + self) == 0) {
        caster = rd16(actor_owner + self);
        wr16(actor_scratch_5, (u16)(rd16(actor_map_x + caster) - 0x0050));
    } else {
        caster = rd16(actor_owner + self);
        wr16(actor_scratch_5, (u16)(rd16(actor_map_x + caster) + 0x0050));
    }
    wr16(actor_scratch_7, (u16)(rd16(actor_map_y + caster) + 0x0028));
    ActorAimVector();

    double_long(aim_step_x_part, aim_step_x);
    double_long(aim_step_x_part, aim_step_x);
    double_long(aim_step_y_part, aim_step_y);
    double_long(aim_step_y_part, aim_step_y);

    self = rd16(actor_now);
    target = rd16(actor_script_place + self);
    step = rd16(aim_step_x);
    wr16(hero_x + target, (u16)(step + rd16(hero_x + target)));
    step = rd16(aim_step_y);
    wr16(hero_y + target, (u16)(step + rd16(hero_y + target)));
    return self;
}

/*
 * @routine C2:9EDA MagicHoldStart
 * WHAT IT DOES: State 0 of the holding spell: shows the spell's text and its sign at the caster.
 * HOW: As the common start, with the top bit of $98 cleared.
 * WAITS: no.
 * Entry: nothing. Exit: false, the spell goes on.
 */
bool MagicHoldStart(void)
{
    u16 self = rd16(actor_now);
    u16 animation;

    StatusDoorMessage(rd16(actor_start_routine + self));
    self = rd16(actor_now);
    animation = rd16(magic_sign_animations + (u16)(rd16(actor_start_routine + self) << 1));
    self = rd16(actor_now);
    ActorSetAnimation(animation, self);
    self = MagicCastSound(self);
    inc16(actor_state + self);
    wr16(actor_screen_y + self, 0x07FF);
    clear16(actor_look + self, 0x8000);
    MagicShowPlace(self);
    return false;
}

/*
 * @routine C2:9F0D MagicHoldBegin
 * WHAT IT DOES: State 1 of the holding spell: shows it on the first target at once.
 * HOW: Clears the counts, then the picture and the movement that follows the target.
 * WAITS: no.
 * Entry: nothing. Exit: false, the spell goes on.
 */
bool MagicHoldBegin(void)
{
    u16 self = rd16(actor_now);

    inc16(actor_state + self);
    wr16(actor_frames + self, 0);
    wr16(actor_struck_choice + self, 0);
    wr16(actor_screen_y + self, 0);
    begin_on_target(self);
    return false;
}

/*
 * @routine C2:9F26 MagicHoldShow
 * WHAT IT DOES: State 2 of the holding spell: holds the target until the picture is over, then takes effect.
 * HOW: After the effect it goes on to the next target. While the picture lasts it sets no answer of its own:
 * it hands back the carry it was entered with, which is always clear.
 * WAITS: no.
 * Entry: carry, clear. Exit: true when the spell is over.
 */
bool MagicHoldShow(bool carry)
{
    u16 self = rd16(actor_now);

    MagicTargetHold(self);
    if (rd16(actor_animation_runs + self) != 0) {
        return carry;
    }
    MagicTargetHit(self);
    self = rd16(actor_now);
    wr16(actor_struck_choice + self, 0);
    return MagicNextTarget();
}

/*
 * @routine C2:9F3C MagicDropStart
 * WHAT IT DOES: State 0 of the falling spell: shows its text and lets it begin to fall from high up.
 * HOW: Animation $126 at height $200, field $70 at 1, then the sound of the hit and the order $8B00 to the
 * routine at C1:CB12.
 * WAITS: no.
 * Entry: nothing. Exit: false, the spell goes on.
 */
bool MagicDropStart(void)
{
    u16 self = rd16(actor_now);

    StatusDoorMessage(rd16(actor_start_routine + self));
    self = rd16(actor_now);
    ActorSetAnimation(0x0126, self);
    inc16(actor_state + self);
    wr16(actor_altitude + self, 0x0200);
    wr16(actor_screen_y + self, 0x07FF);
    clear16(actor_look + self, 0x8000);
    wr16(actor_flags + self, 0x0001);
    wr16(actor_in_use + self, 0x0001);
    wr8(actor_plane + self, 0x01);
    (void)MagicHitSound(self);
    (void)ActorAskForMessage(0x8B00);
    return false;
}

/*
 * @routine C2:9F85 MagicDropFall
 * WHAT IT DOES: State 1 of the falling spell: falls on the target, which reacts and is held.
 * HOW: At height 0 animation $127 starts and the next state follows. The place is the target's all the time.
 * WAITS: no.
 * Entry: nothing. Exit: false, the spell goes on.
 */
bool MagicDropFall(void)
{
    u16 self = rd16(actor_now);

    if (rd16(actor_altitude + self) == 0) {
        inc16(actor_state + self);
        ActorSetAnimation(0x0127, self);
    }
    MagicTargetReact(self);
    MagicTargetHold(self);
    MagicMoveOnTarget(self);
    return false;
}

/*
 * @routine C2:9FA0 MagicDropLand
 * WHAT IT DOES: State 2 of the falling spell: when the last picture is over it takes effect.
 * HOW: Until then the target reacts and is held. At the end the routine at C1:CB12 gets the order $8A00.
 * WAITS: no.
 * Entry: nothing. Exit: true when the spell is over.
 */
bool MagicDropLand(void)
{
    u16 self = rd16(actor_now);

    if (rd16(actor_animation_runs + self) == 0) {
        MagicTargetHit(self);
        (void)ActorAskForMessage(0x8A00);
        return true;
    }
    MagicTargetReact(self);
    MagicTargetHold(self);
    MagicMoveOnTarget(self);
    return false;
}
