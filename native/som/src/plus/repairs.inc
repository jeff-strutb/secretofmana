/*
 * repairs.inc: mistakes in the original's data that are put right in both games. The rows are those of plus/data_rows.inc and come before
 * them. The water of the fountains is put right by the converter (tools/convert/art.c).
 */

/* ---- what is where ---- */

/* the earth's seed raises the flag of its own spirit */
NUMBERS(REPAIRS, SET(MAP_OBJECTS), 26512, 0x91)
NUMBERS(REPAIRS, SET(MAP_OBJECTS), 26528, 0x91)
/* the way into the vampire's room is no door that opens */
NUMBERS(REPAIRS, TABLE(doors), 3171, 0x80)
/* the western end of the frozen land is there to land on, not a town at the other end */
NUMBERS(REPAIRS, TABLE(world_maps), 69, 0xC5, 0x32, 0x32)
NUMBERS(REPAIRS, TABLE(world_maps), 81, 0x08, 0x10, 0x0E)
/* the king of Pandora goes to bed by the door, also when he is spoken to before one has left the room */
NUMBERS(REPAIRS, SET(EVENTS_FIRST), 19803, 0x06)
NUMBERS(REPAIRS, SET(EVENTS_FIRST), 20005, 0x06)
NUMBERS(REPAIRS, SET(EVENTS_FIRST), 20009, 0x06)
NUMBERS(REPAIRS, SET(EVENTS_FIRST), 20016, 0x06)
NUMBERS(REPAIRS, SET(MAP_OBJECTS), 25858, 0x05, 0x0B, 0x09, 0x00, 0x01, 0x01, 0x07, 0xBD)
NUMBERS(REPAIRS, SET(MAP_OBJECTS), 25870, 0x81)
NUMBERS(REPAIRS, SET(MAP_OBJECTS), 25875, 0x0D)
NUMBERS(REPAIRS, SET(MAP_OBJECTS), 25879, 0x02, 0x07, 0xBC)
NUMBERS(REPAIRS, SET(MAP_OBJECTS), 25886, 0x82)
NUMBERS(REPAIRS, SET(MAP_OBJECTS), 25890, 0x04, 0x0B, 0x0E, 0x00, 0x00, 0x00, 0x00, 0xA0)
NUMBERS(REPAIRS, SET(MAP_OBJECTS), 25902, 0x80)
/* no drum before the ice castle, and no rope in the barracks of Pandora, where they led out of the story */
NUMBERS(REPAIRS, TABLE(map_headers), 604, 0x00)
NUMBERS(REPAIRS, TABLE(map_headers), 2124, 0x20)
/* three spots where one could walk in and not out: at the wind's temple, in the caves of Matango, and in the pure land */
NUMBERS(REPAIRS, SET(MAP_PIECES), 87068, 0xB9, 0xE8, 0x18, 0x26)
NUMBERS(REPAIRS, SET(MAP_PIECES), 87077, 0xB9, 0xE8, 0x18)
NUMBERS(REPAIRS, SET(MAP_PIECES), 87409, 0xE5, 0xAB, 0x86, 0xE8, 0x18, 0xA7, 0x3C, 0x86, 0xE8, 0x1D, 0xA7, 0x86)
NUMBERS(REPAIRS, SET(MAP_PIECES), 87424, 0x6D)
NUMBERS(REPAIRS, SET(MAP_PIECES), 90812, 0x7B)
NUMBERS(REPAIRS, SET(MAP_PIECES), 217023, 0x49)
/* The rope leads out of the ruins by their front door. Two of the maps in the open share a list of events; the third, a balcony, gets one
   on arrival, 554, that says which door it is. */
NUMBERS(REPAIRS, SET(MAP_EVENTS), 4070, 0x47, 0x06)
NUMBERS(REPAIRS, SET(MAP_EVENTS), 4156, 0x54, 0x05)
NUMBERS(REPAIRS, TABLE(map_event_lists), 810, 0xE6, 0x0F, 0x3C, 0x10)
NUMBERS(REPAIRS, TABLE(map_headers), 3251, 0x04)

/* ---- music ---- */

/* the underground city by its back door, the tropics from the air, and where the cannons land: the song of the place begins */
NUMBERS(REPAIRS, TABLE(map_headers), 347, 0x05)
NUMBERS(REPAIRS, TABLE(tile_kind_lists), 10175, 0x00)
NUMBERS(REPAIRS, SET(MAP_EVENTS), 424, 0x10, 0x07, 0xBA, 0x0B, 0xC1, 0x0B, 0xC3, 0x0B, 0xC0, 0x0B, 0xC0, 0x0B, 0xBE, 0x0B, 0xBE)
NUMBERS(REPAIRS, SET(MAP_PIECES), 177595, 0xBF, 0xBF)
NUMBERS(REPAIRS, SET(MAP_EVENTS), 2042, 0x24, 0x07)
NUMBERS(REPAIRS, TABLE(map_headers), 459, 0x05)
NUMBERS(REPAIRS, TABLE(map_headers), 1243, 0x05)
NUMBERS(REPAIRS, TABLE(map_headers), 1251, 0x05)
NUMBERS(REPAIRS, TABLE(map_headers), 1259, 0x05)
NUMBERS(REPAIRS, TABLE(map_headers), 1267, 0x05)
NUMBERS(REPAIRS, TABLE(map_headers), 1275, 0x05)
NUMBERS(REPAIRS, TABLE(map_headers), 1371, 0x05)
NUMBERS(REPAIRS, TABLE(tile_kind_lists), 959, 0x17)
NUMBERS(REPAIRS, SET(MAP_EVENTS), 606, 0x0A, 0x07, 0xEF, 0x09, 0x06, 0x06)
NUMBERS(REPAIRS, SET(MAP_EVENTS), 1864, 0x0D, 0x07)
NUMBERS(REPAIRS, SET(MAP_EVENTS), 1868, 0x06, 0x06, 0x24, 0x07)
NUMBERS(REPAIRS, SET(MAP_EVENTS), 1874, 0x06, 0x06, 0x1F)
NUMBERS(REPAIRS, SET(MAP_EVENTS), 1880, 0x06, 0x06, 0x0A, 0x07, 0xB2, 0x08, 0x7F, 0x02)
NUMBERS(REPAIRS, SET(MAP_EVENTS), 1890, 0x0E, 0x07)
NUMBERS(REPAIRS, SET(MAP_EVENTS), 1894, 0x06, 0x06)
NUMBERS(REPAIRS, SET(MAP_EVENTS), 1992, 0x05, 0x07)
NUMBERS(REPAIRS, SET(MAP_EVENTS), 1996, 0x06, 0x06)
NUMBERS(REPAIRS, SET(MAP_PIECES), 17589, 0xBF)
NUMBERS(REPAIRS, SET(MAP_PIECES), 17602, 0xBF)

/* ---- animations and pictures ---- */

/* the whip's strongest blow, up and down: the hands do not jump from side to side */
NUMBERS(REPAIRS, SET(OBJECT_ANIMATIONS), 26559, 0x94)
NUMBERS(REPAIRS, SET(OBJECT_ANIMATIONS), 26565, 0x90)
NUMBERS(REPAIRS, SET(OBJECT_ANIMATIONS), 26571, 0x90)
NUMBERS(REPAIRS, SET(OBJECT_ANIMATIONS), 26577, 0x94)
NUMBERS(REPAIRS, SET(OBJECT_ANIMATIONS), 26592, 0x90)
NUMBERS(REPAIRS, SET(OBJECT_ANIMATIONS), 26598, 0x94)
NUMBERS(REPAIRS, SET(OBJECT_ANIMATIONS), 26604, 0x94)
NUMBERS(REPAIRS, SET(OBJECT_ANIMATIONS), 26610, 0x90)
/* the fire and water beings use the pictures that they have */
NUMBERS(REPAIRS, SET(ACTOR_SCRIPTS), 8707, 0x0E)
NUMBERS(REPAIRS, SET(ACTOR_SCRIPTS), 16130, 0x07)
NUMBERS(REPAIRS, SET(ACTOR_SCRIPTS), 16136, 0x0F)
NUMBERS(REPAIRS, SET(ACTOR_SCRIPTS), 16182, 0x0E)
NUMBERS(REPAIRS, SET(ACTOR_SCRIPTS), 16231, 0x0E)
NUMBERS(REPAIRS, SET(ACTOR_SCRIPTS), 16253, 0x06)
/* its head comes out once and not again at once: this step counts as an attack */
NUMBERS(REPAIRS, SET(ENEMY_SCRIPTS), 4532, 0x15, 0x5E, 0x1E)
NUMBERS(REPAIRS, SET(ENEMY_SCRIPTS), 7774, 0x11, 0x09, 0x00, 0x01, 0x00, 0xFF)
/* six pictures of the snakes have no boxes, where the picture behind was read as some that float beside them */
NUMBERS(REPAIRS, SET(ACTOR_PICTURES), 30436, 0x01, 0x00, 0xF0, 0xF0, 0x60, 0x2A, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00)
NUMBERS(REPAIRS, SET(ACTOR_PICTURES), 30448, 0x01, 0x00, 0xF0, 0xF0, 0x68, 0x2A, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00)
NUMBERS(REPAIRS, SET(ACTOR_PICTURES), 30460, 0x01, 0x00, 0xF8, 0xF8, 0xA8, 0x0A, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00)
NUMBERS(REPAIRS, SET(ACTOR_PICTURES), 30472, 0x01, 0x00, 0xF0, 0xF0, 0x6C, 0x2A, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00)
NUMBERS(REPAIRS, SET(ACTOR_PICTURES), 30484, 0x01, 0x00, 0xF8, 0xF8, 0xAA, 0x0A, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00)
NUMBERS(REPAIRS, SET(ACTOR_PICTURES), 30496, 0x01, 0x00, 0xF0, 0xF0, 0x64, 0x2A, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00)
NUMBERS(REPAIRS, SET(ACTOR_ANIMATIONS), 4511, 0x20, 0x77)
NUMBERS(REPAIRS, SET(ACTOR_ANIMATIONS), 4514, 0xE4, 0x76)
NUMBERS(REPAIRS, SET(ACTOR_ANIMATIONS), 4520, 0xE4, 0x76)
NUMBERS(REPAIRS, SET(ACTOR_ANIMATIONS), 4524, 0xF0, 0x76)
NUMBERS(REPAIRS, SET(ACTOR_ANIMATIONS), 4528, 0xFC, 0x76)
NUMBERS(REPAIRS, SET(ACTOR_ANIMATIONS), 4532, 0x08, 0x77)
NUMBERS(REPAIRS, SET(ACTOR_ANIMATIONS), 4536, 0x14, 0x77)
/* the strongest change of form goes on to an animation that bosses have as well */
NUMBERS(REPAIRS, SET(SPELL_SCRIPTS), 3078, 0x2F)
/* the last fight: its own settings of the screen, in which the ground is not mixed with what lies behind it */
NUMBERS(REPAIRS, TABLE(map_screen_settings), 225, 0x00, 0x11, 0x00, 0x00, 0x17, 0x10, 0x7F, 0x02, 0x14)
NUMBERS(REPAIRS, TABLE(map_headers), 2029, 0x19)
/* the horizon of the flight: its upper edge without dots, its lower one in the colours of the ground */
NUMBERS(REPAIRS, SET(FLIGHT_HORIZON_TILES), 288, 0xAA)
NUMBERS(REPAIRS, SET(FLIGHT_HORIZON_TILES), 334, 0xFF)
NUMBERS(REPAIRS, SET(FLIGHT_HORIZON_TILES), 2592,
        0xFF, 0x00, 0x00, 0x00, 0xFF, 0xFF, 0x00, 0xFF, 0x00, 0xFF, 0x00, 0xFF, 0x00, 0xFF, 0x00, 0xFF, 0xFF, 0x00)
NUMBERS(REPAIRS, SET(FLIGHT_HORIZON_TILES), 2612, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00)

/* ---- weapons and orbs ---- */

/* The sword that the Mana Magic makes has a number of its own, 0xBE, so that the ninth sword can be told from it; that one is a sword like
   the others. */
NUMBERS(REPAIRS, TABLE(weapons), 264, 0x4B, 0x38)
NUMBERS(REPAIRS, TABLE(weapons), 2850, 0x01, 0x05, 0x05, 0x00, 0x00, 0x00, 0x00, 0x04, 0x00, 0x63, 0x7F, 0x00, 0x00, 0x63, 0x00)
/* the spear is given to a party that has none, also when an orb for it has been found before */
NUMBERS(REPAIRS, SET(EVENTS_FIRST), 13391, 0x3F, 0x03, 0x00)
/* one orb too many of a kind is left, and the event that finds it goes on */
NUMBERS(REPAIRS, SET(EVENTS_SECOND), 19562, 0x8F)
NUMBERS(REPAIRS, SET(EVENTS_SECOND), 19616, 0x8F)
NUMBERS(REPAIRS, SET(EVENTS_SECOND), 19641, 0x8F)
NUMBERS(REPAIRS, SET(EVENTS_SECOND), 19668, 0x8F)
NUMBERS(REPAIRS, SET(EVENTS_SECOND), 19694, 0x8F)
NUMBERS(REPAIRS, SET(EVENTS_SECOND), 19719, 0x8F)
NUMBERS(REPAIRS, SET(EVENTS_SECOND), 19750, 0x8F)
NUMBERS(REPAIRS, SET(EVENTS_SECOND), 19777, 0x02)
