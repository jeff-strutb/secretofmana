/* What the actors that show a boss's spell have in common, and the first step of each kind. */
#include "som.h"

enum {
    HERO_RECORDS = 0xE000, ENEMY_RECORDS = 0xE600,
    OUT_OF_REACH = 0xC568 /* state bits of a character that a spell leaves alone */
};

/* The caster is beaten: the top bit of its $190. */
static bool caster_beaten(u16 self)
{
    u16 caster = rd16(actor_owner + self);

    return (rd16(actor_conditions + caster) & 0x8000) != 0;
}

/* The state number as an index of a table of addresses. */
static u16 state_index(u16 self)
{
    return (u16)(rd16(actor_state + self) << 1);
}

/* Which record a record's address is, counted from the first of its kind. */
static u16 record_number(u16 record, u16 first)
{
    u16 half = (u16)(record - first) >> 1;

    return (u16)(half << 8 | half >> 8);
}

/* Puts a code for its reaction into the target's record, unless it is out of reach or already busy. */
static void react(u16 self, u8 code)
{
    u16 target = rd16(actor_script_place + self);

    if ((rd16(actor_conditions + target) & OUT_OF_REACH) == 0) {
        if (rd8(actor_effect + target) == 0) {
            wr8(actor_act_wanted + target, code);
        }
    }
}

/*
 * @routine C2:98DA MagicShowPlace
 * WHAT IT DOES: Puts a spell's actor in play with no height and no fractions in its place.
 * HOW: Marks the record as in use, clears both fractions and the height, sets byte $0B to 1.
 * WAITS: no.
 * Entry: self, the actor's record. Exit: nothing.
 */
void MagicShowPlace(u16 self)
{
    wr16(actor_in_use + self, 0x0001);
    wr16(actor_x_part + self, 0);
    wr16(actor_y_part + self, 0);
    wr16(actor_altitude_part + self, 0);
    wr16(actor_altitude + self, 0);
    wr8(actor_plane + self, 0x01);
}

/*
 * @routine C2:98F6 MagicTargetReact
 * WHAT IT DOES: Asks the character a spell is aimed at to react to it.
 * HOW: Puts the code $19 into $1E5 of the character's record, unless its state bits or a busy $60 forbid it.
 * WAITS: no.
 * Entry: self, the actor's record, with the target's in $B2. Exit: nothing.
 */
void MagicTargetReact(u16 self)
{
    react(self, 0x19);
}

/*
 * @routine C2:9910 MagicTargetHold
 * WHAT IT DOES: Keeps the character a spell is aimed at in its grip for the next moment.
 * HOW: Sets bit 0 of the state bits in $190 and the count of $1B4 to 32, unless the state bits forbid it.
 * WAITS: no.
 * Entry: self, the actor's record, with the target's in $B2. Exit: nothing.
 */
void MagicTargetHold(u16 self)
{
    u16 target = rd16(actor_script_place + self);

    if ((rd16(actor_conditions + target) & OUT_OF_REACH) == 0) {
        set8(actor_conditions + target, 0x01);
        wr8(actor_held_time + target, 0x20);
    }
}

/*
 * @routine C2:992D MagicTargetFree
 * WHAT IT DOES: Lets go of the character a spell was aimed at.
 * HOW: Clears bit 0 of the state bits in $190.
 * WAITS: no.
 * Entry: self, the actor's record, with the target's in $B2. Exit: nothing.
 */
void MagicTargetFree(u16 self)
{
    u16 target = rd16(actor_script_place + self);

    clear8(actor_conditions + target, 0x01);
}

/*
 * @routine C2:993D MagicMoveOnTarget
 * WHAT IT DOES: Movement each frame: keeps the spell's picture on the character it is aimed at.
 * HOW: Copies the character's place.
 * WAITS: no.
 * Entry: self, the actor's record, with the target's in $B2. Exit: nothing.
 */
void MagicMoveOnTarget(u16 self)
{
    u16 target = rd16(actor_script_place + self);

    wr16(actor_map_x + self, rd16(hero_x + target));
    wr16(actor_map_y + self, rd16(hero_y + target));
}

/*
 * @routine C2:994D MagicStrikeUpdate
 * WHAT IT DOES: Runs a plain spell: a sign at the caster, then a picture on each target.
 * HOW: Gives up if the caster is beaten; else the state number picks the routine.
 * WAITS: no.
 * Entry: self, the actor's record. Exit: true when the spell is over.
 */
bool MagicStrikeUpdate(u16 self)
{
    if (caster_beaten(self)) {
        return MagicGiveUp();
    }
    return MagicStrikeStateTable(state_index(self));
}

/*
 * @routine C2:995D MagicBoltUpdate
 * WHAT IT DOES: Runs a spell that flies from the caster to the target.
 * HOW: Gives up if the caster is beaten; else the state number picks the routine.
 * WAITS: no.
 * Entry: self, the actor's record. Exit: true when the spell is over.
 */
bool MagicBoltUpdate(u16 self)
{
    if (caster_beaten(self)) {
        return MagicGiveUp();
    }
    return MagicBoltStateTable(state_index(self));
}

/*
 * @routine C2:996D MagicShimmerUpdate
 * WHAT IT DOES: Runs a short spell on each target in turn.
 * HOW: Gives up if the caster is beaten; else the state number picks the routine.
 * WAITS: no.
 * Entry: self, the actor's record. Exit: true when the spell is over.
 */
bool MagicShimmerUpdate(u16 self)
{
    if (caster_beaten(self)) {
        return MagicGiveUp();
    }
    return MagicShimmerStateTable(state_index(self));
}

/*
 * @routine C2:997D MagicPlainUpdate
 * WHAT IT DOES: Runs a spell that shows nothing on its targets but their reaction.
 * HOW: Gives up if the caster is beaten; else the state number picks the routine.
 * WAITS: no.
 * Entry: self, the actor's record. Exit: true when the spell is over.
 */
bool MagicPlainUpdate(u16 self)
{
    if (caster_beaten(self)) {
        return MagicGiveUp();
    }
    return MagicPlainStateTable(state_index(self));
}

/*
 * @routine C2:998D MagicColourUpdate
 * WHAT IT DOES: Runs a spell whose picture changes colours while it stands on the target.
 * HOW: Gives up if the caster is beaten; else the state number picks the routine.
 * WAITS: no.
 * Entry: self, the actor's record. Exit: true when the spell is over.
 */
bool MagicColourUpdate(u16 self)
{
    if (caster_beaten(self)) {
        return MagicGiveUp();
    }
    return MagicColourStateTable(state_index(self));
}

/*
 * @routine C2:999D MagicPullUpdate
 * WHAT IT DOES: Runs a spell that drags the target to the caster.
 * HOW: Gives up if the caster is beaten; else the state number picks the routine.
 * WAITS: no.
 * Entry: self, the actor's record. Exit: true when the spell is over.
 */
bool MagicPullUpdate(u16 self)
{
    if (caster_beaten(self)) {
        return MagicGiveUp();
    }
    return MagicPullStateTable(state_index(self));
}

/*
 * @routine C2:99AD MagicHoldUpdate
 * WHAT IT DOES: Runs a spell that holds each target until its animation is over.
 * HOW: Gives up if the caster is beaten; else the state number picks the routine. The top bit of the state
 * number, always 0, goes along as the carry, which the last state hands back.
 * WAITS: no.
 * Entry: self, the actor's record. Exit: true when the spell is over.
 */
bool MagicHoldUpdate(u16 self)
{
    u16 state;

    if (caster_beaten(self)) {
        return MagicGiveUp();
    }
    state = rd16(actor_state + self);
    return MagicHoldStateTable((u16)(state << 1), (state & 0x8000) != 0);
}

/*
 * @routine C2:99BD MagicDropUpdate
 * WHAT IT DOES: Runs a spell that falls on the target from high up.
 * HOW: Gives up if the caster is beaten; else the state number picks the routine.
 * WAITS: no.
 * Entry: self, the actor's record. Exit: true when the spell is over.
 */
bool MagicDropUpdate(u16 self)
{
    if (caster_beaten(self)) {
        return MagicGiveUp();
    }
    return MagicDropStateTable(state_index(self));
}

/*
 * @routine C2:99CD MagicGiveUp
 * WHAT IT DOES: Ends a spell whose caster is beaten.
 * HOW: Hands back carry set, which takes the actor away.
 * WAITS: no.
 * Entry: nothing. Exit: true, the actor is done.
 */
bool MagicGiveUp(void)
{
    return true;
}

/*
 * @routine C2:9A01 MagicCastSign
 * WHAT IT DOES: State 0 of most spells: shows the spell's text and its sign at the caster.
 * HOW: The spell number ($B4) gives the text, the animation and the sound, each from its table. Field $22 is
 * set to $7FF; the actor is then put in play.
 * WAITS: no.
 * Entry: nothing. Exit: false, the spell goes on.
 */
bool MagicCastSign(void)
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
    MagicShowPlace(self);
    return false;
}

/*
 * @routine C2:9A2B MagicCastSound
 * WHAT IT DOES: Plays the sound of a spell being cast.
 * HOW: By the spell number, from a table of words; 0 is silence.
 * WAITS: no.
 * Entry: self, the actor's record. Exit: the record of the actor now running.
 */
u16 MagicCastSound(u16 self)
{
    u16 sound = rd16(magic_cast_sounds + (u16)(rd16(actor_start_routine + self) << 1));

    if (sound != 0) {
        SoundActorEffect((u8)sound, 0x000F);
    }
    return rd16(actor_now);
}

/*
 * @routine C2:9A67 MagicFirstTarget
 * WHAT IT DOES: Shows the spell on its first target.
 * HOW: Moves the target number ($B8) on by one, sets the frame count back, puts the actor in play and
 * starts the picture.
 * WAITS: no.
 * Entry: self, the actor's record. Exit: nothing.
 */
void MagicFirstTarget(u16 self)
{
    inc16(actor_attack_choice + self);
    wr16(actor_frames + self, 0);
    MagicShowPlace(self);
    MagicShowOnTarget();
}

/*
 * @routine C2:9A74 MagicNextTarget
 * WHAT IT DOES: Goes on to the next character if the spell is aimed at all of them.
 * HOW: Bit 2 of the target number ($B8) says all; its low bits are the next character. Characters that are
 * not in play or are beaten are passed over.
 * WAITS: no.
 * Entry: nothing. Exit: true when there is no target left.
 */
bool MagicNextTarget(void)
{
    u16 self, next, swapped, target;

    do {
        self = rd16(actor_now);
        next = rd16(actor_attack_choice + self);
        if ((next & 0x0004) == 0 || next >= 7) {
            return true;
        }
        next &= 0x0003;
        swapped = (u16)(next << 8);
        target = (u16)((u16)(swapped << 1) + HERO_RECORDS);
        wr16(actor_script_place + self, target);
        inc16(actor_attack_choice + self);
    } while (rd16(actor_in_use + target) != 1 || (rd16(actor_conditions + target) & 0x8000));

    self = rd16(actor_now);
    wr16(actor_frames + self, 0);
    MagicShowPlace(self);
    MagicShowOnTarget();
    return false;
}

/*
 * @routine C2:9AAF MagicShowOnTarget
 * WHAT IT DOES: Starts the spell's picture and sound on its target and makes the target react.
 * HOW: Animation and sound come from tables by the spell number. The first palette ($B6) becomes the one
 * shown.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MagicShowOnTarget(void)
{
    u16 self = rd16(actor_now);
    u16 animation = rd16(magic_hit_animations + (u16)(rd16(actor_start_routine + self) << 1));

    self = rd16(actor_now);
    ActorSetAnimation(animation, self);
    self = MagicHitSound(self);
    MagicMoveOnTarget(self);
    wr16(actor_first_script + self, rd16(actor_move_choice + self));
    MagicTargetReact(self);
}

/*
 * @routine C2:9AD1 MagicHitSound
 * WHAT IT DOES: Plays the sound of a spell reaching its target.
 * HOW: By the spell number, from a table of words; 0 is silence.
 * WAITS: no.
 * Entry: self, the actor's record. Exit: the record of the actor now running.
 */
u16 MagicHitSound(u16 self)
{
    u16 sound = rd16(magic_hit_sounds + (u16)(rd16(actor_start_routine + self) << 1));

    if (sound != 0) {
        SoundActorEffect((u8)sound, 0x000F);
    }
    return rd16(actor_now);
}

/*
 * @routine C2:9E55 MagicTargetDragged
 * WHAT IT DOES: Asks the character to react to having been dragged to the caster.
 * HOW: Puts the code $24 into $1E5 of the character's record, unless its state bits or a busy $60 forbid it.
 * WAITS: no.
 * Entry: self, the actor's record, with the target's in $B2. Exit: nothing.
 */
void MagicTargetDragged(u16 self)
{
    react(self, 0x24);
}

/*
 * @routine C2:9FBD MagicTargetHit
 * WHAT IT DOES: The spell takes effect: marks caster and target as having met, so that the harm is worked
 * out.
 * HOW: Lets go of the target; the caster's bit goes into $59 of the target's record, the target's bit
 * into $5A of the record of this actor.
 * WAITS: no.
 * Entry: self, the actor's record, with the caster's in $B0 and the target's in $B2. Exit: nothing.
 */
void MagicTargetHit(u16 self)
{
    u16 target;
    u8 bit;

    MagicTargetFree(self);
    target = rd16(actor_script_place + self);
    bit = rd8(bit_of_number + record_number(rd16(actor_owner + self), ENEMY_RECORDS));
    set8(actor_hit_by + target, bit);

    self = rd16(actor_now);
    bit = rd8(bit_of_number + record_number(rd16(actor_script_place + self), HERO_RECORDS));
    self = rd16(actor_now);
    set8(actor_has_hit + self, bit);
}

#if !JP
/*
 * @routine C2:9FF8 MagicTargetHitTail
 * WHAT IT DOES: Three instructions left over behind the routine before, a second copy of its end.
 * HOW: Stores a word at $5A of a record. Nothing found calls it, and only the US version has it.
 * WAITS: no.
 * Entry: bits, the word; self, the actor's record. Exit: nothing.
 */
void MagicTargetHitTail(u16 bits, u16 self)
{
    wr16(actor_has_hit + self, bits);
}
#endif
