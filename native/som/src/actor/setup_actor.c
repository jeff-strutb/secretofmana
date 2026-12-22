/* setup_actor.c: what the setup scripts do in one go: placing a new actor, its colours, and clearing screen and records. */
#include "actor/setup_actor.h"

#include <string.h>

#include "actor/actor_drawing.h"
#include "actor/actor_move.h"
#include "actor/actor_tiles.h"
#include "actor/boss_scripts.h"
#include "actor/color_sets.h"
#include "engine/objects.h"
#include "menu/record_setup.h"

/*
 * @routine C2:2309 ActorLoadColors
 * WHAT IT DOES: Loads the sets of colours a new enemy needs and notes in its record which they are. With several big enemies
 * on a map each has its sets one behind those of the one before.
 */
static void load_colours(Actor *a, int kind)
{
    enum { FIRST_KIND = 0x54, LIST_END = 0xFF };
    const u8 *list = data_at(SET_ENEMY_COLOUR_SETS, data.enemy_color_lists[kind - FIRST_KIND]);

    a->boss.tile_and_palette = g.setup_enemies_before;
    for (int i = 0; list[2 * i] != LIST_END; i++) {
        a->boss.palettes[i] = (u8)(list[2 * i] + g.setup_enemies_before);
        EffectColorsSet(list[2 * i + 1], a->boss.palettes[i]);
    }
}

/*
 * @routine C2:2293 ActorPlaceFromMap
 * WHAT IT DOES: Makes a new actor ready: its place from the map's list, no movement, its enemy's values and its colours.
 */
void ActorPlaceFromMap(Actor *a)
{
    enum { DOTS_A_TILE = 16 };

    a->boss.place_x = 0;
    a->boss.place_y = 0;
    set_whole(&a->boss.place_x, g.setup_enemy_place->tile_x * DOTS_A_TILE);
    set_whole(&a->boss.place_y, g.setup_enemy_place->tile_y * DOTS_A_TILE);
    a->boss.end_event = g.setup_enemy_place->event;
    a->boss.variant = g.setup_variant;
    boss_show(a, true);
    a->boss.feet = 0;
    a->screen_y = whole(a->boss.place_y);
    a->boss.struck_marks = 0;
    a->boss.second_mark = 0;
    a->body_list_made[0].tile = 0;
    a->body_list_made[0].look = 0x30;
    a->effect = EFFECT_NONE;
    a->lift &= 0xFF;
    a->colour_pace = 0;
    a->height = 0;
    a->facing = FACING_DOWN;
    EnemySetUpRecord(a, g.setup_enemy);
    load_colours(a, g.setup_enemy);
    ActorTouchesWall(a);
}

/*
 * @routine C2:234B ActorSetupBlankLayer
 * WHAT IT DOES: Empties the layer a big enemy is drawn on.
 */
void ActorSetupBlankLayer(void)
{
    enum { BLANK_TILE = 0x0300 };

    for (int row = 0; row < COUNT(g.actor_layer_map); row++)
        for (int column = 0; column < COUNT(g.actor_layer_map[0]); column++)
            g.actor_layer_map[row][column] = BLANK_TILE;
    video_map_fill(MAP_LAYER_2, BLANK_TILE);
}

/*
 * @routine C2:238A ActorSetupClearRecords
 * WHAT IT DOES: Clears the records of the helpers, the lists of sprites of all actors behind the characters, and what they
 * share: which records and which tiles are in use, the layer one is drawn on, who is being set up, and the ground's pull.
 * HOW: The state of the screen's flicker and the count of a colour's end lie among the bytes that the original cleared, and
 * go with them.
 */
void ActorSetupClearRecords(void)
{
    memset(&g.actors[HEROES + ENEMIES], 0, (ACTORS - HEROES - ENEMIES) * sizeof(Actor));
    for (int i = HEROES + ENEMIES; i < ACTORS; i++)
        g.actors[i].few_colours_at = g.sprite_palettes;     /* its 0 is that place */
    for (int i = HEROES; i < ACTORS; i++)
        memset(&g.actors[i].boss.pieces, 0, sizeof(PieceList));
    memset(g.actor_taken, 0, sizeof(g.actor_taken));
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
 * @routine C2:23F0 ActorSetupClearTurnLayer
 * WHAT IT DOES: Clears the turning layer, its tiles and its map.
 */
void ActorSetupClearTurnLayer(void)
{
    enum { GROUND_TILES = 256, GROUND_TILE = 64 };
    static const u8 blank[GROUND_TILES * GROUND_TILE];

    memset(g.actor_turn_map, 0, sizeof(g.actor_turn_map));
    video_ground_tiles(TILES_GROUND, 0, blank, GROUND_TILES);
    video_map_fill(MAP_GROUND, 0);
}
