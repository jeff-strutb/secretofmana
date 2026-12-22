/* The sets of data (data.h). One line each, with what it holds: DATA_SET(ENEMY_SCRIPTS)  then a comment */
DATA_SET(SHOP_GOODS)    /* what each shop sells: a code for each thing, 12 at most, $FF behind the last (data.shop_goods) */
DATA_SET(SHOP_TEXTS)    /* what shopkeepers and the smith say in a ring menu, in the form of all texts (data.shop_texts) */
DATA_SET(ACTOR_SCRIPTS)         /* what enemies, people and unled heroes do: sprite/script_commands.h */
DATA_SET(BATTLE_TEXTS)      /* the pieces of the messages of a fight, and the two scripts that open and close their window: codes up to a 0 */
DATA_SET(PLACE_NAMES)       /* the names of the places a game is saved at, and the refusals of rope and drum: codes up to a 0 */
DATA_SET(TITLE_SCENERY)         /* title: the packed picture behind the prologue: the tree of its codes, its 232 colours, its dots; one piece, no links */
DATA_SET(SONGS)                 /* the songs' sequences, a block for each (audio/sound_data.h) */
DATA_SET(EFFECTS)               /* the sound effects' sequences */
DATA_SET(SAMPLES)               /* the instruments' samples */
DATA_SET(HELD_TILES)    /* tiles of held pictures, missiles and spells, 24 bytes each (engine/object_tiles.h); a tile's place is its number times 24 */
DATA_SET(CASTING_TILES) /* the same form: what is shown while a hero casts, 64 tiles from tile 2n on for picture n */
DATA_SET(DIGIT_TILES)   /* the same form: 50 tiles, the digits of the numbers over the heads in three sizes */
DATA_SET(TITLE_TABLES)          /* the opening: one TitleTables (title/title_data.h) */
DATA_SET(TITLE_PROLOGUE)        /* lines of the prologue: blanks before it, letters as tile numbers (a space for the blank), 0; a last 0 */
DATA_SET(TITLE_MAKERS)          /* the lines with the makers' names, the same way */
DATA_SET(TITLE_LETTERS)         /* 128 tiles of 16 colours: the letters, the logo, the presenter's name */
DATA_SET(TITLE_FLYER_TILES)     /* 9 tiles of 16 colours, in the order of a flyer's sprites */
DATA_SET(TITLE_SKY_TILES)       /* 46 tiles of 16 colours: all sprites of the sky */
DATA_SET(TITLE_PICTURE_TILES)   /* 17 tiles of 16 colours: the sky's picture */
DATA_SET(TITLE_PANEL_TILES)     /* 512 tiles of 4 colours: the sky's panel */
DATA_SET(WORLD_FIELDS)          /* the world: 512 rows of 512 fields, a byte each, unpacked (engine/flight_map.h) */
DATA_SET(FLIGHT_GROUND)         /* the 256 tiles of the ground: 64 bytes each, a byte a dot, the row of colours in its high half */
DATA_SET(FLIGHT_PALETTES)       /* two sets of 15 rows of 15 colours, u16: the usual ones, those with FLIGHT_HOVERING */
DATA_SET(FLIGHT_HORIZON_TILES)  /* 128 tiles of 16 colours for the two layers of the horizon */
DATA_SET(FLIGHT_HORIZON_NEAR)   /* the near layer: 224 columns of 16 tile words, from the top down */
DATA_SET(FLIGHT_HORIZON_FAR)    /* the far layer: 160 columns, the same */
DATA_SET(FLIGHT_CREATURE)       /* 128 sprite tiles of the creature that carries the heroes */
DATA_SET(WORLD_MARKS)           /* five tiles of 16 colours: the marks on the map of the world */
DATA_SET(NAMES)             /* the names of the spells, things and enemies, and what the menus tell of weapons and spells: codes up to a 0 */
DATA_SET(MENU_TEXTS)        /* the menu screens' titles, labels, help and words, the names of ailments and weapon kinds: codes up to a 0, $7F between lines */
DATA_SET(MENU_LAYOUTS)      /* the menu screens' windows, the places of their labels and their fixed pictures: menu/window.h */
DATA_SET(FONT)              /* the letters' dots: SoM 12 rows of 8 from code $80 on; SD2 512 letters in pages of 128, 12 rows of 12, packed */
DATA_SET(EVENTS_FIRST)          /* the events 0 to 0x3FF: orders with texts among them (engine/events.h; data.event_starts_low) */
DATA_SET(EVENTS_SECOND)         /* the events 0x400 to 0x7FF (data.event_starts_high) */
DATA_SET(MAP_OBJECTS)           /* 512 MapObjects, one for each map, then the MapObject records of all (engine/object_appear.h) */
DATA_SET(CREATURE_PICTURES)     /* flight: the creature's parts: a byte with rows and columns, then a tile word for each sprite; and lists of two or three links to such pictures */
DATA_SET(HOVER_PICTURES)        /* flight: the hovering thing: a count, then four bytes a piece: shift down, shift across, tile word */
DATA_SET(STATUS_ICONS)          /* the icons in the status line, the heroes and what they can be changed into: data_item(), 16 of four tiles, 128 bytes each */
DATA_SET(STAFF_ROLL_LETTERS)    /* 64 tiles of 4 colours, unpacked by the converter; the roll's text itself lies in the event texts */
DATA_SET(SPELL_SCRIPTS)         /* what the picture of a spell or an item goes through: orders and steps in the form of SET_OBJECT_ANIMATIONS (engine/effect_script.h) */
DATA_SET(SPELL_FRAMES)          /* lists of links in this set, one for each frame, and the pictures they lead to, in the form of SET_HELD_FRAMES: spells and items */
DATA_SET(CASTING_FRAMES)        /* the same: the pictures before a hero who casts */
DATA_SET(OBJECT_ANIMATIONS)     /* the animations of the map's objects: lists of three links an animation, the steps they lead to (two bytes each, orders from 0x80 on), and the frame lists (FrameEntry) */
DATA_SET(PERSON_FRAMES)         /* the frames of the bodies of heroes, people and three enemies: lists of links, then for each frame its form, tiles, pieces and boxes */
DATA_SET(ENEMY_FRAMES)          /* the same of all other enemies and things */
DATA_SET(HELD_FRAMES)           /* the frames of what is held: lists of links, then for each frame its form, tiles, pieces and box */
DATA_SET(BODY_TILES)            /* the tiles of the bodies, 32 bytes each; over 64 KB, read with data_item() by ObjectKind.tiles, 64 bytes a unit */
DATA_SET(ENEMY_SCRIPTS)         /* actor-scripts: scripts, steps and step tables of the great enemies (actor/enemy_script.h) */
DATA_SET(ENEMY_KINDS)           /* an EnemyKind for each kind of great enemy (actor/enemy_script.h; data.enemy_descriptions) */
DATA_SET(SETUP_SCRIPTS)         /* what is set up for a big enemy's fight (actor/setup_script.h; data.big_enemy_setup_scripts) */
DATA_SET(ENEMY_COLOUR_SETS)     /* two bytes for each set of colours a big enemy needs: set, number of its list; 0xFF ends (data.enemy_color_lists) */
DATA_SET(COLOUR_LISTS)          /* 16 colours each, u16le (data.color_lists) */
DATA_SET(ACTOR_ANIMATIONS)      /* the big enemies' animations: pictures with their time, and commands (actor/animation_commands.h; data.animation_scripts) */
DATA_SET(ACTOR_PICTURES)        /* their pictures: sprites or pieces of map, then three boxes (actor/actor_picture.h) */
DATA_SET(ACTOR_MAP_SQUARES)     /* the pieces of map of those drawn as a layer, unpacked: tile words, or a byte a tile for the turning layer */
DATA_SET(ACTOR_TILES)           /* their tiles, unpacked: data_item(), 32 bytes (data.actor_tile_loads) */
DATA_SET(EFFECT_PIECES)         /* 12 pieces of the effects' pictures, unpacked: data_item(), 32 tiles of 32 bytes each (data.picture_piece_lists) */
DATA_SET(TILE_SLOT_STARTS)      /* what the 77 slots of the tile store begin with, 77 bytes for each kind of enemy (actor/actor_tiles.h) */
DATA_SET(MAP_EVENTS)            /* the events of the maps, u16 each, the number in the low 12 bits: with MAP_HAS_ARRIVAL_EVENT first the one of the arrival, then one for each tile that has one (data.map_event_lists) */
DATA_SET(MAP_PIECE_LISTS)       /* what each map is put together from: lists of MapPieceEntry (data.map_piece_lists) */
DATA_SET(MAP_PIECES)            /* the packed pieces of the maps, over 64 KB: width and height less one, the small parts that lie in it, then the codes of its fields (engine/map_pieces.c; data.map_piece_places) */
DATA_SET(MAP_TILE_WORDS)        /* packed tile words of the maps' tiles of 16 dots, codes of two bits (engine/map_tiles_unpack.c; data.tile_word_sets) */
DATA_SET(TILE_RUNS)             /* what each map's tiles are put together from: lists of TileRun (data.tile_sets) */
DATA_SET(MAP_TILES_WHOLE)       /* tiles of 16 colours for the maps: data_item(), 32 bytes each; the turning pictures from tile 1024 on */
DATA_SET(MAP_TILES_THREE)       /* tiles kept with three planes: data_item(), 24 bytes each */
DATA_SET(MAP_TILES_TWO)         /* tiles kept with two planes: data_item(), 16 bytes each */
DATA_SET(MOVING_TILE_LISTS)     /* the tiles of the maps that move: lists of MovingTileEntry (data.moving_tile_sets) */
DATA_SET(LOGO_TILES)            /* 128 tiles of 4 colours: the game's logo over the first scene */
DATA_SET(LINE_TILES)            /* 48 tiles of 4 colours: the fixed ones of the status line */
