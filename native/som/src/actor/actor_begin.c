/* actor_begin.c: setting up the big enemies: at the start, for a map that has some, and one new actor. */
#include "actor/actor.h"

#include <string.h>

#include "actor/actor_companions.h"
#include "actor/actor_drawing.h"
#include "actor/actor_math.h"
#include "actor/actor_tiles.h"
#include "actor/actor_vblank.h"
#include "actor/color_sets.h"
#include "actor/setup_script.h"
#include "data/data.h"
#include "engine/event_flags.h"
#include "menu/status_random.h"
#include "menu/tile_store_send.h"

enum {
    FIRST_BIG_ENEMY = 0x57,     /* kinds in the map's list from here to 0x7F are big enemies */
    PAST_BIG_ENEMIES = 0x80,
    SCRIPTS_FROM = 0x54,        /* the tables of setup scripts begin with this kind */
    HELPERS = 3                 /* of the nine records, those from here on are for LOOK_HELPER */
};

static bool is_big_enemy(u8 kind) { return kind >= FIRST_BIG_ENEMY && kind < PAST_BIG_ENEMIES; }

static void run_setup_script(const u16le *scripts, int entry)
{
    ActorSetupRun(data_at(SET_SETUP_SCRIPTS, scripts[entry]));
}

/*
 * @routine C2:001B ActorResetAll
 * WHAT IT DOES: Puts the big enemies' variables in order when a map is started: the random numbers get going, and the
 * fighting's variables are cleared.
 */
void ActorResetAll(u16 seed)
{
    ActorRandomStart((u8)seed);
    StatusVariablesClear(seed);
}

/*
 * @routine C2:0040 ActorSetupBigEnemies
 * WHAT IT DOES: Sets up the big enemies of a map: pictures, colours and actors.
 * HOW: Runs the script that clears everything, clears what a big enemy leaves, marks the 16 rows of colours as free, then
 * goes through the map's list, which ends at kind 0. Who is there by the story's flags has the script for his kind run.
 */
void ActorSetupBigEnemies(void)
{
    run_setup_script(data.setup_scripts, SETUP_FIRST);
    ActorLayerForget();
    ActorBlankForget();
    g.spell_caster = NULL;
    g.actor_messages_off = false;
    memset(&g.turn, 0, sizeof g.turn);
    g.setup_enemies_before = 0;
    g.big_enemy_brought_back = false;
    memset(g.colour_row_palettes, 0, sizeof g.colour_row_palettes);

    for (const Place *place = g.places; place < &g.places[PLACES] && place->kind != 0; place++) {
        g.setup_enemy_place = place;
        if (!is_big_enemy(place->kind) || !EventFlagInRange(place))
            continue;
        g.setup_enemy = place->kind;
        run_setup_script(data.big_enemy_setup_scripts, place->kind - SCRIPTS_FROM);
        g.setup_enemies_before++;
    }
}

/*
 * @routine C2:01E3 ActorReloadColours
 * WHAT IT DOES: Loads the colours of all rows in use again.
 */
static void reload_colours(void)
{
    for (int row = 0; row < COUNT(g.colour_row_palettes); row++)
        if (g.colour_row_palettes[row] != 0)
            EffectColorsSet(g.colour_row_palettes[row], row);
}

/*
 * @routine C2:019E ActorReloadBigEnemy
 * WHAT IT DOES: Brings back the pictures and colours of the big enemy set up last, after another screen was shown.
 * HOW: Runs the enemy's script from the second table and loads the colours once more. The actor that sets up the text's
 * place has done its work: it is not shown any more.
 */
void ActorReloadBigEnemy(void)
{
    enum { FIFTH = 7, SIXTH = 8 };

    g.big_enemy_brought_back = true;
    run_setup_script(data.big_enemy_reload_scripts, g.setup_enemy - SCRIPTS_FROM);
    reload_colours();
    for (int i = FIFTH; i <= SIXTH; i++) {
        if (g.actors[i].boss.routine == ActorHelperFarUpdate) {
            g.actors[i].state = 0;
            g.actors[i].effect_done = 0;
        }
    }
    SpriteStoreSendAgain();
}

/*
 * @routine C2:0396 ActorMarkGone
 * WHAT IT DOES: Has the big enemies among the first three send the tiles of the number over their heads anew.
 */
void ActorMarkGone(void)
{
    for (int i = HEROES; i < HEROES + ENEMIES; i++)
        if (g.actors[i].effect == EFFECT_NUMBER && is_big_enemy(g.actors[i].kind))
            g.actors[i].effect_tiles_new = true;
}

/*
 * @routine C2:0CEA ActorClearMemory
 * WHAT IT DOES: Clears the actors behind the heroes, the sprites, and what is noted about those actors, their tiles and
 * the layer one is drawn on. What the original keeps apart from their records stays: missiles, lists of sprites and tiles.
 * HOW: The state of the screen's flicker and the count of a colour's end lie among the bytes that the original cleared, and
 * go with them.
 */
void ActorClearMemory(void)
{
    for (int i = HEROES; i < ACTORS; i++) {
        Actor *a = &g.actors[i];
        Actor before = *a;

        *a = (Actor){ .shot_shape = before.shot_shape };
        memcpy(a->missiles, before.missiles, sizeof a->missiles);
        memcpy(a->body_tiles, before.body_tiles, sizeof a->body_tiles);
        memcpy(a->held_tiles, before.held_tiles, sizeof a->held_tiles);
        a->boss.pieces = before.boss.pieces;
        a->few_colours_at = g.sprite_palettes;      /* 0 in the original: a number or a spell on it has its colours there */
    }
    memset(g.sprites, 0, sizeof g.sprites);
    memset(g.actor_taken, 0, sizeof g.actor_taken);
    ActorSlotsForget();
    ActorLayerForget();
    g.setup_enemy = 0;
    g.setup_enemies_before = 0;
    g.setup_enemy_place = NULL;
    g.actor_layer_x = 0;
    g.actor_layer_y = 0;
    g.actor_layer_shift_x = 0;
    g.actor_layer_shift_y = 0;
    g.actor_layer_screen_y = 0;
    g.actor_layer_scroll_x = 0;
    g.leap_pull = 0;
    g.flicker_step = 0;
    g.colour_end_count = 0;
}

/*
 * @routine C2:0D53 ActorMake
 * WHAT IT DOES: Makes a new actor in the first free of the nine records.
 * HOW: The first three are for enemies, and helpers look from the fourth on. What is not set here is as the one before
 * left it, its palettes too: the original means to clear those, and clears something else.
 */
Actor *ActorMake(ActorTest routine, u16 look)
{
    int number = look & LOOK_HELPER ? HELPERS : 0;
    Actor *a;

    while (number < COUNT(g.actor_taken) && g.actor_taken[number])
        number++;
    if (number == COUNT(g.actor_taken))
        return NULL;
    g.actor_taken[number] = true;
    a = &g.actors[HEROES + number];
    a->hit_by = 0;
    a->has_hit = 0;
    a->boss.look = look;
    a->boss.routine = routine;
    a->boss.state = 0;
    a->boss.frames = 0;
    a->boss.rested = 0;
    a->boss.move_routine = NULL;
    a->boss.flags = 0;
    a->boss.burst_offset = 0;
    a->boss.tile_and_palette = 0;
    a->boss.picture_shift_x = 0;
    a->boss.picture_shift_y = 0;
    return a;
}
