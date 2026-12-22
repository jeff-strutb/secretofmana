/* A boss that catches a character and holds him: moves, attacks, the hold, and its end. */
#include "som.h"

enum { HERO_RECORDS = 0xE000, HELD_ANIMATION = 0x24, SHOWN_AS_FREE = 0x7F };

/* What $7E of the record says the boss is about. */
enum { AT_REST = 0, HUNTING = 1, HOLDING = 2 };

/* Where a character's record of $200 bytes stands. */
static u16 hero_record(u16 hero)
{
    u16 swapped = (u16)(hero << 8 | hero >> 8);

    return (u16)((u16)(swapped << 1) + HERO_RECORDS);
}

/* The script for the direction the character is in. */
static u16 script_for_direction(u32 table, u16 self)
{
    u16 direction = rd16(actor_hero_direction + self);

    return rd16(table + (u16)(direction << 1));
}

/* Marks the character as held: bit 0 of $190, and 32 in $1B4. */
static void hold(u16 hero)
{
    set8(actor_conditions + hero, 0x01);
    wr8(actor_held_time + hero, 0x20);
}

/* Ends the hold at once, and lets the character be seen again. */
static void release(u16 hero)
{
    wr8(actor_held_time + hero, 1);
    wr8(actor_look_marks + hero, rd8(actor_look_marks + hero) & SHOWN_AS_FREE);
}

/*
 * @routine C2:5FE0 EnemyCatcherDeathStart
 * WHAT IT DOES: First state of the beaten boss: a last animation, and whoever is held comes free.
 * HOW: Animation $AE, next state, frame count at 0. The first frame of that state is done at once.
 * WAITS: no.
 * Entry: nothing. Exit: false, the boss stays.
 */
bool EnemyCatcherDeathStart(void)
{
    u16 self = rd16(actor_now);

    ActorSetAnimation(0x00AE, self);
    inc16(actor_state + self);
    wr16(actor_frames + self, 0);
    (void)EnemyCatcherFree(self);
    return EnemyCatcherDeathEvent();
}

/*
 * @routine C2:5FF1 EnemyCatcherDeathEvent
 * WHAT IT DOES: After 36 frames starts the event that belongs to the boss's end and gives the reward.
 * HOW: The event's number is in $72 of the record. The Japanese version starts it directly, the US version
 * through a routine that does some more first.
 * WAITS: no.
 * Entry: nothing. Exit: false, the boss stays.
 */
bool EnemyCatcherDeathEvent(void)
{
    u16 self = rd16(actor_now);

    if (rd16(actor_frames + self) == 0x0024) {
        u16 event;

        wr16(actor_frames + self, 0);
        inc16(actor_state + self);
        event = rd16(actor_end_event + self);
#if JP
        (void)EventDoorStart(event, 0);
#else
        EnemyStartEvent(event);
#endif
        StatusDoorActorEnd(rd16(actor_now));
    }
    return false;
}

/*
 * @routine C2:600F EnemyCatcherDeathVanish
 * WHAT IT DOES: 24 frames later takes the boss's picture away.
 * HOW: Next state, bit 2 of $70 on, field $A7 at 0.
 * WAITS: no.
 * Entry: nothing. Exit: false, the boss stays.
 */
bool EnemyCatcherDeathVanish(void)
{
    u16 self = rd16(actor_now);

    if (rd16(actor_frames + self) >= 0x0018) {
        wr16(actor_frames + self, 0);
        inc16(actor_state + self);
        set16(actor_flags + self, 0x0004);
        wr16(actor_shadow_size + self, 0);
    }
    return false;
}

/*
 * @routine C2:602D EnemyCatcherDeathEnd
 * WHAT IT DOES: Last state of the beaten boss: after 24 more frames the actor may go.
 * HOW: Looks at the count in $96. Nothing in memory changes.
 * WAITS: no.
 * Entry: nothing. Exit: true once the count is at 24.
 */
bool EnemyCatcherDeathEnd(void)
{
    return rd16(actor_frames + rd16(actor_now)) >= 0x0018;
}

#if !JP
/*
 * @routine C2:603B EnemyCatcherStartMarked
 * WHAT IT DOES: Start of the boss in the US version.
 * HOW: Writes $C7 to field $A2, then goes on as the Japanese version does.
 * WAITS: no.
 * Entry: self, the actor's record. Exit: nothing.
 */
void EnemyCatcherStartMarked(u16 self)
{
    ActorSetPictureC7(self);
    EnemyCatcherStart(self);
}
#endif

/*
 * @routine C2:603E EnemyCatcherStart
 * WHAT IT DOES: Start of the boss: the first form begins at rest, the second hunting.
 * HOW: The form in $42 is copied to $7E; field $1E becomes 16.
 * WAITS: no.
 * Entry: self, the actor's record. Exit: nothing.
 */
void EnemyCatcherStart(u16 self)
{
    wr16(actor_mode + self, rd16(actor_variant + self));
    wr16(actor_body_size + self, 0x0010);
}

/*
 * @routine C2:604B EnemyCatcherChooseMove
 * WHAT IT DOES: Picks the boss's next move.
 * HOW: What it is about ($7E: at rest, hunting, holding) picks one of three routines.
 * WAITS: no.
 * Entry: self, the actor's record. Exit: the address of the move's script.
 */
u16 EnemyCatcherChooseMove(u16 self)
{
    return EnemyCatcherMoveTable((u16)(rd16(actor_mode + self) << 1));
}

/*
 * @routine C2:6059 EnemyCatcherMoveAtRest
 * WHAT IT DOES: The move while the boss is at rest; it wakes when it is hurt enough.
 * HOW: With under 2 quarters of its hit points in the common count one script; else it goes over to hunting
 * with another.
 * WAITS: no.
 * Entry: nothing. Exit: the address of the move's script.
 */
u16 EnemyCatcherMoveAtRest(void)
{
    if (ActorOwnLoss().a < 2) {
        return VER(0xDD60, 0xDD84);
    }
    wr16(actor_mode + rd16(actor_now), HUNTING);
    return VER(0xDD63, 0xDD87);
}

/*
 * @routine C2:6073 EnemyCatcherMoveHunting
 * WHAT IT DOES: The move while the boss hunts: by the nearest character's distance and direction.
 * HOW: Under 3 steps of 16 away a table by direction, unless that is the script it has just had ($B0);
 * then, and at 3 steps, the second table; from 4 steps on the third.
 * WAITS: no.
 * Entry: nothing. Exit: the address of the move's script.
 */
u16 EnemyCatcherMoveHunting(void)
{
    u16 self = ActorLookAtNearestFour();
    struct r_a16_x16 far = ActorDistanceSteps((u8)rd16(actor_nearest_hero + self));

    self = far.x;
    if (far.a < 3) {
        u16 script = script_for_direction(catcher_near_moves, self);

        self = rd16(actor_now);
        if (script != rd16(actor_owner + self)) {
            return script;
        }
    } else if (far.a >= 4) {
        return script_for_direction(catcher_far_moves, self);
    }
    return script_for_direction(catcher_middle_moves, self);
}

/*
 * @routine C2:60AD EnemyCatcherLookUpUnused
 * WHAT IT DOES: Nothing that shows: looks up a script by direction; no code reaches it.
 * HOW: All four words of its table are the same script. The word is only left in the accumulator.
 * WAITS: no.
 * Entry: self, the actor's record. Exit: nothing in memory.
 */
void EnemyCatcherLookUpUnused(u16 self)
{
    (void)script_for_direction(catcher_unused_moves, self);
}

/*
 * @routine C2:60B7 EnemyCatcherMoveHolding
 * WHAT IT DOES: The move while the boss holds somebody.
 * HOW: Always the same script.
 * WAITS: no.
 * Entry: nothing. Exit: the address of the move's script.
 */
u16 EnemyCatcherMoveHolding(void)
{
    return VER(0xDD77, 0xDD9B);
}

/*
 * @routine C2:60BB EnemyCatcherChooseAttack
 * WHAT IT DOES: Picks the boss's next attack.
 * HOW: What it is about ($7E) picks one of three routines.
 * WAITS: no.
 * Entry: self, the actor's record. Exit: the address of the attack's script, and true if there is none.
 */
struct r_a16_c EnemyCatcherChooseAttack(u16 self)
{
    return EnemyCatcherAttackTable((u16)(rd16(actor_mode + self) << 1));
}

/*
 * @routine C2:60C9 EnemyCatcherAttackAtRest
 * WHAT IT DOES: The attack while the boss is at rest.
 * HOW: Always the same script.
 * WAITS: no.
 * Entry: nothing. Exit: the address of the attack's script, and false.
 */
struct r_a16_c EnemyCatcherAttackAtRest(void)
{
    return (struct r_a16_c){ VER(0xDD82, 0xDDA6), false };
}

/* True when both of the boss's places on the screen are well inside it. */
static bool well_on_screen(u16 self)
{
    u16 place = rd16(actor_screen_x + self);

    if (place < VER(0x0040, 0x0030) || place >= VER(0x00C0, 0x00D0)) {
        return false;
    }
    place = rd16(actor_screen_y + self);
    return place >= VER(0x0040, 0x0030) && place < VER(0x00A0, 0x00B0);
}

/* True when the character the boss is after can be caught: on the same level, and nothing else going on. */
static bool can_be_caught(u16 self)
{
    u16 hero = hero_record(rd16(actor_nearest_hero + self));
    u16 level = rd16(actor_plane + hero);

    if (level != rd16(actor_plane + self)) {
        return false;
    }
    return rd16(actor_effect + hero) == 0 && rd16(actor_look_marks + hero) == 0
        && rd16(actor_act_wanted + hero) != HELD_ANIMATION;
}

/*
 * @routine C2:60CE EnemyCatcherAttackHunting
 * WHAT IT DOES: The attack while the boss hunts: a turn, the catch, or an attack from afar.
 * HOW: Very near (under 2 in the common count) one time in three only a move by direction. Under 4, with
 * the character closer than 16 across or 8 down, the boss well inside the screen and the character free, it
 * goes over to holding, with a script by direction. Otherwise, with 2 or more quarters in the count of hit
 * points, one script for each form; with less it has no attack.
 * WAITS: no.
 * Entry: nothing. Exit: the address of the attack's script and false; or true, with the count of hit
 * points, if there is none.
 */
struct r_a16_c EnemyCatcherAttackHunting(void)
{
    u16 self = ActorLookAtNearestFour();
    struct r_a16_x16 far = ActorNearnessOfHero((u8)rd16(actor_nearest_hero + self));
    struct r_a16_x16 health;

    if (far.a < 2) {
        if (ActorRandom(2).a == 0) {
            return (struct r_a16_c){ script_for_direction(catcher_near_moves, rd16(actor_now)), false };
        }
        self = rd16(actor_now);
        far = ActorNearnessOfHero((u8)rd16(actor_nearest_hero + self));
    }
    if (far.a < 4) {
        struct r_x16_c apart = ActorIsOffHeroLines((u8)rd16(actor_nearest_hero + far.x));

        self = apart.x;
        if (!apart.c && well_on_screen(self) && can_be_caught(self)) {
            wr16(actor_mode + self, HOLDING);
            return (struct r_a16_c){ script_for_direction(catcher_catch_scripts, self), false };
        }
    }
    health = ActorOwnLoss();
    if (health.a < 2) {
        return (struct r_a16_c){ health.a, true };
    }
    if (rd16(actor_variant + health.x) == 0) {
        return (struct r_a16_c){ VER(0xDD84, 0xDDA8), false };
    }
    return (struct r_a16_c){ VER(0xDD92, 0xDDB6), false };
}

/*
 * @routine C2:6170 EnemyCatcherAttackHolding
 * WHAT IT DOES: The attack while the boss holds somebody.
 * HOW: Always the same script.
 * WAITS: no.
 * Entry: nothing. Exit: the address of the attack's script, and false.
 */
struct r_a16_c EnemyCatcherAttackHolding(void)
{
    return (struct r_a16_c){ VER(0xDD60, 0xDD84), false };
}

/*
 * @routine C2:6175 EnemyCatcherHurtScript
 * WHAT IT DOES: Looks up the script to go on with when the boss is hit, by what it is about.
 * HOW: From a table.
 * WAITS: no.
 * Entry: self, the actor's record. Exit: the script's address.
 */
u16 EnemyCatcherHurtScript(u16 self)
{
    u16 mood = rd16(actor_mode + self);

    return rd16(catcher_hurt_scripts + (u16)(mood << 1));
}

/*
 * @routine C2:617F EnemyCatcherCleanUp
 * WHAT IT DOES: What the boss has to put right when it ends: whoever it holds comes free.
 * HOW: A call.
 * WAITS: no.
 * Entry: self, the actor's record. Exit: what the letting go hands back.
 */
u16 EnemyCatcherCleanUp(u16 self)
{
    return EnemyCatcherFree(self);
}

/*
 * @routine C2:6183 EnemyCatcherSetWeapon
 * WHAT IT DOES: Script order: gives the boss the attack values of its own weapon number.
 * HOW: Number $25 for the first form, $26 for the second.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EnemyCatcherSetWeapon(void)
{
    u16 self = rd16(actor_now);

    StatusDoorActorSetKind(rd16(actor_variant + self) == 0 ? 0x25 : 0x26, self);
}

/*
 * @routine C2:619A EnemyCatcherReady
 * WHAT IT DOES: Tells whether the boss may go on with its script.
 * HOW: The second form always; the first when the nearest character is under 4 steps of 16 away.
 * WAITS: no.
 * Entry: self, the actor's record. Exit: true if it may.
 */
bool EnemyCatcherReady(u16 self)
{
    if (rd16(actor_variant + self) != 0) {
        return true;
    }
    self = ActorLookAtNearestFour();
    return ActorDistanceSteps((u8)rd16(actor_nearest_hero + self)).a < 4;
}

/*
 * @routine C2:61B1 EnemyCatcherRandomWay
 * WHAT IT DOES: Script order: a random speed.
 * HOW: Across and down each -1, 0 or 1 dot a frame.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EnemyCatcherRandomWay(void)
{
    u16 self;

    wr16(actor_scratch_1, (u16)(ActorRandom(2).a - 1));
    wr16(actor_scratch_2, (u16)(ActorRandom(2).a - 1));
    self = rd16(actor_now);
    wr16(actor_speed_x + self, rd16(actor_scratch_1));
    wr16(actor_speed_y + self, rd16(actor_scratch_2));
}

/*
 * @routine C2:61D0 EnemyCatcherCatch
 * WHAT IT DOES: Script order: catches the character the boss is after.
 * HOW: Only if his $60 and $0E are 0 and he is not held already. He gets animation $24 and is held. If it
 * does not work the script's place at $0236 goes one on and the boss is hunting again.
 * WAITS: no.
 * Entry: self, the actor's record. Exit: nothing.
 */
void EnemyCatcherCatch(u16 self)
{
    u16 hero = hero_record(rd16(actor_nearest_hero + self));

    if (rd8(actor_effect + hero) == 0 && rd8(actor_look_marks + hero) == 0 && rd8(actor_act_wanted + hero) != HELD_ANIMATION) {
        wr8(actor_act_wanted + hero, HELD_ANIMATION);
        hold(hero);
        return;
    }
    inc16(script_place_next);
    wr16(actor_mode + self, HUNTING);
}

/*
 * @routine C2:620D EnemyCatcherHideHeld
 * WHAT IT DOES: Takes the held character out of sight.
 * HOW: Only if his $60 and $0E are 0 and $11 shows animation $A4, the one of being held. Bit 7 of $0E is
 * set and the hold begins anew. Another boss uses it too.
 * WAITS: no.
 * Entry: self, the actor's record. Exit: the character's record.
 */
u16 EnemyCatcherHideHeld(u16 self)
{
    enum { SHOWS_HELD = 0xA4 };
    u16 hero = hero_record(rd16(actor_nearest_hero + self));

    if (rd8(actor_effect + hero) == 0 && rd8(hero_animation_now + hero) == SHOWS_HELD && rd8(actor_look_marks + hero) == 0) {
        set8(actor_look_marks + hero, 0x80);
        hold(hero);
    }
    return hero;
}

/*
 * @routine C2:6242 EnemyCatcherSpit
 * WHAT IT DOES: Script order: lets the held character go and hunts again.
 * HOW: Unless his $60 is in use or the boss is beaten (bit 15 of $190) he gets animation $0E. In any case
 * the hold ends and he is seen again.
 * WAITS: no.
 * Entry: self, the actor's record. Exit: nothing.
 */
void EnemyCatcherSpit(u16 self)
{
    u16 hero;

    wr16(actor_mode + self, HUNTING);
    hero = hero_record(rd16(actor_nearest_hero + self));
    if (rd8(actor_effect + hero) == 0 && (rd8(actor_conditions + self) & 0x80) == 0) {
        wr8(actor_act_wanted + hero, 0x0E);
    }
    release(hero);
}

/*
 * @routine C2:6273 EnemyCatcherFree
 * WHAT IT DOES: Lets the held character go without more ado, and puts the boss's colours right.
 * HOW: Ends the hold, then runs on into the routine for the colours.
 * WAITS: no.
 * Entry: self, the actor's record. Exit: what the loading of the colours hands back.
 */
u16 EnemyCatcherFree(u16 self)
{
    release(hero_record(rd16(actor_nearest_hero + self)));
    return EnemyCatcherColours();
}

/*
 * @routine C2:6292 EnemyCatcherLoadValues
 * WHAT IT DOES: Script order: loads the values of enemy number $7A into the boss's record.
 * HOW: A far call with the actor's record.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EnemyCatcherLoadValues(void)
{
    EnemyDoorLoadValues(0x7A, rd16(actor_now));
}

/*
 * @routine C2:629C EnemyCatcherColours
 * WHAT IT DOES: Loads the boss's usual colours.
 * HOW: Colour set $31 plus twice the form into the row kept in $18, then the sound program gets order 1
 * with the number 4.
 * WAITS: no.
 * Entry: nothing. Exit: what the loading of the colours hands back.
 */
u16 EnemyCatcherColours(void)
{
    u16 self = rd16(actor_now);
    u16 row = rd16(actor_palettes + self) & 0x00FF;
    u16 colours = (u16)((u16)(rd16(actor_variant + self) << 1) + 0x0031);
    u16 left = EffectColorsSet(colours, row);

    SoundActorOrderOne(4);
    return left;
}
