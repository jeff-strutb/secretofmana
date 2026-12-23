/* actor_defeat.c: the end of a big enemy: it flashes, bursts, is gone, and what follows is started. */
#include "actor/actor_defeat.h"

#include "actor/actor.h"
#include "actor/actor_colours.h"
#include "actor/actor_companions.h"
#include "actor/actor_math.h"
#include "actor/actor_tiles.h"
#include "actor/color_sets.h"
#include "actor/enemy_script.h"
#include "engine/events.h"
#include "menu/actor_death.h"

enum { ORDER_STOP_SHAKING = 0x8A, ORDER_SHAKE = 0x8B };
enum { BLAST_TILES = 0x27, BLAST_COLOURS = 0x48, BEATEN_COLOURS = 0x49, BLAST_SET = 15 };
enum { EVENT_FIGHT_OVER = 0x7F8 };

/*
 * @routine C2:0C11 EnemyStartEvent
 * @routine C2:0C1B EnemyMarkFirstPlayer
 * WHAT IT DOES: Starts an event at the end of a fight, in the place of one that still runs, and first marks all players who have a
 * character.
 */
void EnemyStartEvent(int event)
{
    for (int player = 0; player < COUNT(g.player_hero_bits); player++) {
        if (g.player_hero_bits[player] != 0)
            g.player_hero_bits[player] |= 0x80;
    }
    g.event_state = EVENT_NONE;
    EventStart((u16)event);
}

/*
 * @routine C2:0B14 EnemyDefeatFlash
 * WHAT IT DOES: Starts the end of a beaten big enemy: its colours change, the tiles of the blasts are loaded and the screen
 * begins to shake.
 */
void EnemyDefeatFlash(Actor *a)
{
    a->effect = EFFECT_GATHERS;
    a->boss.frames = 0;
    for (int i = 0; i < COUNT(a->boss.palettes) && a->boss.palettes[i] != 0; i++)
        EffectColorsSet(BEATEN_COLOURS, a->boss.palettes[i]);
    ActorTilesLoad(BLAST_TILES);
    ActorAskForMessage(ORDER_SHAKE, 0);
}

/*
 * @routine C2:0AFD EnemyDefeatBegin
 * WHAT IT DOES: First state of a beaten big enemy: waits until nothing is shown over it any more, then starts its end. One
 * that has routines of its own for its end stays in this state.
 */
bool EnemyDefeatBegin(Actor *a)
{
    if (a->effect != EFFECT_NONE || a->boss.end_routines != NULL)
        return false;
    a->boss.state++;
    EnemyDefeatFlash(a);
    return false;
}

/*
 * @routine C2:0C3C ActorMakeFlashNear
 * WHAT IT DOES: Makes a blast at a random place on the actor: up to 32 dots to either side and up to 64 dots above.
 */
void ActorMakeFlashNear(Actor *a)
{
    enum { FLASH_LOOK = LOOK_STORE_TILES | LOOK_HELPER | LOOK_ANIMATED | 0x0100 | LOOK_OWN_LINE };
    int across = 32 - ActorRandom(64);
    int down = ActorRandom(64) - 64;
    Actor *flash = ActorMake(ActorFlashUpdate, (a->boss.look & LOOK_SCROLLS) | FLASH_LOOK);

    /* Without a free actor the Japanese version wrote the place over the record of the object whose event was started last,
       which is none during this end. */
    if (flash == NULL)
        return;
    set_whole(&flash->boss.place_x, (s16)(whole(a->boss.place_x) + across));
    set_whole(&flash->boss.place_y, (s16)(whole(a->boss.place_y) + down));
}

/*
 * @routine C2:0C33 EnemyDefeatMakeFlash
 * WHAT IT DOES: Makes one blast on a beaten enemy, colours included.
 */
void EnemyDefeatMakeFlash(Actor *a)
{
    EffectColorsSet(BLAST_COLOURS, BLAST_SET);
    ActorMakeFlashNear(a);
}

/*
 * @routine C2:0C89 ActorTurnRowColours
 * WHAT IT DOES: Moves the colours of the actor round by one place: the last of each of its sets becomes the one with number 2.
 */
void ActorTurnRowColours(Actor *a)
{
    for (int i = 0; i < COUNT(a->boss.palettes) && a->boss.palettes[i] != 0; i++)
        EffectColoursTurn(a->boss.palettes[i], 2, SET_COLOURS - 1);
}

/* The end of a boss stops at the frame that has an event, as long as another one runs. */
bool EnemyEndWaits(Actor *a, int event_frame)
{
    if (a->boss.frames != event_frame || g.event_state == EVENT_NONE)
        return false;
    a->boss.frames--;
    return true;
}

/*
 * @routine C2:0B8B EnemyDefeatSparks
 * WHAT IT DOES: Second state of a beaten big enemy: blasts break out all over it, one every fourth frame, while its colours go
 * round. At the 24th frame the fight is settled; after 52 the shadow goes, the screen stops shaking and the next state comes.
 */
bool EnemyDefeatSparks(Actor *a)
{
    enum { EVENT_FRAME = 24 };

    if (EnemyEndWaits(a, EVENT_FRAME))
        return false;
    if (a->boss.frames == EVENT_FRAME) {
        EnemyStartEvent(EVENT_FIGHT_OVER);
        StatusEnemyBeaten(a);
    }
    if (a->boss.frames < 52) {
        if (a->boss.frames % 4 == 0)
            EnemyDefeatMakeFlash(a);
        ActorTurnRowColours(a);
        return false;
    }
    a->boss.shadow_size = 0;
    a->boss.state++;
    a->boss.frames = 0;
    ActorAskForMessage(ORDER_STOP_SHAKING, 0);
    return false;
}

/* The last thing a beaten enemy does: once nothing holds it up, its event is started. True if it is done. */
static bool end_with_event(const Actor *a)
{
    if (((g.player_hero_bits[0] | g.player_hero_bits[1] | g.player_hero_bits[2]) & 0x80) || g.text_status.window_open)
        return false;
    if (a->boss.end_event != 0)
        EnemyStartEvent(a->boss.end_event);
    return true;
}

/* `own`: run when the enemy vanishes, NULL for none. */
static bool vanish(Actor *a, ActorRoutine own)
{
    enum { VANISHES = 8, MAY_END = 128 };

    if (a->boss.frames >= MAY_END)
        return end_with_event(a);
    if (a->boss.frames == VANISHES) {
        if (own != NULL)
            own(a);
        EnemyBurstMake(a);
    }
    ActorTurnRowColours(a);
    return false;
}

/*
 * @routine C2:0B50 EnemyDefeatVanish
 * WHAT IT DOES: Last state of a beaten big enemy: it turns into a burst of dots; then it waits until no player is marked and no
 * window is open, and its event is started.
 */
bool EnemyDefeatVanish(Actor *a)
{
    return vanish(a, NULL);
}

/*
 * @routine C2:0BC9 EnemyDefeatRunOwn
 * @routine C2:0BCE EnemyDefeatVanishOwn
 * WHAT IT DOES: The same for an enemy that may have a routine of its own for the moment it vanishes.
 */
bool EnemyDefeatVanishOwn(Actor *a)
{
    return vanish(a, a->boss.vanish_routine);
}
