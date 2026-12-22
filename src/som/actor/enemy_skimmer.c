/* A boss that floats low over the ground: its start, its moves and attacks, and its picture on the ground. */
#include "som.h"

enum { OWNER_GONE = 6 };

/* One of a few scripts by chance: `last` is the highest number that may come up. */
static struct r_a16_c random_script(u32 scripts, u8 last)
{
    u16 pick = ActorRandom(last).a;

    return (struct r_a16_c){ rd16(scripts + (u16)(pick << 1)), false };
}

/*
 * @routine C2:6501 EnemySkimmerStart
 * WHAT IT DOES: Start of the low floating boss: sets its height and makes the picture on the ground below it.
 * HOW: Height 63. The picture is an actor of its own that keeps the boss's record in $B0; it gets effect $64.
 * $7E is cleared in the picture's record, not in the boss's, although the boss is the one that uses it. If no
 * actor is free the maker hands back 9 in place of a record, and the words go to $7E:00B9 and $7E:0087.
 * WAITS: no.
 * Entry: self, the actor's record. Exit: nothing.
 */
void EnemySkimmerStart(u16 self)
{
    wr16(actor_altitude + self, 0x003F);

    u16 picture = ActorMake(at_EnemySkimmerGroundUpdate, 0xB901).x;
    wr16(actor_owner + picture, rd16(actor_now));
    wr16(actor_mode + picture, 0);
    StatusDoorActorSetKind(0x64, picture);
}

/*
 * @routine C2:6520 EnemySkimmerChooseMove
 * WHAT IT DOES: Picks the boss's next move by how far away the nearest character is and which way he stands.
 * HOW: The distance counts in steps of 16. Below 6 the script comes from one table by direction, from 8 on
 * from another; in between it is always the same one.
 * WAITS: no.
 * Entry: nothing. Exit: the address of the move's script.
 */
u16 EnemySkimmerChooseMove(void)
{
    struct r_x16_y16 look = ActorLookAtNearestEight();
    struct r_a16_x16 far = ActorDistanceSteps((u8)rd16(actor_nearest_hero + look.x));

    if (far.a < 6) {
        return rd16(skimmer_moves_near + (u16)(rd16(actor_hero_direction + far.x) << 1));
    }
    if (far.a < 8) {
        return VER(0xE146, 0xE16A);
    }
    return rd16(skimmer_moves_far + (u16)(rd16(actor_hero_direction + far.x) << 1));
}

/*
 * @routine C2:654B EnemySkimmerChooseAttack
 * WHAT IT DOES: Picks the boss's next attack.
 * HOW: The low byte of $7E is the mode the boss is in, 0 to 4. One time in three, if the top bit of $7E is
 * set, one of five scripts comes up by chance, unless the number drawn is the mode it is in already.
 * Otherwise the mode picks a routine with scripts of its own.
 * WAITS: no.
 * Entry: nothing. Exit: the script's address, and false.
 */
struct r_a16_c EnemySkimmerChooseAttack(void)
{
    u16 self, mode;

    (void)ActorLookAtNearestEight();
    if (ActorRandom(2).a == 0) {
        self = rd16(actor_now);
        if (rd16(actor_mode + self) & 0x8000) {
            wr16(boss_scratch_1, rd16(actor_mode + self) & 0x00FF);
            mode = ActorRandom(4).a;
            if (mode != rd16(boss_scratch_1)) {
                return (struct r_a16_c){ rd16(skimmer_mode_scripts + (u16)(mode << 1)), false };
            }
        }
    }
    self = rd16(actor_now);
    mode = rd16(actor_mode + self) & 0x00FF;
    return EnemySkimmerAttackTable((u16)(mode << 1));
}

/*
 * @routine C2:6593 EnemySkimmerAttackMode0
 * WHAT IT DOES: The attack in mode 0.
 * HOW: One of two scripts by chance.
 * WAITS: no.
 * Entry: nothing. Exit: the script's address, and false.
 */
struct r_a16_c EnemySkimmerAttackMode0(void)
{
    return random_script(skimmer_attacks_0, 1);
}

/*
 * @routine C2:65A1 EnemySkimmerAttackMode1
 * WHAT IT DOES: The attack in mode 1.
 * HOW: One of three scripts by chance.
 * WAITS: no.
 * Entry: nothing. Exit: the script's address, and false.
 */
struct r_a16_c EnemySkimmerAttackMode1(void)
{
    return random_script(skimmer_attacks_1, 2);
}

/*
 * @routine C2:65AF EnemySkimmerAttackMode2
 * WHAT IT DOES: The attack in mode 2.
 * HOW: One of three scripts by chance.
 * WAITS: no.
 * Entry: nothing. Exit: the script's address, and false.
 */
struct r_a16_c EnemySkimmerAttackMode2(void)
{
    return random_script(skimmer_attacks_2, 2);
}

/*
 * @routine C2:65BD EnemySkimmerAttackMode3
 * WHAT IT DOES: The attack in mode 3.
 * HOW: One of three scripts by chance.
 * WAITS: no.
 * Entry: nothing. Exit: the script's address, and false.
 */
struct r_a16_c EnemySkimmerAttackMode3(void)
{
    return random_script(skimmer_attacks_3, 2);
}

/*
 * @routine C2:65CB EnemySkimmerAttackMode4
 * WHAT IT DOES: The attack in mode 4.
 * HOW: One of three scripts by chance.
 * WAITS: no.
 * Entry: nothing. Exit: the script's address, and false.
 */
struct r_a16_c EnemySkimmerAttackMode4(void)
{
    return random_script(skimmer_attacks_4, 2);
}

/*
 * @routine C2:65DC EnemySkimmerNothing
 * WHAT IT DOES: Nothing: the boss has no routine of its own for this field of its record.
 * HOW: Returns at once.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EnemySkimmerNothing(void)
{
}

/*
 * @routine C2:65DD EnemySkimmerPlainColours
 * WHAT IT DOES: Gives the boss its usual colours.
 * HOW: Colour set $38 into line 15 of the palette.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EnemySkimmerPlainColours(void)
{
    (void)EffectColorsSet(0x0038, 0x000F);
}

/*
 * @routine C2:65E7 EnemySkimmerFly
 * WHAT IT DOES: Moves the boss by its speed for one frame.
 * HOW: The common movement that stops at walls and turns the speed round there; 0 asks for the turning.
 * WAITS: no.
 * Entry: self, the actor's record. Exit: nothing.
 */
void EnemySkimmerFly(u16 self)
{
    (void)ActorMoveChoosing(rd16(word_zero), self);
}

/*
 * @routine C2:65ED EnemySkimmerModeColours
 * WHAT IT DOES: Shows the mode the boss is in by its colours, with a sound.
 * HOW: Colour set $78 plus the word at $7E is noted for line 14 and an actor made that brings it in slowly;
 * the sound is $86.
 * WAITS: no.
 * Entry: self, the actor's record. Exit: nothing.
 */
void EnemySkimmerModeColours(u16 self)
{
    enum { MODE_LINE = 0x000E };
    u16 colours = (u16)(rd16(actor_mode + self) + 0x0078);

    wr8(colour_row_palettes + MODE_LINE, (u8)colours);
    (void)EffectFadeStart(0x0020, colours, MODE_LINE);
    SoundActorEffect(0x86, 0x000F);
}

/*
 * @routine C2:6610 EnemySkimmerGroundUpdate
 * WHAT IT DOES: Runs the state of the picture on the ground.
 * HOW: The state number ($94) picks one of two routines: start, follow.
 * WAITS: no.
 * Entry: self, the actor's record. Exit: true when the picture may go.
 */
bool EnemySkimmerGroundUpdate(u16 self)
{
    return EnemySkimmerGroundStateTable((u16)(rd16(actor_state + self) << 1));
}

/*
 * @routine C2:661C EnemySkimmerGroundStart
 * WHAT IT DOES: State 0 of the picture on the ground: brings it into play.
 * HOW: Animation $C7, height 0, next state, and that state's work at once.
 * WAITS: no.
 * Entry: nothing. Exit: true when the picture may go.
 */
bool EnemySkimmerGroundStart(void)
{
    u16 self = rd16(actor_now);

    wr16(actor_in_use + self, 1);
    ActorSetAnimation(0x00C7, self);
    wr16(actor_altitude + self, 0);
    inc16(actor_state + self);
    return EnemySkimmerGroundFollow();
}

/*
 * @routine C2:6630 EnemySkimmerGroundFollow
 * WHAT IT DOES: State 1 of the picture on the ground: stays under the boss and looks as he does.
 * HOW: It strikes whoever stands in it, takes the boss's place, his picture number and the two bits that
 * mirror him, and goes when he is in state 6 or later.
 * WAITS: no.
 * Entry: nothing. Exit: true when the picture may go.
 */
bool EnemySkimmerGroundFollow(void)
{
    enum { MIRRORED = 0x00C0 };
    u16 self, boss, look;

    (void)ActorOwnerHitsHero();
    self = rd16(actor_now);
    boss = rd16(actor_owner + self);
    if (rd16(actor_state + boss) >= OWNER_GONE) {
        return true;
    }
    wr16(actor_scratch_1, rd16(actor_map_x + boss));
    wr16(actor_scratch_2, rd16(actor_map_y + boss));
    wr16(actor_scratch_3, rd16(actor_picture_shift + boss));
    wr16(actor_scratch_4, rd16(actor_look + boss) & MIRRORED);

    self = rd16(actor_now);
    wr16(actor_map_x + self, rd16(actor_scratch_1));
    wr16(actor_map_y + self, rd16(actor_scratch_2));
    look = (u16)(rd16(actor_look + self) & 0xFF3F);
    look |= rd16(actor_scratch_4);
    wr16(actor_look + self, look);
    EnemySkimmerGroundPicture();
    return false;
}

/*
 * @routine C2:6678 EnemySkimmerGroundPicture
 * WHAT IT DOES: Gives the picture on the ground the animation that goes with the boss's own picture.
 * HOW: Looks the low byte of the boss's picture number up in a list of four; its position picks the animation
 * from a second list. With any other picture nothing changes.
 * WAITS: no.
 * Entry: nothing; the picture number at $0299. Exit: nothing.
 */
void EnemySkimmerGroundPicture(void)
{
    enum { PICTURES = 4 };

    for (u8 i = 0; i < PICTURES; i++) {
        u8 picture = rd8(skimmer_ground_pictures + i);

        if (picture == rd8(actor_scratch_3)) {
            u16 animation = rd16(skimmer_ground_animations + i * 2u);

            ActorSetAnimation(animation, rd16(actor_now));
            return;
        }
    }
}
