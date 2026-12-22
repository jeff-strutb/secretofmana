/* A boss one can see through, and the part that goes with it: moves, colours, blending of layers. */
#include "som.h"

/* Bit 0 of $7E in the record is the boss's other shape, the top bit turns over with each attack. */
enum { OTHER_SHAPE = 0x0001, TURN = 0x8000 };

/* One of a few scripts by chance: `last` is the highest number that may come up. */
static u16 random_script(u32 scripts, u8 last)
{
    u16 pick = ActorRandom(last).a;

    return rd16(scripts + (u16)(pick << 1));
}

/* The script for the direction the character is in. */
static u16 direction_script(u32 scripts, u16 self)
{
    return rd16(scripts + (u16)(rd16(actor_hero_direction + self) << 1));
}

/* Notes the colour sets of palette lines 6 and 7. */
static void note_lines_6_7(u8 sixth, u8 seventh)
{
    wr8(colour_row_palettes + 6, sixth);
    wr8(colour_row_palettes + 7, seventh);
}

/* Makes the actors that bring colour sets into palette lines 6 and 7. */
static void change_lines_6_7(u16 sixth, u16 seventh)
{
    (void)EffectFadeStart(0x0036, sixth, 6);
    (void)EffectFadeStart(0x0036, seventh, 7);
}

/* The next of the four steps of the colour run. */
static void next_colour_step(void)
{
    u16 self = rd16(actor_now);

    inc16(actor_script_place + self);
    wr16(actor_script_place + self, rd16(actor_script_place + self) & 0x0003);
}

/*
 * @routine C2:6DE7 EnemyPhantomStart
 * WHAT IT DOES: Start of the see-through boss: makes the part that goes with it.
 * HOW: The part keeps the boss's record in $B0. $7E is cleared in the part's record, not in the boss's. If no
 * actor is free the maker hands back 9 in place of a record, and the words go to $7E:00B9 and $7E:0087.
 * WAITS: no.
 * Entry: self, the actor's record. Exit: nothing.
 */
void EnemyPhantomStart(u16 self)
{
    u16 part;

    wr16(actor_scratch_1, self);
    part = ActorMake(at_EnemyPhantomPartUpdate, 0x2909).x;
    wr16(actor_owner + part, rd16(actor_scratch_1));
    wr16(actor_mode + part, 0);
}

/*
 * @routine C2:6DFB EnemyPhantomChooseMove
 * WHAT IT DOES: Picks the boss's next move.
 * HOW: In the first shape one time in five a fixed script, else one by the character's direction, from one
 * table within eight steps of 16 and another beyond. In the other shape the top bit of $7E chooses between
 * two tables by direction; where a table holds 0, one of two scripts comes up by chance. With that bit clear
 * one time in five it is a fixed script.
 * WAITS: no.
 * Entry: self, the actor's record. Exit: the address of the move's script.
 */
u16 EnemyPhantomChooseMove(u16 self)
{
    u16 script;

    if (!(rd16(actor_mode + self) & OTHER_SHAPE)) {
        if (ActorRandom(4).a == 0) {
            return VER(0xE85C, 0xE880);
        }
        self = ActorLookAtNearestFour();
        struct r_a16_x16 far = ActorDistanceSteps((u8)rd16(actor_nearest_hero + self));
        return direction_script(far.a < 8 ? phantom_moves_near : phantom_moves_far, far.x);
    }

    self = ActorLookAtNearestFour();
    if (rd16(actor_mode + self) & TURN) {
        script = direction_script(phantom_other_moves_turned, rd16(actor_now));
        return script != 0 ? script : random_script(phantom_spare_moves_turned, 1);
    }
    if (ActorRandom(4).a == 0) {
        return VER(0xE860, 0xE884);
    }
    script = direction_script(phantom_other_moves, rd16(actor_now));
    return script != 0 ? script : random_script(phantom_spare_moves, 1);
}

/*
 * @routine C2:6E82 EnemyPhantomChooseAttack
 * WHAT IT DOES: Picks the boss's next attack.
 * HOW: In the first shape the top bit of $7E turns over each time, and one of nine scripts or one of seven
 * comes up by chance. In the other shape it is a fixed script, or no attack while the top bit is set.
 * WAITS: no.
 * Entry: self, the actor's record. Exit: false and the script's address, or true and the word at $7E for no
 * attack.
 */
struct r_a16_c EnemyPhantomChooseAttack(u16 self)
{
    u16 mode = rd16(actor_mode + self);

    if (!(mode & OTHER_SHAPE)) {
        mode ^= TURN;
        wr16(actor_mode + self, mode);
        if (mode & TURN) {
            return (struct r_a16_c){ random_script(phantom_attacks_turned, 8), false };
        }
        return (struct r_a16_c){ random_script(phantom_attacks, 6), false };
    }
    if (mode & TURN) {
        return (struct r_a16_c){ mode, true };
    }
    return (struct r_a16_c){ VER(0xE894, 0xE8B8), false };
}

/*
 * @routine C2:6EBA EnemyPhantomThirdScript
 * WHAT IT DOES: Finds the script for the shape the boss is in, for the third of the choosing routines.
 * HOW: Bit 0 of $7E chooses between two.
 * The one place that jumps here is itself never called, so nothing comes of it.
 * WAITS: no.
 * Entry: self, the actor's record. Exit: the script's address.
 */
u16 EnemyPhantomThirdScript(u16 self)
{
    return (rd16(actor_mode + self) & 0x0001) == 0 ? VER(0xE84A, 0xE86E) : VER(0xE84C, 0xE870);
}

/*
 * @routine C2:6ECA EnemyPhantomNothing
 * WHAT IT DOES: Nothing: the boss has no routine of its own for this field of its record.
 * HOW: Returns at once.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EnemyPhantomNothing(void)
{
}

/*
 * @routine C2:6ECB EnemyPhantomBlendOn
 * WHAT IT DOES: Makes the second background layer see-through.
 * HOW: Takes the layer off the main screen and puts it on the second one, and lets the colour sum work on the
 * first layer. The game's own copies of the three registers stay as they are.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EnemyPhantomBlendOn(void)
{
    wr8(TM, rd8(map_main_screens) & 0xFD);
    wr8(TS, rd8(actor_screen_y) | 0x02);
    wr8(CGADSUB, rd8(actor_screen_y + 1) | 0x01);
}

/*
 * @routine C2:6EEB EnemyPhantomBlendOff
 * WHAT IT DOES: Puts the layers back as they were before EnemyPhantomBlendOn.
 * HOW: Writes the game's copies of the three registers.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EnemyPhantomBlendOff(void)
{
    wr8(TM, rd8(map_main_screens));
    wr8(TS, rd8(actor_screen_y));
    wr8(CGADSUB, rd8(actor_screen_y + 1));
}

/*
 * @routine C2:6F05 EnemyPhantomColoursAway
 * WHAT IT DOES: Takes the colours of palette lines 6 and 7 away.
 * HOW: Notes colour set 0 for both lines and makes an actor for each that brings it in slowly.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EnemyPhantomColoursAway(void)
{
    note_lines_6_7(0x00, 0x00);
    change_lines_6_7(0x0000, 0x0000);
}

/*
 * @routine C2:6F2E EnemyPhantomColoursOther
 * WHAT IT DOES: Gives the boss the colours of its other shape.
 * HOW: Set $44 into line 13 at once and slowly into line 6, set $3F slowly into line 7. For line 7, set $44
 * is noted at $0346 although $3F is brought in. At last colour run $25 is started.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EnemyPhantomColoursOther(void)
{
    (void)EffectColorsSet(0x0044, 0x000D);
    note_lines_6_7(0x44, 0x44);
    change_lines_6_7(0x0044, 0x003F);
    (void)ActorUnpackToRam(0x0025);
}

/*
 * @routine C2:6F68 EnemyPhantomColoursFirst
 * WHAT IT DOES: Gives the boss the colours of its first shape.
 * HOW: Set $3C into line 13 at once, sets $42 and $3F slowly into lines 6 and 7.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EnemyPhantomColoursFirst(void)
{
    (void)EffectColorsSet(0x003C, 0x000D);
    note_lines_6_7(0x42, 0x3F);
    change_lines_6_7(0x0042, 0x003F);
}

/*
 * @routine C2:6F9C EnemyPhantomPartUpdate
 * WHAT IT DOES: Runs the state of the part that goes with the boss.
 * HOW: The state number ($94) picks one of four routines: start, follow, wait for the boss's end, end.
 * WAITS: no.
 * Entry: self, the actor's record. Exit: true when the part may go.
 */
bool EnemyPhantomPartUpdate(u16 self)
{
    return EnemyPhantomPartStateTable((u16)(rd16(actor_state + self) << 1));
}

/*
 * @routine C2:6FAC EnemyPhantomPartStart
 * WHAT IT DOES: State 0 of the part: brings it into play.
 * HOW: Animation $FA, the colour run at its first step and no animation noted yet ($B4), then the next
 * state's work at once.
 * WAITS: no.
 * Entry: nothing. Exit: false, the part stays.
 */
bool EnemyPhantomPartStart(void)
{
    u16 self = rd16(actor_now);

    inc16(actor_state + self);
    ActorSetAnimation(0x00FA, self);
    wr16(actor_in_use + self, 1);
    wr16(actor_script_place + self, 0);
    wr16(actor_start_routine + self, 0);
    return EnemyPhantomPartFollow();
}

/*
 * @routine C2:6FC3 EnemyPhantomPartFollow
 * WHAT IT DOES: State 1 of the part: stays where the boss is and shows what goes with his pose.
 * HOW: Takes his place, then his animation's partner, then a step of the colours. When he is in state 4 or
 * later the next state follows.
 * WAITS: no.
 * Entry: nothing. Exit: false, the part stays.
 */
bool EnemyPhantomPartFollow(void)
{
    u16 self = rd16(actor_now);
    u16 boss = rd16(actor_owner + self);

    if (rd16(actor_state + boss) >= 4) {
        inc16(actor_state + self);
        return false;
    }
    wr16(actor_map_x + self, rd16(actor_map_x + boss));
    wr16(actor_map_y + self, rd16(actor_map_y + boss));
    self = EnemyPhantomPartPicture(boss);
    EnemyPhantomPartColours(self, boss);
    return false;
}

/*
 * @routine C2:6FE9 EnemyPhantomPartEndWait
 * WHAT IT DOES: State 2 of the part: waits for the last stage of the boss's end.
 * HOW: When he is in state 6 or later it gets animation $133 and goes to the next state.
 * WAITS: no.
 * Entry: nothing. Exit: false, the part stays.
 */
bool EnemyPhantomPartEndWait(void)
{
    u16 self = rd16(actor_now);
    u16 boss = rd16(actor_owner + self);

    if (rd16(actor_state + boss) >= 6) {
        ActorSetAnimation(0x0133, self);
        inc16(actor_state + self);
    }
    return false;
}

/*
 * @routine C2:7001 EnemyPhantomPartEnd
 * WHAT IT DOES: State 3 of the part: it goes.
 * HOW: Hands back true.
 * WAITS: no.
 * Entry: nothing. Exit: true.
 */
bool EnemyPhantomPartEnd(void)
{
    return true;
}

/*
 * @routine C2:7003 EnemyPhantomPartPicture
 * WHAT IT DOES: Gives the part the animation that goes with the boss's pose.
 * HOW: The word at $7A of the boss's record picks it from a table. $B4 of the part keeps the last one, so
 * that an animation is not started again while it runs.
 * WAITS: no.
 * Entry: boss, the boss's record. Exit: the part's record.
 */
u16 EnemyPhantomPartPicture(u16 boss)
{
    u16 animation = rd16(phantom_part_animations + (u16)(rd16(actor_step + boss) << 1));
    u16 self = rd16(actor_now);

    if (animation != rd16(actor_start_routine + self)) {
        wr16(actor_start_routine + self, animation);
        ActorSetAnimation(animation, self);
    }
    return self;
}

/*
 * @routine C2:701A EnemyPhantomPartColours
 * WHAT IT DOES: Every other frame, gives the boss and the part the next colours of their run.
 * HOW: Only in odd frames of the part's count and while the boss has an animation. Animation $133 of the part
 * and the one numbered $FC move only line 13, $FA and $FB move three lines; animations below $FA none.
 * WAITS: no.
 * Entry: self, the part's record; boss, the boss's record. Exit: nothing.
 */
void EnemyPhantomPartColours(u16 self, u16 boss)
{
    enum { FIRST_ANIMATION = 0x00FA };
    u16 animation;

    if (!(rd16(actor_frames + self) & 1) || rd16(actor_animation + boss) == 0) {
        return;
    }
    animation = rd16(actor_animation + self);
    if (animation == 0x0133) {
        EnemyPhantomColourStepBoss();
        return;
    }
    animation = (u16)(animation - FIRST_ANIMATION);
    if (animation & 0x8000) {
        return;
    }
    EnemyPhantomColourStepTable((u16)(animation << 1));
}

/*
 * @routine C2:7041 EnemyPhantomColourStepAll
 * WHAT IT DOES: The next step of the colour run for palette lines 6, 7 and 13.
 * HOW: The step, 0 to 3 in $B2, picks a colour set for each line from three lists of four.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EnemyPhantomColourStepAll(void)
{
    u16 step = rd16(actor_script_place + rd16(actor_now));

    (void)EffectColorsSet(rd16(phantom_colours_line_6 + step) & 0x00FF, 0x0006);
    (void)EffectColorsSet(rd16(phantom_colours_line_7 + step) & 0x00FF, 0x0007);
    (void)EffectColorsSet(rd16(phantom_colours_line_13 + step) & 0x00FF, 0x000D);
    next_colour_step();
}

/*
 * @routine C2:7081 EnemyPhantomColourStepBoss
 * WHAT IT DOES: The next step of the colour run for palette line 13 alone.
 * HOW: The step, 0 to 3 in $B2, picks a colour set from a list of four.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EnemyPhantomColourStepBoss(void)
{
    u16 step = rd16(actor_script_place + rd16(actor_now));

    (void)EffectColorsSet(rd16(phantom_colours_boss + step) & 0x00FF, 0x000D);
    next_colour_step();
}
