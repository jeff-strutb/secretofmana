/*
 * tables.h: the game's named tables, as fields of `data`, each with its own entries and nothing behind them. Where the
 * original reads on past a table's end, the entries it meets there are made part of the table by tools/tables.csv,
 * with a comment here. The converter knows where each lies in the cartridge; nothing here does.
 */
#ifndef SOM_DATA_TABLES_H
#define SOM_DATA_TABLES_H

#include "audio/sound_data.h"
#include "system/types.h"
#include "video/video.h"

/* One sprite of a picture of the spell effects: the tile in the low six bits of `look`, turned over across and down in
   bits 6 and 7, or 255 for no sprite; its place in the picture in steps of 4 dots, 8 the middle: down in the high half
   of `place`, across in the low one. */
typedef struct PieceShape { u8 look, place; } PieceShape;

/* Tiles of a spell effect that go together: `count` of them from the effect's tile `from` on, or empty ones. */
enum { EMPTY_TILES = 0xFF };
typedef struct TileBlock { u8 to, from, count; } TileBlock;       /* `to` is a tile of TILES_EFFECT */

/* What a spell effect is drawn with. */
typedef struct EffectLookRow {
    u16le first_tile;           /* its tiles in SET_HELD_TILES, PACKED_TILE bytes each */
    u8 tiles;
    u8 first_block, blocks;     /* in effect_tile_blocks: where the tiles go */
    u8 colours;                 /* row of effect_colours; the rows behind it are shown in turn where own_way says so */
    u8 own_way, own_pause;      /* how these colours change (sprite/effects.h), and frames from step to step */
    u8 target_colours;          /* row of object_colour_sets for the targets' palettes, or NO_TARGET_COLOURS */
    bool blends;                /* a colour is added to the first two layers, or taken from them */
    bool subtract, half;
    u8 strength;                /* of the grey it begins with, 0 to 31 */
    u8 blend_way, blend_pause;
    u8 sound;
    bool sound_at_target;       /* heard from the first target, not from where the effect starts */
} EffectLookRow;
enum { NO_TARGET_COLOURS = 0xFF };

/* A kind of thing the shops trade in: items, accessories, body armour, helmets, in that order. */
typedef struct ShopKind {
    u16le first_code;                  /* the first of the shops' codes for it; the kinds stand from the highest down */
    u16le first_number;                /* the number that one has in the bags */
    u16le first_price;                 /* where its prices begin in thing_prices */
} ShopKind;

/* An icon of a ring. For a spell, bit 7 of `picture` is no part of the number: the icon has two pictures. */
typedef struct RingIcon { u8 picture, colours; } RingIcon;

/* A piece of armour. */
typedef struct ArmourRecord {
    u8 fixed;                          /* bit 7: it cannot be thrown away; bits 4 to 1: it gives 5 more strength, agility,
                                          constitution, intelligence; bit 6 is set in all, but see StatusArmourBonus */
    u8 defence, evade, magic_defence, magic_evade;
    u8 wearers;                        /* who may wear it: bit 7 the boy, 6 the girl, 5 the sprite child */
    u8 elements;
    u16le ailments;                    /* those it keeps off */
    u8 unread;
} ArmourRecord;

/* The fighting rules' records, made from the original's packed ones by tools/formats/rules.py. */
/* A weapon, or whatever an enemy strikes with. */
typedef struct WeaponRecord {
    u8 type;                           /* a hero's: which of the eight kinds; an enemy's: the shape of the thing it holds */
    s8 bonuses[5];                     /* what it adds to strength, agility, constitution, intelligence, wisdom: 0, 1, 5
                                          or -5 */
    u8 second_shape;                   /* what its shots look like (Actor.shot_shape), 0 for none */
    u8 colours;                        /* which set of colours it is drawn in */
    u8 critical;                       /* chance in 256 that a blow is critical */
    u8 hit_percent;
    u8 attack;                         /* the strength is added to it */
    u16le ailments;                    /* AILMENT_ bits a blow can give */
    u8 ailment_chance;                 /* chance in 100 of those */
} WeaponRecord;

/* What a great enemy strikes with. */
typedef struct BossWeapon {
    u8 hit_percent, attack;            /* as in WeaponRecord */
    u16le ailments;
    u8 ailment_chance;
} BossWeapon;

/* An enemy, by the number of its name. */
typedef struct EnemyRecord {
    u8 level;
    u16le hit_points;
    u8 magic_points;
    u8 strength, agility, intelligence, wisdom;
    u8 evade_percent;
    u16le defence;
    u8 magic_evade_percent;
    u16le magic_defence;
    u8 family;                         /* what kind of being it is */
    u8 elements;                       /* its own elements */
    u16le experience;                  /* what it is worth */
    u8 magic_forces[2];                /* strength of its spells: those by intelligence, those by wisdom */
    u16le guarded_ailments;            /* AILMENT_ bits that cannot take hold */
    u8 weapons[2];                     /* its first and its second weapon: in data.weapons, a great enemy's in
                                          data.boss_weapons */
    u8 shields;                        /* SHIELD_ bits it begins with */
    u8 other_attacks;                  /* 1: it has SHIELD_OTHER_ATTACKS whenever its values are worked out */
    u8 chest_kind;                     /* which look its chest has, 0 to 15 */
    u8 weapon_skill, magic_skill;      /* skill levels, 0 to 8 */
    u16le money;                       /* what it is worth */
} EnemyRecord;

/* What an enemy may leave behind, by the number of the enemy's name. */
typedef struct DropRecord {
    u8 chest_chance;                   /* chance in 64 that it leaves a chest; bit 6 always */
    u8 lock;                           /* difficulty of the lock, 0 to 15 */
    u8 trap_level;                     /* level at which a spell notices the trap, 0 to 15 */
    u8 rule;                           /* bits 3 to 5 chance in 64 of the second thing, bits 6 and 7 which are money */
    u8 first, second;                  /* the two things, or how much money */
} DropRecord;

/* A hero at one level. */
typedef struct HeroLevel {
    u16le hit_points;                  /* the most he has */
    u8 magic_points;
    u8 abilities[5];                   /* strength, agility, constitution, intelligence, wisdom */
} HeroLevel;

/* What a hero has on when he joins. */
typedef struct HeroStart {
    u8 armour[3];
    u8 weapon;
} HeroStart;

/* A place in a tile map, or a size. */
typedef struct RowColumn { u8 row, column; } RowColumn;

/* What an order of an animation from 0x8F to 0xAA sets. Across and down are size and way (speed_of_data), rise has its
   sign; SPEED_STAYS in any of the three leaves that one as it is. */
typedef struct ReadySpeed { u8 across, down, rise, unused; } ReadySpeed;
enum { SPEED_STAYS = 0x80 };

/* The map that lies below a square of the world, and where the heroes come in. */
typedef struct WorldSquare {
    u16le map_and_column;              /* the map in the low nine bits, the column in the rest */
    u8 row;                            /* as map_next_y has it */
} WorldSquare;

/* The picture of a spell or an item, tiles in SET_HELD_TILES. */
typedef struct EffectPicture {
    u16le first_tile;                  /* 127 tiles from this one on, or with `gathers` 64 and the 64 that all gathering of power has */
    u8 gathers;
} EffectPicture;

/* How a spell looks on its way and on its targets. */
typedef struct SpellLook {
    u8 colours;                        /* row in effect_colours */
    u8 flight_kind;                    /* SPELL_LANDS_AT_ONCE and so on (system/state.h) */
    u16le frames;                      /* its list of pictures, in SET_SPELL_FRAMES */
    u16le flight_script, target_script;     /* in SET_SPELL_SCRIPTS; the first only for a kind with a flight */
} SpellLook;

/* A spell. Each spirit has six, one after the other: three that go by intelligence, then three that go by wisdom. */
typedef struct Spell {
    u16le cast_script;                 /* the script of the casting picture, in SET_SPELL_SCRIPTS */
    EffectPicture pictures[3];         /* for a level up to 7, for level 8 on one target, for level 8 on several */
    SpellLook looks[6];                /* for levels 0 and 1, 2 and 3, 4 and 5, 6 and 7, for level 8 on one target, on several */
    u8 targets;                        /* at whom it can go: TARGET_ bits (menu/ring_targets.h) */
    u8 power;                          /* its strength in a hero's hands */
    u8 hit_percent;
    u8 element;                        /* one bit */
    u16le ailments;                    /* AILMENT_ bits it gives */
    u8 cost;                           /* magic points */
} Spell;
enum { SPELLS = 42, SPELLS_OF_SPIRIT = 6 };

/* What a hero has before him while he casts, for each spirit. */
typedef struct CastingLook {
    u8 colours[2];                     /* rows in effect_colours: for the first two heroes, for the third */
    u8 picture;                        /* 64 tiles in SET_CASTING_TILES from tile picture * 2 on */
    u16le frames;                      /* its list of pictures, in SET_CASTING_FRAMES */
} CastingLook;

/* What is seen on a hero while an item works on him. */
typedef struct ItemEffect {
    u8 colours;                        /* row in effect_colours */
    EffectPicture picture;
    u16le frames;                      /* in SET_SPELL_FRAMES */
    u16le script;                      /* in SET_SPELL_SCRIPTS */
} ItemEffect;

/* What a menu screen is made of (menu/window.h, menu/menu_text.h). */
typedef struct MenuScreen {
    u16le texts;                       /* its title and labels, a line each, in SET_MENU_TEXTS */
    u16le windows, labels;             /* its windows and pictures, and where the labels stand, in SET_MENU_LAYOUTS */
} MenuScreen;

/* What an object is by its kind, copied into its record when it appears or turns into another. */
typedef struct ObjectKind {
    u16le tiles;                       /* where its tiles begin in SET_BODY_TILES, in units of 64 bytes */
    u8 traits;                         /* TRAIT_ bits */
    u16le person_list, enemy_list;     /* its list of frames in SET_PERSON_FRAMES and in SET_ENEMY_FRAMES: a link for each picture
                                          of its body. Which of them counts is said by Actor.body_set, not by the kind: a chest or a
                                          snowman that was an enemy has other frames than one of the map's. NO_LINK
                                          where a set has none, and for a great enemy, whose pictures are its own code's */
    u8 height;                         /* over the ground, 0 to 127 */
    u8 has_shadow;                     /* 0 or 1 */
    u16le animation_list;              /* these two and the frame lists in SET_OBJECT_ANIMATIONS, for the fields of the same names in Actor */
    u16le action_list;
    u16le script;                      /* in SET_ACTOR_SCRIPTS */
    u16le frame_list_first, frame_list_second;
    u8 blow_sound;                     /* the sound of its blows */
} ObjectKind;

/* What goes with the shape of a held thing. */
typedef struct ShapeHeld {
    u16le tile;                        /* the first of its 64 tiles in SET_HELD_TILES */
    u16le frames;                      /* its list in SET_HELD_FRAMES: a link for each frame */
} ShapeHeld;

/* Tiles of the big enemies that are loaded together. */
typedef struct ActorTileLoad {
    u8 to_sheet;                       /* 1: to g.actor_sheet, from the tile to.at on; 0: to the screen */
    ScreenPlace to;
    u16le first;                       /* where they begin in SET_ACTOR_TILES, in pieces of 32 bytes */
    u16le count;                       /* how many tiles; one of the turning layer has 64 bytes, any other 32 */
} ActorTileLoad;

/* What unpacking those tiles left in two fields of the map's second layer (menu/battle_messages.c). */
typedef struct TileLoadRest {
    u8 reaches;                        /* 1: it wrote over them */
    u8 fields[2];
} TileLoadRest;

/* The header of a map. */
typedef struct MapHeader {
    u8 tiles;                          /* bits 0 to 5: its set of tiles, in tile_sets; bit 6 it has moving tiles and bit 7 turning
                                          pictures, both of the sets with that same number. NO_SUCH_MAP: no map has this number */
    u8 colours;                        /* bits 0 to 6: its set of colours; bit 7 for the motions of the colours */
    u8 blocks;                         /* bits 0 to 5: its set of tiles of 16 dots; bit 6 the first layer, bit 7 the second uses the
                                          second half of the set */
    u8 marks;                          /* MAP_ bits, for map_header_marks */
    u8 place_flags;                    /* bits 0 to 4: how the layers move, in layer_movements; bit 5: a dungeon */
    u8 look_flags;                     /* for map_screen_setting */
    u8 look_number;                    /* the number that goes with it */
    u8 object_colours;                 /* the set of palettes in object_palette_sets; 0xFF: a map with fights */
} MapHeader;
enum { NO_SUCH_MAP = 0xFF };

/* A piece a map is put together from. A list of them ends with an entry whose `begins` is MAP_LIST_END. */
typedef struct MapPieceEntry {
    u8 begins;                         /* PIECE_GOES_ON in the layer of the one before, or it begins the first or the second layer */
    u8 flag, least, most;              /* it is laid when this event flag is not below `least` and not above `most` */
    u16le piece;                       /* number, in map_piece_places */
    u8 column, row;                    /* where in the layer it goes, in fields */
} MapPieceEntry;
enum { PIECE_GOES_ON, PIECE_BEGINS_FIRST, PIECE_BEGINS_SECOND, MAP_LIST_END = 0xFF };

/* How the layers of a map move by themselves and after each other. */
typedef struct LayerMovement {
    u8 follow;                         /* two bits each, a FollowWay: the first layer across and down, the second across and down */
    u8 drift[2];                       /* for each layer the number of its own motion: across in the low half, down in the high */
    u8 waves;                          /* 0 in every movement a map has */
} LayerMovement;

/* A run of tiles in a map's set of tiles; the runs follow each other from tile 0 on. A list ends with a count of 0. */
typedef struct TileRun {
    u8 kind;                           /* TILES_TWO_PLANES and so on: the set the tiles are in */
    u8 third, fourth;                  /* what fills a plane that is not kept: 0 or 0xFF */
    u16le first;                       /* the first tile's number in that set */
    u16le count;                       /* 1 to 256 */
} TileRun;
enum { TILES_TWO_PLANES, TILES_THREE_PLANES, TILES_WHOLE };

/* A tile of a map that moves, whose frames are made when the map is loaded. A list ends with the kind MAP_LIST_END. */
typedef struct MovingTileEntry {
    u16le tile;                        /* number in the map's tiles; those behind it are used too by the kinds that move pairs */
    u8 pace;                           /* 0 to 3: a step every 2, 4, 6 or 8 frames */
    u8 kind;                           /* how it moves (engine/map_tile_frames.c) */
} MovingTileEntry;

/* What a tile of a map is to those who walk on it. */
typedef struct TileGround {
    u16le flags;                       /* GROUND_ bits */
    u8 edge;                           /* 0x10 to 0x1F: a slanting edge, which one in the low three bits; 0xC0 to 0xCB: a weapon
                                          changes it; 0xF0 to 0xFF: a blow or a shot that meets it starts an event */
    u8 other;                          /* for a weapon's change, what comes of it; with an event, the upper eight bits of its number,
                                          whose low four are those of `edge` */
} TileGround;
enum {
    GROUND_PLANE = 0x0007,             /* the plane it belongs to; from 3 on none */
    GROUND_BETWEEN_PLANES = 0x0008,    /* it leads from one plane to the other */
    GROUND_HEIGHT = 0x0030,
    GROUND_PRIORITY = 0x0700,
    GROUND_HEROES_ONLY = 0x1000,       /* only heroes step on it, and not while an event runs or while they act */
    GROUND_EVENT_FOR_ALL = 0x4000,     /* with an event: heroes nobody leads step on it too */
    GROUND_OWN_TILE = 0x8000           /* each field with it gets a tile of its own, so that it can change alone */
};

typedef struct DataTables {
    const ScreenPlace *flight_strip_places; /* [8] flight: where each strip of the window goes among the sprites' tiles */
    const ScreenPlace *flight_clear_places; /* [4] flight: the same when only the inside is cleared */
    const ScreenPlace *text_sprite_places; /* [4] where the four blocks of a sprite text's line go */
    const u8 *text_sprite_tiles;       /* [4] tiles of 16 colours in each of the four blocks, for one row */
    const u8 *kana_column_tiles;       /* [17] for each column of characters in a Japanese line the column of
                                          tiles it starts in, as four characters take seven; US: not there,
                                          all FF */
    const u8 *menu_sound_orders;       /* [36] orders for the menu's nine sounds, four bytes each */
    const u8 *cursor_sprites;          /* [8] offset in the sprite list and number of sprites of the action grid's
                                          four cursors */
    const u8 *menu_first_screens;      /* [8] the screen each way into the menus opens first */
    const u16le *ailment_name_pointers; /* [16] names of the ailments in SET_MENU_TEXTS, highest bit first */
    const u8 *name_letters_packed;     /* [219] the Japanese table of letters for names, packed: runs of letters
                                          with a page byte and single letters, up to $F3 */
    const u8 *chest_trap_table;        /* [8] what a chest does when opened, worse and worse */
    const u8 *skill_points_needed;     /* [11] points a weapon skill takes at each level, all 99 */
    const u8 *action_grid_abilities;   /* [16] for each square of the action grid, two bits each for strength,
                                          agility and constitution: 1 or 2 more, 3 one less */
    const HeroStart *hero_starts;      /* [3] what each hero has on when he joins */
    const u16le *new_game_money;       /* [1] the party's money in a new game, low word */
    const u8 *new_game_extra_force;    /* [2] hero_extra_force in a new game, and the byte behind it */
    const u8 *new_game_fighting_ways;  /* [3] member_fighting_ways in a new game */
    const u8 *new_game_grid_squares;   /* [3] for each character the square of the action grid he is set to in a
                                          new game */
    const u16le *battle_texts;         /* [20] the fixed pieces of the messages of a fight, in SET_BATTLE_TEXTS, in the order
                                          of BattleText (menu/battle_messages.h) */
    const TileLoadRest *tile_load_rests; /* [45] by the number of actor_tile_loads */
    const u16le *ailment_texts;        /* [16] what is told of each ailment behind the name, lowest bit first; in SET_BATTLE_TEXTS */
    const u16le *weak_element_texts;   /* [8] the spirit one fears, lowest bit first; in SET_BATTLE_TEXTS */
    const u16le *trap_texts;           /* [8] the names of the chests' traps, in SET_BATTLE_TEXTS */
    const u16le *weapon_kind_texts;    /* [8] the names of the kinds of weapon, in SET_BATTLE_TEXTS */
    const u16le *enemy_attack_texts;   /* [31] the names of the enemies' special attacks, in SET_BATTLE_TEXTS */
    const u16le *strength_texts;       /* [8] attack, hit, evade and defense going up or down, lowest bit first; in
                                          SET_BATTLE_TEXTS */
    const u16le *random_effect_texts;  /* [9] the outcomes of the spell with a random effect, in SET_BATTLE_TEXTS */
    const u8 *angle_of_ratio;          /* [17] angle for a ratio of 0 to 16 sixteenths, $80 an eighth of the circle */
    const u8 *shadow_middles;          /* [48] middle of the shadow for each of its 16 lines: straight on, to the left,
                                          to the right */
    const u8 *shadow_half_widths;      /* [64] half widths of the shadow, 16 lines for each of 4 shapes */
    const u8 *shadow_lines;            /* [24] line of the screen the shadow lies on, by the height */
    const u8 *shadow_line_scales;      /* [256] 16 scales for each of 16 heights, one a line of the shadow, 0 for a
                                          line left out */
    const u8 *creature_last_part_frames; /* [16] which of its three pictures the creature's last part shows, by its
                                          swing */
    const s8 *creature_part_heights;   /* [16] how far a part moves up and down with its swing */
    const u8 *creature_first_swings;   /* [6] swings of the parts at the start of a flight */
    const u8 *creature_part_goals;     /* [36] places of the 6 parts: straight on and two turns, along the flight
                                          and from above */
    const u8 *creature_last_frames_above; /* [16] the same as creature_last_part_frames, seen from above */
    const s8 *creature_part_shifts;    /* [16] how far a part moves across with its swing, seen from above */
    const u16le *creature_first_part_views; /* [4] the creature's first part seen along the flight, for straight on, the two turns and
                                          from the front: its picture, in SET_CREATURE_PICTURES */
    const u16le *creature_second_part_views; /* [4] the creature's second part seen along the flight, for straight on, the two turns and
                                          from the front: the list of its two pictures, in SET_CREATURE_PICTURES */
    const u16le *creature_third_part_views; /* [4] the creature's third part seen along the flight, for straight on, the two turns and
                                          from the front: the list of its two pictures, in SET_CREATURE_PICTURES */
    const u16le *creature_fourth_part_views; /* [4] the creature's fourth part seen along the flight, for straight on, the two turns and
                                          from the front: its picture, in SET_CREATURE_PICTURES */
    const u16le *creature_fifth_part_views; /* [4] the creature's fifth part seen along the flight, for straight on, the two turns and
                                          from the front: its picture, in SET_CREATURE_PICTURES */
    const u16le *creature_last_part_views; /* [4] the creature's last part seen along the flight, for straight on, the two turns and
                                          from the front: the list of its three pictures, in SET_CREATURE_PICTURES */
    const u16le *creature_first_part_above; /* [4] the creature's first part seen from above, for straight on, the two turns and
                                          from the front: its picture, in SET_CREATURE_PICTURES */
    const u16le *creature_second_part_above; /* [4] the creature's second part seen from above, for straight on, the two turns and
                                          from the front: the list of its two pictures, in SET_CREATURE_PICTURES */
    const u16le *creature_third_part_above; /* [4] the creature's third part seen from above, for straight on, the two turns and
                                          from the front: the list of its two pictures, in SET_CREATURE_PICTURES */
    const u16le *creature_fourth_part_above; /* [4] the creature's fourth part seen from above, for straight on, the two turns and
                                          from the front: its picture, in SET_CREATURE_PICTURES */
    const u16le *creature_fifth_part_above; /* [4] the creature's fifth part seen from above, for straight on, the two turns and
                                          from the front: its picture, in SET_CREATURE_PICTURES */
    const u16le *creature_last_part_above; /* [4] the creature's last part seen from above, for straight on, the two turns and
                                          from the front: the list of its three pictures, in SET_CREATURE_PICTURES */
    const u8 *globe_curve;             /* [64] how far round the world, in fields, a dot lies that is so many
                                          64ths of the radius from the middle */
    const u8 *globe_row_angles;        /* [64] angle north or south of each row from the middle outwards */
    const u16le *quarter_sine;         /* [257] sine of a quarter turn in 256 steps, 256 for 1 */
    const u8 *slope_angles;            /* [17] angle of a slope given in sixteenths, 256 steps a circle */
    const u8 *flight_compass_tiles;    /* [160] five tiles of the compass */
    const u16le *compass_mark_lists;   /* [36] the compass's eight marks one behind the other: the place on the
                                          circle of 1024, then the tile words, three for a main direction, four
                                          for one between */
    const u16le *big_enemy_setup_scripts; /* [44] the setup script of each big enemy from number $54 on, in
                                          SET_SETUP_SCRIPTS */
    const u16le *big_enemy_reload_scripts; /* [44] the script that brings its pictures back,
                                          in the same set */
    const u8 *bit_of_number;           /* [8] 1, 2, 4 and so on up to $80 */
    const u8 *sprite_sizes;            /* [2] dots a sprite is wide, by its size bit */
    const u8 *random_first_bytes;      /* [55] the 55 bytes the random numbers start from */
    const u16le *shadow_animations;    /* [8] animation for each size of shadow */
    const u8 *dot_bits;                /* [8] the bit of each of the 8 dots of a tile's row */
    const u16le *rooted_arm_places;    /* [8] places of the rooted boss's two arms for each variant: across, down */
    const u16le *rooted_wrong_arm_places; /* [1024] where its second arm lands by a mistake when it is made together with the
                                          first: across and down, for each of 512 states of the players' buttons
                                          (actor/rooted_boss.c) */
    const u16le *rooted_spells;        /* [3] the three spells of the rooted boss */
    const u16le *rooted_places;        /* [56] places where the rooted boss comes up, 16 for each variant: across,
                                          down */
    const u16le *arm_puff_pictures;    /* [7] picture of a beaten arm's pieces in each of seven frames, with
                                          attributes */
    const s16le *faller_chase_speeds;  /* [16] speed for each of 8 directions, across and down */
    const u16le *arms_body_looks;      /* [8] for each of 8 directions: low digit added to the animation, high
                                          byte the turning bits */
    const s16le *arm_rest_places;      /* [4] where the tip of each arm rests, across and down from its shoulder,
                                          in 256ths of a dot */
    const u16le *arm_tip_tiles;        /* [8] tile word of the arm's tip for each of 8 directions */
    const u8 *leaper_side_pictures;    /* [4] the boss's pictures the parts at its sides have an animation for */
    const u16le *leaper_side_animations; /* [5] animation for each of those pictures, and 0 for any other */
    const s16le *leaper_side_offsets;  /* [4] place of the two parts beside the leaping boss, across and down */
    const u8 *phantom_colours_line_6;  /* [4] colour set of palette line 6 in each step of the colour run */
    const u8 *phantom_colours_line_7;  /* [4] colour set of palette line 7 in each step */
    const u8 *phantom_colours_line_13; /* [4] colour set of palette line 13 in each step */
    const u8 *phantom_colours_boss;    /* [4] colour set of palette line 13 in the run that changes only this line */
    /* the catching boss's scripts are offsets into SET_ENEMY_SCRIPTS, here and below */
    const u16le *enemy_holder_turn_scripts; /* [4] script for each direction the character may be in */
    const u16le *enemy_holder_scripts; /* [1] by HolderScript (actor/holder_enemy.h) */
    const u8 *enemy_wall_eye_values;   /* [2] for each form of the wall the number of the values its eyes fight
                                          with */
    const u16le *enemy_zoom_boss_natures; /* [4] word for $192 of the record, for each of the four natures */
    const s16le *enemy_zoom_boss_steps; /* [16] step across and step down for each of eight directions */
    const u8 *enemy_zoom_boss_known_spells; /* [10] spells the second form casts back */
    const u8 *enemy_zoom_boss_other_spells; /* [4] spells the second form casts by itself */
    const u8 *enemy_zoom_boss_spells;  /* [7] spells of the first form, one by chance */
    const u8 *enemy_zoom_boss_attacks; /* [4] number of the attack for each nature */
    const u8 *glow_palettes;           /* [6] palette numbers the glow goes through */
    const u16le *hover_body_animations; /* [28] animation of the body's part for each frame number of the boss */
    const u16le *hover_shadow_animations; /* [28] animation of the part on the ground for each frame number of the
                                          boss */
    const u16le *bolt_animations;      /* [16] animation of a flying spell for each of 16 directions */
    const u16le *bolt_mirrors;         /* [16] mirror bits of a flying spell for each of 16 directions */
    const u16le *bolt_speeds;          /* [64] speed of a flying spell for each of 16 directions: across part and
                                          whole, down part and whole */
    const u16le *flight_hover_pictures; /* [8] the pictures of the hovering thing, far to near, in SET_HOVER_PICTURES */
    const u16le *flight_hover_blinks;  /* [4] the two pieces drawn over it while it is entered, taken in turn; in
                                          SET_HOVER_PICTURES */
    const u16le *flight_hover_colours; /* [16] colours of the hovering thing */
    const u8 *flight_hover_tiles;      /* [512] 16 tiles of the hovering thing */
    const u8 *spark_starts;            /* [160] first records of the twenty sparks */
    const u16le *pouncer_moves;        /* [4] move script for each direction of the character */
    const u16le *pouncer_attacks;      /* [2] two attack scripts of the first mode */
    const u16le *pouncer_first_attacks; /* [4] four attack scripts for the second mode's first attack */
    const u16le *pouncer_hit_scripts;  /* [2] script after a hit for each mode */
    /* the pictures of the wall's eyes are links in the same form as those of the animations' scripts */
    const u16le *enemy_wall_left_pictures; /* [3] pictures of the left eye that have an animation beside them */
    const u16le *enemy_wall_left_animations; /* [3] animation for each of those pictures */
    const u16le *enemy_wall_right_pictures; /* [3] pictures of the right eye that have an animation beside them */
    const u16le *enemy_wall_right_animations; /* [3] animation for each of those pictures */
    const SoundOrder *sound_ready_orders; /* [16] the orders behind $70 to $7F */
    const EchoSetting *echo_settings;  /* [16] the echoes a song can be played with */
    const EchoFilter *echo_filters;    /* [4] */
    const Song *songs;                 /* [64] */
    const struct DataWideLink *song_places;    /* [64] each song's block in SET_SONGS */
    const SoundEffect *sound_effects;  /* [256] links into SET_EFFECTS */
    const u16le *system_sounds;        /* [3] links into SET_EFFECTS: the sound driver's own */
    const Instrument *instruments;     /* [44] */
    const struct DataWideLink *sample_places;  /* [44] each instrument's sample in SET_SAMPLES */
    const u16le *note_pitches;         /* [12] pitch of the semitones of octave 4 */
    const u8 *note_lengths;            /* [15] in ticks */
    const s16le *flammie_sines;        /* [72] sine for every 5 degrees, $0100 is 1 */
    const u8 *field_colours;           /* [192] one colour byte for each kind of field of the world: three bits
                                          red, three green, two blue */
    const u8 *flammie_sky_tiles;       /* [768] tiles of the sun and the clouds, 16 colors */
    const u8 *flammie_picture;         /* [512] Flammie from the front, 16 Mode 7 tiles, two dots a byte, the low
                                          half first */
    const u8 *logo_tiles;              /* [288] tiles of the logo, 24 across and 12 down, $FF is empty */
    const u8 *logo_looks;              /* [144] half a byte for each tile of the logo: colours and turning over */
    const u16le *logo_colours;         /* [16] colours of the logo; the first is not used */
    const u16le *flammie_colors;       /* [16] colors of Flammie's picture; the first is the sky */
    const u16le *flammie_sky_sprite_colors; /* [8] colors of the sun and the clouds */
    const u8 *landing_forbidden;       /* [384] for each sixteenth of the world 24 bytes: a bit for each tile, set
                                          where no landing is possible */
    const WorldSquare *world_maps;     /* [256] for each square of 256 dots of the world the map that lies there */
    const u16le *flight_places;        /* [256] places across and down, in steps of 16 dots, for the numbers from
                                          $C00 of the start routine */
    const u16le *map_change_places;    /* [256] two words for each number from $D00: a place in steps of 16 dots,
                                          and a word for $0110 */
    const u16le *save_list_tiles;      /* [4] the first tile (TILES_MENU) of each slot's text on the list */
    const u16le *save_side_text_tiles; /* [4] the first tile of each side text: place, money, save number, Mana power */
    const u16le *save_side_text_lengths;/* [4] how many tiles of each side text are sent */
    const u16le *menu_figure_tiles;    /* [32] tile words of the heroes' figures on the menu screens: 8 for the first,
                                          8 for the second, 16 for the third */
    const u8 *menu_figure_place;       /* [22] line and column, in tiles, of each figure on the menu screens */
    const u8 (*menu_hero_1_tiles)[32]; /* [8] the first hero's figure on the menu screens, tiles of 16 colours */
    const u8 (*menu_hero_2_tiles)[32]; /* [8] the second one's */
    const u8 (*menu_hero_3_tiles)[32]; /* [8] the third one's */
    const u8 (*status_sprite_tiles)[32]; /* [16] the Mana Seeds of the status screen, lit and dark */
    const u8 *action_grid_ways;        /* [16] for each square of the action grid, what goes into the low bits of
                                          the way to fight */
    const u8 *action_grid_numbers;     /* [16] for each square of the action grid, the number stored with the
                                          character */
    const u8 *button_exchanges;        /* [12] six pairs of buttons, one for each bit of a setup */
    const u16le *button_order_tiles;   /* [4] first tile of each of the four orders' names */
    const u8 *button_settings;         /* [24] the setup bits for the 24 ways to give four buttons four orders */
    const RowColumn *window_open_place; /* [3] row and column where each window's frame opens */
    const RowColumn *window_close_place; /* [3] row and column of each window's frame as it closes */
    const RowColumn *window_text_place; /* [3] row and column where each window's text begins */
    const RowColumn *window_size;      /* [3] rows and columns inside each window */
    const RowColumn *window_text_size; /* [3] lines of text, and characters in a line, for each of the three
                                          windows */
    const u8 *window_map_rows;         /* [3] how many rows of the window's map are shown, for each of the three
                                          windows */
    const u8 *skin_background_palette; /* [8] palette of each skin's background */
    const u8 *skin_frame_palette;      /* [8] palette of each skin's frame */
    const u16le *skin_frame_row;       /* [120] tiles of the left half of the frame's top row, 15 words a skin */
    const u16le *skin_frame_side;      /* [32] tiles of the frame's side, 4 words a skin */
    const u16le *letter_pairs;         /* [61] the two characters each pair code of the US text stands for; JP: not there, all FF */
    const u8 *name_letter_table;       /* [54] letter codes of the name screen, two bytes a letter: the code and a
                                          blank */
    const u8 *background_block;        /* [32] tile map entries of the menu background's block of four by four */
    const u8 *save_empty_word;         /* [5] the word shown for an empty save slot */
    const MenuScreen *menu_screens;    /* [11] by g.menu_screen: what each menu screen is made of */
    const u16le *weapon_kind_names;    /* [8] names of the eight kinds of weapon in SET_MENU_TEXTS */
    const u8 *flammie_wide_clouds;     /* [24] eight wide clouds, three bytes each: column, line of the sky in 16
                                          bits */
    const u8 *flammie_round_clouds;    /* [24] eight round clouds, three bytes each: column, line of the sky in 16
                                          bits */
    const u16le *background_colors;    /* [16] colors of the menu's background */
    const u8 *background_tiles;        /* [1024] its 32 tiles of 16 colors */
    const LayerMovement *layer_movements;   /* [64] by number of the movement; the maps use 0 to 19 */
    const u8 *map_screen_settings;     /* [576] nine bytes each: mosaic, main screen, sub screen, colour adding,
                                          three more, the backdrop colour */
    const u8 *band_rows;               /* [64] row of the band across the screen, then the window's edges for its
                                          lines */
    const u8 *map_picture_sets;        /* [256] for each set of turning pictures its first pair in map_picture_list; the next
                                          entry is its end. There are 64 sets; MapLoadMovingTiles looks one up by the
                                          whole byte `tiles` of the header, marks and all, and so reads on */
    const u8 *map_picture_list;        /* [518] turning pictures of the sets: bits 6 and 7 the order of the frames, bits 0
                                          to 5 the number of the picture. 118 belong to sets; the rest are what that
                                          same slip finds behind them. Picture n has four frames of four tiles in
                                          SET_MAP_TILES_WHOLE, from tile 1024 + 16 * n on */
    const u16le *moving_tile_sets;     /* [64] for each set of moving tiles its list of MovingTileEntry in SET_MOVING_TILE_LISTS */
    const u8 *band_tiles;              /* [96] the band's six tiles of 4 colours */
    const u16le *colour_motion_sets;   /* [525] 35 sets of 15 colours that rows of a map's palette take in turn */
    const u8 *colour_motion_lists;     /* [121] where each map's list of motions starts in colour_motion_orders;
                                          the next one's start is its end */
    const u8 *colour_motion_orders;    /* [105] motions of the maps: kind, speed and row in a byte, for kinds from 4
                                          on a second byte with the number of the set */
    const u16le *object_colour_sets;   /* [3840] 256 sets of 15 colours: one for each kind of object, from 231 on
                                          others for the heroes */
    const u16le *ring_sprite_colors;   /* [15] colors of the ring menu's own sprites */
    const u8 *object_palette_sets;     /* [512] four palette numbers for each set of objects */
    const u8 *doors;                   /* [4096] four bytes for each door between maps: map (9 bits), place across
                                          and down, way of arriving */
    const u16le *map_event_lists;      /* [512] for each map its list of events in SET_MAP_EVENTS, u16 each */
    const u16le *map_piece_lists;      /* [512] for each map its list of MapPieceEntry in SET_MAP_PIECE_LISTS */
    const MapHeader *map_headers;      /* [512] by number of the map; its objects are in SET_MAP_OBJECTS */
    const u16le *trap_gas_ailments;    /* [3] ailments of which the gas trap of a chest gives one */
    const u8 *changed_enemy_shapes;    /* [8] shapes of which an enemy changed by ailment bit 11 gets one */
    const u16le *event_starts_low;     /* [1024] where the events 0 to 0x3FF start in SET_EVENTS_FIRST */
    const u16le *event_starts_high;    /* [1024] where the events 0x400 to 0x7FF start in SET_EVENTS_SECOND */
    const u16le *spell_names;          /* [50] in SET_NAMES, as the four after it */
    const u16le *thing_names;          /* [157] the weapons first */
    const u16le *enemy_names;          /* [128] */
    const u16le *weapon_description_pointers; /* [72] descriptions of the weapons in SET_NAMES */
    const u16le *spell_description_pointers; /* [42] descriptions of the spells in SET_NAMES */
    const u16le *place_name_pointers;  /* [64] the name of each place, in SET_PLACE_NAMES; the last two are the texts that
                                          the rope or the drum cannot be used here */
    const u16le *enemy_color_lists;    /* [44] the color sets each enemy from number $54 on needs, in
                                          SET_ENEMY_COLOUR_SETS */
    const TileGround *tile_kinds;      /* [256] the kinds of map tiles */
    const u8 (*tile_kind_lists)[2][192];    /* [40] for each set of map tiles, two halves: the kind of each tile */
    const u16le *tile_word_sets;       /* [64] for each set of map tiles its packed tile words in SET_MAP_TILE_WORDS */
    const u8 *staff_roll_colors;       /* [6] the staff roll's three colors, two white and a grey */
    const u16le (*map_colour_sets)[7][15];  /* [119] colours of the maps: rows 1 to 7, without each row's first colour. The maps
                                          have 24 to 118; the first ones are no colours */
    const u16le *tile_sets;            /* [64] for each set of tiles its list of TileRun in SET_TILE_RUNS */
    const u16le *status_sprite_colours; /* [64] colours of the sprites that only the status screen has, eight
                                          palettes of eight */
    const struct DataWideLink *map_piece_places;    /* [1024] each packed piece in SET_MAP_PIECES */
    const ObjectKind *object_kinds;    /* [256] by a->kind: from $80 on the heroes and people, below them the enemies */
    const WeaponRecord *weapons;       /* [256] by number: the 72 of the heroes, eight kinds of nine, then what enemies hold and strike with */
    const EnemyRecord *enemies;        /* [128] by the number of the name */
    const CastingLook *casting_looks;  /* [8] one for each spirit */
    const Spell *spells;               /* [42] by the spell's number */
    const DropRecord *drops;           /* [128] by the number of the enemy that leaves it */
    const ArmourRecord *armour_data;   /* [63] the pieces of armour: 21 helmets, 21 for the body, 21 accessories */
    const u8 *item_points;             /* [13] points each item gives back */
    const ItemEffect *item_effects;    /* [12] by the item's number */
    const HeroLevel *hero_levels;      /* [297] 99 levels for each hero, one hero after the other */
    const u24le *level_experience;     /* [99] experience each level takes */
    const u8 (*wall_target_orders)[4]; /* [4] orders in which the three of a side are looked at, 0 to 2; the fourth
                                          number of each is not used */
    const u16le *common_scripts;       /* [33] the scripts that break in on any other, places in SET_ACTOR_SCRIPTS */
    const u8 *effect_piece_lists;      /* [31] which list of picture pieces each effect uses */
    const u8 *picture_piece_lists;     /* [45] lists of up to four pieces of SET_EFFECT_PIECES, $FF ends one */
    const u16le *color_lists;          /* [136] each list of 16 colors, in SET_COLOUR_LISTS */
    const u16le *enemy_descriptions;   /* [15] the EnemyKind of each kind of great enemy, in SET_ENEMY_KINDS */
    const ActorTileLoad *actor_tile_loads; /* [45] by the number the setup scripts and ActorTilesLoad have */
    const BossWeapon *boss_weapons;    /* [115] by number, what MARK_BOSS enemies strike with */
    const u16le *ring_grey_colors;     /* [5] the five greys of an entry that cannot be chosen */
    const u8 *ring_frame_tiles;        /* [10] sprite tiles the pictures of frame and marks go to, less 256 */
    const u8 (*ring_first_names)[2];   /* [7] by RingKind: where its things begin in the original's bags, which nothing reads
                                          here, and the number that the first has among the names */
    const u16le *shape_frame_lists;    /* [24] for each shape a hero can hold his frame list, FrameEntry in
                                          SET_OBJECT_ANIMATIONS; people begin with the one of shape 16 */
    const u8 *hero_held_shifts;        /* [4096] how far the held picture is shifted for each of 256 frames, by the shape
                                          0 to 7; first those of the second hero, then of the third: two signed
                                          digits, down and across */
    const u8 *hero_attack_columns;     /* [576] column in hero_attacks for a row made of distance, charge, ailment
                                          and chance */
    const u8 *enemy_attack_columns;    /* [576] the same for enemies, a column in enemy_attacks */
    const u8 *hero_attacks;            /* [320] animations of attacks, 40 for each shape */
    const u8 *enemy_attacks;           /* [8192] the same, 32 for each of 256 kinds: 16 with the first weapon, 16 with the
                                          second. Only 84 kinds are enemies with attacks; behind them lie other bytes,
                                          which people read who fight by their script: the girl, kind 0x8B, on map 38 */
    const u8 (*shadow_tiles)[8];       /* [10] upper halves of the shadows, eight lines of eight dots each */
    const u16le *effect_colours;       /* [1280] 256 rows of five colours for held things, numbers and spells */
    const u16le *recharge_colours;     /* [24] twelve pairs of colours of the recharge figures: while it
                                          recharges, then for each level of the charge; the eleventh pair for when
                                          the charge is at its end */
    const u16le *status_frame_tiles;   /* [30] tiles of a hero's frame in the status line, three lines of ten */
    const u8 (*status_shapes)[16];     /* [8] tiles of 4 colours with a shape that gets wider */
    const u8 *ring_icon_pictures;      /* [16896] the 176 icons: four tiles of three planes each, 24 bytes a tile */
    const u8 *ring_frame_pictures;     /* [640] the ring's frame and marks: ten pieces of two tiles each */
    const u16le *ring_icon_colors;     /* [955] 191 sets of colors for the icons, five each */
    const u8 *skin_frame_tiles;        /* [1024] eight frame tiles of 16 bytes for each skin */
    const u8 *window_background_tiles; /* [1024] tiles of the eight window backgrounds, 128 bytes each */
    const u8 *window_frame_tiles;      /* [448] 28 tiles of the window frame, 16 bytes each */
    const u16le *small_cursor_tiles;   /* [16] two tiles for sprites, two bit planes */
    const u16le *window_palettes;      /* [24] eight palettes of three colours for frames and backgrounds */
    const u16le *menu_colors;          /* [30] ten palettes of three colors for the menu */
    const u8 *shot_shapes;             /* [56] tiles of a missile, eight for each of seven shapes, $FF an empty
                                          one: kind 1 across, up and down; kind 2 the same; 3; 4; from 5 on. The
                                          tiles themselves are SET_HELD_TILES */
    const ShapeHeld *shape_held_table; /* [73] for each shape what is held */
    const u16le *shop_goods;           /* [16] for each shop where its list is in SET_SHOP_GOODS */
    const u16le *forge_prices;         /* [9] the smith's price by the level a weapon has; 65535 none */
    const ShopKind *shop_kinds;        /* [4] the kinds of thing the shops trade in */
    const u16le *thing_prices;         /* [75] the listed prices: 12 items, 21 helmets, 21 pieces of body armour, 21
                                          accessories; 65535 for what has none */
    const u16le *shop_texts;           /* [9] for each ShopText where it is in SET_SHOP_TEXTS */
    const RingIcon *ring_icons;        /* [205] the icons of all rings, one kind behind the other: six spells for each
                                          of seven elements, 8 elements (the last the girl's, in place of the
                                          seventh), 72 weapons, 21 helmets, 21 pieces of body armour, 21
                                          accessories, 12 items, 7 settings, the bin */
    const u16le (*ring_angles)[12];    /* [12] for each number of entries less one, the angle of each entry, 1024 a full
                                          turn; the rest of a row is 0 */
    const u8 *sine_table;              /* [256] sine of the first quarter turn in 1/256, 256 steps to the quarter;
                                          the last 17 are 255 */
    const u8 *barred_side_keep;        /* [5] which bits of the last barred side stay when a new one is noted, by
                                          half the new side's bit */
    const u8 *wall_half_sizes;         /* [36] half width and half height with which an actor meets walls, for
                                          each size number */
    const u8 *actor_half_sizes;        /* [24] half width and half height of an actor's body, for each size number */
    const u16le *tile_slot_tiles;      /* [77] number of the first tile of each slot of the shared store */
    const u16le *ring_refusal_ailments; /* [7] for each ring the ailments that forbid it */
    const u16le *setting_refusal_ailments; /* [7] for each entry of the settings ring the ailments that forbid it */
    const u16le *element_glow_colors;  /* [10] the ten colors of the glow: dark to white and back */
    const u8 *place_digit_pictures;    /* [128] the hexadecimal digits for the place on the map, eight rows each */
    const u16le *animation_scripts;    /* [380] the script of each animation, in SET_ACTOR_ANIMATIONS */
    /* the moves and attacks of the throwing enemy and of that of two parts: places in SET_ENEMY_SCRIPTS */
    const u16le *thrower_moves;        /* [8] script of the throwing enemy's move for each of 8 directions */
    const u16le *thrower_near_attacks; /* [8] script of the throwing enemy's attack near by for each of 8
                                          directions */
    const u16le *thrower_far_attacks;  /* [2] attack scripts of the second form far away */
    const u16le *thrower_middle_attacks; /* [2] attack scripts of the second form at middle distance */
    const s16le *thrown_first_speeds;  /* [16] first speed of the missile for each of 8 directions, across and down */
    const s16le *thrown_steering;      /* [16] the missile: speed added for each of 8 directions, across and down */
    const u16le *two_part_moves;       /* [8] move scripts by 4 directions, calm and then angry */
    const u16le *two_part_attacks_first; /* [4] calm attack scripts by direction, first list */
    const u16le *two_part_attacks_second; /* [4] calm attack scripts by direction, second list */
    const u16le *two_part_attacks_third; /* [4] calm attack scripts by direction, third list */
    const u16le *two_part_angry_first; /* [4] angry attack scripts by direction, first list */
    const u16le *two_part_angry_second; /* [4] angry attack scripts by direction, second list */
    const u16le *two_part_angry_third; /* [4] angry attack scripts by direction, third list */
    const u8 *second_part_animations;  /* [40] animation of the second part for each step, first form; $FF hides it */
    const u8 *second_part_animations_other; /* [51] the same for the other form */
    const u8 *second_part_mirrors;     /* [51] bits $C0: how the second part is mirrored in each step */
    const u16le *rider_moves;          /* [8] move script by mode and direction */
    const u16le *rider_attacks_a;      /* [4] attack scripts of the first mode by direction */
    const u16le *rider_attacks_b;      /* [4] more attack scripts of the first mode by direction */
    const u16le *rider_attacks_c;      /* [4] attack scripts of the second mode by direction */
    const u16le *rider_attacks_d;      /* [4] more attack scripts of the second mode by direction */
    const u16le *recolour_moves_near;  /* [4] move script for a near character by direction; this and the
                                          next seven in SET_ENEMY_SCRIPTS */
    const u16le *recolour_moves_near_rare; /* [4] the same, one time in three */
    const u16le *recolour_moves_far;   /* [4] move script for a far character by direction */
    const u16le *recolour_mode_scripts; /* [2] script of the change to the second mode for each variant */
    const u16le *recolour_attacks_close; /* [4] two attack scripts for each variant right at a character */
    const u16le *recolour_attacks_near_a; /* [16] attack scripts by variant, mode and direction */
    const u16le *recolour_attacks_near_b; /* [16] more attack scripts by variant, mode and direction */
    const u16le *recolour_attacks_in_line; /* [16] attack scripts for a character in line, NO_LINK for none */
    const u16le *side_part_animations_first; /* [25] animation of the first side part for each picture of its boss */
    const u16le *side_part_animations_second; /* [25] animation of the second side part for each picture of its boss */
    const u16le *faller_near_moves;    /* [4] script of the move for each direction of a near character */
    const u16le *faller_far_moves;     /* [4] script of the move for each direction of a character farther off */
    const u16le *faller_usual_attacks; /* [2] attack scripts of the first form */
    const u16le *faller_seldom_attacks; /* [2] attack scripts of the first form, one time in four */
    const u16le *faller_second_attacks; /* [3] attack scripts of the first form while field $7E is set */
    const u16le *faller_form2_usual_attacks; /* [2] attack scripts of the second form */
    const u16le *faller_form2_seldom_attacks; /* [2] attack scripts of the second form, one time in four */
    const u16le *faller_form2_second_attacks; /* [3] attack scripts of the second form while field $7E is set */
    const u16le *catcher_near_moves;   /* [4] script for each direction of a character close by */
    const u16le *catcher_middle_moves; /* [4] script for each direction of a character at middle distance */
    const u16le *catcher_far_moves;    /* [4] script for each direction of a character far off */
    const u16le *catcher_catch_scripts; /* [4] script of the catch for each direction of the character */
    const u16le *catcher_hurt_scripts; /* [3] script after a hit: at rest, hunting, holding */
    const u16le *orbit_attacks_first;  /* [2] attack scripts of the first form */
    const u16le *orbit_attacks_second; /* [2] attack scripts of the second form */
    const u16le *orbit_attacks_third;  /* [3] attack scripts of the third form */
    const u16le *orbit_special_attacks; /* [3] attack script of each form that comes one time in three */
    const u16le *orbit_near_attacks;   /* [3] attack script of each form for a near character in direction 1 */
    const s16le *orbit_part_middles;   /* [12] middle of each part's circle seen from the boss, across and down */
    const u16le *orbit_part_angles_x;  /* [6] angle each part starts with, for its place across */
    const u16le *orbit_part_angles_y;  /* [6] angle each part starts with, for its place down */
    const s16le *orbit_speed_gains;    /* [16] what is added to the speed for each of 8 directions, across and down */
    /* the _moves, _scripts, _attacks, _second and _third from here to the shooting boss: places in SET_ENEMY_SCRIPTS */
    const u16le *skimmer_moves_near;   /* [8] low floating boss: move script for each direction, character near. The
                                          original made it for 4 directions and looks things up by 8: the last four
                                          are those of the table behind it, skimmer_moves_far */
    const u16le *skimmer_moves_far;    /* [8] the same, character far; the last four are the first of
                                          skimmer_mode_scripts, so that he changes his mode instead of moving */
    const u16le *skimmer_mode_scripts; /* [5] low floating boss: script that goes to each mode */
    const u16le *skimmer_attacks_0;    /* [2] low floating boss: attack scripts in mode 0 */
    const u16le *skimmer_attacks_1;    /* [3] low floating boss: attack scripts in mode 1 */
    const u16le *skimmer_attacks_2;    /* [3] low floating boss: attack scripts in mode 2 */
    const u16le *skimmer_attacks_3;    /* [3] low floating boss: attack scripts in mode 3 */
    const u16le *skimmer_attacks_4;    /* [3] low floating boss: attack scripts in mode 4 */
    const u8 *skimmer_ground_pictures; /* [4] low floating boss: the pictures that have one on the ground */
    const u16le *skimmer_ground_animations; /* [4] low floating boss: animation on the ground for each of those
                                          pictures */
    const u16le *leaper_moves;         /* [8] leaping boss: move script for each direction of the character */
    const u16le *leaper_home_moves;    /* [6] leaping boss: scripts by chance from the home place */
    const u16le *leaper_outer_moves;   /* [6] leaping boss: script for each outer place */
    const u16le *leaper_attacks;       /* [4] leaping boss, first variant: attack scripts by chance */
    const u16le *leaper_attacks_well;  /* [2] leaping boss, first variant: scripts against a character without any
                                          condition */
    const u16le *leaper_attacks_second; /* [7] leaping boss, second variant: attack scripts by chance */
    const u16le *leaper_home_first;    /* [2] leaping boss, first variant: home place, across and down */
    const u16le *leaper_home_second;   /* [2] leaping boss, second variant: home place */
    const u16le *leaper_outer_first;   /* [12] leaping boss, first variant: six outer places, across and down */
    const u16le *leaper_outer_second;  /* [12] leaping boss, second variant: six outer places */
    const u16le *leaper_front_first;   /* [4] leaping boss, first variant: two places in front */
    const u16le *leaper_front_second;  /* [4] leaping boss, second variant: two places in front */
    const u16le *grabber_moves;        /* [4] lifting boss: move script for each direction of the character */
    const u16le *grabber_attacks_near; /* [3] lifting boss: attack script for directions 0 to 2, character near */
    const u16le *grabber_attacks_first; /* [3] lifting boss, first variant: scripts by chance */
    const u16le *grabber_attacks_other; /* [6] lifting boss, other variants: scripts by chance */
    const s32le (*grabber_pulls)[2];   /* [4] lifting boss: speed added for each of four directions, across and down,
                                          16.16 */
    const s16le *grabber_speeds;       /* [16] lifting boss: speed across and down for each of eight directions */
    const s16le *grabber_shot_steering; /* [16] lifting boss's shot: speed across and down for each of eight
                                          directions */
    const u16le *phantom_moves_near;   /* [4] see-through boss: move script for each direction, character near */
    const u16le *phantom_moves_far;    /* [4] see-through boss: move script for each direction, character far */
    const u16le *phantom_spare_moves;  /* [2] see-through boss, other shape: scripts by chance where the table has
                                          none */
    const u16le *phantom_spare_moves_turned; /* [2] the same with the top bit of the boss's mode set */
    const u16le *phantom_other_moves;  /* [4] see-through boss, other shape: move script for each direction, 0xFFFF
                                          for none */
    const u16le *phantom_other_moves_turned; /* [4] the same with the top bit of the boss's mode set */
    const u16le *phantom_attacks;      /* [7] see-through boss: attack scripts by chance */
    const u16le *phantom_attacks_turned; /* [9] the same with the top bit of the boss's mode set */
    const u16le *phantom_part_animations; /* [40] animation of the see-through boss's part for each pose */
    const u16le *marksman_attacks_first; /* [4] shooting boss, first variant: on the row right and left, off the row
                                          right and left */
    const u16le *marksman_right_second; /* [3] shooting boss, second variant: scripts on the row, character right */
    const u16le *marksman_left_second; /* [3] shooting boss, second variant: scripts on the row, character left */
    const u16le *marksman_off_right_second; /* [2] shooting boss, second variant: scripts off the row, character right */
    const u16le *marksman_off_left_second; /* [2] shooting boss, second variant: scripts off the row, character left */
    const u16le *marksman_right_third; /* [2] shooting boss, third variant: scripts on the row, character right */
    const u16le *marksman_left_third;  /* [2] shooting boss, third variant: scripts on the row, character left */
    const u16le *marksman_off_right_third; /* [2] shooting boss, third variant: off the row, right: healthy, worn down */
    const u16le *marksman_off_left_third; /* [2] shooting boss, third variant: off the row, left: healthy, worn down */
    const u16le *marksman_shot_animations; /* [8] shooting boss's shot: animation for each direction of flight */
    const u16le *marksman_shot_mirrors; /* [8] shooting boss's shot: mirror bits for each direction of flight */
    const s16le *marksman_shot_steering; /* [16] shooting boss's shot: speed added for each of eight directions,
                                          across and down */
    const u16le *holder_steps_turned;  /* [4] catching boss: step script for each direction, after a turn */
    const u16le *holder_steps_same;    /* [4] catching boss: step script for each direction, going on as before */
    const u16le *enemy_holder_far_scripts; /* [4] first form, character far: script for each direction */
    const u16le *enemy_holder_far_scripts_2; /* [3] second form, character far: three scripts, one by chance */
    const u16le *enemy_holder_near_scripts; /* [4] first form, character near: script for each direction */
    const u16le *enemy_holder_near_scripts_2; /* [4] second form, character near: script for each direction */
    const u16le *enemy_trail_turned;   /* [4] turned bit of a trailing part for each direction to its owner */
    const u16le *enemy_trail_turned_2; /* [4] the same for the second kind of part */
    const u16le *enemy_trail_animations; /* [4] second kind, form 0: animation for each direction to its owner */
    const u16le *enemy_trail_animations_2; /* [4] second kind, other form: animation for each direction to its owner */
    const u16le *hover_near_moves;     /* [8] script of the hovering boss's move for each direction of its
                                          character */
    const u16le *hover_attacks_first;  /* [3] attack scripts of the first variant beside its front */
    const u16le *hover_attacks_second; /* [3] attack scripts of the second variant beside its front */
    const u16le *hover_attacks_third;  /* [3] attack scripts of the third variant beside its front */
    const u16le *hover_front_attacks;  /* [2] attack scripts for a character in directions 1 to 3 */
    const s16le *hover_speed_gains;    /* [16] what is added to the speed for each of 8 directions, across and down */
    const s16le *rooted_ball_steering; /* [16] the rooted boss's ball: speed added for each of 8 directions, across and down */
    const u16le *rooted_mirrors;       /* [8] mirror bit of the rooted boss for each direction of its character */
    const u8 *arm_tip_tile_numbers;    /* [8] tile of an arm's tip for each direction */
    const u8 *arm_joint_tiles;         /* [4] tile of a joint for each picture of a tip */
    const u8 *arm_shrunk_tiles;        /* [4] tile of a tip for each picture of a joint */
    const u8 *arm_tip_mirrors;         /* [8] mirror bits of an arm's tip for each direction */
    const s16le *arm_steps;            /* [8] step from a piece's middle to the next for each picture: across, down */
    const s16le *arm_corners;          /* [8] corner of a piece from its middle for each picture: across, down */
    const u16le *spell_actor_routines; /* [31] number of the routine of the actor that shows each of the enemies' spells, ActorTest */
    const u16le *spell_actor_animations; /* [31] word kept in the record of that actor for each spell, also the
                                          number of its colours */
    const u16le *magic_sign_animations; /* [31] animation at the caster for each of the enemies' spells */
    const u16le *magic_hit_animations; /* [31] animation on the target for each of the enemies' spells */
    const u16le *magic_cast_sounds;    /* [31] sound at the caster for each of the enemies' spells, 0 for none */
    const u16le *magic_hit_sounds;     /* [31] sound on the target for each of the enemies' spells, 0 for none */
    const EffectLookRow *effect_looks; /* [10] what each effect is drawn with, by EffectLook */
    const TileBlock *effect_tile_blocks; /* [109] the looks' blocks of tiles, each look's together */
    const PieceShape *light_shapes;    /* [5] the pictures of a light that closes in on a target */
    const PieceShape (*chaser_shapes)[3]; /* [9] a chaser's pieces in three sizes: for each of the eight directions,
                                          then for the tail */
    const u8 *chaser_piece_sizes;      /* [10] size, 0 to 2, of a chaser's ten pieces, the last piece first */
    const s8 *chaser_piece_waits;      /* [10] how far each piece follows behind on the trail, below 0; the last
                                          piece first */
    const PieceShape (*big_picture_shapes)[16]; /* [2] the two frames of the large picture at a target, 16 sprites each */
    const PieceShape (*star_shapes)[10]; /* [10] the frames of a star that flashes up, ten sprites each */
    const PieceShape (*wheel_shapes)[4]; /* [5] the pictures of a bubble of the wheel, four sprites each */
    const PieceShape (*spark_run_shapes)[6]; /* [16] rows of six pictures of the spark's trail, by the last direction
                                          times 4 and the new one */
    const PieceShape (*spark_past_shapes)[4]; /* [4] the spark's last piece when it has passed the target: four pictures
                                          for each direction */
    const PieceShape (*spark_ahead_shapes)[4]; /* [4] the spark's last piece when the target is still ahead: four
                                          pictures for each direction */
    const PieceShape *gust_shapes;     /* [4] the pictures of a piece that flies past */
    const u16le *wanderer_intervals;   /* [15] time between two new wandering sprites, for 1 to 15 in event flag $F7 */
    const u16le *sine_quarter;         /* [65] sine of a quarter turn in 64 steps, 256 for 1 */
    const u8 *dot_tiles;               /* [128] eight small tiles of two planes, sent when the text engine has
                                          started */

    /* Links the code names by itself, each a list of offsets in one set: the rows of tools/links.csv. */
    const u16le *menu_help_texts;      /* [9] the help texts of the menu screens by g.help_text, in SET_MENU_TEXTS */
    const u16le *menu_words;           /* [11] by MenuWord (menu/menu_text.h), in SET_MENU_TEXTS */
    const u16le *menu_pieces;          /* [9] by MenuPiece (menu/window.h), in SET_MENU_LAYOUTS */
    const u16le *rider_scripts;        /* [6] riding boss: by RIDER_..., in SET_ENEMY_SCRIPTS */
    const u16le *pouncer_scripts;      /* [6] pouncing boss: by POUNCER_..., in SET_ENEMY_SCRIPTS */
    const u16le *faller_scripts;       /* [5] falling boss: by FALLER_..., in SET_ENEMY_SCRIPTS */
    const u16le *catcher_scripts;      /* [6] catching boss: by CATCHER_..., in SET_ENEMY_SCRIPTS */
    const u16le *orbit_scripts;        /* [5] boss with circling parts: by ORBIT_..., in SET_ENEMY_SCRIPTS */
    const u16le *hover_scripts;        /* [6] hovering boss: by HOVER_..., in SET_ENEMY_SCRIPTS */
    const u16le *setup_scripts;        /* [1] by SETUP_..., in SET_SETUP_SCRIPTS */
    const u16le *recolour_scripts;     /* [3] boss that changes its colours: by RECOLOUR_..., in SET_ENEMY_SCRIPTS */
    const u16le *thrower_scripts;      /* [5] throwing enemy: by THROWER_..., in SET_ENEMY_SCRIPTS */
    const u16le *two_part_scripts;     /* [4] enemy of two parts: by TWO_PART_..., in SET_ENEMY_SCRIPTS */
    const u16le *skimmer_scripts;      /* [1] low floating boss: by SKIMMER_..., in SET_ENEMY_SCRIPTS */
    const u16le *leaper_scripts;       /* [1] leaping boss: by LEAPER_..., in SET_ENEMY_SCRIPTS */
    const u16le *grabber_scripts;      /* [4] lifting boss: by GRABBER_..., in SET_ENEMY_SCRIPTS */
    const u16le *phantom_scripts;      /* [5] see-through boss: by PHANTOM_..., in SET_ENEMY_SCRIPTS */
    const u16le *marksman_scripts;     /* [6] shooting boss: by MARKSMAN_..., in SET_ENEMY_SCRIPTS */
    const ReadySpeed *ready_speeds;    /* [28] the speeds that the orders 0x8F to 0xAA of an animation set */
    const u8 *swapped_letters;         /* [32] two tiles of 4 colours that take the place of two of SET_LINE_TILES for a while */
} DataTables;

extern DataTables data;

#endif
