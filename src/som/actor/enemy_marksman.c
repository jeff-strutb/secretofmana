/* A boss that lines up with a character and shoots along his row: moves, attacks, shooting, its end. */
#include "som.h"

enum { HERO_RECORDS = 0xE000, ROW = 0x0020, TURNED = 0x0040 };

/* Where a character's record of $200 bytes stands. */
static u16 hero_record(u16 hero)
{
    u16 swapped = (u16)(hero << 8 | hero >> 8);

    return (u16)((u16)(swapped << 1) + HERO_RECORDS);
}

/* Whether the boss is on the character's line or up to 31 dots below it. */
static bool in_row(u16 self, u16 hero)
{
    u16 below = rd16(actor_map_y + self);

    below = (u16)(below - rd16(hero_y + hero));
    return !(below & 0x8000) && below < ROW;
}

/* Whether the character is to the right of the boss. */
static bool hero_is_right(u16 self, u16 hero)
{
    u16 here = rd16(actor_map_x + self);

    return here < rd16(hero_x + hero);
}

static struct r_a16_c script(u16 address)
{
    return (struct r_a16_c){ address, false };
}

/* One of a few scripts by chance: `last` is the highest number that may come up. */
static struct r_a16_c random_script(u32 scripts, u8 last)
{
    u16 pick = ActorRandom(last).a;

    return script(rd16(scripts + (u16)(pick << 1)));
}

/* Worn down to half of its hit points or less, one of two scripts by chance, else the first of them. */
static struct r_a16_c worn_down_script(u32 scripts)
{
    if (ActorOwnLoss().a >= 2) {
        return random_script(scripts, 1);
    }
    return script(rd16(scripts));
}

/*
 * @routine C2:70B3 EnemyMarksmanStart
 * WHAT IT DOES: Start of the boss that shoots along a row.
 * HOW: Height 32. The third variant has $4C cleared, the word that names the states of its own for its end,
 * so it ends as other enemies do.
 * WAITS: no.
 * Entry: self, the actor's record. Exit: nothing.
 */
void EnemyMarksmanStart(u16 self)
{
    wr16(actor_altitude + self, 0x0020);
    if (rd16(actor_variant + self) == 2) {
        wr16(actor_end_routines + self, 0);
    }
}

/*
 * @routine C2:70C5 EnemyMarksmanChooseMove
 * WHAT IT DOES: Picks the boss's next move by where the character nearest to its row is.
 * HOW: Four scripts: the character left or right of it, on its row or not. On the row means that the boss is
 * on his line or up to 31 dots below.
 * WAITS: no.
 * Entry: self, the actor's record. Exit: the address of the move's script.
 */
u16 EnemyMarksmanChooseMove(u16 self)
{
    u16 hero, across, below;
    bool on_row;

    self = EnemyMarksmanFindRow(self);
    hero = hero_record(rd16(actor_nearest_hero + self));
    wr16(actor_scratch_2, rd16(hero_y + hero));
    across = rd16(hero_x + hero);
    wr16(actor_scratch_1, across);
    across = (u16)(across - rd16(actor_map_x + self));

    below = rd16(actor_map_y + self);
    below = (u16)(below - rd16(actor_scratch_2));
    wr16(actor_scratch_3, below);
    on_row = !(below & 0x8000) && below < ROW;
    if (across & 0x8000) {
        return on_row ? VER(0xEB6F, 0xEB93) : VER(0xEB73, 0xEB97);
    }
    return on_row ? VER(0xEB6D, 0xEB91) : VER(0xEB71, 0xEB95);
}

/*
 * @routine C2:7110 EnemyMarksmanChooseAttack
 * WHAT IT DOES: Picks the boss's next attack.
 * HOW: Finds the character nearest to its row; the variant in the record ($42) picks one of three routines.
 * WAITS: no.
 * Entry: self, the actor's record. Exit: the script's address, and false.
 */
struct r_a16_c EnemyMarksmanChooseAttack(u16 self)
{
    u16 hero;

    self = EnemyMarksmanFindRow(self);
    hero = hero_record(rd16(actor_nearest_hero + self));
    wr16(actor_scratch_1, hero);
    return EnemyMarksmanAttackTable((u16)(rd16(actor_variant + self) << 1), hero);
}

/*
 * @routine C2:712D EnemyMarksmanAttackFirst
 * WHAT IT DOES: The first variant's attack.
 * HOW: On the character's row the script for his side. Off the row, the script for his side from another
 * pair, or a fixed one while the byte at $1B0 of the record is 0.
 * WAITS: no.
 * Entry: hero, the character's record. Exit: the script's address, and false.
 */
struct r_a16_c EnemyMarksmanAttackFirst(u16 hero)
{
    u16 self = rd16(actor_now);

    if (in_row(self, hero)) {
        return script(rd16(hero_is_right(self, hero) ? marksman_attacks_first : (marksman_attacks_first + 2)));
    }
    if ((rd16(actor_magic_marks + self) & 0x00FF) == 0) {
        return script(VER(0xEB99, 0xEBBD));
    }
    return script(rd16(hero_is_right(self, hero) ? (marksman_attacks_first + 4) : (marksman_attacks_first + 6)));
}

/*
 * @routine C2:7172 EnemyMarksmanAttackSecond
 * WHAT IT DOES: The second variant's attack.
 * HOW: On the character's row one of three scripts for his side by chance. Off the row a fixed one while the
 * byte at $1B0 of the record is 0; else, by his side, the first of two, or either of them by chance once the
 * boss is down to half of its hit points or less.
 * WAITS: no.
 * Entry: hero, the character's record. Exit: the script's address, and false.
 */
struct r_a16_c EnemyMarksmanAttackSecond(u16 hero)
{
    u16 self = rd16(actor_now);

    if (in_row(self, hero)) {
        return random_script(hero_is_right(self, hero) ? marksman_right_second : marksman_left_second, 2);
    }
    if ((rd16(actor_magic_marks + self) & 0x00FF) == 0) {
        return script(VER(0xEB99, 0xEBBD));
    }
    return worn_down_script(hero_is_right(self, hero) ? marksman_off_right_second : marksman_off_left_second);
}

/*
 * @routine C2:71F3 EnemyMarksmanAttackThird
 * WHAT IT DOES: The third variant's attack.
 * HOW: On the character's row one of two scripts for his side by chance. Off the row a fixed one while bit 6
 * of the byte at $1B1 is clear, another while the byte at $1B0 is 0; else a script by his side and by whether
 * the boss is down to half of its hit points or less.
 * WAITS: no.
 * Entry: hero, the character's record. Exit: the script's address, and false.
 */
struct r_a16_c EnemyMarksmanAttackThird(u16 hero)
{
    u16 self = rd16(actor_now);

    if (in_row(self, hero)) {
        return random_script(hero_is_right(self, hero) ? marksman_right_third : marksman_left_third, 1);
    }
    if (!(rd16(actor_shield_marks + self) & 0x0040)) {
        return script(VER(0xEB9B, 0xEBBF));
    }
    if ((rd16(actor_magic_marks + self) & 0x00FF) == 0) {
        return script(VER(0xEB99, 0xEBBD));
    }
    if (hero_is_right(self, hero)) {
        return script(rd16(ActorOwnLoss().a >= 2 ? (marksman_off_right_third + 2) : marksman_off_right_third));
    }
    return script(rd16(ActorOwnLoss().a >= 2 ? (marksman_off_left_third + 2) : marksman_off_left_third));
}

/*
 * @routine C2:7272 EnemyMarksmanNothing
 * WHAT IT DOES: Nothing: the boss has no routine of its own for this field of its record.
 * HOW: Returns at once.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EnemyMarksmanNothing(void)
{
}

/*
 * @routine C2:7273 EnemyMarksmanShotColours
 * WHAT IT DOES: Loads the colours of the shot.
 * HOW: Colour set $58 into line 15 of the palette.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EnemyMarksmanShotColours(void)
{
    (void)EffectColorsSet(0x0058, 0x000F);
}

/*
 * @routine C2:727D EnemyMarksmanEndStart
 * WHAT IT DOES: First state of the boss's end: waits until the boss is free, then starts the end.
 * HOW: While the byte at $60 of the record is not 0 nothing happens. Then the next state, animation $10A,
 * mirrored if $7E is set, the first of the colour lines in $18 to $1A replaced by the second and the other
 * two cleared, and the common start of a boss's end.
 * WAITS: no.
 * Entry: nothing. Exit: false, the boss stays.
 */
bool EnemyMarksmanEndStart(void)
{
    u16 self = rd16(actor_now);
    u16 look;

    if ((rd16(actor_effect + self) & 0x00FF) != 0) {
        return false;
    }
    inc16(actor_state + self);
    ActorSetAnimation(0x010A, self);
    if (rd16(actor_mode + self) == 0) {
        wr16(actor_look + self, rd16(actor_look + self) & 0xFB3F);
    } else {
        look = (u16)(rd16(actor_look + self) & 0xFB3F);
        wr16(actor_look + self, look | TURNED);
    }
    wr8(actor_palettes + self, rd8(actor_palettes + 1 + self));
    wr8(actor_palettes + 1 + self, 0);
    wr8(actor_palettes + 2 + self, 0);
    (void)EnemyDefeatFlash(self);
    return false;
}

/*
 * @routine C2:72C1 EnemyMarksmanEndBursts
 * WHAT IT DOES: Second state of the boss's end: 48 frames of bursts while its colours run.
 * HOW: A burst every fourth frame and a step of the colours in each. In frame 24 event $7F8 is started and
 * the boss's effect stopped. After 48 frames the picture is taken away, the next state follows and request
 * $8A00 is made. The American version starts the event through a routine that prepares it first.
 * WAITS: no.
 * Entry: nothing. Exit: false, the boss stays.
 */
bool EnemyMarksmanEndBursts(void)
{
    enum { EVENT_FRAME = 0x0018, LAST_FRAME = 0x0030, END_EVENT = 0x07F8 };
    u16 self = rd16(actor_now);
    u16 frame = rd16(actor_frames + self);

    if (frame == EVENT_FRAME) {
#if JP
        (void)EventDoorStart(END_EVENT, 0);
#else
        EnemyStartEvent(END_EVENT);
#endif
        StatusDoorActorEnd(rd16(actor_now));
        self = rd16(actor_now);
        frame = rd16(actor_frames + self);
    }
    if (frame < LAST_FRAME) {
        if ((frame & 3) == 0) {
            ActorMakeFlashNear();
        }
        ActorTurnRowColours();
        return false;
    }
    wr16(actor_shadow_size + self, 0);
    inc16(actor_state + self);
    wr16(actor_frames + self, 0);
    (void)ActorAskForMessage(0x8A00);
    return false;
}

/*
 * @routine C2:72FF EnemyMarksmanEndLast
 * WHAT IT DOES: Last state of the boss's end: the one all bosses share.
 * HOW: Calls it.
 * WAITS: no.
 * Entry: nothing. Exit: true when the boss may go.
 */
bool EnemyMarksmanEndLast(void)
{
    return EnemyDefeatVanishOwn();
}

/*
 * @routine C2:7303 EnemyMarksmanFindRow
 * WHAT IT DOES: Finds the character whose line is nearest to the boss's.
 * HOW: Goes through the three characters, leaves out those not in play and those with the top condition bit,
 * and keeps the smallest distance up or down. With nobody left the answer is character 0.
 * WAITS: no.
 * Entry: self, the actor's record. Exit: the record, with the character's number in $A9.
 */
u16 EnemyMarksmanFindRow(u16 self)
{
    wr16(actor_scratch_1, rd16(actor_map_y + self));
    wr16(actor_scratch_2, 0x07FF);
    wr16(actor_scratch_3, 0);
    for (u16 number = 0; number < 3; number++) {
        u16 hero = hero_record(number);
        u16 apart;

        if ((rd16(actor_in_use + hero) & 0x00FF) != 1 || (rd16(actor_conditions + hero) & 0x8000)) {
            continue;
        }
        apart = rd16(hero_y + hero);
        apart = (u16)(apart - rd16(actor_scratch_1));
        if (apart & 0x8000) {
            apart = (u16)((apart ^ rd16(word_ones)) + 1);
        }
        if (apart < rd16(actor_scratch_2)) {
            wr16(actor_scratch_2, apart);
            wr16(actor_scratch_3, number);
        }
    }
    self = rd16(actor_now);
    wr16(actor_nearest_hero + self, rd16(actor_scratch_3));
    return self;
}

/*
 * @routine C2:734B EnemyMarksmanGoToRow
 * WHAT IT DOES: Moves the boss up or down until it is on the character's row.
 * HOW: Two dots a frame with the common movement; the speed down is cleared again after each step.
 * WAITS: no.
 * Entry: nothing. Exit: true once it is on the row.
 */
bool EnemyMarksmanGoToRow(void)
{
    u16 self = rd16(actor_now);
    u16 hero = hero_record(rd16(actor_nearest_hero + self));
    u16 way;

    if (in_row(self, hero)) {
        return true;
    }
    way = rd16(hero_y + hero);
    way = (u16)(way - rd16(actor_map_y + self));
    wr16(actor_speed_y + self, way & 0x8000 ? 0xFFFE : 0x0002);
    self = ActorMoveChoosing(rd16(word_zero), self);
    wr16(actor_speed_y + self, 0);
    return false;
}

/*
 * @routine C2:7388 EnemyMarksmanIsNear
 * WHAT IT DOES: Tells whether the character is less than 64 dots away to the left or right.
 * HOW: Takes the difference without its sign.
 * WAITS: no.
 * Entry: self, the actor's record. Exit: true when he is near.
 */
bool EnemyMarksmanIsNear(u16 self)
{
    u16 hero = hero_record(rd16(actor_nearest_hero + self));
    u16 apart = rd16(hero_x + hero);

    apart = (u16)(apart - rd16(actor_map_x + self));
    if (apart & 0x8000) {
        apart = (u16)((apart ^ rd16(word_ones)) + 1);
    }
    return apart < 0x0040;
}

/*
 * @routine C2:73A7 EnemyMarksmanFly
 * WHAT IT DOES: Moves the boss by its speed for one frame.
 * HOW: The common movement that stops at walls and turns the speed round there; 0 asks for the turning.
 * WAITS: no.
 * Entry: self, the actor's record. Exit: nothing.
 */
void EnemyMarksmanFly(u16 self)
{
    (void)ActorMoveChoosing(rd16(word_zero), self);
}

/*
 * @routine C2:73AD EnemyMarksmanWaveStart
 * WHAT IT DOES: Prepares the flight in waves.
 * HOW: The present line becomes the middle of the wave, the angle 0.
 * WAITS: no.
 * Entry: self, the actor's record. Exit: nothing.
 */
void EnemyMarksmanWaveStart(u16 self)
{
    wr16(boss_own_word_2, rd16(actor_map_y + self));
    wr16(boss_own_word_1, 0);
}

/*
 * @routine C2:73B7 EnemyMarksmanWaveFly
 * WHAT IT DOES: One frame of the flight in waves, up to 32 dots above and below the middle line.
 * HOW: The sine of the angle times 32 gives the line the boss is to be on; the way there becomes its speed
 * down, and the common movement runs. The angle goes on by 32 of 1024.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EnemyMarksmanWaveFly(void)
{
    u16 self, line;

    wr16(multiply_a, ActorSine(rd16(boss_own_word_1)).a);
    wr16(multiply_b, 0x0020);
    ActorMultiplySignedWords();
    self = rd16(actor_now);
    line = rd16(product_low + 1);
    line = (u16)(line + rd16(boss_own_word_2));
    wr16(actor_speed_y + self, (u16)(line - rd16(actor_map_y + self)));
    (void)ActorMoveChoosing(rd16(word_zero), self);
    wr16(boss_own_word_1, (u16)(rd16(boss_own_word_1) + 0x0020));
}

/*
 * @routine C2:73E6 EnemyMarksmanShoot
 * WHAT IT DOES: Sends out a shot on the side the boss looks to.
 * HOW: The shot is an actor of its own, 30 dots before the boss and 40 above, with speed 4 across and 4 up;
 * with the boss mirrored both numbers across change their sign. It is told the character's number ($A9) and
 * the boss's record ($B0). With no actor free there is no shot, and its colours are not loaded.
 * WAITS: no.
 * Entry: self, the actor's record. Exit: nothing.
 */
void EnemyMarksmanShoot(u16 self)
{
    u16 value;

    wr16(actor_scratch_1, rd16(actor_map_x + self));
    wr16(actor_scratch_2, rd16(actor_map_y + self));
    wr16(actor_scratch_5, rd16(actor_nearest_hero + self));
    wr16(actor_scratch_6, self);
    wr16(actor_scratch_3, 0x001E);
    wr16(actor_scratch_7, 0x0004);
    wr16(actor_scratch_8, 0xFFFC);
    if (rd16(actor_look + self) & TURNED) {
        value = rd16(actor_scratch_3);
        value ^= rd16(word_ones);
        wr16(actor_scratch_3, (u16)(value + 1));
        value = rd16(actor_scratch_7);
        value ^= rd16(word_ones);
        wr16(actor_scratch_7, (u16)(value + 1));
    }
    wr16(actor_scratch_4, 0xFFD8);

    struct r_x16_c shot = ActorMake(at_EnemyMarksmanShotUpdate, 0xB801);
    if (shot.c) {
        return;
    }
    value = rd16(actor_scratch_1);
    wr16(actor_map_x + shot.x, (u16)(value + rd16(actor_scratch_3)));
    value = rd16(actor_scratch_2);
    wr16(actor_map_y + shot.x, (u16)(value + rd16(actor_scratch_4)));
    wr16(actor_nearest_hero + shot.x, rd16(actor_scratch_5));
    wr16(actor_speed_x + shot.x, rd16(actor_scratch_7));
    wr16(actor_speed_y + shot.x, rd16(actor_scratch_8));
    wr16(actor_owner + shot.x, rd16(actor_scratch_6));
    EnemyMarksmanShotColours();
}
