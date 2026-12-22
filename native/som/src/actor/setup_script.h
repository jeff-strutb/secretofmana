/*
 * setup_script.h: the scripts that set up what a big enemy's fight needs, and their form in SET_SETUP_SCRIPTS: a byte
 * (SetupCommand), then its operands, u16le each, 0xFF at the end.
 */
#ifndef SOM_ACTOR_SETUP_SCRIPT_H
#define SOM_ACTOR_SETUP_SCRIPT_H

#include "data/data.h"
#include "system/state.h"

/* The commands by their numbers. 0 is one with 1; 9 to 16 are one with 17. No script of either version uses 0, 2, 3, 5 to
   16, 20, 21 and 26. */
typedef enum SetupCommand {
    SETUP_COLOURS = 1,                  /* list of colours, set */
    SETUP_NOTHING = 2,                  /* and 3, 5, 6 */
    SETUP_ACTOR = 4,                    /* look, ActorTest */
    SETUP_CLEAR_ACTORS = 7,
    SETUP_MUSIC = 8,                    /* song */
    SETUP_PICTURE = 17,                 /* packed picture: into the store the sprites are taken from */
    SETUP_LAYER_PICTURE = 18,           /* packed picture: to its place on the screen */
    SETUP_VALUE = 19,                   /* SetupValue, value */
    SETUP_PASS_OVER = 20,               /* and 21: a word without a meaning */
    SETUP_PLACED_ACTOR = 22,            /* look, ActorTest: at the place the map's list gives */
    SETUP_BLANK_LAYER = 23,             /* empties the layer a big enemy is drawn on */
    SETUP_CLEAR_RECORDS = 24,
    SETUP_BOSS = 25,                    /* kind of great enemy, an entry of data.enemy_descriptions */
    SETUP_TURN_PICTURE = 26,            /* packed picture, for the turning layer */
    SETUP_CLEAR_TURN_LAYER = 27,
    SETUP_FIGHT_PICTURE = 28,           /* the flying boss's. The original names a routine here, always
                                           ActorSetupFightPicture; the converter leaves the name out */
    SETUP_TWICE_PACKED_PICTURE = 29,    /* as 18, packed twice */
    SETUP_TWICE_PACKED_TURN_PICTURE = 30, /* as 26, packed twice */
    SETUP_COMMANDS,
    SETUP_END = 0xFF
} SetupCommand;

/* What SETUP_VALUE sets; the converter makes these of the original's variables. */
typedef enum SetupValue {
    SETUP_VARIANT,                      /* g.setup_variant */
    SETUP_TILE_SLOTS,                   /* g.tile_slot_start_table: an offset in SET_TILE_SLOT_STARTS */
    SETUP_LEAP_PULL_PART,               /* the part of a dot of g.leap_pull; the dots stay */
    SETUP_LEAP_PULL_DOTS,               /* the dots of g.leap_pull; the part stays */
    SETUP_VALUES
} SetupValue;

/* data.setup_scripts */
enum { SETUP_FIRST };                   /* the script every map begins with, before those of its big enemies */

/* Runs a script. For the placed enemies in it g.setup_enemy and g.setup_enemy_place say who comes and where. */
void ActorSetupRun(const u8 *script);

#endif
