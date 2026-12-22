/* The boss drawn on the turning layer, whose size goes with its hit points: its states, spells and end. */
#include "som.h"

enum {
    HERO_RECORDS = 0xE000,
    DIRECT_PAGE = 0x0200,
    BODY_PALETTES = 0x5B,       /* the first of four palettes, one for each nature */
    NO_SPELL = 0xFF
};

/* The spell goes to the target in $A9; if the cast's answer has 0 in its low byte the battle program is
   told. */
static void cast_spell(u16 spell, u16 self, u16 spare)
{
    struct r_x16_y16 set = EnemyPrepareSpell(spell, self, spare);
    struct r_a16_x8_y8 answer = StatusDoorPairHit(set.x, set.y, DIRECT_PAGE);

    if (LO(answer.a) == 0) {
        (void)EffectDoorCastSpell(rd16(actor_now) & 0x1FFF, answer.y);
    }
}

/* Four times a share of $100, never more than 4: how many steps the body's size number goes up. */
static u16 size_steps(u32 share)
{
    u16 steps;

    wr16(multiply_a, 4);
    wr16(multiply_b, rd16(share));
    ActorMultiplyWords();
    steps = rd16(product_low + 1);
    return steps < 4 ? steps : 4;
}

/* The size the picture is to grow or shrink to, kept in the record of the follower that draws it. */
static void set_picture_goal(u16 self)
{
    u16 follower = rd16(actor_start_routine + self);

    wr16(actor_attack_choice + follower, rd16(actor_scratch_1));
}

/*
 * @routine C2:8455 EnemyZoomBossUpdate
 * WHAT IT DOES: Runs the boss's state for this frame, and keeps its magic full.
 * HOW: Both magic bytes ($186) are set to 99 every frame. The state number ($94) picks the routine: start,
 * wander, attack, hit, three steps of the end.
 * WAITS: no.
 * Entry: self, the actor's record. Exit: true when the boss is done.
 */
bool EnemyZoomBossUpdate(u16 self)
{
    wr16(actor_magic_points + self, 0x6363);
    return EnemyZoomBossStateTable((u16)(rd16(actor_state + self) << 1));
}

/*
 * @routine C2:8471 EnemyZoomBossStart
 * WHAT IT DOES: State 0: brings the boss into play with the follower that draws it and two actors for
 * colours.
 * HOW: Animation $10B, fields $70 and $1E at 8, no spell remembered, $62 at -12 and $45 at 12. The follower
 * gets the boss's place, 16 higher, its form and its record; the boss keeps the follower's in $B4. Then the
 * size the picture begins with, the glow and one more actor, and state 1 at once. If no actor is free the
 * maker hands back 9 in place of a record and the words go to that offset.
 * WAITS: no.
 * Entry: nothing. Exit: false, the boss stays.
 */
bool EnemyZoomBossStart(void)
{
    u16 self = rd16(actor_now);
    u16 follower, lift;

    wr8(hero_stun + self, NO_SPELL);
    inc16(actor_state + self);
    ActorSetAnimation(0x010B, self);
    wr16(actor_flags + self, 8);
    wr16(actor_body_size + self, 8);
    ActorSetAttackWait(self);
    wr16(actor_rested + self, 0);
    wr16(actor_owner + self, 0);
    wr16(actor_move_choice + self, 0);
    lift = 0xFFF4;
    wr16(actor_burst_offset + self, lift);
    lift = (u16)((lift ^ rd16(word_ones)) + 1);
    wr16(actor_height + self, lift);
    wr16(actor_messages_off, rd16(word_ones));

    wr16(actor_scratch_1, rd16(actor_map_x + self));
    wr16(actor_scratch_2, (u16)(rd16(actor_map_y + self) - 0x0010));
    wr16(actor_scratch_3, rd16(actor_variant + self));
    wr16(actor_scratch_4, self);
    follower = ActorMake(at_EnemyZoomFollowerUpdate, 0x290D).x;
    wr16(actor_map_x + follower, rd16(actor_scratch_1));
    wr16(actor_map_y + follower, rd16(actor_scratch_2));
    wr16(actor_variant + follower, rd16(actor_scratch_3));
    wr16(actor_move_choice + follower, rd16(actor_scratch_4));
    self = rd16(actor_now);
    wr16(actor_start_routine + self, follower);
    EnemyZoomBossSetSize(self);
    (void)ActorMake(at_EffectGlowUpdate, 0xB821);
    (void)ActorMake(at_ActorHelperFarUpdate, 0x2A20);
    return EnemyZoomBossWander();
}

/*
 * @routine C2:84FC EnemyZoomBossWander
 * WHAT IT DOES: State 1: goes slowly after the farthest character until it is time to attack.
 * HOW: A hit sends it to state 3. When the count $AD is up to the waiting time in $2D it goes to state 2,
 * without a step in that frame. The first form changes its nature after each thing it has sent out ($B6).
 * WAITS: no.
 * Entry: nothing. Exit: false, the boss stays.
 */
bool EnemyZoomBossWander(void)
{
    struct r_x16_c hit = EnemyZoomBossHit(rd16(actor_now));

    if (!hit.c) {
        u16 self = hit.x;
        u16 waited = rd16(actor_rested + self);

        if (waited >= rd16(actor_pause + self)) {
            inc16(actor_state + self);
            return false;
        }
        if (rd16(actor_variant + self) == 0 && rd16(actor_move_choice + self) >= 1) {
            wr16(actor_move_choice + self, 0);
            EnemyZoomBossChangeNature(self);
        }
    }
    EnemyZoomBossStep();
    return false;
}

/*
 * @routine C2:8528 EnemyZoomBossChangeNature
 * WHAT IT DOES: The boss takes on another nature, seen in its colour, with a sound.
 * HOW: One of four by chance; the one it has already changes nothing. The nature is kept in $B0 and picks the
 * word for $192 from a table. Its palette ($5B and up) is noted for colour set 7, where an actor made for it
 * brings the colours in, and goes into colour set 13 at once. Sound $86.
 * WAITS: no.
 * Entry: self, the actor's record. Exit: nothing.
 */
void EnemyZoomBossChangeNature(u16 self)
{
    enum { PICTURE_SET = 7, SPRITE_SET = 13 };
    u16 nature, traits, palette, sound_place;

    wr16(actor_frames + self, 0);
    nature = ActorRandom(3).a;
    self = rd16(actor_now);
    if (nature == rd16(actor_owner + self)) {
        return;
    }
    wr16(actor_owner + self, nature);
    traits = rd16(enemy_zoom_boss_natures + (u16)(nature << 1));
    self = rd16(actor_now);
    wr16(actor_family_and_elements + self, traits);

    palette = (u16)(rd16(actor_owner + self) + BODY_PALETTES);
    wr8(colour_row_palettes + PICTURE_SET, (u8)palette);
    sound_place = EffectFadeStart(0x0010, palette, PICTURE_SET);
    SoundActorEffect(0x86, sound_place);
    self = rd16(actor_now);
    (void)EffectColorsSet((u16)(rd16(actor_owner + self) + BODY_PALETTES), SPRITE_SET);
}

/*
 * @routine C2:857D EnemyZoomBossHit
 * WHAT IT DOES: Sends the boss to its hit state when it has been hit.
 * HOW: Two routines take the record's hit marks; the answer of the first is not looked at. State 3, $FFFF in
 * $B2, which makes the picture shake faster, and the frame count from 0.
 * WAITS: no.
 * Entry: self, the actor's record. Exit: the actor's record, and true if it was hit.
 */
struct r_x16_c EnemyZoomBossHit(u16 self)
{
    (void)ActorTakeSecondMark(self);
    if (!ActorWasStruck(self)) {
        return (struct r_x16_c){ self, false };
    }
    self = rd16(actor_now);
    wr16(actor_state + self, 3);
    wr16(actor_script_place + self, rd16(word_ones));
    wr16(actor_frames + self, 0);
    return (struct r_x16_c){ self, true };
}

/*
 * @routine C2:8597 EnemyZoomBossStep
 * WHAT IT DOES: One step, one dot long, towards the farthest character.
 * HOW: The direction, one of eight, picks the step across and the step down from a table.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EnemyZoomBossStep(void)
{
    u16 hero = ActorFindFarthestHero().a;
    u16 self = rd16(actor_now);
    u16 direction, entry, place;

    wr16(actor_nearest_hero + self, hero);
    direction = ActorHeroDirection8((u8)hero).a;
    self = rd16(actor_now);
    wr16(actor_hero_direction + self, direction);
    entry = (u16)(direction << 2);
    wr16(actor_scratch_1, rd16(enemy_zoom_boss_steps + entry));
    wr16(actor_scratch_2, rd16(enemy_zoom_boss_steps + 2 + entry));

    self = rd16(actor_now);
    place = rd16(actor_scratch_1);
    place = (u16)(place + rd16(actor_map_x + self));
    wr16(actor_map_x + self, place);
    place = rd16(actor_scratch_2);
    place = (u16)(place + rd16(actor_map_y + self));
    wr16(actor_map_y + self, place);
}

/*
 * @routine C2:85EB EnemyZoomBossAttack
 * WHAT IT DOES: State 2: one attack on the farthest character, then back to wandering.
 * HOW: The first form casts a spell one time in four, else it sends out a thing of its nature and notes that
 * in $B6. The second form casts back the spell last cast on it, if that is one it knows; if not, one
 * time in two it casts one of four, which are all spell $07.
 * WAITS: no.
 * Entry: nothing. Exit: false, the boss stays.
 */
bool EnemyZoomBossAttack(void)
{
    u16 self = rd16(actor_now);
    struct r_a16_y8 hero;

    ActorSetAttackWait(self);
    wr16(actor_rested + self, 0);
    hero = ActorFindFarthestHero();
    self = rd16(actor_now);
    wr16(actor_nearest_hero + self, hero.a);

    if (rd16(actor_variant + self) == 0) {
        if (ActorRandom(3).a == 0) {
            EnemyZoomBossCastRandom(hero.y);
            self = rd16(actor_now);
        } else {
            EnemyZoomBossSendOut();
            self = rd16(actor_now);
            inc16(actor_move_choice + self);
        }
    } else {
        struct r_a8_x16_y16_c known = EnemyZoomBossKnowsSpell(self);

        if (!known.c) {
            cast_spell(known.a, known.x, hero.y);
        } else if (ActorRandom(1).a == 0) {
            u16 spell = rd16(enemy_zoom_boss_other_spells + ActorRandom(3).a) & 0x00FF;

            cast_spell(spell, rd16(actor_now), hero.y);
        }
        self = rd16(actor_now);
    }
    dec16(actor_state + self);
    return false;
}

/*
 * @routine C2:867A EnemyZoomBossKnowsSpell
 * WHAT IT DOES: Tells whether the spell last cast on the boss is one it can cast back.
 * HOW: The spell's number is in $0A of the record. It is looked for in a list of ten. When it is found $0A is
 * set to $FF, so that each spell comes back once.
 * WAITS: no.
 * Entry: self, the actor's record. Exit: the spell and false when it is known, else the list's last entry and
 * true; the actor's record; a word whose high byte is 0.
 */
struct r_a8_x16_y16_c EnemyZoomBossKnowsSpell(u16 self)
{
    enum { KNOWN = 10 };
    u8 entry = 0;
    u16 i;

    wr8(actor_scratch_1, (u8)rd16(hero_stun + self));
    for (i = 0; i < KNOWN; i++) {
        entry = rd8(enemy_zoom_boss_known_spells + i);
        if (entry == rd8(actor_scratch_1)) {
            self = rd16(actor_now);
            wr8(hero_stun + self, NO_SPELL);
            return (struct r_a8_x16_y16_c){ rd8(actor_scratch_1), self, 0, false };
        }
    }
    return (struct r_a8_x16_y16_c){ entry, rd16(actor_now), 0, true };
}

/*
 * @routine C2:86B3 EnemyZoomBossCastRandom
 * WHAT IT DOES: The first form casts a spell on its target.
 * HOW: One of seven entries by chance: spell $24 or $25, three in seven each, or $26.
 * WAITS: no.
 * Entry: spare, only passed on to the spell. Exit: nothing.
 */
void EnemyZoomBossCastRandom(u8 spare)
{
    u16 spell = rd16(enemy_zoom_boss_spells + ActorRandom(6).a) & 0x00FF;

    cast_spell(spell, rd16(actor_now), spare);
}

/*
 * @routine C2:86E4 EnemyZoomBossSendOut
 * WHAT IT DOES: The first form sends out a thing of its nature at its target.
 * HOW: The nature ($B0) picks the attack's number, $53 to $56. The missile starts at the boss's place and
 * gets the target's number and record, the boss's record, 1 in $70 and no speed.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EnemyZoomBossSendOut(void)
{
    u16 self = rd16(actor_now);
    u16 attack, hero, missile;

    wr8(actor_has_hit + self, 0);
    attack = rd16(enemy_zoom_boss_attacks + rd16(actor_owner + self)) & 0x00FF;
    StatusDoorActorSetKind((u8)attack, rd16(actor_now));

    self = rd16(actor_now);
    wr16(actor_scratch_1, rd16(actor_map_x + self));
    wr16(actor_scratch_2, rd16(actor_map_y + self));
    hero = rd16(actor_nearest_hero + self);
    wr16(actor_scratch_3, hero);
    hero = (u16)(hero << 8 | hero >> 8);
    wr16(actor_scratch_4, (u16)((u16)(hero << 1) + HERO_RECORDS));
    missile = ActorMake(at_EnemyMissileUpdate, 0xAA01).x;
    wr16(actor_map_x + missile, rd16(actor_scratch_1));
    wr16(actor_map_y + missile, rd16(actor_scratch_2));
    wr16(actor_nearest_hero + missile, rd16(actor_scratch_3));
    wr16(actor_owner + missile, rd16(actor_now));
    wr16(actor_script_place + missile, rd16(actor_scratch_4));
    wr16(actor_flags + missile, 1);
    wr16(actor_speed_x + missile, 0);
    wr16(actor_speed_y + missile, 0);
}

/*
 * @routine C2:874A EnemyZoomBossRecover
 * WHAT IT DOES: State 3: stands still for 12 frames after a hit, then goes on or begins its end.
 * HOW: Beaten, it goes to state 4. Else back to state 1, the shaking of the picture slow again, and the size
 * is worked out anew from the hit points left.
 * WAITS: no.
 * Entry: nothing. Exit: false, the boss stays.
 */
bool EnemyZoomBossRecover(void)
{
    u16 self = rd16(actor_now);

    if (rd16(actor_frames + self) < 0x000C) {
        return false;
    }
    if (EnemyHasFallen(self)) {
        inc16(actor_state + self);
        return false;
    }
    wr16(actor_state + self, 1);
    wr16(actor_script_place + self, 0);
    EnemyZoomBossSetSize(self);
    return false;
}

/*
 * @routine C2:876C EnemyZoomBossSetSize
 * WHAT IT DOES: Sets the boss's size from its hit points.
 * HOW: The form ($42) picks one of two routines: the first form shrinks as it loses hit points, the second
 * grows.
 * WAITS: no.
 * Entry: self, the actor's record. Exit: nothing.
 */
void EnemyZoomBossSetSize(u16 self)
{
    EnemyZoomBossSizeTable((u16)(rd16(actor_variant + self) << 1));
}

/*
 * @routine C2:8778 EnemyZoomBossSizeByLoss
 * WHAT IT DOES: The first form's size: the more hit points it has lost, the higher the picture's size number.
 * HOW: The share lost, as a part of $100, plus $80 is the goal the follower brings the size number to; a
 * higher number draws a smaller picture. The number of the body's size ($1E) is 8 plus four times the
 * share, 12 at most.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EnemyZoomBossSizeByLoss(void)
{
    u16 self = rd16(actor_now);
    u16 most, steps;

    wr16(multiply_a, 0);
    wr16(multiply_a_high, 0);
    wr16(multiply_b_high, 0);
    most = rd16(actor_hit_points_full + self);
    wr16(multiply_b, most);
    wr16(multiply_a + 1, (u16)(most - rd16(actor_hit_points + self)));
    (void)ActorDivideLongs();
    wr16(actor_scratch_1, (u16)(rd16(product_low) + 0x0080));
    set_picture_goal(rd16(actor_now));

    steps = size_steps(product_low);
    self = rd16(actor_now);
    wr16(actor_body_size + self, (u16)(steps + 8));
}

/*
 * @routine C2:87C1 EnemyZoomBossSizeByLife
 * WHAT IT DOES: The second form's size: the fewer hit points it has left, the lower the picture's size
 * number.
 * HOW: The share left, as a part of $100, times $CC / $100 plus $33 is the goal the follower brings the size
 * number to; a lower number draws a larger picture. The number of the body's size ($1E) is 12 plus four times
 * that goal's share of $100, 16 at most.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EnemyZoomBossSizeByLife(void)
{
    u16 self = rd16(actor_now);
    u16 share, steps;

    wr16(multiply_a, 0);
    wr16(multiply_a_high, 0);
    wr16(multiply_b_high, 0);
    wr16(multiply_a + 1, rd16(actor_hit_points + self));
    wr16(multiply_b, rd16(actor_hit_points_full + self));
    (void)ActorDivideLongs();
    share = rd16(product_low);
    wr16(actor_scratch_1, share);
    wr16(multiply_a, share);
    wr16(multiply_b, 0x00CC);
    ActorMultiplyWords();
    wr16(actor_scratch_1, (u16)(rd16(product_low + 1) + 0x0033));
    set_picture_goal(rd16(actor_now));

    steps = size_steps(actor_scratch_1);
    self = rd16(actor_now);
    wr16(actor_body_size + self, (u16)(steps + 12));
}

/*
 * @routine C2:8817 EnemyZoomBossDeathStart
 * WHAT IT DOES: State 4: starts the end every boss has.
 * HOW: Waits until the low byte of field $60 is 0.
 * WAITS: no.
 * Entry: nothing. Exit: false, the boss stays.
 */
bool EnemyZoomBossDeathStart(void)
{
    u16 self = rd16(actor_now);

    if ((rd16(actor_effect + self) & 0x00FF) == 0) {
        inc16(actor_state + self);
        (void)EnemyDefeatFlash(self);
    }
    return false;
}

/*
 * @routine C2:8829 EnemyZoomBossDeathUnused
 * WHAT IT DOES: A step of a boss's end that nothing uses: 48 frames of flashing and blasts.
 * HOW: At frame 24 the actor is handed to the main program's routine for a beaten enemy. Up to frame 48 its
 * colours run and every fourth frame there is a blast; then $A7 is cleared, the next state follows and sound
 * order $8A00 is given.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EnemyZoomBossDeathUnused(void)
{
    u16 self = rd16(actor_now);
    u16 frame = rd16(actor_frames + self);

    if (frame == 0x0018) {
        StatusDoorActorEnd(self);
        self = rd16(actor_now);
        frame = rd16(actor_frames + self);
    }
    if (frame < 0x0030) {
        if ((frame & 3) == 0) {
            EnemyDefeatMakeFlash();
        }
        ActorTurnRowColours();
        return;
    }
    wr16(actor_shadow_size + self, 0);
    inc16(actor_state + self);
    wr16(actor_frames + self, 0);
    (void)ActorAskForMessage(0x8A00);
}

/*
 * @routine C2:885F EnemyZoomBossMessageUnused
 * WHAT IT DOES: The last step of a boss's end that nothing uses: starts the event that follows the fight.
 * HOW: Waits while bit 7 of any of $D9 to $DB or bit 5 of $1D04 is set. The event is $72 of the record, if
 * any. The original leaves carry set when it is done.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EnemyZoomBossMessageUnused(void)
{
    u16 busy = rd16(player_hero_bits);
    u16 self, event;

    busy |= rd16(player_hero_bits + 1);
    busy |= rd16(player_hero_bits + 2);
    if ((busy & 0x0080) || (rd16(text_status) & 0x0020)) {
        return;
    }
    self = rd16(actor_now);
    event = rd16(actor_end_event + self);
    if (event != 0) {
#if JP
        (void)EventDoorStart(event, 0);
#else
        EnemyStartEvent(event);
#endif
    }
}
