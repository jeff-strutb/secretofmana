/* boss_colours.c: actors that do nothing but move colours while a boss is there. */
#include "actor/actor_colours.h"

#include "actor/color_sets.h"

/* The first state of all of them only lasts a frame. */
enum { COLOURS_START, COLOURS_GO, COLOURS_GO_BACK };

static void go_to(Actor *a, u16 state)
{
    a->boss.state = state;
    a->boss.frames = 0;
}

/*
 * @routine C2:415D EnemyShineUpdate
 * @routine C2:4169 EnemyShineStart
 * @routine C2:4173 EnemyShineTurn
 * WHAT IT DOES: Sends the last four colours of set 14 round in a ring, one place each time its frames have counted 1.
 */
bool EnemyShineUpdate(Actor *a)
{
    enum { SHINE_SET = 14 };

    if (a->boss.state == COLOURS_START) {
        go_to(a, COLOURS_GO);
    } else if (a->boss.frames == 1) {
        EffectColoursTurn(SHINE_SET, 12, 15);
        a->boss.frames = 0;
    }
    return false;
}

/* The last colour of set 13 goes to and fro between those of two lists, six frames after each change in three steps. */
static bool pulse(Actor *a, int forth, int back)
{
    enum { FADE_SET = 13, FADE_COLOUR = 15, FADE_LENGTH = 3, PAUSE = 6 };

    if (a->boss.state == COLOURS_START) {
        go_to(a, COLOURS_GO);
    } else if (a->boss.frames == PAUSE) {
        bool goes_back = a->boss.state == COLOURS_GO_BACK;

        EffectFadeColourStart(FADE_LENGTH, goes_back ? back : forth, FADE_SET, FADE_COLOUR);
        go_to(a, goes_back ? COLOURS_GO : COLOURS_GO_BACK);
    }
    return false;
}

/*
 * @routine C2:41A0 EnemyPulseUpdate
 * @routine C2:41AE EnemyPulseStart
 * @routine C2:41B8 EnemyPulseForth
 * @routine C2:41D8 EnemyPulseBack
 * WHAT IT DOES: Runs the actor that makes one colour go to and fro.
 */
bool EnemyPulseUpdate(Actor *a)
{
    return pulse(a, 0x15, 0x12);
}

/*
 * @routine_jp C2:41CC EnemyPulseSecondUpdate
 * @routine_jp C2:41DA EnemyPulseSecondStart
 * @routine_jp C2:41E4 EnemyPulseSecondForth
 * @routine_jp C2:4204 EnemyPulseSecondBack
 * WHAT IT DOES: The same for another boss, between other lists of colours.
 */
bool EnemyPulseOtherUpdate(Actor *a)
{
    return pulse(a, 0x19, 0x16);
}
