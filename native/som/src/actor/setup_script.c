/* setup_script.c: the setup scripts: what a boss's fight, or a map, needs before it starts. */
#include "actor/setup_script.h"

#include <stdio.h>
#include <stdlib.h>

#include "actor/actor.h"
#include "actor/actor_tiles.h"
#include "actor/color_sets.h"
#include "actor/enemy_script.h"
#include "actor/flyer.h"
#include "actor/routines.h"
#include "actor/setup_actor.h"
#include "audio/orders.h"

static _Noreturn void stop(const char *what, int number)
{
    fprintf(stderr, "setup scripts: that of the big enemy 0x%02X (0: that of every map) has the %s %d, which does not exist\n",
            g.setup_enemy, what, number);
    exit(EXIT_FAILURE);
}

/*
 * @routine C2:225B ActorSetupPutWord
 * WHAT IT DOES: Sets a value of the fight.
 */
static void put_value(int which, u16 value)
{
    switch (which) {
    case SETUP_VARIANT:
        g.setup_variant = value;
        return;
    case SETUP_TILE_SLOTS:
        g.tile_slot_start_table = data_at(SET_TILE_SLOT_STARTS, value);
        return;
    case SETUP_LEAP_PULL_PART:
        g.leap_pull = (s32)(((u32)g.leap_pull & 0xFFFF0000) | value);
        return;
    case SETUP_LEAP_PULL_DOTS:
        set_whole(&g.leap_pull, (s16)value);
        return;
    }
    stop("value", which);
}

/*
 * @routine C2:8F20 ActorSetupFightPicture
 * WHAT IT DOES: The flying boss's picture on the turning layer, from the front or from the side.
 */
static void ActorSetupFightPicture(void)
{
    enum { FROM_FRONT = 0x18, FROM_SIDE = 0x19 };

    ActorTilesLoad(flyer_own(&g.actors[HEROES])->from_front ? FROM_FRONT : FROM_SIDE);
}

/* An actor just made, NULL when none was free: then nobody comes. The scripts run when all are. */
static void place(Actor *a)
{
    if (a != NULL)
        ActorPlaceFromMap(a);
}

/*
 * @routine C2:21D2 ActorSetupCommand
 * @routine C2:2218 ActorSetupColors
 * @routine C2:222A ActorSetupNothingFirst
 * @routine C2:222B ActorSetupActor
 * @routine C2:223C ActorSetupNothingSecond
 * @routine C2:223D ActorSetupClearActors
 * @routine C2:2240 ActorSetupMusic
 * @routine C2:2249 ActorSetupPictureToRam
 * @routine C2:2252 ActorSetupPictureToVram
 * @routine C2:226C ActorSetupSkipFirst
 * @routine C2:2275 ActorSetupSkipSecond
 * @routine C2:227E ActorSetupPlacedActor
 * @routine C2:23DA ActorSetupBoss
 * @routine C2:23E7 ActorSetupTurnPicture
 * @routine C2:2459 ActorSetupCall
 * @routine C2:245D ActorSetupJump
 * @routine C2:2464 ActorSetupTwicePackedPicture
 * @routine C2:246D ActorSetupTwicePackedTurnPicture
 * @routine C2:272C ActorSetupEmpty
 * WHAT IT DOES: Runs one command of a setup script and hands back how many operands it has.
 */
static int run_command(int command, const u16le *operands)
{
    if (command <= SETUP_COLOURS) {
        EffectColorsSet(operands[0], operands[1]);
        return 2;
    }
    if (command >= SETUP_PICTURE - 8 && command <= SETUP_LAYER_PICTURE) {
        ActorTilesLoad(operands[0]);
        return 1;
    }
    switch (command) {
    case SETUP_NOTHING:
    case SETUP_NOTHING + 1:
    case SETUP_NOTHING + 3:
    case SETUP_NOTHING + 4:
        return 0;
    case SETUP_ACTOR:
        ActorMake(actor_test(data_routine_name(operands[1])), operands[0]);
        return 2;
    case SETUP_CLEAR_ACTORS:
        ActorClearMemory();
        return 0;
    case SETUP_MUSIC:
        SoundPlaySong((u8)operands[0], 0, 4, 0, 15);
        return 1;
    case SETUP_VALUE:
        put_value(operands[0], operands[1]);
        return 2;
    case SETUP_PASS_OVER:
    case SETUP_PASS_OVER + 1:
        return 1;
    case SETUP_PLACED_ACTOR:
        place(ActorMake(actor_test(data_routine_name(operands[1])), operands[0]));
        return 2;
    case SETUP_BLANK_LAYER:
        ActorSetupBlankLayer();
        return 0;
    case SETUP_CLEAR_RECORDS:
        ActorSetupClearRecords();
        return 0;
    case SETUP_BOSS:
        place(EnemyMakeFromDescription(operands[0]));
        return 1;
    case SETUP_CLEAR_TURN_LAYER:
        ActorSetupClearTurnLayer();
        return 0;
    case SETUP_FIGHT_PICTURE:
        ActorSetupFightPicture();
        return 0;
    case SETUP_TURN_PICTURE:
    case SETUP_TWICE_PACKED_PICTURE:
    case SETUP_TWICE_PACKED_TURN_PICTURE:
        ActorTilesLoad(operands[0]);
        return 1;
    }
    stop("command", command);
}

/*
 * @routine C2:21B7 ActorSetupRun
 * WHAT IT DOES: Runs a setup script from its first command to its end.
 */
void ActorSetupRun(const u8 *script)
{
    while (*script != SETUP_END)
        script += 1 + run_command(*script, (const u16le *)(script + 1)) * (int)sizeof(u16);
}
